/*
 * Smallest LwM2M client that can register with Leshan.
 * Security mode is NoSec. The server address is an IPv4 literal.
 */

#include <stdio.h>
#include <string.h>

#include <anj/core.h>
#include <anj/defs.h>
#include <anj/dm/security_object.h>
#include <anj/dm/server_object.h>

#include "anjay_demo.h"
#include "apn_connection_profile.h"
#include "app_config.h"
#include "bearer_selection.h"
#include "connectivity_monitor_object.h"
#include "device_object.h"
#include "firmware_update.h"
#include "sal_log.h"
#include "sal_os.h"
#include "simcom_demo_init.h"


#define LOG_INFO(...)  sal_log_info(CUSTOMER_LOG_MODULE, ##__VA_ARGS__)
#define LOG_ERROR(...) sal_log_error(CUSTOMER_LOG_MODULE, ##__VA_ARGS__)

#define ANJAY_POLL_MS 50


static anj_t g_anj;
static anj_dm_server_obj_t g_server;
static anj_dm_security_obj_t g_security;
static char g_uri[64];
static char g_ip[16] = ANJAY_SERVER_IP;

static volatile int g_task_ready;
static volatile int g_start_req;
static volatile int g_stop_req;
static volatile int g_running;
static volatile int g_status = -1;

static const bool g_no_bootstrap = false;
static char g_status_line[80];

static void session_stop(void);
static ret_msg_t anjay_start_cmd(op_t op, arg_t *argv, int argn);
static ret_msg_t anjay_stop_cmd(op_t op, arg_t *argv, int argn);
static ret_msg_t anjay_status_cmd(op_t op, arg_t *argv, int argn);

#define ARG_ANJAY_IP "ip"

static value_t anjay_ip_value = {
    .bufp = ANJAY_SERVER_IP,
    .size = sizeof(ANJAY_SERVER_IP) - 1,
};

static arg_t anjay_start_args[] = {
    {
        .type = TYPE_STR,
        .arg_name = ARG_ANJAY_IP,
        .msg = "Leshan IPv4 address",
        .value = &anjay_ip_value,
    },
};

static const menu_list_t func_anjay_start = {
    .menu_name = "Start",
    .menu_type = TYPE_FUNC,
    .parent = &anjay_menu,
    .function = {
        .argv = anjay_start_args,
        .argn = sizeof(anjay_start_args) / sizeof(arg_t),
        .methods.cmd_handler = anjay_start_cmd,
    },
};

static const menu_list_t func_anjay_stop = {
    .menu_name = "Stop",
    .menu_type = TYPE_FUNC,
    .parent = &anjay_menu,
    .function = {
        .methods.cmd_handler = anjay_stop_cmd,
    },
};

static const menu_list_t func_anjay_status = {
    .menu_name = "Status",
    .menu_type = TYPE_FUNC,
    .parent = &anjay_menu,
    .function = {
        .methods.cmd_handler = anjay_status_cmd,
    },
};

static const menu_list_t *anjay_menu_sub[] = {
    &func_anjay_start,
    &func_anjay_stop,
    &func_anjay_status,
    NULL,
};

const menu_list_t anjay_menu = {
    .menu_name = "Anjay",
    .menu_type = TYPE_MENU,
    .__init = NULL,
    .__uninit = NULL,
    .submenu_list_head = anjay_menu_sub,
    .parent = &root_menu,
};


static void compiler_barrier(void)
{
    __asm__ volatile("" ::: "memory");
}

static int ipv4_ok(const char *text)
{
    unsigned int octet = 0;
    int dots = 0;
    int digits = 0;

    if (text == NULL || text[0] == '\0') {
        return 0;
    }
    for (;; text++) {
        if (*text >= '0' && *text <= '9') {
            if (digits >= 3) {
                return 0;
            }
            octet = octet * 10u + (unsigned int) (*text - '0');
            if (octet > 255u) {
                return 0;
            }
            digits++;
        } else if (*text == '.' || *text == '\0') {
            if (digits == 0) {
                return 0;
            }
            digits = 0;
            octet = 0;
            if (*text == '\0') {
                return dots == 3;
            }
            dots++;
            if (dots > 3) {
                return 0;
            }
        } else {
            return 0;
        }
    }
}

