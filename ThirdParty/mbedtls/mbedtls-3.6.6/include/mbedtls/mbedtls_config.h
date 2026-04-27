/* CH584 project-local mbedTLS configuration.
 *
 * This repository only uses a small subset of mbedTLS for the BLE security
 * handshake (ECDH/ECDSA/HKDF/SHA256 + DRBG + entropy poll).
 *
 * Keep the actual option list in:
 *   ThirdParty/mbedtls/port/mbedtls_config_ch584.h
 */
#ifndef MBEDTLS_CONFIG_H
#define MBEDTLS_CONFIG_H

#include "mbedtls_config_ch584.h"

#endif /* MBEDTLS_CONFIG_H */

