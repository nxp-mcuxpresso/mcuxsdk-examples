/*
 * Copyright 2023 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#if (defined(USE_RTOS) && (USE_RTOS > 0U))
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <lwip/sockets.h>
#include "http_handler.h"
#include "tf_benchmark.h"
//#include "fsl_debug_console.h"
#include "flash_opts.h"


#define HTTP_BUF_SIZE 10670

/* Max multipart name/filename length.*/
#define HTTP_MIME_NAME_MAX 128

int http_mem_write(NNServer* server, char* buf, int buf_len,
                   char* dst, size_t offset, bool flash_write){
    if(flash_write){
        offset += FLASH_MODEL_ADDR;
        FlashErase(server->flash_config, offset, 16384);
        FlashProgram(server->flash_config, offset,(uint32_t*)buf,buf_len);
    }else{
        /* Name matched no model input, discard instead of writing to null */
        if (!dst){
            return -1;
        }
        memcpy(dst+offset, buf, buf_len);
    }
    return 0;
}

size_t http_mem_write_size(){
    return 16384;
}

char
url_decode(const char* in)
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

/* Copy at most cap-1 bytes and always terminate */
static void http_copy_bounded(char* dst, size_t cap, const char* src, size_t src_len)
{
    if (!dst || cap == 0){
        return;
    }
    if (src_len >= cap){
        src_len = cap - 1;
    }
    memcpy(dst, src, src_len);
    dst[src_len] = '\0';
}

/* Percent-decode in place, so a client can escape ';' in a tensor name as %3B */
static void http_percent_decode_inplace(char* s)
{
    size_t r = 0, w = 0;

    while (s[r] != '\0'){
        char decoded = url_decode(&s[r]);
        if (decoded != 0){
            s[w++] = decoded;
            r += 3;
        }else{
            s[w++] = s[r++];
        }
    }
    s[w] = '\0';
}

/* Legacy debug forms pass the tensor name inside filename as ";name=" or ",name=" */
static void http_apply_legacy_name(char* name, size_t name_cap, char* filename)
{
    const char* seps[2] = {";name=", ",name="};

    /* Only those forms leave the field name as "file" */
    if (name[0] != '\0' && strcmp(name, "file") != 0){
        return;
    }

    for (int i = 0; i < 2; i++){
        char* hit = strstr(filename, seps[i]);
        if (hit){
            const char* v = hit + strlen(seps[i]);
            http_copy_bounded(name, name_cap, v, strlen(v));
            *hit = '\0';
            return;
        }
    }
}

/* Quote aware Content-Disposition parser; a ';' inside quotes belongs to the value */
static void http_parse_content_disposition(char* line,
                                           char* name, size_t name_cap,
                                           char* filename, size_t filename_cap)
{
    char* p = strchr(line, ':');

    if (!p){
        return;
    }

    for (p++; *p != '\0';){
        char* key;
        char* val;
        size_t key_len;
        size_t val_len;
        int quoted = 0;

        while (*p == ' ' || *p == ';'){
            p++;
        }
        if (*p == '\0'){
            break;
        }

        key = p;
        while (*p != '\0' && *p != '=' && *p != ';'){
            p++;
        }
        key_len = (size_t)(p - key);
        if (*p != '='){
            continue;
        }

        p++;
        if (*p == '"'){
            quoted = 1;
            p++;
        }
        val = p;
        while (*p != '\0'){
            if (quoted){
                if (*p == '"'){
                    break;
                }
            }else if (*p == ';'){
                break;
            }
            p++;
        }
        val_len = (size_t)(p - val);
        if (quoted && *p == '"'){
            p++;
        }

        if (key_len == 4 && strncmp(key, "name", 4) == 0){
            http_copy_bounded(name, name_cap, val, val_len);
        }else if (key_len == 8 && strncmp(key, "filename", 8) == 0){
            http_copy_bounded(filename, filename_cap, val, val_len);
        }
    }
}

int http_response(int sock, int status_code, char** headers,
                  char* data, size_t size){
    size_t offset = 0;
    size_t bytes_sent;
    char h[150];
    offset += sprintf(h+offset, "HTTP/1.1 %d OK\r\n", status_code);
    offset += sprintf(h+offset, "Content-Type: text/html\r\n");
    offset += sprintf(h+offset, "Content-Length: %d\r\n\r\n", size);
    write(sock, h, offset);
    while (size > 0) {
        bytes_sent = write(sock, data, size);
        if (bytes_sent < 0)
            return -1;
        size -= bytes_sent;
        data += bytes_sent;
    }
    return 0;
}

