/*
 * Copyright 2021 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "tf_benchmark.h"
#include "fsl_debug_console.h"
#include "app.h"

#ifdef USE_NPU
#include "tensorflow/lite/micro/kernels/neutron/neutron.h"
#endif

#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_profiler.h"

#ifndef __XCC__
#include <cmsis_compiler.h>
#else
#define __ALIGNED(x) __attribute__((aligned(x)))
#endif

const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;
TfLiteTensor* output = nullptr;
TfLiteTensor* output_t = nullptr;

static int kTensorArenaSize = 4;

#ifdef KTENSOR_ARENA_SIZE_MEM
constexpr int kTensorArenaSize_mem = KTENSOR_ARENA_SIZE_MEM;
constexpr int kTensorArenaSize_flash = KTENSOR_ARENA_SIZE_FLASH;
#else
constexpr int kTensorArenaSize_mem = 5*1024 * 1024;
constexpr int kTensorArenaSize_flash = 5*1024 * 1024;
#endif

/* A 0-D (scalar) tensor omits the flatbuffer shape field, so shape() is
 * nullptr; dereferencing it does not fault here, it reads a garbage
 * dimension count. Report zero dimensions, the shape of a scalar. */
static const int32_t* tensor_shape_data(const tflite::Tensor* tensor)
{
    auto* shape = tensor->shape();
    return shape ? shape->data() : nullptr;
}

static int32_t tensor_shape_size(const tflite::Tensor* tensor)
{
    auto* shape = tensor->shape();
    return shape ? (int32_t)shape->size() : 0;
}

static const char* tensor_data_type_name(const tflite::Tensor* tensor)
{
    switch (tensor->type()){
    case kTfLiteFloat32:
        return "FLOAT32";
    case kTfLiteInt32:
        return "INT32";
    case kTfLiteUInt8:
        return "UINT8";
    case kTfLiteInt8:
        return "INT8";
    case kTfLiteInt16:
        return "INT16";
    case kTfLiteInt4:
        return "INT4";
    default:
        return "NoType";
    }
}

/* Register one graph output tensor and return its slot. */
static int32_t register_output_tensor(NNServer* server,
                                     const tflite::Tensor* tensor,
                                     int tensor_index)
{
    int32_t slot = server->output.num_outputs;
    if (slot >= (int32_t)(sizeof(server->output.name) / sizeof(server->output.name[0]))){
        return -1;
    }

    server->output.name[slot] = (char*)(tensor->name() ? tensor->name()->c_str() : "");
    server->output.shape_data[slot] = tensor_shape_data(tensor);
    server->output.shape_size[slot] = tensor_shape_size(tensor);
    server->output.tensor_idx[slot] = tensor_index;
    strncpy(server->output.data_type[slot], tensor_data_type_name(tensor),
            sizeof(server->output.data_type[slot]) - 1);
    server->output.data_type[slot][sizeof(server->output.data_type[slot]) - 1] = '\0';
    server->output.num_outputs++;

    return slot;
}

class BProfiler : public tflite::MicroProfilerInterface {
public:
    explicit BProfiler(NNServer* server): server_(server){}

    void Reset() { failed_ = false; }
    bool failed() const { return failed_; }

    uint32_t BeginEvent(const char* tag) {
        TFLITE_DCHECK(tag != nullptr);
        event_tag_ = tag;
        start_time_ = os_clock_now();
        return 0;
    }

    void EndEvent(uint32_t event_handle) {
        if (failed_){
            return;
        }
        const int32_t layer = server_->layers.num_layers;
        if (layer < 0 || layer >= MR_MAX_LAYERS || !server_->layers.name[layer]){
            PRINTF("Model profiling has no layer metadata for event %ld (capacity=%u).\r\n",
                   (long)layer, (unsigned int)MR_MAX_LAYERS);
            failed_ = true;
            return;
        }
        int64_t end_time = os_clock_now() - start_time_;
        server_->run_ns += end_time;
#ifdef DEBUG
        PRINTF("%s - %s took %u us\r\n", server_->layers.name[layer], event_tag_, (int32_t)(end_time));
#endif
        server_->layers.timing[layer] += end_time;
        server_->layers.type[layer] = (char*)event_tag_;
        server_->layers.num_layers++;
	}

private:
    NNServer* server_;
    int64_t start_time_ = { 0 };
    const char* event_tag_ = { nullptr };
    bool failed_ = false;
    TF_LITE_REMOVE_VIRTUAL_DELETE;
};

