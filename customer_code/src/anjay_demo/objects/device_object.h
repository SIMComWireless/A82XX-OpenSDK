#ifndef DEVICE_OBJECT_H
#define DEVICE_OBJECT_H

#include <anj/dm/defs.h>

#define DEVICE_OBJECT_DEFAULT_MANUFACTURER "SIMCom"
#define DEVICE_OBJECT_DEFAULT_MODEL_NUMBER "A8272E"
#define DEVICE_OBJECT_DEFAULT_SERIAL_NUMBER "1234567890"
#define DEVICE_OBJECT_DEFAULT_FIRMWARE_VERSION "2.0"
#define DEVICE_OBJECT_DEFAULT_TIMEZONE "Europe/Warsaw"

/*
 * LwM2M Device object (ID 3), one instance, version 1.0.
 * Resources: Manufacturer, Model Number, Serial Number, Firmware Version,
 * Reboot, Current Time, UTC Offset and Timezone.
 */
const anj_dm_obj_t *device_object_get(void);

#endif /* DEVICE_OBJECT_H */