int http_response_trunk(int sock){
    size_t offset = 0;
    char h[150];
    offset += sprintf(h+offset, "HTTP/1.1 200 OK\r\n");
    offset += sprintf(h+offset, "Transfer-Encoding: chunked\r\n");
    offset += sprintf(h+offset, "Content-Type: text/html\r\n");
    return write(sock, h, offset);
}

int http_readline(int sock, char* buf, size_t* len,
                  size_t* content_length) {
    char c[1];
    int rret;
    int n = 0;
    *len = 0;
    for(int i=0; ;i++){
        rret = recv(sock, c, 1, 0);
        if(rret<=0)
            return -1;
        *content_length -= 1;
        switch (c[0]){
        case '\012':
            if (n == '\012'){
                buf[i-1] = '\0';
                *len+=1;
                return 0;}
        case '\015':
            n = '\012';
            break;
        default:
            buf[i] = c[0];
            *len+=1;
        }
    }
}

int http_parse_mime(NNServer* server, int sock, char* boundary,
                    size_t boundary_len, char* name, char* filename,
                    char* data_buf, size_t* data_len,size_t*
                    content_length, bool flash_write) {

    size_t len;
    char* tmp_buf = (char*)malloc(16384);
    if (!tmp_buf){
        PRINTF("http buf malloc failed \r\n", tmp_buf);
    }
    char* buf = (char*)malloc(1024);
    if (!buf){
        PRINTF("http buf malloc failed \r\n", tmp_buf);
    }
    memset(buf, 0, 1024);
    memset(tmp_buf, 0, 16384);
    name[0] = '\0';
    filename[0] = '\0';

    http_readline(sock, buf, &len, content_length);
    if(strncmp(buf, "Conntent-Disposition", 20) > 0){
        http_parse_content_disposition(buf, name, HTTP_MIME_NAME_MAX,
                                       filename, HTTP_MIME_NAME_MAX);
    }
    http_readline(sock, buf, &len, content_length);

    if(strncmp(buf, "Conntent-Disposition", 20) > 0){
        http_parse_content_disposition(buf, name, HTTP_MIME_NAME_MAX,
                                       filename, HTTP_MIME_NAME_MAX);
    }

    http_apply_legacy_name(name, HTTP_MIME_NAME_MAX, filename);
    http_percent_decode_inplace(name);

    if (!data_buf){
        /* Index-based access: field name "input_idx_<N>" selects tensor by index */
        if (strncmp(name, "input_idx_", 10) == 0) {
            int idx = atoi(name + 10);
            if (idx >= 0 && idx < server->input.inputs_size) {
                data_buf = server->input.input_data[idx];
                server->input_tensor_load[idx] = true;
            } else {
                PRINTF("Input tensor index %d out of range (valid: 0 ~ %d)\r\n",
                       idx, server->input.inputs_size - 1);
            }
        } else {
            /* Name-based access (original behavior) */
            for (int i=0; i<server->input.inputs_size; i++){
                if (strcmp (name, server->input.name [i] ) == 0){
                    data_buf = server->input.input_data [i];
                    server->input_tensor_load[i] = true;
                    break;  /* stop on first match; name should be unique */
                }
            }
            /* Report the mismatch instead of silently leaving the tensor unset */
            if (!data_buf){
                PRINTF("TENSOR ERROR: input \"%s\" not found, model expects:\r\n", name);
                for (int i=0; i<server->input.inputs_size; i++){
                    PRINTF("  [%d] \"%s\"\r\n", i, server->input.name[i]);
                }
            }
        }
    }

    while(len>1 && *content_length >0){
        http_readline(sock, buf, &len, content_length);
    }
    int rret =0;
    *data_len = 0;
    char n = '\015';
    int end = 0;
    size_t offset = 0;

    for(size_t i = 0; *content_length > 0;)
    {
        rret = recv(sock, buf, 1, 0);
        if(rret<=0){
            free(tmp_buf);
            free(buf);
            return -1;
        }
        *content_length -= rret;
        tmp_buf[*data_len] = buf[0];
        *data_len +=1;
        if (*data_len == 16384){
            http_mem_write(server, tmp_buf, 16384, data_buf, offset,
                           flash_write);
            *data_len = 0;
            offset += 16384;
            continue;
        }
        switch (buf[0]){
        case '\015':
            if(n==0){
                break;
            }
            i = 1;
            n = '\012';
            break;
        case '\012':
            if(n==0){
                *data_len -= boundary_len + 6 + end;
                http_mem_write(server, tmp_buf, *data_len,
                               data_buf, offset, flash_write);
                *data_len += offset;
                free(tmp_buf);
                free(buf);
                return end;
            }
            if (n!='\012'){
                i = 0;
                break;
            }
            i ++;
            n = '\055';
            break;
        case '\055':
            if(n == 0){
                end++;
                break;
            }
            if (n!='\055'){
                i = 0;
                break;
            }
            if (i < 4){
                i ++;
                break;
            }
        default:
            if (n==0)
                break;
            if(i > 3){
                if(boundary[i-4] == buf[0] && i < (boundary_len + 4) ){
                    if(i == boundary_len+3){
                        n=0;
                    }else {
                        n = boundary[i-3];
                    }
                    i++;
                }else{
                    i=0;
                    n = '\015';
                }
            }else if (n!='\015'){
                i=0;
                n = '\015';
            }
            break;
        }
    }
    free(tmp_buf);
    free(buf);
    return -1;
}

