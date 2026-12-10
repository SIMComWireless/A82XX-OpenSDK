/*
 * LwM2M Device (object 3) for Anjay Lite.
 *
 * The resource set comes from the full-Anjay object this file replaces:
 * Manufacturer, Model Number, Serial Number and Firmware Version are
 * read-only strings, Timezone is read/write, and Reboot resets the module.
 * Current Time is the UTC clock as a Unix timestamp. UTC Offset is the
 * local clock minus UTC, formatted as +HH:MM or -HH:MM.
 */

#include <stdio.h>
#include <string.h>

#include <anj/defs.h>
#include <anj/dm/core.h>
#include <anj/dm/defs.h>
#include <anj/utils.h>

#include "app_config.h"
#include "sal_log.h"
#include "sc_power.h"
#include "simcom_rtc.h"

#include "device_object.h"


#define DEV_OID 3
#define DEV_RESOURCES_COUNT 8

enum {
    RID_MANUFACTURER = 0,
    RID_MODEL_NUMBER = 1,
    RID_SERIAL_NUMBER = 2,
    RID_FIRMWARE_VERSION = 3,
    RID_REBOOT = 4,
    RID_CURRENT_TIME = 13,
    RID_UTC_OFFSET = 14,
    RID_TIMEZONE = 15
};

enum {
    IDX_MANUFACTURER = 0,
    IDX_MODEL_NUMBER,
    IDX_SERIAL_NUMBER,
    IDX_FIRMWARE_VERSION,
    IDX_REBOOT,
    IDX_CURRENT_TIME,
    IDX_UTC_OFFSET,
    IDX_TIMEZONE
};

typedef struct {
    char manufacturer[64];
    char model_number[64];
    char serial_number[64];
    char firmware_version[64];
    char timezone[16];
} device_data_t;

static device_data_t g_data;
static char g_utc_offset[8] = "+00:00";

static const anj_dm_res_t RES[DEV_RESOURCES_COUNT] = {
    [IDX_MANUFACTURER] = {
        .rid = RID_MANUFACTURER,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_R
    },
    [IDX_MODEL_NUMBER] = {
        .rid = RID_MODEL_NUMBER,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_R
    },
    [IDX_SERIAL_NUMBER] = {
        .rid = RID_SERIAL_NUMBER,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_R
    },
    [IDX_FIRMWARE_VERSION] = {
        .rid = RID_FIRMWARE_VERSION,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_R
    },
    [IDX_REBOOT] = {
        .rid = RID_REBOOT,
        .kind = ANJ_DM_RES_E
    },
    [IDX_CURRENT_TIME] = {
        .rid = RID_CURRENT_TIME,
        .type = ANJ_DATA_TYPE_TIME,
        .kind = ANJ_DM_RES_RW
    },
    [IDX_UTC_OFFSET] = {
        .rid = RID_UTC_OFFSET,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_R
    },
    [IDX_TIMEZONE] = {
        .rid = RID_TIMEZONE,
        .type = ANJ_DATA_TYPE_STRING,
        .kind = ANJ_DM_RES_RW
    }
};

static void set_defaults(device_data_t *data)
{
    snprintf(data->manufacturer, sizeof(data->manufacturer), "%s",
             DEVICE_OBJECT_DEFAULT_MANUFACTURER);
    snprintf(data->model_number, sizeof(data->model_number), "%s",
             DEVICE_OBJECT_DEFAULT_MODEL_NUMBER);
    snprintf(data->serial_number, sizeof(data->serial_number), "%s",
             DEVICE_OBJECT_DEFAULT_SERIAL_NUMBER);
    snprintf(data->firmware_version, sizeof(data->firmware_version), "%s",
             DEVICE_OBJECT_DEFAULT_FIRMWARE_VERSION);
    snprintf(data->timezone, sizeof(data->timezone), "%s",
             DEVICE_OBJECT_DEFAULT_TIMEZONE);
}

