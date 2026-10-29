/*
 * Copyright 2021, 2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _DEMO_CONFIG_H_
#define _DEMO_CONFIG_H_

#define EXAMPLE_NAME       "Label image"
#define FRAMEWORK_NAME     "TensorFlow Lite Micro"
#define DETECTION_TRESHOLD 23
#define NUM_RESULTS        1
#define DEMO_VERBOSE       false
#define EOL "\r\n"

/* Benchmark mode: repeat the inference multiple times and report a trimmed mean result. */
#ifndef BENCHMARK_MODE
#define BENCHMARK_MODE 0
#endif

#if BENCHMARK_MODE
#ifndef BENCHMARK_NUM_INFERENCE_RUNS
/* Total number of run times. */
#define BENCHMARK_NUM_INFERENCE_RUNS 8
#endif

#if (BENCHMARK_NUM_INFERENCE_RUNS < 4)
#error "BENCHMARK_NUM_INFERENCE_RUNS must be at least 4 (1 cold run + 1 lowest + 1 highest are discarded, at least 1 valid sample must remain)"
#endif
#endif

#endif // _DEMO_CONFIG_H_
