/* Light.cpp — curated reconstruction
 * Addresses: type-parser 0x00203ac0, dtor 0x00203b80, related ctor 0x00203f00,
 *            related dtor 0x00203f50, light-factory 0x00203bf0,
 *            light-spawner 0x00203c70 (656B)
 * Semantics verified against byte-exact wrappers (oracle).
 *
 * Light system. Script type names map to light kinds:
 *   "Ambient" -> 4, "Directional" -> 2, "ObjectPoint" -> 1,
 *   "Spotlight" -> 3 (unmatched -> 0).
 * The spawner (0x00203c70) reads Object flags byte +0x28:
 *   bit1 (<<0x3d): emit light, bit2 (<<0x3b): flare, bit4 (<<0x3a): emitter.
 * Populates the 0xe0-byte light object (ctor 0x00137ca0), loads its data
 * (FUN_00138680, 9 args), creates a LightFlare with a packed color word
 * (RGB/B packing of floats at +0x90/0x94/0x98/0x9c) and wires emitters.
 */
#include "types.h"
#include "Light.h"

extern long  Str_equals(void *a, const char *b);                 /* FUN_0036f8b8 */
extern const char KN_Ambient[];    /* "Ambient"     0x429df0 */
extern const char KN_Directional[];/* "Directional" 0x429df8 */
extern const char KN_ObjectPoint[];/* "ObjectPoint" 0x429e08 */
extern const char KN_Spotlight[];  /* "Spotlight"   0x429e18 */
extern void  Fun_release_ref(void *obj, u32 flag);               /* FUN_00203270 */
extern void  Base_ctor(void *this);                              /* FUN_00105b30 */
extern void  Base_cleanup(void *this, u32 flag);                 /* FUN_00105c10 */
extern void  Fun_delete(void *ptr);                              /* FUN_00103e70 */
extern void  Fun_free_hdr(void *ptr);                            /* FUN_00103f20 */
extern void  Ref_release_0034cfc0(void *obj, u32 flag);
extern void *Fun_alloc(u32 size, const char *file, int line);    /* FUN_00103e30 */
extern Light *Light_ctor(Light *this);                           /* FUN_00203100 */
extern void  Light_setupFromScript(Light *this, u64 a, u64 b);   /* vt +0x8 of +0xf4 */
extern void *LightData_ctor(void *mem, u32 flag);                /* FUN_00137ca0 */
extern long  LightData_load(u32 a, Light *l, u32 c, u32 *d, u32 e, u32 auto, u32 dat, u32 bit, u32 f); /* FUN_00138680 */
extern void  LightData_type3Setup(u32 a, u32 b, Light *l);       /* FUN_00138650 */
extern void  LightData_destroy(Light *l);                        /* vt+8+0x10 */
extern void  LightEmitter_render(u32 g, Light *l, u32 d);        /* FUN_001399f0 */
extern void *LightFlare_ctor(void *mem, u32 flag);               /* FUN_001c65d0 */
extern void  LightFlare_setup(u32 flare, u32 n, u32 idx, u32 *color, u32 extent, u32 f); /* FUN_001c66f0 */
extern void  LightFlare_bind(u32 flare, u32 cam, u32 flag);      /* FUN_001c76d0 */
extern void  Light_bind(u32 l, u32 flare);                       /* FUN_00138050 */
extern void  LightEmitter_setup(u32 a, u32 b, u32 l, u32 c);     /* FUN_00138080 */
extern void  Fun_log_001fb930(void);
extern u32   g_lightCameras;                                     /* 0x0047d700 */

/* type parser: script light-kind string -> light kode */
u32 Light_parseType(const char *name)
{
    if (Str_equals((void *)name, KN_Ambient) == 0)      return 4;
    if (Str_equals((void *)name, KN_Directional) == 0)  return 2;
    if (Str_equals((void *)name, KN_ObjectPoint) == 0)  return 1;
    if (Str_equals((void *)name, KN_Spotlight) == 0)    return 3;
    return 0;
}

/* light container dtor */
void *LightRefHolder_dtor(void *this, short flag)
{
    if (this != NULL) {
        *(void **)((char *)this + 8) = (void *)0x00456d90;
        if (*(u32 *)((char *)this + 4) != 0) {
            Fun_release_ref(*(void **)((char *)this + 4), 1);
            *(u32 *)((char *)this + 4) = 0;
        }
        if (0 < flag)
            Fun_delete(this);
    }
    return this;
}

