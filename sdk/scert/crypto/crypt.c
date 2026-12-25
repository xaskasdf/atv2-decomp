// cc: 2.96 -O1 -G0
/* Keys of the connections and what is done with them ("rt_crypt version: 1.01.0"): RSA to exchange keys, a stream cipher for the data */
#include "lint.h"
#include "../inc/crypt.h"
#include "../inc/libc.h"

#define ANY_PEER 0xffff
#define HASH_MASK 0x1fffffff           /* a tag: the kind of cipher in 3 bits, 29 bits of the text's hash */
#define KIND_MASK 0xe0000000
#define KIND_SESSION 0x20000000
#define KIND_PEER 0x60000000
#define KIND_RSA 0xe0000000

extern int memAlloc(void **out, unsigned long size); /* 0x0037ccb0 */
extern int memFree(void *p); /* 0x0037cd98 */
extern void lintAddTo(LargeInt *a, const LargeInt *b); /* 0x0038201c */
extern void cipherSetKey(Cipher *c, const u8 *key); /* 0x00382bf0 */
extern void cipherSetKeyAndSeed(Cipher *c, const u8 *key, u32 seed); /* 0x00382c80 */
extern void cipherEncrypt(Cipher *c, u8 *data, u32 size); /* 0x00382d68 */
extern void cipherDecrypt(Cipher *c, u8 *data, u32 size); /* 0x00382e10 */
extern void rsaMakeKeys(u8 *modulus, u8 *privateExponent); /* 0x00382eb8 */
extern void rsaMakeKeysFromTable(u8 *modulus, u8 *privateExponent); /* 0x00383304 */
extern int rsaEncryptBlocks(const u8 *modulus, const u8 *in, u8 *out, u32 size); /* 0x00383a08 */
extern int rsaApplyBlocks(const u8 *modulus, const u8 *exponent, const u8 *in, u8 *out, u32 size); /* 0x00383a3c */
extern void RandomStart(u32 seed); /* 0x0038d318 */
extern u32 RandomNext(void); /* 0x0038d1f8 */
extern void ShaInit(void *h); /* 0x00392110 */
extern void ShaUpdate(void *h, const void *data, u32 size); /* 0x00392164 */
extern void ShaFinal(void *h, void *out, u32 size); /* 0x00392368 */
extern const char *g_crypt_version; /* 0x0041c858 */
extern CryptConnection *g_crypt_connections; /* 0x0041c85c */
extern u8 g_crypt_seeded; /* 0x0041c860 */
KeyPair g_crypt_server_keys; /* 0x00509688 */
KeyPair g_crypt_client_keys; /* 0x00509708 */

int cryptSetPeerKey(int id, u32 peer, const u8 *key);
int cryptSetKeys(int id, const u8 *keys);

/* 0x00384270 (64 B) a key of 512 bits is 0, or there is none */
int keyIsZero(const u8 *key)
{
    const Key512Words *k = (const Key512Words *)key;
    u32 i;

    if (k != 0) {
        for (i = 0; i < 16; i++)
            if (k->w[i] != 0) return 0;
    }
    return 1;
}

/* 0x003842b0 (64 B) a session key is 0, or there is none */
int sessionKeyIsZero(const u8 *key)
{
    u32 i;

    if (key != 0) {
        for (i = 0; i < 64; i++)
            if (key[i] != 0) return 0;
    }
    return 1;
}

/* 0x003842f0 (72 B) the connections are a ring */
CryptConnection *cryptFind(int id)
{
    CryptConnection *c = g_crypt_connections;

    while (c != 0 && c->id != id) {
        c = c->next;
        if (c == g_crypt_connections) c = 0;
    }
    return c;
}

/* 0x00384338 (100 B) a peer without keys */
CryptPeer *peerNew(void)
{
    CryptPeer *p = 0;

    memAlloc((void **)&p, sizeof(CryptPeer));
    if (p != 0) {
        p->prev = 0;
        p->next = 0;
        p->publicKey = 0;
        p->encrypt = 0;
        p->decrypt = 0;
        p->sessionKey = 0;
        p->id = 0;
    }
    return p;
}

