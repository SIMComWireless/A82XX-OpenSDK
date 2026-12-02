#ifndef BEARER_SELECTION_H
#define BEARER_SELECTION_H

#include <anj/dm/defs.h>

/*
 * LwM2M Bearer selection (object 13, version 1.1), one instance.
 * Every resource from the 1.1 definition is present. Values are placeholders
 * until a later change fills them from the modem.
 */
const anj_dm_obj_t *bearer_selection_object_get(void);

#endif /* BEARER_SELECTION_H */
