/*
 * Customer application main.
 *
 * Called from userspace_main() in main.c, after open_at_init() and the stock
 * demo menu have been started.
 */

#include <stddef.h>

#include "sal_os.h"
#include "sal_log.h"

#include "anjay_demo.h"
#include "app_config.h"


#define LOG_INFO(...)  sal_log_info(CUSTOMER_LOG_MODULE, ##__VA_ARGS__)


void customer_app_main(void)
{
    /* The UART demo menu starts the client. The task waits until then. */
    anjay_demo_start();
    LOG_INFO("customer application ready");
}