/* 0x0038439c (128 B) frees a peer and its keys */
void peerFree(CryptPeer *p)
{
    if (p != 0) {
        if (p->publicKey != 0) memFree(&p->publicKey);
        if (p->sessionKey != 0) memFree(&p->sessionKey);
        if (p->encrypt != 0) memFree(&p->encrypt);
        if (p->decrypt != 0) memFree(&p->decrypt);
        memFree(&p);
    }
}

/* 0x0038441c (56 B) adds a peer at the end of the connection's list */
void peerAppend(CryptConnection *c, CryptPeer *p)
{
    if (c != 0) {
        p->next = 0;
        if (c->first != 0) {
            CryptPeer *last = c->last;

            p->prev = last;
            last->next = p;
        } else {
            c->first = p;
            p->prev = 0;
        }
        c->last = p;
    }
}

/* 0x00384454 (52 B) 0: there is none with this number */
CryptPeer *peerFind(CryptConnection *c, u32 id)
{
    CryptPeer *p = 0;

    id &= HASH_MASK;
    if (c != 0) p = c->first;
    while (p != 0 && p->id != id) p = p->next;
    return p;
}

/* 0x00384488 (72 B) takes a peer out of the connection's list; does not free it */
void peerUnlink(CryptConnection *c, CryptPeer *p)
{
    if (c != 0 && p != 0) {
        if (p->next != 0) p->next->prev = p->prev;
        else c->last = p->prev;
        if (p->prev != 0) p->prev->next = p->next;
        else c->first = p->next;
    }
}

/* 0x003844d0 (60 B) starts the random numbers, once and always with the same seed */
void cryptSeed(void)
{
    if (!g_crypt_seeded) {
        g_crypt_seeded = 1;
        RandomStart(0x35d2325);
    }
}

/* 0x0038450c (108 B) the first out_size bytes of the SHA hash */
void cryptHash(const void *data, u32 size, void *out, u32 out_size)
{
    u8 h[96];

    ShaInit(h);
    ShaUpdate(h, data, size);
    ShaFinal(h, out, out_size);
}

/* 0x00384578 (12 B) */
const char *cryptGetVersion(void)
{
    return g_crypt_version;
}

/* 0x00384584 (444 B) the keys which new connections get: which 0x80000000: to servers, else to clients; keys 0: none */
void cryptSetDefaultKeys(int which, const KeyPair *keys)
{
    if (which == 0x80000000) {
        if (keys != 0) g_crypt_server_keys = *keys;
        else memset(&g_crypt_server_keys, 0, sizeof(KeyPair));
    } else {
        if (keys != 0) g_crypt_client_keys = *keys;
        else memset(&g_crypt_client_keys, 0, sizeof(KeyPair));
    }
}

/* 0x00384740 (312 B) a new connection with the default keys; key: of the other side. Nothing is done when id exists */
int cryptAdd(int id, int self, const u8 *key)
{
    CryptConnection *c;

    c = cryptFind(id);
    if (c != 0) return 0;
    memAlloc((void **)&c, sizeof(CryptConnection));
    memset(c, 0, sizeof(CryptConnection));
    if (c == 0) return -1;
    c->id = id;
    c->self = self;
    c->session = 0;
    if (g_crypt_connections != 0) {
        c->prev = g_crypt_connections->prev;
        c->prev->next = c;
    } else {
        g_crypt_connections = c;
    }
    g_crypt_connections->prev = c;
    c->next = g_crypt_connections;
    if ((id & 0x80000000) && id != -1) cryptSetKeys(id, (u8 *)&g_crypt_server_keys);
    else cryptSetKeys(id, (u8 *)&g_crypt_client_keys);
    if (self != ANY_PEER && id != -1) cryptSetPeerKey(id, ANY_PEER, key);
    return 0;
}

/* 0x00384878 (44 B) the number of this machine in the connection */
void cryptSetSelf(int id, int self)
{
    CryptConnection *c = cryptFind(id);

    if (c != 0) c->self = self;
}

/* 0x003848a4 (340 B) the public key of a peer, which is added when it is new; a key of 0 takes it away */
int cryptSetPeerKey(int id, u32 peer, const u8 *key)
{
    CryptConnection *c;
    CryptPeer *p;

    c = cryptFind(id);
    if (c == 0) return -1;
    p = peerFind(c, peer);
    if (keyIsZero(key)) {
        if (p != 0 && p->publicKey != 0) memset(p->publicKey, 0, 64);
    } else {
        if (p == 0) {
            p = peerNew();
            p->id = peer;
            peerAppend(c, p);
        }
        if (p->publicKey == 0) memAlloc((void **)&p->publicKey, 64);
        memcpy(p->publicKey, key, 64);
    }
    return 0;
}

