#ifndef ANJAY_DEMO_H
#define ANJAY_DEMO_H

/*
 * LwM2M client driven from the UART demo menu (the same menu as the
 * HTTPS demo). Open "Anjay", then:
 *
 *   Start    connect, NoSec, UDP port ANJAY_SERVER_PORT
 *   Stop     disconnect
 *   Status   running flag, server IP, connection status
 *
 * Status notices are reported on the Start item. The cellular data
 * connection has to be up before Start.
 */

void anjay_demo_start(void);

#endif /* ANJAY_DEMO_H */
