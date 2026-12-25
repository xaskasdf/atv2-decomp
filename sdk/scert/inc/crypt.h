/* Types of the RT library's keys and ciphers. */
#ifndef CRYPT_H
#define CRYPT_H
#include "types.h"

typedef struct Key512 { u8 b[64]; } Key512;
typedef struct Key512Words { u32 w[16]; } Key512Words;
typedef struct KeyPair { Key512 modulus, exponent; } KeyPair;
typedef struct Cipher { u32 count; u32 i, j; u8 s[256]; } Cipher;      /* RC4 with a count of the bytes */

typedef struct CryptPeer {
    struct CryptPeer *prev, *next;
    u32 id;                                                 /* 0x08 */
    u8 *publicKey;                                          /* 0x0c */
    Cipher *encrypt;                                        /* 0x10 */
    Cipher *decrypt;                                        /* 0x14 */
    u8 *sessionKey;                                         /* 0x18 */
} CryptPeer;

typedef struct CryptConnection {                            /* a circular list */
    struct CryptConnection *prev, *next;
    CryptPeer *first, *last;                                /* 0x08 */
    int id;                                                 /* 0x10 */
    int self;                                               /* 0x14: the peer which this machine is, 0xffff: none */
    int session;                                            /* 0x18 */
    u8 *publicKey;                                          /* 0x1c */
    u8 *privateKey;                                         /* 0x20 */
    Cipher *encrypt;                                        /* 0x24 */
    Cipher *decrypt;                                        /* 0x28 */
    u8 *sessionKey;                                         /* 0x2c */
} CryptConnection;

/* functions */
extern int keysGetVersion(void); /* 0x0037cfa0 */
extern int keysGetDefault(Key512 *modulus, Key512 *exponent); /* 0x0037cfac */
extern int keyIsZero(const u8 *key); /* 0x00384270 */
extern int sessionKeyIsZero(const u8 *key); /* 0x003842b0 */
extern CryptConnection *cryptFind(int id); /* 0x003842f0 */
extern CryptPeer *peerNew(void); /* 0x00384338 */
extern void peerFree(CryptPeer *p); /* 0x0038439c */
extern void peerAppend(CryptConnection *c, CryptPeer *p); /* 0x0038441c */
extern CryptPeer *peerFind(CryptConnection *c, u32 id); /* 0x00384454 */
extern void peerUnlink(CryptConnection *c, CryptPeer *p); /* 0x00384488 */
extern void cryptSeed(void); /* 0x003844d0 */
extern void cryptHash(const void *data, u32 size, void *out, u32 out_size); /* 0x0038450c */
extern const char *cryptGetVersion(void); /* 0x00384578 */
extern void cryptSetDefaultKeys(int which, const KeyPair *keys); /* 0x00384584 */
extern int cryptAdd(int id, int self, const u8 *key); /* 0x00384740 */
extern void cryptSetSelf(int id, int self); /* 0x00384878 */
extern int cryptSetPeerKey(int id, u32 peer, const u8 *key); /* 0x003848a4 */
extern int cryptGetPeerKey(int id, u32 peer, u8 *key); /* 0x003849f8 */
extern int cryptSetKeys(int id, const u8 *keys); /* 0x00384af4 */
extern int cryptGetDefaultKey(int which, Key512 *key); /* 0x00384cb4 */
extern int cryptSetSessionKey(int id, int session, const u8 *key); /* 0x00384e4c */
extern int cryptGetSessionKey(int id, int session, u8 *key); /* 0x00384fb0 */
extern int cryptSetPeerSessionKey(int id, u32 peer, const u8 *key); /* 0x00385094 */
extern int cryptCopyPeer(int id, u32 peer, int to_id, u32 to_peer); /* 0x0038520c */
extern int cryptSignSession(int id, u32 peer, const u8 *modulus, const u8 *exponent, u8 *out); /* 0x00385484 */
extern int cryptVerifySession(int id, u32 peer, const u8 *modulus, const u8 *signature); /* 0x00385564 */
extern void cryptRemovePeer(int id, u32 peer); /* 0x00385658 */
extern void cryptRemove(int id); /* 0x003856b4 */
extern void cryptRemoveAll(int which); /* 0x003857e4 */
extern void cryptMakeKeys(u8 *modulus, u8 *privateExponent); /* 0x003858a0 */
extern void cryptMakeKeysFromTable(u8 *modulus, u8 *privateExponent); /* 0x003858dc */
extern void cryptMakeSessionKey(u32 *key); /* 0x00385918 */
extern u32 cryptEncrypt(int id, u32 peer, u8 *data, u32 size); /* 0x0038596c */
extern u32 cryptEncryptFor(CryptConnection *c, CryptPeer *p, u8 *data, u32 size); /* 0x00385b70 */
extern int cryptDecrypt(int id, u32 peer, u32 tag, u8 *data, u32 size); /* 0x00385d20 */
extern int cryptDecryptFor(CryptConnection *c, CryptPeer *p, u32 tag, u8 *data, u32 size); /* 0x00385f60 */
#endif