/* 0x003849f8 (252 B) 0, or -1 and a key of 0 */
int cryptGetPeerKey(int id, u32 peer, u8 *key)
{
    CryptConnection *c;
    CryptPeer *p;

    c = cryptFind(id);
    if (c != 0) {
        p = peerFind(c, peer);
        if (p != 0 && !keyIsZero(p->publicKey)) {
            memcpy(key, p->publicKey, 64);
            return 0;
        }
    }
    if (key != 0) memset(key, 0, 64);
    return -1;
}

/* 0x00384af4 (448 B) the connection's own keys: modulus and private exponent */
int cryptSetKeys(int id, const u8 *keys)
{
    CryptConnection *c;

    c = cryptFind(id);
    if (c == 0) return -1;
    if (keyIsZero(keys) || keyIsZero(keys + 64)) {
        if (c->publicKey != 0) memset(c->publicKey, 0, 64);
        if (c->privateKey != 0) memset(c->privateKey, 0, 64);
    } else {
        if (c->publicKey == 0) memAlloc((void **)&c->publicKey, 64);
        if (c->privateKey == 0) memAlloc((void **)&c->privateKey, 64);
        memcpy(c->publicKey, keys, 64);
        memcpy(c->privateKey, keys + 64, 64);
    }
    return 0;
}

/* 0x00384cb4 (408 B) 0, or -3 when there is no default key */
int cryptGetDefaultKey(int which, Key512 *key)
{
    int r = 0;

    if (which == 0x80000000) {
        if (keyIsZero((u8 *)&g_crypt_server_keys)) r = -3;
        if (key != 0) *key = g_crypt_server_keys.modulus;
    } else {
        if (keyIsZero((u8 *)&g_crypt_client_keys)) r = -3;
        if (key != 0) *key = g_crypt_client_keys.modulus;
    }
    if (key != 0 && r != 0) memset(key, 0, 64);
    return r;
}

/* 0x00384e4c (356 B) the key of the session, also for connection -1 */
int cryptSetSessionKey(int id, int session, const u8 *key)
{
    CryptConnection *c;

    c = cryptFind(id);
    if (c == 0) return -1;
    if (sessionKeyIsZero(key)) return -1;
    if (c->sessionKey == 0) memAlloc((void **)&c->sessionKey, 64);
    if (c->encrypt == 0) memAlloc((void **)&c->encrypt, sizeof(Cipher));
    if (c->decrypt == 0) memAlloc((void **)&c->decrypt, sizeof(Cipher));
    c->session = session;
    memcpy(c->sessionKey, key, 64);
    cipherSetKey(c->encrypt, key);
    cipherSetKey(c->decrypt, key);
    if (id != -1) cryptSetSessionKey(-1, session, key);
    return 0;
}

/* 0x00384fb0 (228 B) 0, or -1 and a key of 0 */
int cryptGetSessionKey(int id, int session, u8 *key)
{
    CryptConnection *c;

    c = cryptFind(id);
    if (key != 0) {
        if (c != 0 && !sessionKeyIsZero(c->sessionKey)) {
            memcpy(key, c->sessionKey, 64);
            return 0;
        }
        memset(key, 0, 64);
    }
    return -1;
}

/* 0x00385094 (376 B) the session key of one peer, which is added when it is new */
int cryptSetPeerSessionKey(int id, u32 peer, const u8 *key)
{
    CryptConnection *c;
    CryptPeer *p;

    c = cryptFind(id);
    if (c == 0) return -1;
    if (sessionKeyIsZero(key)) return -1;
    p = peerFind(c, peer);
    if (p == 0) {
        p = peerNew();
        p->id = peer;
        peerAppend(c, p);
    }
    if (p->sessionKey == 0) memAlloc((void **)&p->sessionKey, 64);
    if (p->encrypt == 0) memAlloc((void **)&p->encrypt, sizeof(Cipher));
    if (p->decrypt == 0) memAlloc((void **)&p->decrypt, sizeof(Cipher));
    memcpy(p->sessionKey, key, 64);
    cipherSetKey(p->encrypt, key);
    cipherSetKey(p->decrypt, key);
    return 0;
}

