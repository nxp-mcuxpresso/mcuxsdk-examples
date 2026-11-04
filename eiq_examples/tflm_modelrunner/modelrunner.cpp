/*
 * Copyright 2023 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*******************************************************************************
 * Includes
 ******************************************************************************/

#include "modelrunner.h"
#include "tf_benchmark.h"
#if (defined(USE_RTOS) && (USE_RTOS > 0U))
#include "http.h"
#endif

#if defined(__XCC__)
/* HiFi4 DSP: flush D-cache after bulk data lands in memory so that NPU and
 * CPU observe coherent data. Implemented in board hardware_init.c. */
extern "C" void cleanCacheByRange(uint32_t start_addr, uint32_t size);
/* XCLIB lacks C11 aligned_alloc; memalign (declared in malloc.h) is used
 * instead for the NPU-facing model buffer. */
#include <malloc.h>
#endif

/*******************************************************************************
 * Definitions
 ******************************************************************************/
#define CMD_SIZE 350

#ifndef MODEL_SIZE
#define MODEL_SIZE 10 * 1024 * 1024
#endif

#define MODEL_ALIGNMENT 16U

#if defined(__ARMCC_VERSION)
/* The Arm C library does not provide aligned_alloc; posix_memalign is
 * available instead and the returned pointer can be released by free(). */
static char* model_alloc_aligned(size_t alignment, size_t size)
{
    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, size) != 0)
    {
        return nullptr;
    }
    return (char*)ptr;
}
#elif defined(__XCC__)
/* XCLIB lacks C11 aligned_alloc; memalign (declared in malloc.h, included
 * above) provides the same alignment guarantee and is free()-compatible. */
static char* model_alloc_aligned(size_t alignment, size_t size)
{
    return (char*)memalign(alignment, size);
}
#else
/* Toolchains whose libc provides C11 aligned_alloc */
static char* model_alloc_aligned(size_t alignment, size_t size)
{
    return (char*)aligned_alloc(alignment, size);
}
#endif

static char* model_buf = nullptr;

char cmd[CMD_SIZE + 2];
size_t cmd_pos = 0u;
bool echo = 1;

static size_t s_recv(char* buf, int size, NNServer* server);
static int do_cmd_model_loadb(char* buf, NNServer* server);
static int do_cmd_model_addr_set(NNServer* server);
static int do_cmd_tensor_loadb(NNServer* server);
static int do_cmd_model_run(NNServer* server);
static int do_cmd_model_print(NNServer* server);
static int do_cmd_echo(NNServer* server);
static int do_cmd_reset();


char
cmd_decode(const char* in)
{
    if (strncmp(in, "%3A", 3) == 0) {
        return ':';
    } else if (strncmp(in, "%2F", 3) == 0) {
        return '/';
    } else if (strncmp(in, "%3B", 3) == 0) {
        return ';';
    } else if (strncmp(in, "%20", 3) == 0) {
        return ' ';
    } else {
        return 0;
    }
}

void parse_cmd(void* arg){
    NNServer* server = (NNServer*) arg;
    char c;
    PRINTF("\r\n=> ");
    while(1){
        c = GETCHAR();
        if(echo){
            PRINTF("%c", c);
        }

        if(c == 127){
            if (cmd_pos > 0){
                cmd_pos--;
                PRINTF("\b \b");
            }
            continue;
        }

        if(c == '\r'){
            cmd[cmd_pos] = 0;
            if(cmd_pos > 0)
            {
                cmd_pos = 0;
                cmd_router(cmd, server);
            }
            PRINTF("\r\n=> ");
            continue;
        }

        if (cmd_pos > CMD_SIZE){
            PRINTF("\b \b");
            continue;
        }

        cmd[cmd_pos] = c;
        cmd_pos++;
    }
}

int modelrunner(){
    NNServer* server = (NNServer *)malloc(sizeof(NNServer));
    if (!server)
    {
        PRINTF("nnserver malloc failed \r\n");
        return -1;
    }
    FlashConfig* config = (FlashConfig *)malloc(sizeof(FlashConfig));
    if (!config)
    {
        PRINTF("flashconfig malloc failed \r\n");
        free(server);
        return -1;
    }
    memset(server, 0, sizeof(NNServer));
    memset(config,0,sizeof(FlashConfig));
    FlashInit(config);
    server->flash_config = config;

#if (defined(USE_RTOS) && (USE_RTOS > 0U))
    http(server);
#endif
    parse_cmd(server);
    return 0;
}

