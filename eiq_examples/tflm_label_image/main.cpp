/*
 * Copyright 2020-2022, 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "board_init.h"
#include "demo_config.h"
#include "demo_info.h"
#include "fsl_debug_console.h"
#include "image.h"
#include "image_utils.h"
#include "model.h"
#include "output_postproc.h"
#include "timer.h"

int main(void)
{
    BOARD_Init();
    TIMER_Init();

    DEMO_PrintInfo();

    if (MODEL_Init() != kStatus_Success)
    {
        PRINTF("Failed initializing model" EOL);
        for (;;) {}
    }

    tensor_dims_t inputDims;
    tensor_type_t inputType;
    uint8_t* inputData = MODEL_GetInputTensorData(&inputDims, &inputType);

    tensor_dims_t outputDims;
    tensor_type_t outputType;
    uint8_t* outputData = MODEL_GetOutputTensorData(&outputDims, &outputType);

#if BENCHMARK_MODE

    /* Benchmark mode: repeat the inference on the same static input. */
    if (IMAGE_GetImage(inputData, inputDims.data[2], inputDims.data[1], inputDims.data[3]) != kStatus_Success)
    {
        PRINTF("Failed retrieving input image" EOL);
        for (;;) {}
    }

    MODEL_ConvertInput(inputData, &inputDims, inputType);

    uint32_t samples[BENCHMARK_NUM_INFERENCE_RUNS];
    uint32_t sum     = 0U;
    uint32_t minTime = UINT32_MAX;
    uint32_t maxTime = 0U;

    for (int i = 0; i < BENCHMARK_NUM_INFERENCE_RUNS; i++)
    {
        auto startTime = TIMER_GetTimeInUS();
        if (MODEL_RunInference() != kStatus_Success)
        {
            PRINTF("Failed running inference" EOL);
            for (;;) {}
        }
        auto endTime = TIMER_GetTimeInUS();

        samples[i] = static_cast<uint32_t>(endTime - startTime);
        sum += samples[i];

        /* The cold run (i == 0) is excluded from the min/max statistics */
        if (i > 0)
        {
            if (samples[i] < minTime)
            {
                minTime = samples[i];
            }
            if (samples[i] > maxTime)
            {
                maxTime = samples[i];
            }
        }

        MODEL_ProcessOutput(outputData, &outputDims, outputType, endTime - startTime);
    }

    /* Trimmed mean: discard the cold run, one lowest and one highest sample */
    uint32_t avg = (sum - samples[0] - minTime - maxTime) / (BENCHMARK_NUM_INFERENCE_RUNS - 3U);
    PRINTF("Benchmark result (trimmed mean of %d valid runs): %u us" EOL, BENCHMARK_NUM_INFERENCE_RUNS - 3, avg);

    for (;;) {}

#else

    while (1)
    {
        /* Expected tensor dimensions: [batches, height, width, channels] */
        if (IMAGE_GetImage(inputData, inputDims.data[2], inputDims.data[1], inputDims.data[3]) != kStatus_Success)
        {
            PRINTF("Failed retrieving input image" EOL);
            for (;;) {}
        }

        MODEL_ConvertInput(inputData, &inputDims, inputType);

        auto startTime = TIMER_GetTimeInUS();
        MODEL_RunInference();
        auto endTime = TIMER_GetTimeInUS();

        MODEL_ProcessOutput(outputData, &outputDims, outputType, endTime - startTime);
    }

#endif
}
