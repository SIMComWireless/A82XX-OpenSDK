/*
 * LwM2M Firmware Update (object 5) for Anjay Lite.
 *
 * Push mode only. Package writes go to c:/customer_app.bin. The Update
 * execute, handled on the next fw_update_check() call, copies that file
 * into the app package partition the same way as the LOCAL_APP_UPDATER demo:
 * FsSwitchDir, AppPackageOpen/Write/Close, AppPackageCrc, then SysReset.
 */

#include <stdio.h>
#include <string.h>

#include <anj/defs.h>
#include <anj/dm/fw_update.h>

#include "app_config.h"
#include "sal_log.h"
#include "sc_app_update.h"
#include "sc_power.h"
#include "simcom_file.h"

#include "firmware_update.h"


#define FW_IMAGE_PATH "c:/customer_app.bin"
#define FW_MARKER_PATH "c:/fw-updated"
#define FW_COPY_CHUNK 1024

#define LOG_INFO(...)  sal_log_info(CUSTOMER_LOG_MODULE, ##__VA_ARGS__)
#define LOG_ERROR(...) sal_log_error(CUSTOMER_LOG_MODULE, ##__VA_ARGS__)

typedef struct {
    anj_t *anj;
    const char *endpoint_name;
    const char *firmware_version;
    SCFILE *firmware_file;
    int waiting_for_reboot;
    size_t offset;
} firmware_update_t;

static firmware_update_t g_fu;
static anj_dm_fw_update_entity_ctx_t g_fu_entity;
static uint8_t g_copy_buf[FW_COPY_CHUNK];
static uint8_t g_apppkg_buf[FW_COPY_CHUNK];

static int switch_image_dir(const char *path)
{
    char name[64];
    size_t len = strlen(path);

    if (len >= sizeof(name)) {
        return -1;
    }
    snprintf(name, sizeof(name), "%s", path);
    if (sAPI_FsSwitchDir(name, DIR_C_TO_SIMDIR) != 0) {
        return -1;
    }
    return 0;
}

static void close_image(void)
{
    if (g_fu.firmware_file != NULL) {
        sAPI_fclose(g_fu.firmware_file);
        g_fu.firmware_file = NULL;
    }
}

static anj_dm_fw_update_result_t fu_write_start(void *user_ptr)
{
    firmware_update_t *fu = (firmware_update_t *) user_ptr;

    close_image();
    (void) sAPI_remove(FW_IMAGE_PATH);
    if (switch_image_dir(FW_IMAGE_PATH) != 0) {
        LOG_ERROR("firmware path switch failed");
        return ANJ_DM_FW_UPDATE_RESULT_FAILED;
    }
    fu->firmware_file = sAPI_fopen(FW_IMAGE_PATH, "wb");
    if (fu->firmware_file == NULL) {
        LOG_ERROR("cannot open %s for writing", FW_IMAGE_PATH);
        return ANJ_DM_FW_UPDATE_RESULT_NOT_ENOUGH_SPACE;
    }
    fu->offset = 0;
    LOG_INFO("firmware download started");
    return ANJ_DM_FW_UPDATE_RESULT_SUCCESS;
}

static anj_dm_fw_update_result_t
fu_write(void *user_ptr, const void *data, size_t data_size)
{
    firmware_update_t *fu = (firmware_update_t *) user_ptr;
    int written;

    if (fu->firmware_file == NULL) {
        return ANJ_DM_FW_UPDATE_RESULT_FAILED;
    }
    if (data_size == 0) {
        return ANJ_DM_FW_UPDATE_RESULT_SUCCESS;
    }
    written = sAPI_fwrite(data, 1, data_size, fu->firmware_file);
    if (written != (int) data_size) {
        LOG_ERROR("firmware write failed at offset %u",
                  (unsigned) fu->offset);
        return ANJ_DM_FW_UPDATE_RESULT_FAILED;
    }
    fu->offset += data_size;
    return ANJ_DM_FW_UPDATE_RESULT_SUCCESS;
}

