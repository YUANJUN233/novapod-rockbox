//
// Created by jam233 on 2026/12/28.
//
#include "nova_proto.h"

#include <math.h>
#include <stddef.h>
#include <sys/types.h>

static void write_u16_le(uint8_t* dst, uint16_t val) {
    dst[0] = (uint8_t)(val & 0xFF);
    dst[1] = (uint8_t)((val >> 8) & 0xFF);
}

static uint16_t read_u16_le(const uint8_t* src) {
    uint16_t low = (uint16_t)src[0];
    uint16_t high = (uint16_t)src[1] << 8;
    return (uint16_t)(high | low);
}

static uint16_t crc16_update(uint16_t crc, const uint8_t* data, int len) {
    int i, bit;
    if (data == NULL || len <= 0) {
        return crc;
    }

    for (i = 0; i < len; i++) {
        crc = (uint16_t)(crc ^ ((uint16_t)data[i] << 8));
        for (bit = 0; bit < 8; bit++) {
            if ((crc & 0x8000) != 0) {
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

uint16_t nova_crc16(const uint8_t* data, int len) {
    return crc16_update(0xFFFF, data, len);
}

void nova_encode_header(const struct nova_header* hdr, const uint8_t* payload, uint8_t out_buf[NOVA_HEADER_SIZE]) {
    uint16_t crc;

    out_buf[0] = NOVA_MAGIC_0;
    out_buf[1] = NOVA_MAGIC_1;
    out_buf[2] = hdr->version;
    out_buf[3] = hdr->type;
    out_buf[4] = hdr->cmd;
    out_buf[5] = hdr->seq;

    write_u16_le(&out_buf[6], hdr->length);

    crc = nova_crc16(out_buf, 8);
    if (hdr->length > 0 && payload != NULL) {
        crc = crc16_update(crc, payload, hdr->length);
    }

    write_u16_le(&out_buf[8], crc);
}

bool nova_decode_header(const uint8_t in_buf[NOVA_HEADER_SIZE], struct nova_header* out_hdr) {
    if (in_buf[0] != NOVA_MAGIC_0 || in_buf[1] != NOVA_MAGIC_1) {
        return false;
    }
    if (in_buf[2] != NOVA_PROTO_VER) {
        return false;
    }

    out_hdr->version = in_buf[2];
    out_hdr->type    = in_buf[3];
    out_hdr->cmd     = in_buf[4];
    out_hdr->seq     = in_buf[5];
    out_hdr->length  = read_u16_le(&in_buf[6]);
    out_hdr->crc16   = read_u16_le(&in_buf[8]);
    return true;
}

bool nova_verify_frame(const uint8_t raw_header[NOVA_HEADER_SIZE], const uint8_t* payload, uint16_t payload_len) {
    uint16_t crc, expected_crc;

    crc = nova_crc16(raw_header, 8);
    if (payload_len > 0 && payload != NULL) {
        crc = crc16_update(crc, payload, payload_len);
    }
    expected_crc = read_u16_le(&raw_header[8]);
    if (crc == expected_crc) {
        return true;
    } else {
        return false;
    }
}

