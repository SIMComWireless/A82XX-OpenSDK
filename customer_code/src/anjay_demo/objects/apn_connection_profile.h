#ifndef APN_CONNECTION_PROFILE_H
#define APN_CONNECTION_PROFILE_H

#include <anj/dm/defs.h>

/*
 * LwM2M APN connection profile (object 11, version 1.1), one instance.
 * Every resource from the 1.1 definition is present. Username, secret and
 * authentication type come from the modem CGAUTH record, and the APN is read
 * from PDP context 1. The other values are placeholders.
 */
const anj_dm_obj_t *apn_connection_profile_object_get(void);

#endif /* APN_CONNECTION_PROFILE_H */
