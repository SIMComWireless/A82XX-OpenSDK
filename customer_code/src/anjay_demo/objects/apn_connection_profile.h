#ifndef APN_CONNECTION_PROFILE_H
#define APN_CONNECTION_PROFILE_H

#include <anj/dm/defs.h>

/*
 * LwM2M APN connection profile (object 11, version 1.1), one instance.
 * Every resource from the 1.1 definition is present. Values are placeholders
 * until a later change fills them from the modem.
 */
const anj_dm_obj_t *apn_connection_profile_object_get(void);

#endif /* APN_CONNECTION_PROFILE_H */
