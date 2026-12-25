// cc: 2.96 -O1 -G0
/* The keys built into the library, for connections to a server */
#include "../inc/crypt.h"

extern int g_keys_version; /* 0x00414428 */
extern Key512 g_key_modulus; /* 0x00414430 */
extern Key512 g_key_exponent; /* 0x00414470 */

/* 0x0037cfa0 (12 B) the version of the keys */
int keysGetVersion(void)
{
    return g_keys_version;
}

/* 0x0037cfac (284 B) copies both keys */
int keysGetDefault(Key512 *modulus, Key512 *exponent)
{
    *modulus = g_key_modulus;
    *exponent = g_key_exponent;
    return 0;
}
