/* Shared contract between the `gn.net` Blood layer and the OS HTTP shims.
 *
 * Both platforms export the same `blood_net_*` symbols. Every call returns a handle (> 0),
 * a byte count, or one of the negative error codes below. The shims never decompress, never
 * follow redirects, never store cookies, never relax certificate checks and never log.
 */
#ifndef BLOOD_NET_ERRORS_H
#define BLOOD_NET_ERRORS_H

#include <stddef.h>
#include <stdint.h>

#define BLOOD_NET_OK 0
#define BLOOD_NET_ERR_PROTOCOL (-1)
#define BLOOD_NET_ERR_TIMEOUT (-2)
#define BLOOD_NET_ERR_TLS (-3)
#define BLOOD_NET_ERR_DNS (-4)
#define BLOOD_NET_ERR_CONNECT (-5)
#define BLOOD_NET_ERR_CANCELLED (-6)
#define BLOOD_NET_ERR_TOO_LARGE (-7)
#define BLOOD_NET_ERR_DENIED (-8)
#define BLOOD_NET_ERR_BAD_URL (-9)
#define BLOOD_NET_ERR_IO (-10)
#define BLOOD_NET_ERR_UNSUPPORTED (-11)

#endif