int cmd_router(char* cmd, NNServer* server){
    char* r;
    r =  strtok_r(cmd , " ", &server->params);

    if (strcmp(r, "model_loadb") == 0){
        do_cmd_model_loadb(model_buf, server);
    }else if( strcmp(r, "tensor_loadb") == 0){
        do_cmd_tensor_loadb(server);
    }else if( strcmp(r, "run") == 0){
        do_cmd_model_run(server);
    }else if( strcmp(r, "model") == 0){
        do_cmd_model_print(server);
    }else if( strcmp(r, "echo") == 0){
        do_cmd_echo(server);
    }else if( strcmp(r, "model_addr") == 0){
        do_cmd_model_addr_set(server);
    }else if( strcmp(r, "reset") == 0){
        do_cmd_reset();
    }

    return 0;
}

static int print_results(const char* buf){
    PRINTF("\r\n\r\nResults:");
    if(buf)
        PRINTF("\r\n%s\r\n", buf);
    return 0;
}

static int do_cmd_reset(){
#ifndef __XCC__
    NVIC_SystemReset();
#endif
    return 0;
}

static int do_cmd_echo(NNServer* server){
    char* param;
    param =  strtok(server->params , " ");
    if (strcmp(param, "on") == 0){
        echo = 1;
    }else if(strcmp(param, "off") == 0){
        echo = 0;
    }
    return 0;
}

static int do_cmd_model_addr_set(NNServer* server){
    int addr = atoi(strtok(server->params , " "));
    server->model_upload = (char*)(addr);
    server->model_flash_load = true;
    Model_Setup(server);
    return 0;
}

static int do_cmd_tensor_loadb(NNServer* server){
    char* name;
    int size = 1;
    name = strtok(server->params , " ");

    /* Support index-based access: tensor_loadb input_idx_<N> */
    if (strncmp(name, "input_idx_", 10) == 0) {
        int idx = atoi(name + 10);
        if (idx < 0 || idx >= server->input.inputs_size) {
            PRINTF("TENSOR ERROR: Input tensor index %d out of range (valid: 0 ~ %d)\r\n",
                   idx, server->input.inputs_size - 1);
            return 1;
        }
        for (int j = 0; j < server->input.shape_size[idx]; j++) {
            size *= server->input.shape_data[idx][j];
        }
        size *= server->input.bytes[idx];
        if (!server->input.input_data[idx]) {
            PRINTF("tensor arena not allocated\r\n");
            return 1;
        }
        PRINTF("\r\n######### Ready for input_idx_%d tensor download ", idx);
        s_recv(server->input.input_data[idx], size, server);
        server->input_tensor_load[idx] = true;
#if defined(__XCC__)
        cleanCacheByRange((uint32_t)server->input.input_data[idx], size);
#endif
        return 0;
    }

    /* Name-based access (original behavior) */
    for (int i=0; i<server->input.inputs_size; i++){
        if (strcmp (name, server->input.name [i] ) == 0){
            for(int j=0; j<server->input.shape_size[i]; j++){
                size *= server->input.shape_data[i][j];
            }
            size *= server->input.bytes[i];
            if(!server->input.input_data [i]){
                PRINTF("tensor arena not allocated\r\n");
                return 1;
            }
            PRINTF("\r\n######### Ready for %s tensor download ", server->input.name[i]);
            s_recv(server->input.input_data[i], size, server);
            server->input_tensor_load[i] = true;
#if defined(__XCC__)
            cleanCacheByRange((uint32_t)server->input.input_data[i], size);
#endif
            return 0;
        }
    }

    PRINTF("TENSOR ERROR: No such input tensor '%s'\r\n", name);
    return 1;
}

static int do_cmd_model_loadb(char* model_buf, NNServer* server){
    int size = atoi(strtok(server->params , " "));
    if (server->model_upload && !server->model_flash_load){
        free(server->model_upload);
        server->model_upload = nullptr;
    }
    if (server->m_tensor_arena){
	free(server->m_tensor_arena);
	server->m_tensor_arena = nullptr;
    }
    PRINTF("\r\n######### Ready for TFLite model download");
    
    server->model_size = size;
    if (size <= MODEL_SIZE){
        //model_buf = (char*)malloc(size+8);
        size_t alloc_size = ((size_t)size + 8u + (MODEL_ALIGNMENT - 1u)) &
                            ~(size_t)(MODEL_ALIGNMENT - 1u);
        model_buf = (char*)model_alloc_aligned(MODEL_ALIGNMENT, alloc_size);

        if (!model_buf) {
            PRINTF("model malloc failed\r\n");
            return -1;
        }
        server->model_upload = model_buf;
        server->model_flash_load = false;
    } else {
#ifndef __XCC__
    server->model_upload = (char*)(FLASH_BASE_ADDR + FLASH_MODEL_ADDR);
    server->model_flash_load = true;
#else
    return -1;
#endif
    }
    s_recv(model_buf, size, server);
#if defined(__XCC__)
    cleanCacheByRange((uint32_t)model_buf, size);
#endif
    return Model_Setup(server);
}

