/*
 * LwM2M Connectivity Monitoring (object 4) for Anjay Lite.
 *
 * The resource set and the SIMCOM queries come from the full-Anjay object
 * this file replaces. Reads go straight to sAPI_NetworkGetCpsi,
 * sAPI_NetworkGetCgpaddr and sAPI_NetworkGetCgdcontByCid.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <anj/defs.h>
#include <anj/dm/core.h>
#include <anj/dm/defs.h>

#include "simcom_network.h"

#include "connectivity_monitor_object.h"


#define CM_OID 4
#define CM_RESOURCES_COUNT 13

enum {
    CM_RES_NETWORK_BEARER = 0,
    CM_RES_AVAILABLE_NETWORK_BEARER = 1,
    CM_RES_RADIO_SIGNAL_STRENGTH = 2,
    CM_RES_LINK_QUALITY = 3,
    CM_RES_IP_ADDRESSES = 4,
    CM_RES_ROUTER_IP_ADDRESSES = 5,
    CM_RES_LINK_UTILIZATION = 6,
    CM_RES_APN = 7,
    CM_RES_CELL_ID = 8,
    CM_RES_SMNC = 9,
    CM_RES_SMCC = 10,
    CM_RES_SIGNAL_SNR = 11,
    CM_RES_LAC = 12
};

/* OMA-TS-LightweightM2M Network Bearer, cellular range. */
enum {
    NB_CELLULAR_GSM = 0,
    NB_CELLULAR_TD_SCDMA = 1,
    NB_CELLULAR_WCDMA = 2,
    NB_CELLULAR_CDMA2000 = 3,
    NB_CELLULAR_WIMAX = 4,
    NB_CELLULAR_LTE_TDD = 5,
    NB_CELLULAR_LTE_FDD = 6,
    NB_CELLULAR_NB_IOT = 7
};

enum {
    CM_IDX_NETWORK_BEARER = 0,
    CM_IDX_AVAILABLE_NETWORK_BEARER,
    CM_IDX_RADIO_SIGNAL_STRENGTH,
    CM_IDX_LINK_QUALITY,
    CM_IDX_IP_ADDRESSES,
    CM_IDX_ROUTER_IP_ADDRESSES,
    CM_IDX_LINK_UTILIZATION,
    CM_IDX_APN,
    CM_IDX_CELL_ID,
    CM_IDX_SMNC,
    CM_IDX_SMCC,
    CM_IDX_SIGNAL_SNR,
    CM_IDX_LAC,
    CM_IDX_LAST
};

/* PDP context the IP address and APN are read from. */
#define CM_CID 1

static const anj_riid_t g_bearer_insts[] = { 0, 1, 2 };
static const anj_riid_t g_one_inst[] = { 0 };

static char g_ip_addr[16] = "NaN";
static char g_apn[40] = "NaN";

