//
// Created by jam233 on 2026/12/28.
//
#include "nova_proto.h"
#include <stddef.h>
#include <sys/types.h>

static void write_u16_le(uint8_t *dst, uint16_t val)
{
    dst[0] = (uint8_t)(val & 0xFF);
    dst[1] = (uint8_t)((val >> 8) & 0xFF);
}

static uint16_t read_u16_le(const uint8_t *src)
{
    uint16_t low = (uint16_t)src[0];
    uint16_t high = (uint16_t)src[1] << 8;
    return (uint16_t)(high | low);
}

static uint16_t crc16_update(uint16_t crc, const uint8_t *data, int len)
{

}