int Model_Setup(NNServer* server) {
    memset(server->layers.name, 0, sizeof(server->layers.name));
    model = tflite::GetModel(server->model_upload);
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        PRINTF("Model provided is schema version %d not equal "
               "to supported version %d.",
                model->version(), TFLITE_SCHEMA_VERSION);
        return kStatus_Fail;
    }
    auto* subgraphs = model->subgraphs();
    const tflite::SubGraph* subgraph = (*subgraphs)[0];
    auto tensors = subgraph->tensors();
    /* operators() is nullptr if the graph has no operators (an optional flatbuffer field). */
    const flatbuffers::Vector<flatbuffers::Offset<tflite::Operator>>* operators = subgraph->operators();
    const size_t operators_size = operators ? operators->size() : 0;
    if (operators_size > MR_MAX_LAYERS){
        PRINTF("Model has too many layers: count=%u, capacity=%u.\r\n",
               (unsigned int)operators_size, (unsigned int)MR_MAX_LAYERS);
        return kStatus_Fail;
    }
    server->output.num_outputs = 0;
    for (size_t i = 0; i < operators_size; i++) {
        const tflite::Operator* cur_operator = (*operators)[i];
        /* inputs()/outputs() are nullptr if the operator has none. */
        auto* outputs = cur_operator->outputs();
        auto* inputs = cur_operator->inputs();
        server->layers.shape_data[i] = nullptr;
        server->layers.shape_size[i] = 0;
        if (inputs && inputs->size() > 0) {
            int input_idx = (int)(*inputs)[0];
            if (input_idx != kTfLiteOptionalTensor){
                if (input_idx < 0 || (size_t)input_idx >= tensors->size()){
                    PRINTF("Model layer %u has invalid first input tensor index %d.\r\n",
                           (unsigned int)i, input_idx);
                    return kStatus_Fail;
                }
                const tflite::Tensor* input_tensor = (*tensors)[input_idx];
                server->layers.shape_data[i] = tensor_shape_data(input_tensor);
                server->layers.shape_size[i] = tensor_shape_size(input_tensor);
            }
        }
        server->layers.name[i] = (char*)"";
        if (outputs && outputs->size() > 0){
            int idx = (int)(*outputs)[0];
            if (idx < 0 || (size_t)idx >= tensors->size()){
                PRINTF("Model layer %u has invalid first output tensor index %d.\r\n",
                       (unsigned int)i, idx);
                return kStatus_Fail;
            }
            const tflite::Tensor* tensor = (*tensors)[idx];
            server->layers.name[i] = (char*)(tensor->name() ? tensor->name()->c_str() : "");
        }
    }

    server->output.outputs_size = subgraph->outputs()->size();
    if (server->output.outputs_size >
        (int32_t)(sizeof(server->output.index) / sizeof(server->output.index[0]))){
        PRINTF("Model has more graph outputs than supported.\r\n");
        return kStatus_Fail;
    }
    for (int i = 0; i < server->output.outputs_size; i++)
    {
        int idx = (int)(*subgraph->outputs())[i];
        if (idx < 0 || (size_t)idx >= tensors->size()){
            PRINTF("Model graph output %d has invalid tensor index %d.\r\n", i, idx);
            return kStatus_Fail;
        }
        /* Reuse records for repeated graph outputs by tensor index, not name. */
        int32_t slot = -1;
        for (int j = server->output.num_outputs - 1; j >= 0; j--){
            if (server->output.tensor_idx[j] == idx){
                slot = j;
                break;
            }
        }
        if (slot < 0){
            /* Register each graph output tensor once, including outputs with no producer. */
            slot = register_output_tensor(server, (*tensors)[idx], idx);
            if (slot < 0){
                PRINTF("Model output metadata capacity exceeded while registering graph output: "
                       "used=%ld, capacity=%u, graph_output=%d, tensor=%d.\r\n",
                       (long)server->output.num_outputs, (unsigned int)MR_MAX_GRAPH_OUTPUTS, i, idx);
                return kStatus_Fail;
            }
        }
        server->output.index[i] = slot;
    }

    server->input.inputs_size = subgraph->inputs()->size();
    if (server->input.inputs_size > MR_MAX_GRAPH_INPUTS){
        PRINTF("Model has too many graph inputs: count=%ld, capacity=%u.\r\n",
               (long)server->input.inputs_size, (unsigned int)MR_MAX_GRAPH_INPUTS);
        return kStatus_Fail;
    }
    for (int32_t i = 0; i < server->input.inputs_size; i++){
        int idx = (int)(*subgraph->inputs())[i];
        if (idx < 0 || (size_t)idx >= tensors->size()){
            PRINTF("Model graph input %ld has invalid tensor index %d.\r\n", (long)i, idx);
            return kStatus_Fail;
        }
        auto tensor = (*tensors)[idx];
        server->input.name[i] = (char*)(tensor->name() ? tensor->name()->c_str() : "");
        server->input.shape_data[i] = tensor_shape_data(tensor);
        server->input.shape_size[i] = tensor_shape_size(tensor);
        
        switch (tensor->type()){
        case tflite::TensorType_FLOAT32:
            strcpy(server->input.data_type [i], "FLOAT32");
            server->input.bytes[i] = 4;
            break;
        case tflite::TensorType_INT32:
            strcpy(server->input.data_type [i], "INT32");
            server->input.bytes[i] = 4;
            break;
        case tflite::TensorType_UINT8:
            strcpy(server->input.data_type [i], "UINT8");
            server->input.bytes[i] = 1;
            break;
        case tflite::TensorType_INT8:
            strcpy(server->input.data_type [i], "INT8");
            server->input.bytes[i] = 1;
            break;
        case tflite::TensorType_INT16:
            strcpy(server->input.data_type [i], "INT16");
            server->input.bytes[i] = 2;
            break;
        case tflite::TensorType_INT4:
            strcpy(server->input.data_type [i], "INT4");
            server->input.bytes[i] = 1;
            break;
        default:
            break;
        }
    }

    kTensorArenaSize = 4;
    server->inference_count = 1;
    if (server->interpreter){
        delete (tflite::MicroInterpreter*)server->interpreter;
        server->interpreter = nullptr;
    }
    int ret = Model_RunInference (server);
    return ret;
}

