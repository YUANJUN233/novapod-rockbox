//
// Created by jam233 on 2026/12/28.
//

#ifndef ROCKBOX_NOVA_LINK_H
#define ROCKBOX_NOVA_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "nova_proto.h"

bool nova_link_connect(const char* host, int port);

void nova_link_close(void);

bool nova_link_is_connected(void);

bool nova_link_request(uint8_t cmd, const uint8_t* req_payload, uint16_t req_len,
                       struct nova_header* resp_hdr, uint8_t* resp_buf, uint16_t resp_buf_max);
#endif  // ROCKBOX_NOVA_LINK_H