static const anj_dm_res_t RES[CM_RESOURCES_COUNT] = {
    [CM_IDX_NETWORK_BEARER] = {
        .rid = CM_RES_NETWORK_BEARER,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_AVAILABLE_NETWORK_BEARER] = {
        .rid = CM_RES_AVAILABLE_NETWORK_BEARER,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_RM,
        .insts = g_bearer_insts,
        .max_inst_count = 3
    },
    [CM_IDX_RADIO_SIGNAL_STRENGTH] = {
        .rid = CM_RES_RADIO_SIGNAL_STRENGTH,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_LINK_QUALITY] = {
        .rid = CM_RES_LINK_QUALITY,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_IP_ADDRESSES] = {
        .rid = CM_RES_IP_ADDRESSES,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [CM_IDX_ROUTER_IP_ADDRESSES] = {
        .rid = CM_RES_ROUTER_IP_ADDRESSES,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [CM_IDX_LINK_UTILIZATION] = {
        .rid = CM_RES_LINK_UTILIZATION,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_APN] = {
        .rid = CM_RES_APN,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RM,
        .insts = g_one_inst,
        .max_inst_count = 1
    },
    [CM_IDX_CELL_ID] = {
        .rid = CM_RES_CELL_ID,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_SMNC] = {
        .rid = CM_RES_SMNC,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_SMCC] = {
        .rid = CM_RES_SMCC,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_SIGNAL_SNR] = {
        .rid = CM_RES_SIGNAL_SNR,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    },
    [CM_IDX_LAC] = {
        .rid = CM_RES_LAC,
        .type = ANJ_DATA_TYPE_INT,
        .kind = ANJ_DM_RES_R
    }
};

static int get_signal_stats(int *rssi, int *rsrq, int *rssnr)
{
    SCcpsiParm cpsi;
    unsigned int ret;

    memset(&cpsi, 0, sizeof(cpsi));
    ret = sAPI_NetworkGetCpsi(&cpsi);
    if (ret != SC_NET_SUCCESS) {
        return -1;
    }
    if (rssi != NULL) {
        *rssi = (int) cpsi.Rssi - 110;
    }
    if (rsrq != NULL) {
        *rsrq = ((int) cpsi.Rsrq - 40) / 2;
    }
    if (rssnr != NULL) {
        *rssnr = (int) cpsi.SINR;
    }
    return 0;
}

/*
 * CPSI reports the PLMN as MCC-MNC ("260-01"). The field is named Mnc_Mcc,
 * but the first number is the country code.
 */
static void get_mcc_mnc(int *mcc, int *mnc)
{
    SCcpsiParm cpsi;
    char *field;
    char *next;

    if (mcc != NULL) {
        *mcc = 0;
    }
    if (mnc != NULL) {
        *mnc = 0;
    }
    memset(&cpsi, 0, sizeof(cpsi));
    if (sAPI_NetworkGetCpsi(&cpsi) != SC_NET_SUCCESS) {
        return;
    }
    field = strtok(cpsi.Mnc_Mcc, "-");
    if (field == NULL) {
        return;
    }
    if (mcc != NULL) {
        *mcc = (int) strtoul(field, NULL, 10);
    }
    next = strtok(NULL, "-");
    if (next != NULL && mnc != NULL) {
        *mnc = (int) strtoul(next, NULL, 10);
    }
}

static int res_read(anj_t *anj,
                    const anj_dm_obj_t *obj,
                    anj_iid_t iid,
                    anj_rid_t rid,
                    anj_riid_t riid,
                    anj_res_value_t *out_value)
{
    SCcpsiParm cpsi;
    SCcgpaddrParm cgpaddr;
    SCApnParm cgdcont;
    int value;

    (void) anj;
    (void) obj;
    (void) iid;

    switch (rid) {
    case CM_RES_NETWORK_BEARER:
        out_value->int_value = NB_CELLULAR_LTE_FDD;
        return 0;
    case CM_RES_AVAILABLE_NETWORK_BEARER:
        if (riid == 0) {
            out_value->int_value = NB_CELLULAR_GSM;
        } else if (riid == 1) {
            out_value->int_value = NB_CELLULAR_LTE_TDD;
        } else if (riid == 2) {
            out_value->int_value = NB_CELLULAR_NB_IOT;
        } else {
            return ANJ_DM_ERR_NOT_FOUND;
        }
        return 0;
    case CM_RES_RADIO_SIGNAL_STRENGTH: {
            int16_t rsrp = 99;
            memset(&cpsi, 0, sizeof(cpsi));
            if (sAPI_NetworkGetCpsi(&cpsi) == SC_NET_SUCCESS) {
                rsrp = cpsi.Rsrp;
            }
            out_value->int_value = (int64_t)rsrp;
            return 0;
        }
    case CM_RES_LINK_QUALITY: {
            int16_t rsrq = 99;
            memset(&cpsi, 0, sizeof(cpsi));
            if (sAPI_NetworkGetCpsi(&cpsi) == SC_NET_SUCCESS) {
                rsrq = cpsi.Rsrq;
            }
            out_value->int_value = (int64_t)rsrq;
            return 0;
        }
    case CM_RES_IP_ADDRESSES:
        if (riid != 0) {
            return ANJ_DM_ERR_NOT_FOUND;
        }
        memset(&cgpaddr, 0, sizeof(cgpaddr));
        snprintf(cgpaddr.ipv4addr, sizeof(cgpaddr.ipv4addr), "%s", "NaN");
        sAPI_NetworkGetCgpaddr(CM_CID, &cgpaddr);
        snprintf(g_ip_addr, sizeof(g_ip_addr), "%.*s",
                 (int) sizeof(cgpaddr.ipv4addr), cgpaddr.ipv4addr);
        out_value->bytes_or_string.data = g_ip_addr;
        return 0;
    case CM_RES_ROUTER_IP_ADDRESSES:
        if (riid != 0) {
            return ANJ_DM_ERR_NOT_FOUND;
        }
        out_value->bytes_or_string.data = "0.0.0.0";
        return 0;
    case CM_RES_LINK_UTILIZATION:
        out_value->int_value = 50;
        return 0;
    case CM_RES_APN:
        if (riid != 0) {
            return ANJ_DM_ERR_NOT_FOUND;
        }
        memset(&cgdcont, 0, sizeof(cgdcont));
        snprintf(cgdcont.ApnStr, sizeof(cgdcont.ApnStr), "%s", "NaN");
        sAPI_NetworkGetCgdcontByCid(CM_CID, &cgdcont);
        snprintf(g_apn, sizeof(g_apn), "%.*s",
                 (int) sizeof(cgdcont.ApnStr), cgdcont.ApnStr);
        out_value->bytes_or_string.data = g_apn;
        return 0;
    case CM_RES_CELL_ID:
        memset(&cpsi, 0, sizeof(cpsi));
        sAPI_NetworkGetCpsi(&cpsi);
        out_value->int_value = (int64_t) cpsi.CellID;
        return 0;
    case CM_RES_SMNC:
        get_mcc_mnc(NULL, &value);
        out_value->int_value = value;
        return 0;
    case CM_RES_SMCC:
        get_mcc_mnc(&value, NULL);
        out_value->int_value = value;
        return 0;
    case CM_RES_SIGNAL_SNR:
        memset(&cpsi, 0, sizeof(cpsi));
        sAPI_NetworkGetCpsi(&cpsi);
        out_value->int_value = (int64_t)cpsi.SINR;
        return 0;
    case CM_RES_LAC:
        memset(&cpsi, 0, sizeof(cpsi));
        sAPI_NetworkGetCpsi(&cpsi);
        out_value->int_value = (int64_t) cpsi.LAC;
        return 0;
    default:
        return ANJ_DM_ERR_NOT_FOUND;
    }
}

static const anj_dm_handlers_t HANDLERS = {
    .res_read = res_read
};

static const anj_dm_obj_inst_t INST = {
    .iid = 0,
    .resources = RES,
    .res_count = CM_RESOURCES_COUNT
};

static const anj_dm_obj_t OBJ = {
    .oid = CM_OID,
    .version = "1.0",
    .max_inst_count = 1,
    .insts = &INST,
    .handlers = &HANDLERS
};

const anj_dm_obj_t *connectivity_monitor_object_get(void)
{
    return &OBJ;
}
