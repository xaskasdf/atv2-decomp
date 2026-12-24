/* ParticleEmitterTempData.cpp — curated reconstruction
 * Addresses: ctor 0x00240dd0, load 0x00240eb0, tmp-ctor 0x00241000,
 *            tmp-dtor 0x00241020, emitter-create 0x002410b0
 * Semantics verified against byte-exact wrappers (oracle).
 *
 * Per-instance data for a particle emitter, deserialized from the event
 * script. Real script keys (recovered from the binary):
 *   TypeID, AttachToSoultree (vs ChildObject/OffsetFromSoultree),
 *   Position, NumberOfInstances, EmitterFilename, StartOn.
 * "Soultree" is the scene graph root.
 */
#include "types.h"
#include "ParticleEmitterTempData.h"

extern void  Fun_setVtable0x458fe8(void *this);                 /* ctor vtable */
extern long  Str_len(const char *s);                            /* FUN_0036fb98 */
extern void  Str_copy(char *dst, const char *src, long n);      /* FUN_00370160 */
extern void  Script_readString(void *s, const char *key, u32 opt, void *dst);   /* FUN_001421b0 */
extern void  Script_readString2(void *s, const char *key, const char *alt, void *dst, u64 opt); /* FUN_00142150 */
extern void  Script_readQuad(void *s, const char *key, const void *def, void *dst);  /* FUN_00142250 */
extern long  Str_equals(void *a, const char *b);                /* FUN_0036f8b8 */
extern const char K_none[];        /* "none"              0x42eb38 */
extern const char K_StartZone[];   /* "StartingZone"       0x42eb60 */
extern const char K_TypeID[];      /* "TypeID"             0x42f218 */
extern const char K_Attach[];      /* "AttachToSoultree"   0x42f220 */
extern const char K_NONE[];        /* "NONE"               0x42f238 */
extern const char K_Position[];    /* "Position"           0x42f060 */
extern const char K_ChildObject[]; /* "ChildObject"        0x42f240 */
extern const char K_Offset[];      /* "OffsetFromSoultree" 0x42f250 */
extern const char K_NumInst[];     /* "NumberOfInstances"  0x42f270 */
extern const char K_EmitterFile[]; /* "EmitterFilename"    0x42f290 */
extern const char K_StartOn[];     /* "StartOn"            0x42f2a0 */
extern u32 g_defaultQuad[4];       /* 0x004a7b10 */

/* ctor: default name "none", default quad from globals */
ParticleEmitterTempData *ParticleEmitterTempData_ctor(ParticleEmitterTempData *this)
{
    this->vtable = (void *)0x00458fe8;   /* +0x338 */
    Mem_zero(&this->quad320, 16);        /* +0x320 */
    long n = Str_len(K_none);
    if (n > 0x103) n = 0x103;
    Str_copy(this->name8, K_none, n);          /* +0x08 */
    this->name8[n] = 0;
    n = Str_len(K_none);
    if (n > 0x103) n = 0x103;
    Str_copy(this->name210, K_none, n);        /* +0x210 */
    this->name210[n] = 0;
    this->field_0 = 0;
    this->field_4 = 0;
    this->quad320[0] = g_defaultQuad[0];
    this->quad320[1] = g_defaultQuad[1];
    this->quad320[2] = g_defaultQuad[2];
    this->quad320[3] = g_defaultQuad[3];
    return this;
}

/* load: parse the emitter script section */
u32 ParticleEmitterTempData_load(ParticleEmitterTempData *this, void *script)
{
    Script_readString(script, K_StartZone, 0, this);          /* (overload target) */
    Script_readString(script, K_TypeID, 0, &this->field_4);
    Script_readString2(script, K_Attach, K_NONE, &this->field_8, (u64)-1);
    if (Str_equals(&this->field_8, K_NONE) == 0) {
        /* attached to soultree: absolute position */
        Script_readQuad(script, K_Position, g_defaultQuad, &this->quad320);
        this->field_330 = 1;
    } else {
        /* child object: named child + offset from soultree */
        Script_readString2(script, K_ChildObject, K_NONE, &this->field_10c, (u64)-1);
        Script_readQuad(script, K_Offset, g_defaultQuad, &this->quad320);
        Script_readString(script, K_NumInst, 1, &this->field_330);
    }
    Script_readString2(script, K_EmitterFile, K_NONE, &this->name210, (u64)-1);
    Script_readString(script, K_StartOn, 1, &this->field_334);
    return 1;
}

/* ---- temp-holder ---- */
TempHolder *TempHolder_ctor(TempHolder *this)
{
    this->vtable = (void *)0x00458fd0;   /* +0x14 */
    this->field_0 = 0;
    this->field_4 = 0;
    return this;
}

TempHolder *TempHolder_dtor(TempHolder *this, short flag)
{
    if (this != NULL) {
        this->vtable = (void *)0x00458fd0;
        if (this->field_4 != 0) {
            Fun_delete((void *)this->field_4);
            this->field_4 = 0;
        }
        if (this->field_0 != 0) {
            Fun_free_hdr((void *)this->field_0);
            this->field_0 = 0;
        }
        if (0 < flag)
            Fun_delete(this);
    }
    return this;
}

/* emitter factory: create the 0x340 temp-data and init from script */
void ParticleEmitter_create(ParticleEmitter *this, u64 script)
{
    void *mem = Fun_alloc(0x340, "ParticleEmitterTempData.cpp", 0x829);
    u32 td = 0;
    if (mem != 0)
        td = (u32)ParticleEmitterTempData_ctor(mem);
    this->tempData = td;   /* +0x04 */
    ((void (**)(u32, u64))(*(u32 *)(*(u32 *)(td + 0x338) + 8)))(td, script);
}