/* related class (vtable 0x456d10) ctor/dtor */
void *LightHolder2_ctor(void *this)
{
    Base_ctor(this);
    *(void **)((char *)this + 8) = (void *)0x00456d10;
    *(u32 *)((char *)this + 0x30) = 0;
    *(u32 *)((char *)this + 0x38) = 0;
    *(u32 *)((char *)this + 0x3c) = 0;
    *(u32 *)((char *)this + 0x40) = 0;
    return this;
}

void *LightHolder2_dtor(void *this, short flag)
{
    if (this != NULL) {
        *(void **)((char *)this + 8) = (void *)0x00456d10;
        if (*(u32 *)((char *)this + 0x38) != 0) {
            Ref_release_0034cfc0(*(void **)((char *)this + 0x38), (u32)0x203b80);
            *(u32 *)((char *)this + 0x38) = 0;
        }
        if (*(u32 *)((char *)this + 0x3c) != 0) { Fun_free_hdr(*(void **)((char *)this + 0x3c)); *(u32 *)((char *)this + 0x3c) = 0; }
        if (*(u32 *)((char *)this + 0x40) != 0) { Fun_free_hdr(*(void **)((char *)this + 0x40)); *(u32 *)((char *)this + 0x40) = 0; }
        ((void (**)(void *, u32))Base_cleanup)(this, 0);
        if (0 < flag)
            Fun_delete(this);
    }
    return this;
}

/* light factory: create + init from script */
void Scene_createLight(void *scene, u64 p2, u64 p3)
{
    void *mem = Fun_alloc(0xf8, "Scene.cpp", 0xc8d);
    Light *light = NULL;
    if (mem != 0)
        light = Light_ctor(mem);
    *(Light **)((char *)scene + 4) = light;
    ((void (**)(Light *, u64, u64))(*(u32 *)(*(u32 *)((char *)light + 0xf4) + 8)))(
        light, p2, p3);
}

/* light spawner: full object-light construction from Object flags */
u32 Scene_spawnLight(s32 *slot, u64 flag, s32 camIdx)
{
    /* emit-light bit (bit1) or flare bit (bit2) required */
    if (!((*(u8 *)((char *)slot[1] + 0x28) & 2) || ((*(u8 *)((char *)slot[1] + 0x28) & 4)))
        goto emitterPart;

    void *mem = Fun_alloc(0xe0, "Scene.cpp", 0xc9c);
    u32 data = 0;
    if (mem != 0)
        data = (u32)LightData_ctor(mem, 1);
    *slot = data;
    u32 *obj = (u32 *)slot[1];
    if (LightData_load(obj[9], data, *obj, obj + 1, obj[5], obj[6], obj[7],
                       ((*(u8 *)(obj + 10) & 0x7f) >> 6), 0) == 0) {
        Fun_log_001fb930();
        LightData_destroy((void *)*slot);
        *slot = 0;
        Fun_release_ref((void *)slot[1], 1);
        slot[1] = 0;
        return 0;
    }
    if (*obj == 3) {   /* spotlight needs two extra passes */
        LightData_type3Setup(obj[0xb], obj[0xc], (Light *)*slot);
    }

emitterPart:
    if ((*(u8 *)((char *)slot[1] + 0x28) & 2)) {
        LightEmitter_render(g_lightCameras, (Light *)*slot, *(u32 *)(slot[1] + 0x20));
    }
    if ((*(u8 *)((char *)slot[1] + 0x28) & 4)) {   /* flare */
        u32 color = ((u32)*(float *)((char *)slot[1] + 0x98) |
                     ((u32)*(float *)((char *)slot[1] + 0x94) << 8) |
                     ((u32)*(float *)((char *)slot[1] + 0x9c) << 0x18) |
                     ((u32)*(float *)((char *)slot[1] + 0x90) << 0x10));
        void *fmem = Fun_alloc(0xa0, "Scene.cpp", 0xcbd);
        u32 flare = 0;
        if (fmem != 0)
            flare = (u32)LightFlare_ctor(fmem, 1);
        u32 *obj = (u32 *)slot[1];
        LightFlare_setup(*(u32 *)(obj + 0xa0), flare, obj[0x14 / 4], &color,
                         (u32)obj + 0xa4, obj[0xe4 / 4]);
        LightFlare_bind(flare, *(u32 *)(*(u32 *)(camIdx + 0x4c8) + *(u32 *)(obj + 0x20) * 4), 1);
        Light_bind(*slot, flare);
    }
    if ((*(u8 *)((char *)slot[1] + 0x28) & 8)) {   /* emitter bit4 */
        LightEmitter_setup(((u32 *)slot[1])[0xec/4], ((u32 *)slot[1])[0xf0/4], *slot, ((u32 *)slot[1])[0xe8/4]);
    }
    Fun_release_ref((void *)slot[1], 1);
    slot[1] = 0;
    return 1;
}