static int is_leap(int year)
{
    return ((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0);
}

/* t_rtc.tm_year is the calendar year and tm_mon is 1..12. */
static int rtc_to_unix(const t_rtc *time, int64_t *out)
{
    static const int mdays[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int64_t days = 0;
    int year;
    int month;

    if (time->tm_year < 1970 || time->tm_year > 2070
            || time->tm_mon < 1 || time->tm_mon > 12
            || time->tm_mday < 1 || time->tm_mday > 31
            || time->tm_hour < 0 || time->tm_hour > 23
            || time->tm_min < 0 || time->tm_min > 59
            || time->tm_sec < 0 || time->tm_sec > 59) {
        return -1;
    }
    for (year = 1970; year < time->tm_year; year++) {
        days += is_leap(year) ? 366 : 365;
    }
    for (month = 1; month < time->tm_mon; month++) {
        days += mdays[month - 1];
        if (month == 2 && is_leap(time->tm_year)) {
            days++;
        }
    }
    days += (int64_t) time->tm_mday - 1;
    *out = days * 86400
            + (int64_t) time->tm_hour * 3600
            + (int64_t) time->tm_min * 60
            + time->tm_sec;
    return 0;
}

static int unix_to_rtc(int64_t unix_time, t_rtc *out)
{
    static const int mdays[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    int64_t days;
    int64_t rem;
    int year;
    int month;
    int dim;

    if (unix_time < 0) {
        return -1;
    }
    days = unix_time / 86400;
    rem = unix_time % 86400;
    year = 1970;
    while (year <= 2070) {
        int diy = is_leap(year) ? 366 : 365;
        if (days < diy) {
            break;
        }
        days -= diy;
        year++;
    }
    if (year > 2070) {
        return -1;
    }
    for (month = 1; month <= 12; month++) {
        dim = mdays[month - 1];
        if (month == 2 && is_leap(year)) {
            dim++;
        }
        if (days < dim) {
            break;
        }
        days -= dim;
    }
    if (month > 12) {
        return -1;
    }
    memset(out, 0, sizeof(*out));
    out->tm_year = year;
    out->tm_mon = month;
    out->tm_mday = (int) days + 1;
    out->tm_hour = (int) (rem / 3600);
    rem %= 3600;
    out->tm_min = (int) (rem / 60);
    out->tm_sec = (int) (rem % 60);
    /* 1970-01-01 was a Thursday, and this clock counts Sunday as 0. */
    out->tm_wday = (int) ((4 + unix_time / 86400) % 7);
    return 0;
}

static int read_unix_utc(int64_t *out)
{
    t_rtc utc;

    memset(&utc, 0, sizeof(utc));
    if (sAPI_GetUtcTime(&utc) != 0) {
        return -1;
    }
    return rtc_to_unix(&utc, out);
}

static int read_offset_minutes(int *out_minutes)
{
    t_rtc utc;
    t_rtc local;
    int64_t utc_unix;
    int64_t local_unix;
    int64_t delta;
    int64_t abs_delta;

    memset(&utc, 0, sizeof(utc));
    memset(&local, 0, sizeof(local));
    if (sAPI_GetUtcTime(&utc) != 0 || sAPI_GetRealTimeClock(&local) != 0) {
        return -1;
    }
    if (rtc_to_unix(&utc, &utc_unix) != 0
            || rtc_to_unix(&local, &local_unix) != 0) {
        return -1;
    }
    delta = local_unix - utc_unix;
    abs_delta = delta < 0 ? -delta : delta;
    abs_delta = (abs_delta + 30) / 60;
    *out_minutes = (int) (delta < 0 ? -abs_delta : abs_delta);
    return 0;
}

static int format_utc_offset(char *out, size_t out_len)
{
    int minutes;
    int abs_minutes;
    char sign;

    if (read_offset_minutes(&minutes) != 0) {
        return -1;
    }
    if (minutes < -14 * 60 || minutes > 14 * 60) {
        return -1;
    }
    sign = minutes < 0 ? '-' : '+';
    abs_minutes = minutes < 0 ? -minutes : minutes;
    snprintf(out, out_len, "%c%02d:%02d", sign,
             abs_minutes / 60, abs_minutes % 60);
    return 0;
}

static int write_unix_utc(int64_t unix_time)
{
    t_rtc utc;
    t_rtc local;
    t_rtc set_time;
    int64_t utc_unix;
    int64_t local_unix;
    int64_t offset = 0;

    memset(&utc, 0, sizeof(utc));
    memset(&local, 0, sizeof(local));
    if (sAPI_GetUtcTime(&utc) == 0 && sAPI_GetRealTimeClock(&local) == 0
            && rtc_to_unix(&utc, &utc_unix) == 0
            && rtc_to_unix(&local, &local_unix) == 0) {
        offset = local_unix - utc_unix;
    }
    if (unix_to_rtc(unix_time + offset, &set_time) != 0) {
        return -1;
    }
    if (sAPI_SetRealTimeClock(&set_time) != 0) {
        return -1;
    }
    return 0;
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
    const char *text = NULL;

    (void) anj;
    (void) obj;
    (void) iid;

    if (riid != ANJ_ID_INVALID) {
        return ANJ_DM_ERR_NOT_FOUND;
    }

    if (rid == RID_CURRENT_TIME) {
        int64_t unix_time;
        if (read_unix_utc(&unix_time) != 0) {
            return ANJ_DM_ERR_INTERNAL;
        }
        out_value->time_value = unix_time;
        return 0;
    }
    if (rid == RID_UTC_OFFSET) {
        if (format_utc_offset(g_utc_offset, sizeof(g_utc_offset)) != 0) {
            return ANJ_DM_ERR_INTERNAL;
        }
        out_value->bytes_or_string.data = g_utc_offset;
        return 0;
    }

    switch (rid) {
    case RID_MANUFACTURER:
        text = g_data.manufacturer;
        break;
    case RID_MODEL_NUMBER:
        text = g_data.model_number;
        break;
    case RID_SERIAL_NUMBER:
        text = g_data.serial_number;
        break;
    case RID_FIRMWARE_VERSION:
        text = g_data.firmware_version;
        break;
    case RID_TIMEZONE:
        text = g_data.timezone;
        break;
    default:
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }

    out_value->bytes_or_string.data = text;
    return 0;
}

static int res_write(anj_t *anj,
                     const anj_dm_obj_t *obj,
                     anj_iid_t iid,
                     anj_rid_t rid,
                     anj_riid_t riid,
                     const anj_res_value_t *value)
{
    (void) anj;
    (void) obj;
    (void) iid;

    if (riid != ANJ_ID_INVALID) {
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }
    if (rid == RID_CURRENT_TIME) {
        if (write_unix_utc(value->time_value) != 0) {
            return ANJ_DM_ERR_BAD_REQUEST;
        }
        return 0;
    }
    if (rid != RID_TIMEZONE) {
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }
    if (anj_dm_write_string_chunked(value, g_data.timezone,
                                    sizeof(g_data.timezone), NULL) != 0) {
        return ANJ_DM_ERR_BAD_REQUEST;
    }
    return 0;
}

static int res_execute(anj_t *anj,
                       const anj_dm_obj_t *obj,
                       anj_iid_t iid,
                       anj_rid_t rid,
                       const char *execute_arg,
                       size_t execute_arg_len)
{
    (void) anj;
    (void) obj;
    (void) iid;
    (void) execute_arg;
    (void) execute_arg_len;

    if (rid != RID_REBOOT) {
        return ANJ_DM_ERR_METHOD_NOT_ALLOWED;
    }
    sal_log_info(CUSTOMER_LOG_MODULE, "lwm2m reboot requested");
    sAPI_SysReset();
    return 0;
}

static const anj_dm_handlers_t HANDLERS = {
    .inst_reset = inst_reset,
    .res_read = res_read,
    .res_write = res_write,
    .res_execute = res_execute
};

static const anj_dm_obj_inst_t INST = {
    .iid = 0,
    .resources = RES,
    .res_count = DEV_RESOURCES_COUNT
};

static const anj_dm_obj_t OBJ = {
    .oid = DEV_OID,
    .version = "1.0",
    .max_inst_count = 1,
    .insts = &INST,
    .handlers = &HANDLERS
};

const anj_dm_obj_t *device_object_get(void)
{
    set_defaults(&g_data);
    return &OBJ;
}
