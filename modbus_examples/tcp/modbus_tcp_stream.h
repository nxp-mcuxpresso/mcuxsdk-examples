#ifndef MODBUS_TCP_STREAM_H
#define MODBUS_TCP_STREAM_H

#include <stdint.h>

#define MODBUS_TCP_MAX_LENGTH 254U
#define MODBUS_TCP_ADU_SIZE (6U + MODBUS_TCP_MAX_LENGTH)

typedef struct
{
    uint8_t data[MODBUS_TCP_ADU_SIZE];
    uint16_t used;
    uint16_t expected;
} modbus_tcp_stream_t;

static inline void modbus_tcp_stream_reset(modbus_tcp_stream_t *stream)
{
    stream->used = 0;
    stream->expected = 0;
}

static inline int modbus_tcp_stream_push(modbus_tcp_stream_t *stream, uint8_t byte)
{
    if (stream->used >= sizeof(stream->data))
    {
        return -1;
    }
    stream->data[stream->used++] = byte;
    if (stream->used == 4U && (stream->data[2] != 0 || stream->data[3] != 0))
    {
        return -1;
    }
    if (stream->used == 6U)
    {
        uint16_t length = ((uint16_t)stream->data[4] << 8) | stream->data[5];
        if (length < 2U || length > MODBUS_TCP_MAX_LENGTH)
        {
            return -1;
        }
        stream->expected = length + 6U;
    }
    return stream->expected != 0 && stream->used == stream->expected;
}

#endif