/* 0x0038520c (632 B) copies the keys of a peer, and where its ciphers are, to a peer of another connection */
int cryptCopyPeer(int id, u32 peer, int to_id, u32 to_peer)
{
    CryptConnection *c;
    CryptPeer *p, *q;

    c = cryptFind(id);
    if (c == 0) return -1;
    p = peerFind(c, peer);
    if (p == 0) return -1;
    c = cryptFind(to_id);
    if (c == 0) return -1;
    q = peerFind(c, to_peer);
    if (q == 0) {
        q = peerNew();
        q->id = to_peer;
        peerAppend(c, q);
    }
    if (!keyIsZero(p->publicKey)) cryptSetPeerKey(to_id, to_peer, p->publicKey);
    if (!sessionKeyIsZero(p->sessionKey)) {
        cryptSetPeerSessionKey(to_id, to_peer, p->sessionKey);
        *q->encrypt = *p->encrypt;
        *q->decrypt = *p->decrypt;
    }
    return 0;
}

/* 0x00385484 (224 B) the signature of a peer's session key: its hash, encrypted with the private key */
int cryptSignSession(int id, u32 peer, const u8 *modulus, const u8 *exponent, u8 *out)
{
    CryptConnection *c;
    CryptPeer *p;

    if (out == 0) goto bad;           /* the first and the last test share their exit, as in the original */
    if (keyIsZero(modulus)) return -1;
    if (keyIsZero(exponent)) return -1;
    c = cryptFind(id);
    if (c == 0) return -1;
    p = peerFind(c, peer);
    if (p == 0) return -1;
    if (sessionKeyIsZero(p->sessionKey)) {
bad:
        return -1;
    }
    cryptHash(p->sessionKey, 4, out, 64);
    rsaApplyBlocks(modulus, exponent, out, out, 64);
    return 0;
}

/* 0x00385564 (244 B) 0: the signature is right */
int cryptVerifySession(int id, u32 peer, const u8 *modulus, const u8 *signature)
{
    CryptConnection *c;
    CryptPeer *p;
    u32 hash[16];
    u32 text[16];
    u32 i;

    if (signature == 0) goto bad;           /* the first and the last test share their exit, as in the original */
    if (keyIsZero(modulus)) return -1;
    c = cryptFind(id);
    if (c == 0) return -1;
    p = peerFind(c, peer);
    if (p == 0) return -1;
    if (sessionKeyIsZero(p->sessionKey)) {
bad:
        return -1;
    }
    cryptHash(p->sessionKey, 4, hash, 64);
    rsaEncryptBlocks(modulus, signature, (u8 *)text, 64);
    for (i = 0; i < 16; i++)
        if (hash[i] != text[i]) return -1;
    return 0;
}

/* 0x00385658 (92 B) takes a peer out of a connection */
void cryptRemovePeer(int id, u32 peer)
{
    CryptConnection *c;
    CryptPeer *p;

    c = cryptFind(id);
    p = peerFind(c, peer);
    if (p != 0) {
        peerUnlink(c, p);
        peerFree(p);
    }
}

/* 0x003856b4 (304 B) closes a connection: its peers and its keys */
void cryptRemove(int id)
{
    CryptConnection *c;
    CryptPeer *p;

    c = cryptFind(id);
    if (c != 0) {
        while ((p = c->last) != 0) {
            peerUnlink(c, p);
            peerFree(p);
        }
        if (c->privateKey != 0) memFree(&c->privateKey);
        if (c->publicKey != 0) memFree(&c->publicKey);
        if (c->sessionKey != 0) memFree(&c->sessionKey);
        if (c->encrypt != 0) memFree(&c->encrypt);
        if (c->decrypt != 0) memFree(&c->decrypt);
        if (g_crypt_connections == c) g_crypt_connections = c->next;
        c->next->prev = c->prev;
        c->prev->next = c->next;
        if (g_crypt_connections == c) g_crypt_connections = 0;
        memFree(&c);
    }
}