static int do_cmd_model_print(NNServer* server){
    print_results(nullptr);
    model_info(0, server);
    return 0;
}

static int do_cmd_model_run(NNServer* server){
    if (!server->model_upload){
        print_results("{\"error\": \"Model Not Uploaded\"}");
	return 1;
    }

    int n_outputs = 0;
    int outputs_idx[MR_MAX_GRAPH_OUTPUTS];

    memset(outputs_idx, 0, sizeof(outputs_idx));

    char *val, *key, *query, *rem;
    rem = server->params;
    for(query = strtok_r(NULL, " ", &rem); query != NULL; query = strtok_r(NULL, " ", &rem)) {
        key = strtok_r(query,"=", &val );

        if (strcmp("run", key) == 0){
            server->inference_count = atoi(val);
        } else if(strcmp("output_idx", key) == 0) {
            /* Index-based output selection: run output_idx=<N> */
            int oidx = atoi(val);
            if (oidx < 0 || oidx >= server->output.outputs_size) {
                print_results("{\"error\": \"Output tensor index out of range\"}");
                return 1;
            }
            if (n_outputs >= MR_MAX_GRAPH_OUTPUTS) {
                print_results(nullptr);
                PRINTF("\r\n{\"error\": \"Too many output_idx parameters (max %d)\"}\r\n",
                       MR_MAX_GRAPH_OUTPUTS);
                return 1;
            }
            outputs_idx[n_outputs] = server->output.index[oidx];
            n_outputs++;
        } else if(strcmp("output", key) == 0) {
            char out_tensor_name[512];
            size_t outind = 0;
            int index  = 0;
            while (outind < strlen(val)) {
                char decoded = cmd_decode(&val[outind]);
                if (decoded != 0) {
                    out_tensor_name[index++] = decoded;
                    outind += 3;
                } else {
                    out_tensor_name[index++] = val[outind];
                    outind++;
                }
            }
            out_tensor_name[index] = '\0';

            int output = 0;
            for (int i=0; i < server->output.outputs_size; i++) {
                if (strcmp (out_tensor_name, server->output.name[server->output.index[i]]) == 0 ){
                    output = 1;
                    outputs_idx[n_outputs] = server->output.index[i];
                    n_outputs++;
                    break;
                }
            }
            if (!output) {
                print_results("{\"error\": \"Output Tensor Not Found\"}");
                return 1;
            }
        }
    }

    Model_RunInference(server);
    print_results(nullptr);
    inference_results(0, server, outputs_idx, n_outputs);
    return 0;
}

static size_t s_recv(char *buf, int size, NNServer* server){
    char* tmp_buf = buf;
    if(tmp_buf){
        PRINTF(" MEM\r\n");
        char c;
	for(int j = size; j > 0; j--)
	{
            c = GETCHAR();
            *tmp_buf++ = c;
	}

	for(int i=0; i < 7; i++)
	{
            c = GETCHAR();
            if(c != '%')
                PRINTF("EOF");
        }
        *tmp_buf++ = 0;
        PRINTF("\r\n######### %d bytes received #########\r\n", size);

    }else{
        PRINTF(" Flash\r\n");
        buf = (char*)malloc(16384+8);
        if(!buf){
            PRINTF("malloc failed \r\n");
            return 1;
        }
        tmp_buf = buf;
        char c;
        int i = 0;
        int32_t start = FLASH_MODEL_ADDR;
	for(int j = size; j > 0; j--)
	{
            c = GETCHAR();
            *tmp_buf++ = c;
	    i++;
	    if(i == 16384 || j == 1){
		if(j == 1)
		{
                    *tmp_buf++ = 0;
		}
                FlashErase(server->flash_config, start, 16384);
                FlashProgram(server->flash_config,start,(uint32_t*)buf,16384);
                start += 16384;
                tmp_buf = buf;
		i = 0;
	    }
	}
	for(int i=0; i < 7; i++)
	{
                c = GETCHAR();
		if(c != '%')
			PRINTF("EOF");
        }
                    PRINTF("\r\n######### %d bytes received #########\r\n", size);
        free(buf);
    }
    return 0;
}