tflite::MicroOpResolver &MODEL_GetOpsResolver()
{
    static tflite::MicroMutableOpResolver<114> s_microOpResolver;
    if (s_microOpResolver.FindOp(tflite::BuiltinOperator_ZEROS_LIKE) != nullptr){
        return s_microOpResolver;
	}

    s_microOpResolver.AddAbs();
    s_microOpResolver.AddAdd();
    s_microOpResolver.AddAddN();
    s_microOpResolver.AddArgMax();
    s_microOpResolver.AddArgMin();
    s_microOpResolver.AddAssignVariable();
    s_microOpResolver.AddAveragePool2D();
    s_microOpResolver.AddBatchMatMul();
    s_microOpResolver.AddBatchToSpaceNd();
    s_microOpResolver.AddBroadcastArgs();
    s_microOpResolver.AddBroadcastTo();
    s_microOpResolver.AddCallOnce();
    s_microOpResolver.AddCast();
    s_microOpResolver.AddCeil();
    s_microOpResolver.AddCircularBuffer();
    s_microOpResolver.AddConcatenation();
    s_microOpResolver.AddConv2D();
    s_microOpResolver.AddCos();
    s_microOpResolver.AddCumSum();
    s_microOpResolver.AddDelay();
    s_microOpResolver.AddDepthToSpace();
    s_microOpResolver.AddDepthwiseConv2D();
    s_microOpResolver.AddDequantize();
    s_microOpResolver.AddDetectionPostprocess();
    s_microOpResolver.AddDiv();
    s_microOpResolver.AddEmbeddingLookup();
    s_microOpResolver.AddEnergy();
    s_microOpResolver.AddElu();
    s_microOpResolver.AddEqual();
    s_microOpResolver.AddEthosU();
    s_microOpResolver.AddExp();
    s_microOpResolver.AddExpandDims();
    s_microOpResolver.AddFftAutoScale();
    s_microOpResolver.AddFill();
    s_microOpResolver.AddFilterBank();
    s_microOpResolver.AddFilterBankLog();
    s_microOpResolver.AddFilterBankSquareRoot();
    s_microOpResolver.AddFilterBankSpectralSubtraction();
    s_microOpResolver.AddFloor();
    s_microOpResolver.AddFloorDiv();
    s_microOpResolver.AddFloorMod();
    s_microOpResolver.AddFramer();
    s_microOpResolver.AddFullyConnected();
    s_microOpResolver.AddGather();
    s_microOpResolver.AddGatherNd();
    s_microOpResolver.AddGreater();
    s_microOpResolver.AddGreaterEqual();
    s_microOpResolver.AddHardSwish();
    s_microOpResolver.AddIf();
    s_microOpResolver.AddIrfft();
    s_microOpResolver.AddL2Normalization();
    s_microOpResolver.AddL2Pool2D();
    s_microOpResolver.AddLeakyRelu();
    s_microOpResolver.AddLess();
    s_microOpResolver.AddLessEqual();
    s_microOpResolver.AddLog();
    s_microOpResolver.AddLogicalAnd();
    s_microOpResolver.AddLogicalNot();
    s_microOpResolver.AddLogicalOr();
    s_microOpResolver.AddLogistic();
    s_microOpResolver.AddLogSoftmax();
    s_microOpResolver.AddMaximum();
    s_microOpResolver.AddMaxPool2D();
    s_microOpResolver.AddMirrorPad();
    s_microOpResolver.AddMean();
    s_microOpResolver.AddMinimum();
    s_microOpResolver.AddMul();
    s_microOpResolver.AddNeg();
    s_microOpResolver.AddNotEqual();
    s_microOpResolver.AddOverlapAdd();
    s_microOpResolver.AddPack();
    s_microOpResolver.AddPad();
    s_microOpResolver.AddPadV2();
    s_microOpResolver.AddPCAN();
    s_microOpResolver.AddPrelu();
    s_microOpResolver.AddQuantize();
    s_microOpResolver.AddReadVariable();
    s_microOpResolver.AddReduceMax();
    s_microOpResolver.AddRelu();
    s_microOpResolver.AddRelu6();
    s_microOpResolver.AddReshape();
    s_microOpResolver.AddResizeBilinear();
    s_microOpResolver.AddResizeNearestNeighbor();
    s_microOpResolver.AddRfft();
    s_microOpResolver.AddRound();
    s_microOpResolver.AddRsqrt();
    s_microOpResolver.AddSelectV2();
    s_microOpResolver.AddShape();
    s_microOpResolver.AddSin();
    s_microOpResolver.AddSlice();
    s_microOpResolver.AddSoftmax();
    s_microOpResolver.AddSpaceToBatchNd();
    s_microOpResolver.AddSpaceToDepth();
    s_microOpResolver.AddSplit();
    s_microOpResolver.AddSplitV();
    s_microOpResolver.AddSqueeze();
    s_microOpResolver.AddSqrt();
    s_microOpResolver.AddSquare();
    s_microOpResolver.AddSquaredDifference();
    s_microOpResolver.AddStridedSlice();
    s_microOpResolver.AddStacker();
    s_microOpResolver.AddSub();
    s_microOpResolver.AddSum();
    s_microOpResolver.AddSvdf();
    s_microOpResolver.AddTanh();
    s_microOpResolver.AddTransposeConv();
    s_microOpResolver.AddTranspose();
    s_microOpResolver.AddUnpack();
    s_microOpResolver.AddUnidirectionalSequenceLSTM();
    s_microOpResolver.AddVarHandle();
    s_microOpResolver.AddWhile();
    s_microOpResolver.AddWindow();
    s_microOpResolver.AddZerosLike();
#ifdef USE_NPU
    s_microOpResolver.AddCustom(tflite::GetString_NEUTRON_GRAPH(),
        tflite::Register_NEUTRON_GRAPH());
#endif

    return s_microOpResolver;
}