static const char *status_name(int status)
{
    switch (status) {
    case ANJ_CONN_STATUS_INITIAL:       return "initial";
    case ANJ_CONN_STATUS_INVALID:       return "invalid";
    case ANJ_CONN_STATUS_FAILURE:       return "failure";
    case ANJ_CONN_STATUS_BOOTSTRAPPING: return "bootstrapping";
    case ANJ_CONN_STATUS_BOOTSTRAPPED:  return "bootstrapped";
    case ANJ_CONN_STATUS_REGISTERING:   return "registering";
    case ANJ_CONN_STATUS_REGISTERED:    return "registered";
    case ANJ_CONN_STATUS_SUSPENDED:     return "suspended";
    case ANJ_CONN_STATUS_ENTERING_QUEUE_MODE: return "entering-queue";
    case ANJ_CONN_STATUS_QUEUE_MODE:    return "queue";
    default:                            return "idle";
    }
}

static void post_status_notice(const char *text)
{
    arg_t out_arg = {0};

    out_arg.arg_name = "status";
    out_arg.type = TYPE_STR;
    out_arg.value = pl_demo_make_value(0, text, (int) strlen(text));
    if (out_arg.value == NULL) {
        return;
    }
    pl_demo_post_urc(&func_anjay_start, TYPE_URC_NOTICE, &out_arg, 1, NULL, 0);
    pl_demo_release_value(out_arg.value);
}

static void on_conn_status(void *arg, anj_t *anj, anj_conn_status_t status)
{
    (void) arg;
    (void) anj;
    g_status = (int) status;
    LOG_INFO("lwm2m %s", status_name((int) status));
    post_status_notice(status_name((int) status));
}

static int session_start(const char *ip)
{
    anj_configuration_t config;
    anj_dm_security_instance_init_t security_inst;
    anj_dm_server_instance_init_t server_inst;
    static const anj_net_socket_configuration_t net_cfg = {
        .af_setting = ANJ_NET_AF_SETTING_FORCE_INET4
    };

    memset(&g_anj, 0, sizeof(g_anj));
    memset(&g_server, 0, sizeof(g_server));
    memset(&g_security, 0, sizeof(g_security));
    memset(&config, 0, sizeof(config));
    memset(&security_inst, 0, sizeof(security_inst));
    memset(&server_inst, 0, sizeof(server_inst));

    snprintf(g_uri, sizeof(g_uri), "coap://%s:%u", ip,
             (unsigned) ANJAY_SERVER_PORT);

    config.endpoint_name = ANJAY_ENDPOINT_NAME;
    config.connection_status_cb = on_conn_status;
    config.net_socket_cfg = &net_cfg;

    security_inst.ssid = 1;
    security_inst.server_uri = g_uri;
    security_inst.security_mode = ANJ_DM_SECURITY_NOSEC;

    server_inst.ssid = 1;
    server_inst.lifetime = ANJAY_SERVER_LIFETIME;
    server_inst.binding = "U";
    server_inst.bootstrap_on_registration_failure = &g_no_bootstrap;

    if (anj_core_init(&g_anj, &config) != 0) {
        return -1;
    }
    anj_dm_server_obj_init(&g_server);
    anj_dm_security_obj_init(&g_security);
    if (anj_dm_add_obj(&g_anj, device_object_get()) != 0
            || anj_dm_server_obj_add_instance(&g_server, &server_inst) != 0
            || anj_dm_security_obj_add_instance(&g_security, &security_inst) != 0
            || anj_dm_security_obj_install(&g_anj, &g_security) != 0
            || anj_dm_server_obj_install(&g_anj, &g_server) != 0
            || anj_dm_add_obj(&g_anj, connectivity_monitor_object_get()) != 0
            || anj_dm_add_obj(&g_anj, apn_connection_profile_object_get()) != 0
            || anj_dm_add_obj(&g_anj, bearer_selection_object_get()) != 0
            || fw_update_object_install(&g_anj,
                                        DEVICE_OBJECT_DEFAULT_FIRMWARE_VERSION,
                                        ANJAY_ENDPOINT_NAME) != 0) {
        session_stop();
        return -1;
    }

    LOG_INFO("lwm2m client started, endpoint %s, server %s",
             ANJAY_ENDPOINT_NAME, g_uri);
    return 0;
}

