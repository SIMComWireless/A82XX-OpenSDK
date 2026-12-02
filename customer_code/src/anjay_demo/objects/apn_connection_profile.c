/*
 * LwM2M APN connection profile (object 11) for Anjay Lite.
 *
 * Version 1.1, one instance. Resource ids 0..25 are contiguous, so each id
 * is also its index in the resource table. Multiple-instance resources keep
 * a single instance, riid 0. Strings hold short examples, because an empty
 * string is encoded with no payload and Leshan cannot decode that. Booleans
 * are false, integers and times are zero, and the vendor link is the LwM2M
 * null link. Writes update that stored copy and do not touch the modem.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <anj/defs.h>
#include <anj/dm/core.h>
#include <anj/dm/defs.h>
#include <anj/utils.h>

#include "apn_connection_profile.h"


#define APN_OID 11
#define STR_LEN_MAX 64

enum {
    RID_PROFILE_NAME = 0,
    RID_APN = 1,
    RID_AUTO_SELECT_APN = 2,
    RID_ENABLE_STATUS = 3,
    RID_AUTH_TYPE = 4,
    RID_USER_NAME = 5,
    RID_SECRET = 6,
    RID_RECONNECT_SCHEDULE = 7,
    RID_VALIDITY = 8,
    RID_CONN_EST_TIME = 9,
    RID_CONN_EST_RESULT = 10,
    RID_CONN_EST_REJECT_CAUSE = 11,
    RID_CONN_END_TIME = 12,
    RID_TOTAL_BYTES_SENT = 13,
    RID_TOTAL_BYTES_RECEIVED = 14,
    RID_IP_ADDRESS = 15,
    RID_PREFIX_LENGTH = 16,
    RID_SUBNET_MASK = 17,
    RID_GATEWAY = 18,
    RID_PRIMARY_DNS = 19,
    RID_SECONDARY_DNS = 20,
    RID_QCI = 21,
    RID_VENDOR_EXT = 22,
    RID_TOTAL_PACKETS_SENT = 23,
    RID_PDN_TYPE = 24,
    RID_APN_RATE_CONTROL = 25,
    RID_COUNT
};

static const anj_riid_t g_one_inst[] = { 0 };

typedef struct {
    char profile_name[STR_LEN_MAX];
    char apn[STR_LEN_MAX];
    bool auto_select_apn;
    bool enable_status;
    int64_t auth_type;
    char user_name[STR_LEN_MAX];
    char secret[STR_LEN_MAX];
    char reconnect_schedule[STR_LEN_MAX];
    char validity[STR_LEN_MAX];
    int64_t conn_est_time;
    int64_t conn_est_result;
    int64_t conn_est_reject_cause;
    int64_t conn_end_time;
    int64_t total_bytes_sent;
    int64_t total_bytes_received;
    char ip_address[STR_LEN_MAX];
    char prefix_length[STR_LEN_MAX];
    char subnet_mask[STR_LEN_MAX];
    char gateway[STR_LEN_MAX];
    char primary_dns[STR_LEN_MAX];
    char secondary_dns[STR_LEN_MAX];
    int64_t qci;
    anj_objlnk_value_t vendor_ext;
    int64_t total_packets_sent;
    int64_t pdn_type;
    int64_t apn_rate_control;
} apn_profile_t;

static apn_profile_t g_data;

static const anj_dm_res_t RES[RID_COUNT] = {
    [RID_PROFILE_NAME] = {
        .rid = RID_PROFILE_NAME,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_APN] = {
        .rid = RID_APN,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_AUTO_SELECT_APN] = {
        .rid = RID_AUTO_SELECT_APN,
        .type = ANJ_DATA_TYPE_BOOL,
        .kind = ANJ_DM_RES_RW
    },
    [RID_ENABLE_STATUS] = {
        .rid = RID_ENABLE_STATUS,
        .type = ANJ_DATA_TYPE_BOOL,
        .kind = ANJ_DM_RES_RW
    },
    [RID_AUTH_TYPE] = {
        .rid = RID_AUTH_TYPE,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_USER_NAME] = {
        .rid = RID_USER_NAME,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_SECRET] = {
        .rid = RID_SECRET,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_RECONNECT_SCHEDULE] = {
        .rid = RID_RECONNECT_SCHEDULE,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_VALIDITY] = {
        .rid = RID_VALIDITY,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    /*
     * LwM2M Time is a Unix timestamp, and SenML CBOR carries it as a plain
     * integer. ANJ_DATA_TYPE_TIME wraps that integer in CBOR tag 1, which
     * Leshan does not treat as a SenML value.
     */
    [RID_CONN_EST_TIME] = {
        .rid = RID_CONN_EST_TIME,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_CONN_EST_RESULT] = {
        .rid = RID_CONN_EST_RESULT,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_CONN_EST_REJECT_CAUSE] = {
        .rid = RID_CONN_EST_REJECT_CAUSE,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_CONN_END_TIME] = {
        .rid = RID_CONN_END_TIME,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_TOTAL_BYTES_SENT] = {
        .rid = RID_TOTAL_BYTES_SENT,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [RID_TOTAL_BYTES_RECEIVED] = {
        .rid = RID_TOTAL_BYTES_RECEIVED,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [RID_IP_ADDRESS] = {
        .rid = RID_IP_ADDRESS,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_PREFIX_LENGTH] = {
        .rid = RID_PREFIX_LENGTH,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_SUBNET_MASK] = {
        .rid = RID_SUBNET_MASK,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_GATEWAY] = {
        .rid = RID_GATEWAY,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_PRIMARY_DNS] = {
        .rid = RID_PRIMARY_DNS,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_SECONDARY_DNS] = {
        .rid = RID_SECONDARY_DNS,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_QCI] = {
        .rid = RID_QCI,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [RID_VENDOR_EXT] = {
        .rid = RID_VENDOR_EXT,
        .type = ANJ_DATA_TYPE_OBJLNK,
        .kind = ANJ_DM_RES_R
    },
    [RID_TOTAL_PACKETS_SENT] = {
        .rid = RID_TOTAL_PACKETS_SENT,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [RID_PDN_TYPE] = {
        .rid = RID_PDN_TYPE,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_APN_RATE_CONTROL] = {
        .rid = RID_APN_RATE_CONTROL,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    }
};

static void set_defaults(apn_profile_t *data)
{
    memset(data, 0, sizeof(*data));
    strncpy(data->profile_name, "default", sizeof(data->profile_name));
    strncpy(data->apn, "internet", sizeof(data->apn));
    strncpy(data->user_name, "user", sizeof(data->user_name));
    strncpy(data->secret, "secret", sizeof(data->secret));
    strncpy(data->reconnect_schedule, "10,60,600,3600,86400", sizeof(data->reconnect_schedule));
    strncpy(data->validity, "234,15", sizeof(data->validity));
    strncpy(data->ip_address, "192.0.2.10", sizeof(data->ip_address));
    strncpy(data->prefix_length, "64", sizeof(data->prefix_length));
    strncpy(data->subnet_mask, "255.255.255.0", sizeof(data->subnet_mask));
    strncpy(data->gateway, "192.0.2.1", sizeof(data->gateway));
    strncpy(data->primary_dns, "192.0.2.53", sizeof(data->primary_dns));
    strncpy(data->secondary_dns, "192.0.2.54", sizeof(data->secondary_dns));
    data->vendor_ext.oid = ANJ_ID_INVALID;
    data->vendor_ext.iid = ANJ_ID_INVALID;
}

static int resource_is_multiple(anj_rid_t rid)
{
    return rid == RID_VALIDITY
            || (rid >= RID_CONN_EST_TIME && rid <= RID_CONN_END_TIME)
            || (rid >= RID_IP_ADDRESS && rid <= RID_SECONDARY_DNS);
}

static int string_is_multiple(anj_rid_t rid)
{
    return rid == RID_VALIDITY
            || (rid >= RID_IP_ADDRESS && rid <= RID_SECONDARY_DNS);
}

static char *string_value(anj_rid_t rid)
{
    switch (rid) {
    case RID_PROFILE_NAME:
        return g_data.profile_name;
    case RID_APN:
        return g_data.apn;
    case RID_USER_NAME:
        return g_data.user_name;
    case RID_SECRET:
        return g_data.secret;
    case RID_RECONNECT_SCHEDULE:
        return g_data.reconnect_schedule;
    case RID_VALIDITY:
        return g_data.validity;
    case RID_IP_ADDRESS:
        return g_data.ip_address;
    case RID_PREFIX_LENGTH:
        return g_data.prefix_length;
    case RID_SUBNET_MASK:
        return g_data.subnet_mask;
    case RID_GATEWAY:
        return g_data.gateway;
    case RID_PRIMARY_DNS:
        return g_data.primary_dns;
    case RID_SECONDARY_DNS:
        return g_data.secondary_dns;
    default:
        return NULL;
    }
}

static int inst_reset(anj_t *anj, const anj_dm_obj_t *obj, anj_iid_t iid)
{
    (void) anj;
    (void) obj;
    (void) iid;
    set_defaults(&g_data);
    return 0;
}

static int res_read(anj_t *anj,
                    const anj_dm_obj_t *obj,
                    anj_iid_t iid,
                    anj_rid_t rid,
                    anj_riid_t riid,
                    anj_res_value_t *out_value)
{
    char *text;

    (void) anj;
    (void) obj;
    (void) iid;

    if (resource_is_multiple(rid)) {
        if (riid != 0) {
            return ANJ_DM_ERR_NOT_FOUND;
        }
    } else if (riid != ANJ_ID_INVALID) {
        return ANJ_DM_ERR_NOT_FOUND;
    }

    text = string_value(rid);
    if (text != NULL) {
        out_value->bytes_or_string.data = text;
        return 0;
    }

    switch (rid) {
    case RID_AUTO_SELECT_APN:
        out_value->bool_value = g_data.auto_select_apn;
        return 0;
    case RID_ENABLE_STATUS:
        out_value->bool_value = g_data.enable_status;
        return 0;
    case RID_AUTH_TYPE:
        out_value->int_value = g_data.auth_type;
        return 0;
    case RID_CONN_EST_TIME:
        out_value->int_value = g_data.conn_est_time;
        return 0;
    case RID_CONN_EST_RESULT:
        out_value->int_value = g_data.conn_est_result;
        return 0;
    case RID_CONN_EST_REJECT_CAUSE:
        out_value->int_value = g_data.conn_est_reject_cause;
        return 0;
    case RID_CONN_END_TIME:
        out_value->int_value = g_data.conn_end_time;
        return 0;
    case RID_TOTAL_BYTES_SENT:
        out_value->int_value = g_data.total_bytes_sent;
        return 0;
    case RID_TOTAL_BYTES_RECEIVED:
        out_value->int_value = g_data.total_bytes_received;
        return 0;
    case RID_QCI:
        out_value->int_value = g_data.qci;
        return 0;
    case RID_VENDOR_EXT:
        out_value->objlnk = g_data.vendor_ext;
        return 0;
    case RID_TOTAL_PACKETS_SENT:
        out_value->int_value = g_data.total_packets_sent;
        return 0;
    case RID_PDN_TYPE:
        out_value->int_value = g_data.pdn_type;
        return 0;
    case RID_APN_RATE_CONTROL:
        out_value->int_value = g_data.apn_rate_control;
        return 0;
    default:
        return ANJ_DM_ERR_NOT_FOUND;
    }
}

static int res_write(anj_t *anj,
                     const anj_dm_obj_t *obj,
                     anj_iid_t iid,
                     anj_rid_t rid,
                     anj_riid_t riid,
                     const anj_res_value_t *value)
{
    char *text;

    (void) anj;
    (void) obj;
    (void) iid;

    text = string_value(rid);
    if (text != NULL) {
        if (string_is_multiple(rid)) {
            if (riid != 0) {
                return ANJ_DM_ERR_NOT_FOUND;
            }
        } else if (riid != ANJ_ID_INVALID) {
            return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
        }
        if (anj_dm_write_string_chunked(value, text, STR_LEN_MAX, NULL) != 0) {
            return ANJ_DM_ERR_BAD_REQUEST;
        }
        return 0;
    }

    if (riid != ANJ_ID_INVALID) {
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }

    switch (rid) {
    case RID_AUTO_SELECT_APN:
        g_data.auto_select_apn = value->bool_value;
        return 0;
    case RID_ENABLE_STATUS:
        g_data.enable_status = value->bool_value;
        return 0;
    case RID_AUTH_TYPE:
        g_data.auth_type = value->int_value;
        return 0;
    case RID_PDN_TYPE:
        g_data.pdn_type = value->int_value;
        return 0;
    default:
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }
}

static const anj_dm_handlers_t HANDLERS = {
    .inst_reset = inst_reset,
    .res_read = res_read,
    .res_write = res_write
};

static const anj_dm_obj_inst_t INST = {
    .iid = 0,
    .resources = RES,
    .res_count = RID_COUNT
};

static const anj_dm_obj_t OBJ = {
    .oid = APN_OID,
    .version = "1.1",
    .max_inst_count = 1,
    .insts = &INST,
    .handlers = &HANDLERS
};

const anj_dm_obj_t *apn_connection_profile_object_get(void)
{
    set_defaults(&g_data);
    return &OBJ;
}
