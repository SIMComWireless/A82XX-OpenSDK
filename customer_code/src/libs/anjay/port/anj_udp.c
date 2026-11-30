/*
 * One non-blocking IPv4 UDP socket on the module lwIP stack.
 * Replaces src/anj/compat/posix/anj_socket.c. Hostnames are not resolved:
 * anj_udp_connect() accepts a dotted IPv4 address only.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <anj/compat/net/anj_net_api.h>
#include <anj/compat/net/anj_udp.h>

#include "sal_inet.h"
#include "sal_socket.h"


#define NET_GENERAL_ERROR (-1)

typedef struct {
    int sockfd;
    anj_net_socket_state_t state;
} net_ctx_impl_t;

/* One LwM2M server, so one socket context is enough. */
static net_ctx_impl_t g_ctx;
static int g_ctx_used;


static int would_block(int err)
{
    return err == EAGAIN || err == EWOULDBLOCK || err == EINPROGRESS;
}

static unsigned short parse_port(const char *port_str)
{
    unsigned int value = 0;

    if (port_str == NULL || port_str[0] == '\0') {
        return 0;
    }
    for (; *port_str != '\0'; port_str++) {
        if (*port_str < '0' || *port_str > '9') {
            return 0;
        }
        value = value * 10u + (unsigned int) (*port_str - '0');
        if (value > 65535u) {
            return 0;
        }
    }
    return (unsigned short) value;
}

int anj_udp_create_ctx(anj_net_ctx_t **ctx, const anj_net_config_t *config)
{
    (void) config;

    if (ctx == NULL || g_ctx_used) {
        return NET_GENERAL_ERROR;
    }

    memset(&g_ctx, 0, sizeof(g_ctx));
    g_ctx.sockfd = -1;
    g_ctx.state = ANJ_NET_SOCKET_STATE_CLOSED;
    g_ctx_used = 1;
    *ctx = (anj_net_ctx_t *) &g_ctx;
    return ANJ_NET_OK;
}

int anj_udp_connect(anj_net_ctx_t *ctx_,
                    const char *hostname,
                    const char *port_str)
{
    net_ctx_impl_t *ctx = (net_ctx_impl_t *) ctx_;
    struct sockaddr_in addr;
    unsigned short port;
    unsigned long nonblock = 1;
    unsigned int ip;

    if (ctx == NULL || hostname == NULL) {
        return NET_GENERAL_ERROR;
    }

    port = parse_port(port_str);
    ip = inet_addr(hostname);
    if (port == 0 || ip == INADDR_NONE) {
        return NET_GENERAL_ERROR;
    }

    ctx->sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (ctx->sockfd < 0) {
        return NET_GENERAL_ERROR;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_len = sizeof(addr);
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = ip;

    if (connect(ctx->sockfd, (struct sockaddr *) &addr, sizeof(addr)) != 0) {
        close(ctx->sockfd);
        ctx->sockfd = -1;
        return NET_GENERAL_ERROR;
    }

    ioctlsocket(ctx->sockfd, FIONBIO, &nonblock);
    ctx->state = ANJ_NET_SOCKET_STATE_CONNECTED;
    return ANJ_NET_OK;
}

int anj_udp_send(anj_net_ctx_t *ctx_,
                 size_t *bytes_sent,
                 const uint8_t *buf,
                 size_t length)
{
    net_ctx_impl_t *ctx = (net_ctx_impl_t *) ctx_;
    int result;

    if (ctx == NULL || ctx->sockfd < 0 || bytes_sent == NULL) {
        return NET_GENERAL_ERROR;
    }

    result = send(ctx->sockfd, buf, (unsigned int) length, 0);
    if (result < 0) {
        return would_block(getsockerrno(ctx->sockfd)) ? ANJ_NET_EINPROGRESS
                                                      : NET_GENERAL_ERROR;
    }
    *bytes_sent = (size_t) result;
    if (*bytes_sent < length) {
        return NET_GENERAL_ERROR;
    }
    return ANJ_NET_OK;
}

int anj_udp_recv(anj_net_ctx_t *ctx_,
                 size_t *bytes_received,
                 uint8_t *buf,
                 size_t length)
{
    net_ctx_impl_t *ctx = (net_ctx_impl_t *) ctx_;
    int result;
    int err;

    if (ctx == NULL || ctx->sockfd < 0 || bytes_received == NULL) {
        return NET_GENERAL_ERROR;
    }

    result = recv(ctx->sockfd, buf, (unsigned int) length, 0);
    if (result < 0) {
        err = getsockerrno(ctx->sockfd);
        if (err == EAGAIN || err == EWOULDBLOCK) {
            return ANJ_NET_EAGAIN;
        }
        return would_block(err) ? ANJ_NET_EINPROGRESS : NET_GENERAL_ERROR;
    }
    *bytes_received = (size_t) result;
    if (*bytes_received == length) {
        return ANJ_NET_EMSGSIZE;
    }
    return ANJ_NET_OK;
}

int anj_udp_close(anj_net_ctx_t *ctx_)
{
    net_ctx_impl_t *ctx = (net_ctx_impl_t *) ctx_;

    if (ctx == NULL) {
        return NET_GENERAL_ERROR;
    }
    if (ctx->sockfd >= 0) {
        close(ctx->sockfd);
        ctx->sockfd = -1;
    }
    ctx->state = ANJ_NET_SOCKET_STATE_CLOSED;
    return ANJ_NET_OK;
}

int anj_udp_cleanup_ctx(anj_net_ctx_t **ctx_)
{
    if (ctx_ == NULL || *ctx_ == NULL) {
        return NET_GENERAL_ERROR;
    }
    anj_udp_close(*ctx_);
    *ctx_ = NULL;
    g_ctx_used = 0;
    return ANJ_NET_OK;
}

int anj_udp_get_inner_mtu(anj_net_ctx_t *ctx, int32_t *out_value)
{
    (void) ctx;
    if (out_value == NULL) {
        return NET_GENERAL_ERROR;
    }
    *out_value = 548; /* IPv4 minimum reassembly size, minus 28 bytes of headers. */
    return ANJ_NET_OK;
}

int anj_udp_get_state(anj_net_ctx_t *ctx_, anj_net_socket_state_t *out_value)
{
    net_ctx_impl_t *ctx = (net_ctx_impl_t *) ctx_;

    if (ctx == NULL || out_value == NULL) {
        return NET_GENERAL_ERROR;
    }
    *out_value = ctx->state;
    return ANJ_NET_OK;
}

int anj_udp_queue_mode_rx_off(anj_net_ctx_t *ctx_)
{
    (void) ctx_;
    return ANJ_NET_OK;
}
