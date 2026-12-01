#ifndef FIRMWARE_UPDATE_H
#define FIRMWARE_UPDATE_H

#include <anj/core.h>

/*
 * LwM2M Firmware Update object (ID 5), push delivery on /5/0/0.
 *
 * A Write of the Package resource stores the image at c:/customer_app.bin.
 * Execute of Update copies that file into the app package partition, checks
 * its CRC, and resets the module so the bootloader applies it.
 */
void fw_update_check(void);

int fw_update_object_install(anj_t *anj,
                             const char *firmware_version,
                             const char *endpoint_name);

#endif /* FIRMWARE_UPDATE_H */