static anj_dm_fw_update_result_t fu_write_finish(void *user_ptr)
{
    firmware_update_t *fu = (firmware_update_t *) user_ptr;

    if (fu->firmware_file == NULL) {
        return ANJ_DM_FW_UPDATE_RESULT_FAILED;
    }
    if (sAPI_fclose(fu->firmware_file) != 0) {
        fu->firmware_file = NULL;
        LOG_ERROR("cannot close firmware image");
        return ANJ_DM_FW_UPDATE_RESULT_FAILED;
    }
    fu->firmware_file = NULL;
    LOG_INFO("firmware download finished, %u bytes", (unsigned) fu->offset);
    fu->offset = 0;
    return ANJ_DM_FW_UPDATE_RESULT_SUCCESS;
}

static int fu_update_start(void *user_ptr)
{
    firmware_update_t *fu = (firmware_update_t *) user_ptr;

    LOG_INFO("firmware update scheduled");
    fu->waiting_for_reboot = 1;
    return 0;
}

static void fu_reset(void *user_ptr)
{
    firmware_update_t *fu = (firmware_update_t *) user_ptr;

    fu->waiting_for_reboot = 0;
    fu->offset = 0;
    close_image();
    (void) sAPI_remove(FW_IMAGE_PATH);
}

static const char *fu_get_version(void *user_ptr)
{
    firmware_update_t *fu = (firmware_update_t *) user_ptr;
    return fu->firmware_version;
}

static anj_dm_fw_update_handlers_t g_fu_handlers = {
    .package_write_start_handler = fu_write_start,
    .package_write_handler = fu_write,
    .package_write_finish_handler = fu_write_finish,
    .update_start_handler = fu_update_start,
    .reset_handler = fu_reset,
    .get_version = fu_get_version
};

static int cmp_app_package_file_with_fs_file(void)
{
    SCFILE *fp;
    char mode[] = "r";
    int read_len;
    int read_total;

    LOG_INFO("comparing app_pkg file with fs file");

    (void)sAPI_AppPackageClose();

    if (switch_image_dir(FW_IMAGE_PATH) != 0) {
        LOG_ERROR("firmware path switch failed");
        return -1;
    }
    fp = sAPI_fopen(FW_IMAGE_PATH, "rb");
    if (fp == NULL) {
        LOG_ERROR("cannot open %s for reading", FW_IMAGE_PATH);
        return -2;
    }
    LOG_INFO("FS file (%s) opened OK", FW_IMAGE_PATH);

    if (sAPI_AppPackageOpen(mode) != 0) {
        LOG_ERROR("cannot open app package");
        sAPI_fclose(fp);
        return -3;
    }
    LOG_INFO("APP PKG file opened OK");

    read_total = 0;
    for (;;) {
        read_len = sAPI_fread(g_copy_buf, 1, sizeof(g_copy_buf), fp);
        if (read_len <= 0) {
            break;
        }

        if (sAPI_AppPackageRead((char *) g_apppkg_buf,
                                 (unsigned int) read_len) != 0) {
            LOG_ERROR("app package read failed");
            sAPI_fclose(fp);
            (void) sAPI_AppPackageClose();
            return -4;
        }

        if(memcmp(g_copy_buf, g_apppkg_buf, read_len) != 0) {
            LOG_INFO("memcmp[%d]: failed!", read_total);
            sAPI_fclose(fp);
            (void) sAPI_AppPackageClose();
            return -5;
        }

        read_total += read_len;
    }
    LOG_INFO("FS and APP PKG files are the same");

    sAPI_fclose(fp);

    if (sAPI_AppPackageClose() != 0) {
        LOG_ERROR("cannot close app package");
        return -6;
    }

    return 0;
}

