//
// Created by jam233 on 2026/12/28.
//

#include "nova_link.h"

#include <stddef.h>

#ifdef SIMULATOR
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#else
#include "plugin.h"
#endif

static int g_fd = -1;
static uint8_t g_next_seq = 1;

static bool raw_send_all(const uint8_t* data, int len) {
#ifdef SIMULATOR
    int sent = 0;
    while (sent < len) {
        ssize_t n = send(g_fd, data + sent, (size_t)(len - sent), 0);
        if (n <= 0) {
            return false;
        }
        sent = sent + (int)n;
    }
    return true;
#else
    if (rb->nova_uart_write(data, len) == len) {
        return true;
    } else {
        return false;
    }
#endif
}

static bool raw_recv_exact(uint8_t* buf, int len) {
#ifdef SIMULATOR
    int got = 0;
    while (got < len) {
        ssize_t n = recv(g_fd, buf + got, (size_t)(len - got), 0);
        if (n <= 0) {
            return false;
        }
        got = got + (int)n;
    }
    return true;
#else
    int got = 0;
    while (got < len) {
        int n = rb->nova_uart_read(buf + got, len - got, 2000);
        if (n <= 0) {
            return false;
        }
        got = got + n;
    }
    return true;
#endif
}

bool nova_link_connect(const char* host, int port) {
#ifdef SIMULATOR
    struct sockaddr_in addr;
    struct timeval tv;

    if (g_fd >= 0) {
        nova_link_close();
    }

    g_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_fd < 0) {
        return false;
    }

    tv.tv_sec = 2;
    tv.tv_usec = 0;
    setsockopt(g_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(g_fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
        nova_link_close();
        return false;
    }

    if (connect(g_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        nova_link_close();
        return false;
    }
    return true;
#else
    (void) host;
    (void) port;
    rb->nova_uart_enable(true);
    g_fd = 1;
    return true;
#endif
}

void nova_link_close(void) {
#ifdef SIMULATOR
    if (g_fd >= 0) {
        close(g_fd);
        g_fd = -1;
    }
#else
    if (g_fd >= 0) {
        rb->nova_uart_enable(false);
        g_fd = -1;
    }
#endif
}

bool nova_link_is_connected(void) {
    if (g_fd >= 0) {
        return true;
    } else {
        return false;
    }
}

bool nova_link_request(uint8_t cmd, const uint8_t* req_payload, uint16_t req_len,
                       struct nova_header* resp_hdr, uint8_t* resp_buf, uint16_t resp_buf_max) {
    struct nova_header req_hdr;
    uint8_t raw_req[NOVA_HEADER_SIZE];
    uint8_t raw_resp[NOVA_HEADER_SIZE];
    uint8_t b = 0;

    if (!nova_link_is_connected()) {
        return false;
    }

    req_hdr.version = NOVA_PROTO_VER;
    req_hdr.type = NOVA_TYPE_REQ;
    req_hdr.cmd = cmd;
    req_hdr.seq = g_next_seq;
    req_hdr.length = req_len;
    req_hdr.crc16 = 0;

    g_next_seq = (uint8_t)(g_next_seq + 1);
    if (g_next_seq == 0) {
        g_next_seq = 1;
    }

    nova_encode_header(&req_hdr, req_payload, raw_req);

    if (!raw_send_all(raw_req, NOVA_HEADER_SIZE)) {
        nova_link_close();
        return false;
    }
    if (req_len > 0 && req_payload != NULL) {
        if (!raw_send_all(req_payload, req_len)) {
            nova_link_close();
            return false;
        }
    }

    while (true) {
        if (!raw_recv_exact(&b, 1)) {
            nova_link_close();
            return false;
        }
        if (b == NOVA_MAGIC_0) {
            if (!raw_recv_exact(&b, 1)) {
                nova_link_close();
                return false;
            }
            if (b == NOVA_MAGIC_1) {
                raw_resp[0] = NOVA_MAGIC_0;
                raw_resp[1] = NOVA_MAGIC_1;
                break;
            }
        }
    }

    if (!raw_recv_exact(&raw_resp[2], NOVA_HEADER_SIZE - 2)) {
        nova_link_close();
        return false;
    }
    if (!nova_decode_header(raw_resp,resp_hdr)) {
        return false;
    }
    if (resp_hdr->length > resp_buf_max) {
        return false;
    }

    if (resp_hdr->length > 0 && resp_buf != NULL) {
        if (!raw_recv_exact(resp_buf, resp_hdr->length)) {
            nova_link_close();
            return false;
        }
    }

    if (!nova_verify_frame(raw_resp, resp_buf, resp_hdr->length)) {
        return false;
    }
    return true;
}