int v1_handler_get(int                sock,
                   size_t*           content_length,
                   const char*        path,
                   struct phr_header* headers,
                   size_t             n_headers,
                   NNServer*          server){
    char data[50] = "{\"model_limits\": {\"block_size\": 10000000}}";
    int size = strlen(data);

    http_response(sock, 200, NULL, data, size);
    return 0;
}

int v1_handler_put(int                sock,
                   size_t*           content_length,
                   const char*        path,
                   struct phr_header* headers,
                   size_t             n_headers,
                   NNServer*          server){
    char* boundary=nullptr;
    int boundary_len=0;
    for (size_t i = 0; i != n_headers; ++i) {
        if (strncmp(headers[i].name, "Content-Length", (int)headers[i].name_len)==0){
            *content_length = atoi(headers[i].value);
        } else if (strncmp(headers[i].name, "Content-Type", (int)headers[i].name_len)==0){
            char* c;
            for (c = (char* )headers[i].value; *c != '\075'; c++);
            boundary = c+1;
            for (c++; c != NULL; c++)
            {
                if(*c == '\012' || *c == '\015')
                {
                    break;
                }
                boundary_len++;
            }
        }
    }

    char buf[2];
    size_t rret=0;

    rret = recv(sock, buf, 2, 0);
    if(rret<=0)
        return -1;
    if (strncmp(buf, "--", 2)){
        PRINTF("no boundary found %s len: %d\r\n", buf, boundary_len);
    }
    *content_length -=2;

    for (int i = 0; i < boundary_len ; i++){
        rret = recv(sock, buf, 1, 0);
        if(rret<=0)
            return -1;
        if (*buf != boundary[i])
            return -1;
        *content_length -=1 ;
    }

    size_t data_buf_len;
    if(*content_length > MODEL_SIZE){
        server->model_flash_load = true;
        if(server->model_upload && !server->model_flash_load){
            free(server->model_upload);
	    server->model_upload = nullptr;
	}
        server->model_upload = (char*)(FLASH_BASE_ADDR + FLASH_MODEL_ADDR);
    }else{
        if(server->model_upload && !server->model_flash_load){
            free(server->model_upload);
	    free(server->m_tensor_arena);
	    server->m_tensor_arena = nullptr;
	    server->model_upload = nullptr;
        }
        server->model_flash_load = false;
        server->model_upload = (char*) malloc(*content_length);
    }

    char name[HTTP_MIME_NAME_MAX], filename[HTTP_MIME_NAME_MAX];
    http_parse_mime(server, sock, boundary, boundary_len, name,
                    filename, server->model_upload, &data_buf_len,
                    content_length, server->model_flash_load);

    server->model_size = data_buf_len;
    char msg[50] = "{\"reply\": \"success\"}";
    size_t size = strlen(msg);

    if (strcmp(name, "block_count") == 0){
        http_response(sock, 200, NULL, msg, size);
        return 0;

    }else if (strcmp(name, "block_content") == 0){
        Model_Setup(server);
        http_response(sock, 200, NULL, msg, size);
        return 0;
    }
    return 0;
}

