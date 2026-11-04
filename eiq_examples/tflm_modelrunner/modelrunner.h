/*
 * Copyright 2023 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef MODELRUNNER_H
#define MODELRUNNER_H
#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */

#include "fsl_debug_console.h"
#include <inttypes.h>
#include <stdlib.h>
#include "flash_opts.h"

#define MR_MAX_LAYERS 256
#define MR_MAX_GRAPH_INPUTS 16
#define MR_MAX_GRAPH_OUTPUTS 16
#define MR_TYPE_NAME_SIZE 20

struct nn_server {
    const char* model_name;
    char* params;
    size_t      model_size;
    size_t      kTensorArenaSize;
    char*       json_buffer;
    size_t      json_size;
    int*   input_dims_data;
    struct {
        int64_t run;
        int64_t decode;
        int64_t input;
        int64_t output;
    } timing;
    struct{
	char* name[MR_MAX_LAYERS];
	char* type[MR_MAX_LAYERS];
        int64_t timing[MR_MAX_LAYERS];
        int32_t num_layers;
	const int32_t* shape_data[MR_MAX_LAYERS];
        int32_t shape_size[MR_MAX_LAYERS];
    }layers;
    struct {
        int32_t num_outputs;
        char* name[MR_MAX_GRAPH_OUTPUTS];
        char* type[MR_MAX_GRAPH_OUTPUTS];
        size_t bytes[MR_MAX_GRAPH_OUTPUTS];
        char* data[MR_MAX_GRAPH_OUTPUTS];
        char data_type[MR_MAX_GRAPH_OUTPUTS][MR_TYPE_NAME_SIZE];
        const int32_t* shape_data[MR_MAX_GRAPH_OUTPUTS];
        int32_t shape_size[MR_MAX_GRAPH_OUTPUTS];
        float scale[MR_MAX_GRAPH_OUTPUTS];
        int32_t zero_point[MR_MAX_GRAPH_OUTPUTS];
        int32_t tensor_idx[MR_MAX_GRAPH_OUTPUTS];
        int32_t index[MR_MAX_GRAPH_OUTPUTS];
        int32_t outputs_size;
    } output;
    struct {
        char* name[MR_MAX_GRAPH_INPUTS];
        size_t bytes[MR_MAX_GRAPH_INPUTS];
        char* data[MR_MAX_GRAPH_INPUTS];
        char data_type[MR_MAX_GRAPH_INPUTS][MR_TYPE_NAME_SIZE];
        const int32_t* shape_data[MR_MAX_GRAPH_INPUTS];
        int32_t shape_size[MR_MAX_GRAPH_INPUTS];
        int32_t inputs_size;
        float scale[MR_MAX_GRAPH_INPUTS];
        int32_t zero_point[MR_MAX_GRAPH_INPUTS];
        char* input_data[MR_MAX_GRAPH_INPUTS];
    } input;
    uint8_t* image_upload_data;
    char* model_upload;
    int inference_count;
    bool model_flash_load;
    bool input_tensor_load[MR_MAX_GRAPH_INPUTS]; /* per-tensor upload flags, indexed by input tensor index */

    FlashConfig* flash_config;
    char* m_tensor_arena;
    int m_tensor_arena_size;
    void* interpreter;
    int64_t run_ns;
};

typedef struct nn_server NNServer;

int cmd_router(char* cmd, NNServer* server);
void parse_cmd(void* arg);
int modelrunner();
int inference_results(int sock, NNServer* server, int outputs_idx[], int n_outputs);
int model_info(int sock, NNServer* server);

int64_t os_clock_now();

#if defined(__cplusplus)
}
#endif /* __cplusplus */


#endif
