/*
 * LwM2M Bearer selection (object 13) for Anjay Lite.
 *
 * Version 1.1, one instance. Resource ids 0..12 are contiguous, so each id
 * is also its index in the resource table. The preferred bearer is the only
 * multiple-instance resource and keeps a single instance, riid 0. Strings
 * hold short examples, because an empty string is encoded with no payload
 * and Leshan cannot decode that. Booleans are false, integers are zero, and
 * the vendor link is the LwM2M null link. Writes update that stored copy and
 * do not touch the modem.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include <anj/defs.h>
#include <anj/dm/core.h>
#include <anj/dm/defs.h>
#include <anj/utils.h>

#include "bearer_selection.h"


#define BEARER_OID 13
#define BEARER_STR_MAX 100

enum {
    RID_PREFERRED_BEARER = 0,
    RID_ACCEPTABLE_RSSI_GSM = 1,
    RID_ACCEPTABLE_RSCP_UMTS = 2,
    RID_ACCEPTABLE_RSRP_LTE = 3,
    RID_ACCEPTABLE_RSSI_EVDO = 4,
    RID_CELL_LOCK_LIST = 5,
    RID_OPERATOR_LIST = 6,
    RID_OPERATOR_LIST_MODE = 7,
    RID_AVAILABLE_PLMNS = 8,
    RID_VENDOR_EXT = 9,
    RID_ACCEPTABLE_RSRP_NBIOT = 10,
    RID_HPPLMN_SEARCH_TIMER = 11,
    RID_ATTACH_WITHOUT_PDN = 12,
    RID_COUNT
};

static const anj_riid_t g_one_inst[] = { 0 };

typedef struct {
    int64_t preferred_bearer;
    int64_t acceptable_rssi_gsm;
    int64_t acceptable_rscp_umts;
    int64_t acceptable_rsrp_lte;
    int64_t acceptable_rssi_evdo;
    char cell_lock_list[BEARER_STR_MAX];
    char operator_list[BEARER_STR_MAX];
    bool operator_list_mode;
    char available_plmns[BEARER_STR_MAX];
    anj_objlnk_value_t vendor_ext;
    int64_t acceptable_rsrp_nbiot;
    int64_t hpplmn_search_timer;
    bool attach_without_pdn;
} bearer_selection_t;

static bearer_selection_t g_data;

static const anj_dm_res_t RES[RID_COUNT] = {
    [RID_PREFERRED_BEARER] = {
        .rid = RID_PREFERRED_BEARER,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RWM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [RID_ACCEPTABLE_RSSI_GSM] = {
        .rid = RID_ACCEPTABLE_RSSI_GSM,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_ACCEPTABLE_RSCP_UMTS] = {
        .rid = RID_ACCEPTABLE_RSCP_UMTS,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_ACCEPTABLE_RSRP_LTE] = {
        .rid = RID_ACCEPTABLE_RSRP_LTE,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_ACCEPTABLE_RSSI_EVDO] = {
        .rid = RID_ACCEPTABLE_RSSI_EVDO,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_CELL_LOCK_LIST] = {
        .rid = RID_CELL_LOCK_LIST,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_OPERATOR_LIST] = {
        .rid = RID_OPERATOR_LIST,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    },
    [RID_OPERATOR_LIST_MODE] = {
        .rid = RID_OPERATOR_LIST_MODE,
        .type = ANJ_DATA_TYPE_BOOL,
        .kind = ANJ_DM_RES_RW
    },
    [RID_AVAILABLE_PLMNS] = {
        .rid = RID_AVAILABLE_PLMNS,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_R
    },
    [RID_VENDOR_EXT] = {
        .rid = RID_VENDOR_EXT,
        .type = ANJ_DATA_TYPE_OBJLNK,
        .kind = ANJ_DM_RES_R
    },
    [RID_ACCEPTABLE_RSRP_NBIOT] = {
        .rid = RID_ACCEPTABLE_RSRP_NBIOT,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_HPPLMN_SEARCH_TIMER] = {
        .rid = RID_HPPLMN_SEARCH_TIMER,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RW
    },
    [RID_ATTACH_WITHOUT_PDN] = {
        .rid = RID_ATTACH_WITHOUT_PDN,
        .type = ANJ_DATA_TYPE_BOOL,
        .kind = ANJ_DM_RES_RW
    }
};

static void copy_str(char *dst, const char *src)
{
    size_t i;

    for (i = 0; i + 1 < BEARER_STR_MAX && src[i] != '\0'; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

static void set_defaults(bearer_selection_t *data)
{
    memset(data, 0, sizeof(*data));
    copy_str(data->cell_lock_list, "26201012340001");
    copy_str(data->operator_list, "26001,26002");
    copy_str(data->available_plmns, "26001,26002");
    data->vendor_ext.oid = ANJ_ID_INVALID;
    data->vendor_ext.iid = ANJ_ID_INVALID;
}

static char *string_value(anj_rid_t rid)
{
    switch (rid) {
    case RID_CELL_LOCK_LIST:
        return g_data.cell_lock_list;
    case RID_OPERATOR_LIST:
        return g_data.operator_list;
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

    if (rid == RID_PREFERRED_BEARER) {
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
    case RID_PREFERRED_BEARER:
        out_value->int_value = g_data.preferred_bearer;
        return 0;
    case RID_ACCEPTABLE_RSSI_GSM:
        out_value->int_value = g_data.acceptable_rssi_gsm;
        return 0;
    case RID_ACCEPTABLE_RSCP_UMTS:
        out_value->int_value = g_data.acceptable_rscp_umts;
        return 0;
    case RID_ACCEPTABLE_RSRP_LTE:
        out_value->int_value = g_data.acceptable_rsrp_lte;
        return 0;
    case RID_ACCEPTABLE_RSSI_EVDO:
        out_value->int_value = g_data.acceptable_rssi_evdo;
        return 0;
    case RID_OPERATOR_LIST_MODE:
        out_value->bool_value = g_data.operator_list_mode;
        return 0;
    case RID_AVAILABLE_PLMNS:
        out_value->bytes_or_string.data = g_data.available_plmns;
        return 0;
    case RID_VENDOR_EXT:
        out_value->objlnk = g_data.vendor_ext;
        return 0;
    case RID_ACCEPTABLE_RSRP_NBIOT:
        out_value->int_value = g_data.acceptable_rsrp_nbiot;
        return 0;
    case RID_HPPLMN_SEARCH_TIMER:
        out_value->int_value = g_data.hpplmn_search_timer;
        return 0;
    case RID_ATTACH_WITHOUT_PDN:
        out_value->bool_value = g_data.attach_without_pdn;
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

    if (rid == RID_PREFERRED_BEARER) {
        if (riid != 0) {
            return ANJ_DM_ERR_NOT_FOUND;
        }
        g_data.preferred_bearer = value->int_value;
        return 0;
    }

    text = string_value(rid);
    if (text != NULL) {
        if (riid != ANJ_ID_INVALID) {
            return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
        }
        if (anj_dm_write_string_chunked(value, text, BEARER_STR_MAX, NULL) != 0) {
            return ANJ_DM_ERR_BAD_REQUEST;
        }
        return 0;
    }

    if (riid != ANJ_ID_INVALID) {
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }

    switch (rid) {
    case RID_ACCEPTABLE_RSSI_GSM:
        g_data.acceptable_rssi_gsm = value->int_value;
        return 0;
    case RID_ACCEPTABLE_RSCP_UMTS:
        g_data.acceptable_rscp_umts = value->int_value;
        return 0;
    case RID_ACCEPTABLE_RSRP_LTE:
        g_data.acceptable_rsrp_lte = value->int_value;
        return 0;
    case RID_ACCEPTABLE_RSSI_EVDO:
        g_data.acceptable_rssi_evdo = value->int_value;
        return 0;
    case RID_OPERATOR_LIST_MODE:
        g_data.operator_list_mode = value->bool_value;
        return 0;
    case RID_ACCEPTABLE_RSRP_NBIOT:
        g_data.acceptable_rsrp_nbiot = value->int_value;
        return 0;
    case RID_HPPLMN_SEARCH_TIMER:
        g_data.hpplmn_search_timer = value->int_value;
        return 0;
    case RID_ATTACH_WITHOUT_PDN:
        g_data.attach_without_pdn = value->bool_value;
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
    .oid = BEARER_OID,
    .version = "1.1",
    .max_inst_count = 1,
    .insts = &INST,
    .handlers = &HANDLERS
};

const anj_dm_obj_t *bearer_selection_object_get(void)
{
    set_defaults(&g_data);
    return &OBJ;
}