int v1_handler_post(int                sock,
                    size_t*           content_length,
                    const char*        path,
                    struct phr_header* headers,
                    size_t             n_headers,
                    NNServer*          server){

    char* boundary;
    int boundary_len=0;
    int ret;

    for (size_t i = 0; i != n_headers; ++i) {
        if (strncmp(headers[i].name, "Content-Length", (int)headers[i].name_len)==0){
            *content_length = atoi(headers[i].value);
        } else if (strncmp(headers[i].name, "Content-Type", (int)headers[i].name_len)==0){
            char* c;
            for (c = (char* )headers[i].value; *c != '\075'; c++);
            boundary = c+1;
            for (c++; c != NULL; c++)
            {
                if(*c == '\012' || *c == '\015')
                {
                    break;
                }
                boundary_len++;
            }
        }
    }

    if (boundary_len>0){
        char *buf = (char*) malloc(HTTP_BUF_SIZE);
        size_t rret=0;

        rret = recv(sock, buf, 2, 0);
        if(rret<=0)
            return -1;
        if (strncmp(buf, "--", 2)){
            PRINTF("no bund found %s len: %d\r\n", buf, boundary_len);
        }
        *content_length -=2;
        for (int i = 0; i < boundary_len ; i++){
            rret = recv(sock, buf, 1, 0);
            if(rret<=0)
                return -1;
            if (*buf != boundary[i])
                return -1;
            *content_length -=1 ;
        }
        free(buf);

        char name[HTTP_MIME_NAME_MAX];
        char filename[HTTP_MIME_NAME_MAX];
	size_t tensor_len = 0;

        do{
            ret = http_parse_mime(server, sock, boundary, boundary_len,
                                  name, filename, nullptr, &tensor_len,
                                  content_length, false);
        }while(ret!=2);
    }

    int n_outputs = 0;
    int outputs_idx[MR_MAX_GRAPH_OUTPUTS];

    memset(outputs_idx, 0, sizeof(outputs_idx));

    char *val, *key, *query, *rem;
    rem = (char*)path;
    for(query = strtok_r(NULL, "&", &rem); query != NULL; query = strtok_r(NULL, "&", &rem)) {
        key = strtok_r(query,"=", &val );

        if (strcmp("run", key) == 0){
            server->inference_count = atoi(val);
        } else if(strcmp("output_idx", key) == 0) {
            /* Index-based output selection: ?output_idx=<N> */
            int oidx = atoi(val);
            if (oidx < 0 || oidx >= server->output.outputs_size) {
                PRINTF("Output tensor index %d out of range\r\n", oidx);
                return 1;
            }
            if (n_outputs >= MR_MAX_GRAPH_OUTPUTS) {
                PRINTF("Too many output_idx parameters (max %d)\r\n", MR_MAX_GRAPH_OUTPUTS);
                return 1;
            }
            outputs_idx[n_outputs] = server->output.index[oidx];
            n_outputs++;
        } else if(strcmp("output", key) == 0) {
            char out_tensor_name[512];
            size_t outind = 0;
            int index  = 0;
            while (outind < strlen(val)) {
                char decoded = url_decode(&val[outind]);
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
                PRINTF("Output Tensor Not Found");
                return 1;
            }
        }
    }

    ret = Model_RunInference(server);
    if(ret){
        char msg[40] = "\"error\": \"model inference failed\"";
        ret = http_response(sock, 200, NULL, msg, strlen(msg));
        return 0;
    }

    ret = inference_results(sock, server, outputs_idx, n_outputs);
	if (ret){
        char msg[40] = "\"error\": \"json results to large\"";
        ret = http_response(sock, 200, NULL, msg, strlen(msg));
		return 0;
	}
    return 0;
}

int v1_model_handler_get(int                sock,
                         size_t*           content_length,
                         const char*        path,
                         struct phr_header* headers,
                         size_t             n_headers,
                         NNServer*          server){

    model_info(sock, server);
    return 0;
}


int handle_client(int sock, http_router* routes) {
    char hdr[4096] ;
    char *method, *path;
    int pret, minor_version;
    struct phr_header headers[100];
    size_t hdr_len = 0, prevhdr_len = 0, method_len, path_len, num_headers;
    size_t rret;
    while (1) {
        rret = recv (sock, hdr, sizeof(headers), MSG_PEEK);
        if (rret <= 0)
            return -1;
        prevhdr_len = hdr_len;
        hdr_len += rret;
        /*  parse the request */
        num_headers = sizeof(headers) / sizeof(headers[0]);
        pret = phr_parse_request(hdr, hdr_len, (const char**) &method, &method_len, (const char**) &path, &path_len,
                                 &minor_version, headers, &num_headers, prevhdr_len);
        if (pret > 0)
            break; /*  successfully parsed the request */
        else if (pret == -1)
            return -1;
        /*  request is incomplete, continue the loop */
        if(pret == -2)
            continue;
        if (hdr_len == sizeof(hdr))
            return -1;
    }
    rret = recv (sock, hdr, pret, 0);


    char* route;
    char* params;
    *(path + path_len) = '\0';
    route = strtok_r(path, "?", &params);

    size_t content_length = 0;

    for (const struct http_router* r = routes; r->path != NULL;
         ++r) {
        if (
            strcmp(r->path, route) == 0 &&
            strncmp(method, r->method, method_len) == 0) {

            r->handler(sock,
                       &content_length,
                       params,
                       headers,
                       num_headers,
                       r->server);
            break;
        }
    }
    return 0;
}
#endif