/* 0x003857e4 (188 B) -1: that one; 0x80000000: every server's; 0: every client's */
void cryptRemoveAll(int which)
{
    CryptConnection *c = g_crypt_connections;

    while (c != 0) {
        int cid = c->id;

        if ((which == -1 && cid == which) || (which == 0x80000000 && cid == (cid & 0x7fffffff) + which) ||
            (which == 0 && cid == (cid & 0x7fffffff))) {
            cryptRemove(cid);
            c = g_crypt_connections;
        } else {
            c = c->next;
            if (c == g_crypt_connections) c = 0;
        }
    }
}

/* 0x003858a0 (60 B) new RSA keys, from random primes */
void cryptMakeKeys(u8 *modulus, u8 *privateExponent)
{
    cryptSeed();
    rsaMakeKeys(modulus, privateExponent);
}

/* 0x003858dc (60 B) new RSA keys, from the table of primes (faster) */
void cryptMakeKeysFromTable(u8 *modulus, u8 *privateExponent)
{
    cryptSeed();
    rsaMakeKeysFromTable(modulus, privateExponent);
}

/* 0x00385918 (84 B) 64 random bytes */
void cryptMakeSessionKey(u32 *key)
{
    u8 i = 0;
    u32 *k = key;

    cryptSeed();
    for (; i < 16; i++) k[i] = RandomNext();
}

/* 0x0038596c (516 B) encrypts in place; the tag which the other side needs, 0: not encrypted */
u32 cryptEncrypt(int id, u32 peer, u8 *data, u32 size)
{
    CryptConnection *c;
    CryptPeer *p;
    u32 hash;
    u32 tag;

    c = cryptFind(id);
    tag = 0;
    hash = 0;
    p = 0;
    if (size != 0 && data != 0) {
        cryptHash(data, size, &hash, 4);
        hash &= HASH_MASK;
    } else {
        size = 0;
        hash = 0;
    }
    if (c == 0) return 0;
    if (peer == 0xfffe) peer = ANY_PEER;
    if (peer != ANY_PEER || c->self != peer) p = peerFind(c, peer);
    if (p == 0) {
        if (peer == ANY_PEER) goto session;      /* nobody in particular: the key of the session, tested below */
        goto done;                               /* no such peer: not encrypted */
    }
    if (p->encrypt != 0) {
        tag = (hash & HASH_MASK) | KIND_PEER;
        if (size != 0) {
            cipherSetKeyAndSeed(p->encrypt, p->sessionKey, tag);
            cipherEncrypt(p->encrypt, data, size);
        }
    } else session: if (c->encrypt != 0 && (peer == ANY_PEER || c->self != ANY_PEER || p == 0 || keyIsZero(p->publicKey))) {
        tag = (hash & HASH_MASK) | KIND_SESSION;
        if (size != 0) {
            cipherSetKeyAndSeed(c->encrypt, c->sessionKey, tag);
            cipherEncrypt(c->encrypt, data, size);
        }
    } else if (p != 0 && !keyIsZero(p->publicKey) && (c->self == ANY_PEER || p->encrypt == 0)) {
        tag = (hash & HASH_MASK) | KIND_RSA;
        if (size != 0) rsaEncryptBlocks(p->publicKey, data, data, size);
    }
done:
    return tag;
}

/* 0x00385b70 (432 B) cryptEncrypt for a connection and a peer which are known already */
u32 cryptEncryptFor(CryptConnection *c, CryptPeer *p, u8 *data, u32 size)
{
    u32 hash;
    u32 tag;

    tag = 0;
    hash = 0;
    if (size != 0 && data != 0) {
        cryptHash(data, size, &hash, 4);
        hash &= HASH_MASK;
    } else {
        size = 0;
        hash = 0;
    }
    if (c == 0) return 0;
    if (p != 0 && p->encrypt != 0) {
        tag = (hash & HASH_MASK) | KIND_PEER;
        if (size != 0) {
            cipherSetKeyAndSeed(p->encrypt, p->sessionKey, tag);
            cipherEncrypt(p->encrypt, data, size);
        }
    } else if (c->encrypt != 0 && (c->self != ANY_PEER || p == 0 || keyIsZero(p->publicKey))) {
        tag = (hash & HASH_MASK) | KIND_SESSION;
        if (size != 0) {
            cipherSetKeyAndSeed(c->encrypt, c->sessionKey, tag);
            cipherEncrypt(c->encrypt, data, size);
        }
    } else if (p != 0 && !keyIsZero(p->publicKey) && (c->self == ANY_PEER || p->encrypt == 0)) {
        tag = (hash & HASH_MASK) | KIND_RSA;
        if (size != 0) rsaEncryptBlocks(p->publicKey, data, data, size);
    }
    return tag;
}

