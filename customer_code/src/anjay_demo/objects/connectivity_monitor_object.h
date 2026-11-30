#ifndef CONNECTIVITY_MONITOR_OBJECT_H
#define CONNECTIVITY_MONITOR_OBJECT_H

#include <anj/dm/defs.h>

/*
 * LwM2M Connectivity Monitoring object (ID 4), one instance.
 * Version 1.0 matches LwM2M 1.1. Resources 11 and 12 (SNR, LAC) are the
 * 1.2 additions from the object this file was copied from.
 */
const anj_dm_obj_t *connectivity_monitor_object_get(void);

#endif /* CONNECTIVITY_MONITOR_OBJECT_H */
