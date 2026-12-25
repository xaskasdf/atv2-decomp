// cc: 2.96 -O1 -G0
/* A stream cipher after RC4: the index moves by 5 and the state also depends on the text */
#include "../inc/crypt.h"

/* 0x00382bf0 (144 B) mixes the 64 bytes of the key into the state */
void cipherSetKey(Cipher *c, const u8 *key)
{
    u8 *s = c->s;
    u8 i, j, k, t;

    i = 0;
    do {
        s[i] = ~i;
        i++;
    } while (i != 0);
    j = 0;
    k = 0;
    i = 0;
    do {
        j = j + key[k] + s[i];
        t = s[i];
        s[i] = s[j];
        s[j] = t;
        k = (k + 1) & 63;
        i += 3;
    } while (i != 0);
    c->i = 0;
    c->j = 0;
    c->count = 0;
}

/* 0x00382c80 (232 B) the key and a number for each message */
void cipherSetKeyAndSeed(Cipher *c, const u8 *key, u32 seed)
{
    u8 *s = c->s;
    u8 i, j, k, t;

    i = 0;
    do {
        s[i] = ~i;
        i++;
    } while (i != 0);
    j = 0;
    k = 0;
    i = 0;
    do {
        j = j + ((u8 *)&seed)[k] + s[i];
        t = s[i];
        s[i] = s[j];
        s[j] = t;
        k = (k + 1) & 3;
        i += 5;
    } while (i != 0);
    j = 0;
    k = 0;
    i = 0;
    do {
        j = j + key[k] + s[i];
        t = s[i];
        s[i] = s[j];
        s[j] = t;
        k = (k + 1) & 63;
        i += 3;
    } while (i != 0);
    c->i = 0;
    c->j = 0;
    c->count = 0;
}

/* 0x00382d68 (168 B) encrypts in place */
void cipherEncrypt(Cipher *c, u8 *data, u32 size)
{
    u8 i = c->i;
    u8 j = c->j;
    u8 *s = c->s;
    u8 t, k;
    u32 n;

    for (n = 0; n < size; n++) {
        i += 5;
        j += s[i];
        t = s[i];
        s[i] = s[j];
        s[j] = t;
        k = s[i] + s[j];
        j += s[data[n]];
        data[n] ^= s[k];
    }
    c->i = i;
    c->j = j;
    c->count += size;
}

/* 0x00382e10 (168 B) decrypts in place */
void cipherDecrypt(Cipher *c, u8 *data, u32 size)
{
    u8 i = c->i;
    u8 j = c->j;
    u8 *s = c->s;
    u8 t, k;
    u32 n;

    for (n = 0; n < size; n++) {
        i += 5;
        j += s[i];
        t = s[i];
        s[i] = s[j];
        s[j] = t;
        k = s[i] + s[j];
        data[n] ^= s[k];
        j += s[data[n]];
    }
    c->i = i;
    c->j = j;
    c->count += size;
}