/* 0x00385d20 (576 B) decrypts in place; 0, -1: no key, -2: the hash is another one */
int cryptDecrypt(int id, u32 peer, u32 tag, u8 *data, u32 size)
{
    CryptConnection *c;
    CryptPeer *p;
    LargeInt text;
    LargeInt modulus;
    u32 hash;
    int r;

    c = cryptFind(id);
    r = 0;
    hash = 0;
    if (c == 0) return -1;
    switch (tag & KIND_MASK) {
    case KIND_RSA:
        rsaApplyBlocks(c->publicKey, c->privateKey, data, data, size);
        break;
    case KIND_PEER:
        p = peerFind(c, peer);
        if (p != 0 && p->decrypt != 0) {
            cipherSetKeyAndSeed(p->decrypt, p->sessionKey, tag);
            cipherDecrypt(p->decrypt, data, size);
        } else {
            r = -1;
        }
        break;
    case KIND_SESSION:
        if (c->decrypt != 0) {
            cipherSetKeyAndSeed(c->decrypt, c->sessionKey, tag);
            cipherDecrypt(c->decrypt, data, size);
        } else {
            r = -1;
        }
        break;
    case 0x40000000:
        r = -1;
        break;
    case 0:
        break;
    default:
        r = -1;
        break;
    }
    if (size != 0 && r == 0) {
        cryptHash(data, size, &hash, 4);
        hash = (hash & HASH_MASK) | (tag & KIND_MASK);
        if (tag != hash && (tag & KIND_MASK) == KIND_RSA) {
            /* the text may have been a number above the modulus: try text + modulus */
            memset((u8 *)&text + size, 0, sizeof(text) - size);
            memcpy(&text, data, size);
            memset((u8 *)&modulus + size, 0, sizeof(modulus) - size);
            memcpy(&modulus, c->publicKey, size);
            lintAddTo(&text, &modulus);
            memcpy(data, &text, size);
            cryptHash(data, size, &hash, 4);
            hash = (hash & HASH_MASK) | (tag & KIND_MASK);
        }
        if (tag != hash) r = -2;
    }
    return r;
}

/* 0x00385f60 (560 B) cryptDecrypt for a connection and a peer which are known already */
int cryptDecryptFor(CryptConnection *c, CryptPeer *p, u32 tag, u8 *data, u32 size)
{
    LargeInt text;
    LargeInt modulus;
    u32 hash;
    int r;

    r = 0;
    hash = 0;
    if (c == 0) return -1;
    switch (tag & KIND_MASK) {
    case KIND_RSA:
        rsaApplyBlocks(c->publicKey, c->privateKey, data, data, size);
        break;
    case KIND_PEER:
        if (p != 0 && p->decrypt != 0) {
            cipherSetKeyAndSeed(p->decrypt, p->sessionKey, tag);
            cipherDecrypt(p->decrypt, data, size);
        } else {
            r = -1;
        }
        break;
    case KIND_SESSION:
        if (c->decrypt != 0) {
            cipherSetKeyAndSeed(c->decrypt, c->sessionKey, tag);
            cipherDecrypt(c->decrypt, data, size);
        } else {
            r = -1;
        }
        break;
    case 0x40000000:
        r = -1;
        break;
    case 0:
        break;
    default:
        r = -1;
        break;
    }
    if (size != 0 && r == 0) {
        cryptHash(data, size, &hash, 4);
        hash = (hash & HASH_MASK) | (tag & KIND_MASK);
        if (tag != hash && (tag & KIND_MASK) == KIND_RSA) {
            /* the text may have been a number above the modulus: try text + modulus */
            memset((u8 *)&text + size, 0, sizeof(text) - size);
            memcpy(&text, data, size);
            memset((u8 *)&modulus + size, 0, sizeof(modulus) - size);
            memcpy(&modulus, c->publicKey, size);
            lintAddTo(&text, &modulus);
            memcpy(data, &text, size);
            cryptHash(data, size, &hash, 4);
            hash = (hash & HASH_MASK) | (tag & KIND_MASK);
        }
        if (tag != hash) r = -2;
    }
    return r;
}
