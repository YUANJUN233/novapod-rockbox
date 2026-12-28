//
// Created by jam233 on 2026/12/27.
//

#ifndef ROCKBOX_NOVA_PROTO_H
#define ROCKBOX_NOVA_PROTO_H

#define NOVA_MAGIC_0 0x4E
#define NOVA_MAGIC_1 0x56
#define NOVA_PROTO_VER 1
#define NOVA_HEADER_SIZE 10

#include <stdbool.h>
#include <stdint.h>

enum nova_msg_type {
    NOVA_TYPE_REQ = 0,
    NOVA_TYPE_OK = 1,
    NOVA_TYPE_ERR = 2,
    NOVA_TYPE_EVT = 3,
};

enum nova_cmd {
    NOVA_CMD_PING = 1,
    NOVA_CMD_LIST = 2,
    NOVA_CMD_PLAY = 3,
    NOVA_CMD_CONTROL = 4,
    NOVA_CMD_STATUS = 5,
    NOVA_CMD_ART = 6
};

struct nova_header {
    uint8_t version;
    uint8_t type;
    uint8_t cmd;
    uint8_t seq;
    uint16_t length;
    uint16_t crc16;
};

uint16_t nova_crc16(const uint8_t* data, int len);

void nova_encode_header(const struct nova_header* hdr, const uint8_t* payload,
                        uint8_t out_buf[NOVA_HEADER_SIZE]);

bool nova_decode_header(const uint8_t in_buf[NOVA_HEADER_SIZE], struct nova_header* out_hdr);

bool nova_verify_frame(const uint8_t raw_header[NOVA_HEADER_SIZE], const uint8_t* payload,
                       uint16_t payload_len);

#endif  // ROCKBOX_NOVA_PROTO_H