int Model_RunInference(NNServer* server) {
    static BProfiler profiler(server);

    tflite::MicroOpResolver &resolver = MODEL_GetOpsResolver();

    if ( !server->m_tensor_arena){
        if(kTensorArenaSize == 4){
            if(server->model_flash_load){
            	kTensorArenaSize = kTensorArenaSize_flash;
            }else{
            	kTensorArenaSize = kTensorArenaSize_mem;
            }
        }

        server->m_tensor_arena = (char*)malloc(kTensorArenaSize);
        while(!server->m_tensor_arena){
            kTensorArenaSize -= 1024;
            if (kTensorArenaSize < 0){
                PRINTF("tensor_arena alloc failed.");
                return kStatus_Fail;
            }
            server->m_tensor_arena = (char*)malloc(kTensorArenaSize);
        }
	server->m_tensor_arena_size = kTensorArenaSize;
    }

    if (not server->interpreter){
        /* Clear new or reused arena memory before creating any kernel state. */
        memset(server->m_tensor_arena, 0, server->m_tensor_arena_size);
        interpreter = new tflite::MicroInterpreter(model, resolver, (uint8_t*)server->m_tensor_arena, server->m_tensor_arena_size, nullptr, &profiler);
        TfLiteStatus allocate_status = interpreter->AllocateTensors();
        if (allocate_status != kTfLiteOk) {
            free(server->m_tensor_arena);
            server->m_tensor_arena = nullptr;
            delete(interpreter);
            interpreter = nullptr;
            return kStatus_Fail;
        }
        server->kTensorArenaSize = interpreter->arena_used_bytes();
	server->interpreter = interpreter;
    } else {
        interpreter = (tflite::MicroInterpreter*)server->interpreter;
    }

    for (size_t i = 0; i<interpreter->inputs_size(); i++){
        server->input.scale [i] = interpreter->input(i)->params.scale;
        server->input.zero_point [i] = interpreter->input(i)->params.zero_point;
    }

    for (size_t i=0; i<interpreter->outputs_size(); i++){
        server->output.scale [server->output.index[i]] = interpreter->output(i)->params.scale;
        server->output.zero_point [server->output.index[i]] = interpreter->output(i)->params.zero_point;
    }

    for (size_t i = 0; i<interpreter->inputs_size(); i++){
        if (!server->input_tensor_load[i]){
            memset(interpreter->input(i)->data.raw, 0, interpreter->input(i)->bytes);
        } else {
            server->input_tensor_load[i] = false;  /* consume flag after use */
        }
        server->input.input_data[i] = interpreter->input(i)->data.raw;
    }
    server->input_dims_data = interpreter->inputs_size() ? interpreter->input(0)->dims->data : nullptr;


    // Obtain pointers to the model's input and output tensors.
    int64_t run_ns = 0;
    for(int i=0; i< server->layers.num_layers; i++)
    {
        server->layers.timing[i] = 0;
    }
    for(int i = 1; i <= server->inference_count; i++)
    {
#ifdef DEBUG
        PRINTF("\r\nloop %d: \r\n", i);
#endif

        server->run_ns = 0;
        server->layers.num_layers = 0;
        profiler.Reset();
        // Run inference, and report any error
        TfLiteStatus invoke_status = interpreter->Invoke();
        if (invoke_status != kTfLiteOk) {
            PRINTF("Invoke failed\n");
            return -1;
        }
        if (profiler.failed()){
            return kStatus_Fail;
        }

#ifdef DEBUG
        PRINTF("run ms: %f ", (double)(server->run_ns/1e3));
#endif
 
        run_ns += server->run_ns;

        for(size_t i = 0; i<interpreter->outputs().size(); i++){
            server->output.data [server->output.index[i]] = interpreter->output(i)->data.raw;
            server->output.bytes [server->output.index[i]] = interpreter->output(i)->bytes;
	    switch (interpreter->output (i)->type){
            case kTfLiteFloat32:
                strcpy(server->output.data_type [server->output.index[i]], "FLOAT32");
                break;
            case kTfLiteUInt8:
                strcpy(server->output.data_type [server->output.index[i]], "UINT8");
                break;
            case kTfLiteInt8:
                strcpy(server->output.data_type [server->output.index[i]], "INT8");
                break;
            case kTfLiteInt16:
                strcpy(server->output.data_type [server->output.index[i]], "INT16");
                break;
            case kTfLiteInt4:
                strcpy(server->output.data_type [server->output.index[i]], "INT4");
                break;
            default:
                strcpy(server->output.data_type [server->output.index[i]], "");
                break;
            }
        }
    }
    server->run_ns = (int64_t)(run_ns/(int64_t)server->inference_count);
    return 0;
}