static void session_stop(void)
{
    int ret;

    do {
        ret = anj_core_shutdown(&g_anj);
        if (ret == ANJ_NET_EAGAIN) {
            sal_task_sleep(ANJAY_POLL_MS);
        }
    } while (ret == ANJ_NET_EAGAIN);

    g_status = -1;
    LOG_INFO("lwm2m client stopped");
}

static void anjay_demo_task(void *args)
{
    char ip[16];

    (void) args;
    LOG_INFO("anjay task running");

    for (;;) {
        if (g_start_req) {
            g_start_req = 0;
            compiler_barrier();
            memcpy(ip, g_ip, sizeof(ip));
            ip[sizeof(ip) - 1] = '\0';

            if (g_stop_req || session_start(ip) != 0) {
                g_stop_req = 0;
                g_running = 0;
                LOG_ERROR("lwm2m client failed to start");
            }
        }

        if (!g_running) {
            sal_task_sleep(200);
            continue;
        }

        if (g_stop_req) {
            g_stop_req = 0;
            session_stop();
            g_running = 0;
            continue;
        }

        anj_core_step(&g_anj);
        fw_update_check();
        if (g_status == ANJ_CONN_STATUS_FAILURE) {
            LOG_ERROR("lwm2m registration failed");
            session_stop();
            g_running = 0;
            continue;
        }
        sal_task_sleep(ANJAY_POLL_MS);
    }
}

void anjay_demo_start(void)
{
    sal_task_ref task = NULL;

    if (g_task_ready) {
        return;
    }
    if (SAL_OS_SUCCESS != sal_task_create(&task,
                                          NULL,
                                          ANJAY_TASK_STACK,
                                          sal_task_priority_low_1,
                                          "anjay",
                                          anjay_demo_task,
                                          NULL)) {
        LOG_ERROR("cannot create the anjay task");
        return;
    }
    g_task_ready = 1;
    LOG_INFO("anjay demo ready, server %s:%u",
             ANJAY_SERVER_IP, (unsigned) ANJAY_SERVER_PORT);
}

static ret_msg_t anjay_start_cmd(op_t op, arg_t *argv, int argn)
{
    ret_msg_t ret = {0};
    const char *ip = NULL;
    int ip_len;

    (void) op;
    anjay_demo_start();
    if (!g_task_ready) {
        ret.errcode = -1;
        ret.msg = "anjay task is not running";
        return ret;
    }
    if (g_running) {
        ret.errcode = -1;
        ret.msg = "already running";
        return ret;
    }

    ip_len = pl_demo_get_data(&ip, argv, argn, ARG_ANJAY_IP);
    if (ip_len < 0 || ip == NULL || ip[0] == '\0') {
        ip = ANJAY_SERVER_IP;
    }
    if (!ipv4_ok(ip) || strlen(ip) >= sizeof(g_ip)) {
        ret.errcode = -1;
        ret.msg = "invalid IPv4 address";
        return ret;
    }

    memcpy(g_ip, ip, strlen(ip) + 1);
    compiler_barrier();
    g_running = 1;
    g_start_req = 1;
    ret.msg = "start requested";
    return ret;
}

static ret_msg_t anjay_stop_cmd(op_t op, arg_t *argv, int argn)
{
    ret_msg_t ret = {0};

    (void) op;
    (void) argv;
    (void) argn;
    if (g_running) {
        g_stop_req = 1;
    }
    ret.msg = "stop requested";
    return ret;
}

static ret_msg_t anjay_status_cmd(op_t op, arg_t *argv, int argn)
{
    ret_msg_t ret = {0};

    (void) op;
    (void) argv;
    (void) argn;
    snprintf(g_status_line, sizeof(g_status_line), "%s %s status=%d (%s)",
             g_running ? "running" : "stopped", g_ip, g_status,
             status_name(g_status));
    ret.msg = g_status_line;
    return ret;
}
