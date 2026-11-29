/*
 * Anjay log lines go to the same CATStudio log as the rest of the application.
 */

#include <stddef.h>

#include <anj/compat/log_impl_decls.h>

#include "app_config.h"
#include "sal_log.h"


void anj_log_handler_output(const char *output, size_t len)
{
    (void) len;
    sal_log_info(CUSTOMER_LOG_MODULE, "%s", output);
}