static int copy_image_to_package(void)
{
    SCFILE *fp;
    char mode[] = "w";
    int read_len;
    int fsize;
    SCAppPackageInfo info;

    if (switch_image_dir(FW_IMAGE_PATH) != 0) {
        LOG_ERROR("firmware path switch failed");
        return -1;
    }
    fp = sAPI_fopen(FW_IMAGE_PATH, "rb");
    if (fp == NULL) {
        LOG_ERROR("cannot open %s for reading", FW_IMAGE_PATH);
        return -1;
    }

    fsize = sAPI_fsize(fp);
    LOG_ERROR("fsfile size: %d", fsize);

    (void) sAPI_AppPackageClose();
    if (sAPI_AppPackageOpen(mode) != 0) {
        LOG_ERROR("cannot open app package");
        sAPI_fclose(fp);
        return -1;
    }

    for (;;) {
        read_len = sAPI_fread(g_copy_buf, 1, sizeof(g_copy_buf), fp);
        if (read_len <= 0) {
            break;
        }
        LOG_INFO("fsfile read_len: %d", read_len);
        if (sAPI_AppPackageWrite((char *) g_copy_buf,
                                 (unsigned int) read_len) != 0) {
            LOG_ERROR("app package write failed");
            sAPI_fclose(fp);
            (void) sAPI_AppPackageClose();
            return -1;
        }
    }
    sAPI_fclose(fp);

    if (sAPI_AppPackageClose() != 0) {
        LOG_ERROR("cannot close app package");
        return -1;
    }

    memset(&info, 0, sizeof(info));
    if (sAPI_AppPackageCrc(&info) != 0) {
        LOG_ERROR("app package crc failed");
        (void)sAPI_AppPackageClose();
        return -2;
    }

    LOG_INFO("app package crc ok, size %u", info.binSize);
    return 0;
}

static void write_success_marker(void)
{
    SCFILE *fp;

    if (switch_image_dir(FW_MARKER_PATH) != 0) {
        return;
    }
    fp = sAPI_fopen(FW_MARKER_PATH, "wb");
    if (fp == NULL) {
        return;
    }
    (void) sAPI_fwrite("1", 1, 1, fp);
    sAPI_fclose(fp);
}

void fw_update_check(void)
{
    int copied;

    if (!g_fu.waiting_for_reboot) {
        return;
    }
    g_fu.waiting_for_reboot = 0;

    copied = copy_image_to_package();
    if (copied != 0) {
        anj_dm_fw_update_object_set_update_result(
                g_fu.anj,
                &g_fu_entity,
                copied == -2 ? ANJ_DM_FW_UPDATE_RESULT_INTEGRITY_FAILURE
                             : ANJ_DM_FW_UPDATE_RESULT_FAILED);

        if (cmp_app_package_file_with_fs_file() != 0) {
            LOG_ERROR("comparing fs file and app pkg file failed");
        }

        return;
    }

    write_success_marker();
    LOG_INFO("rebooting to apply firmware");
    sAPI_SysReset();
}

int fw_update_object_install(anj_t *anj,
                             const char *firmware_version,
                             const char *endpoint_name)
{
    SCFILE *marker;

    g_fu.anj = anj;
    g_fu.firmware_version = firmware_version;
    g_fu.endpoint_name = endpoint_name;
    g_fu.waiting_for_reboot = 0;
    g_fu.firmware_file = NULL;
    g_fu.offset = 0;

    if (anj_dm_fw_update_object_install(anj, &g_fu_entity, &g_fu_handlers,
                                        &g_fu) != 0) {
        return -1;
    }

    if (switch_image_dir(FW_MARKER_PATH) == 0) {
        marker = sAPI_fopen(FW_MARKER_PATH, "rb");
        if (marker != NULL) {
            sAPI_fclose(marker);
            (void) sAPI_remove(FW_MARKER_PATH);
            LOG_INFO("firmware update succeeded");
            anj_dm_fw_update_object_set_update_result(
                    anj, &g_fu_entity, ANJ_DM_FW_UPDATE_RESULT_SUCCESS);
        }
    }
    (void) g_fu.endpoint_name;
    return 0;
}
