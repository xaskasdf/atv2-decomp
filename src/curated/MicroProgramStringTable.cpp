/* MicroProgramStringTable.cpp - curated reconstruction of the TU at
 * 0x1ad460-0x1adfff (no asserts; named for its first class): the two
 * fixed StringTables (NamedTable in curated/psx_render.h) of the VU1
 * code. MicroProgramStringTable (vtable 0x454680) names each microprogram
 * (its address in the ELF); Vu1OffsetStringTable (vtable 0x454650) names
 * the VU1 data words the materials set. WaterObject.cpp ends before it;
 * StringTable.cpp follows at 0x1ae000.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"                 /* NamedTable, NT_SLOT_ADD, Mem_Delete */
#include "curated/vtables.h"
#include "curated/vcall.h"

/* the microprogram and VU1-offset tables: the original's classes (constructors and destructors compiled
   from *_ctor / *_dtor, config/symbol_aliases.csv); the static initializer 0x0044dff0 builds both and
   registers their destructors */
struct MicroProgramStringTable : NamedTable {
    MicroProgramStringTable();
    ~MicroProgramStringTable();
};
struct Vu1OffsetStringTable : NamedTable {
    Vu1OffsetStringTable();
    ~Vu1OffsetStringTable();
};
MicroProgramStringTable g_microProgramTableObject;     /* 0x004989f0 */
Vu1OffsetStringTable g_vuConstantTableObject;          /* 0x00498a30 */
NamedTable *g_microProgramTable = &g_microProgramTableObject; /* 0x00408338 */
NamedTable *g_vuConstantTable = &g_vuConstantTableObject;     /* 0x00408340 */

extern NamedTable *NamedTable_ctor(NamedTable *self);                           /* 0x001ae000 */
extern NamedTable *NamedTable_dtor(NamedTable *self, short flag);               /* 0x001ae050 */

/* each name added through the table's own Add (slot 7) */
#define NT_ADD(t, name, value) \
    (VIRTUAL_CALL((t), vtbl, NT_SLOT_ADD, s32 (*)(NamedTable *, const char *, void *))((t), (name), \
                                                                             (void *)(value)))

/* the VU1 microprograms, named as the table names them (their code is linked
   in from the microcode objects; the original takes their addresses) */
extern u32 KickGSCode[];                /* 0x003bf540 */
extern u32 EcoSystemCode2D[];           /* 0x003b5680 */
extern u32 TerrainRendererClipCode[];   /* 0x003b5d40 */
extern u32 ParticleCode[];              /* 0x003b9240 */
extern u32 StripPreambleCode[];         /* 0x003bf580 */
extern u32 ScissorCoreCode[];           /* 0x003c0600 */
extern u32 TerrainScisPreambleCode[];   /* 0x003bfea0 */
extern u32 TerrainScissorCode[];        /* 0x003bb250 */
extern u32 TerrainShadowScisCode[];     /* 0x003bbea0 */
extern u32 TerrainRendererHalfResCode[]; /* 0x003b7d70 */
extern u32 ScreenObjectRendererCode[];  /* 0x003bab60 */
extern u32 ParticlePhysics[];           /* 0x003b9740 */
extern u32 CubeSubdiv[];                /* 0x003bdcb0 */
extern u32 Water[];                     /* 0x003bcfc0 */
extern u32 ScreenObject[];              /* 0x003bab60 */
extern u32 ProjectedShadow[];           /* 0x003ba690 */
extern u32 ShadowReceiver[];            /* 0x003beaf0 */
extern u32 DiffuseCompressed[];         /* 0x003c54f0 */
extern u32 PrelitCompressed[];          /* 0x003cf950 */
extern u32 EnvironmentMapCompressed[];  /* 0x003c91d0 */
extern u32 PrelitReflXYEnvmapCompressed[]; /* 0x003cc5c0 */
extern u32 PrelitReflXZEnvmapCompressed[]; /* 0x003cd6f0 */
extern u32 PrelitReflYZEnvmapCompressed[]; /* 0x003ce7c0 */
extern u32 SpecularMapCompressed[];     /* 0x003c73f0 */
extern u32 SpecularMapDualCompressed[]; /* 0x003dc410 */
extern u32 DiffuseTexTransCompressed[]; /* 0x003d4670 */
extern u32 RefractionCompressed[];      /* 0x003cb260 */
extern u32 DiffuseScaledTexTransCompressed[]; /* 0x003d7630 */
extern u32 PrelitScaledTexTransCompressed[]; /* 0x00401bc0 */
extern u32 TexTransformPrelitCompressed[]; /* 0x003fff70 */
extern u32 SpecularCompressed[];        /* 0x003f5d30 */
extern u32 DiffuseScaledCompressed[];   /* 0x003d95e0 */
extern u32 PreLitScaledCompressed[];    /* 0x003db4a0 */
extern u32 TriStripSpecularCompressed[]; /* 0x003f5d30 */
extern u32 TriStripDiffuseScaledCompressed[]; /* 0x003d95e0 */
extern u32 TriStripPreLitScaledCompressed[]; /* 0x003db4a0 */
extern u32 DualDiffuseCompressed[];     /* 0x003dffe0 */
extern u32 DualDiffuseScaledCompressed[]; /* 0x003e16e0 */
extern u32 DualPrelitCompressed[];      /* 0x003e4430 */
extern u32 DualPrelitScaledCompressed[]; /* 0x003e5860 */
extern u32 DualSpecularMapCompressed[]; /* 0x003dc410 */
extern u32 DualProjtexPrelitCompressed[]; /* 0x003e2df0 */
extern u32 DualGlossyRefractionCompressed[]; /* 0x003ddf40 */
extern u32 BackfaceCullCompressed[];    /* 0x003f2100 */
extern u32 NormEnvmapCompressed[];      /* 0x003f41c0 */
extern u32 EmbossCompressed[];          /* 0x003f7f60 */
extern u32 ChameleonCompressed[];       /* 0x003fa4e0 */
extern u32 ColorCodedCompressed[];      /* 0x003fc3e0 */
extern u32 StripDisplaced[];            /* 0x003fdf80 */
extern u32 ProjtexPrelit[];             /* 0x003d14c0 */
extern u32 DualProjtexPrelit[];         /* 0x003e2df0 */
extern u32 ProjtexConstlitCompressed[]; /* 0x003d2550 */
extern u32 TextransConstlitCompressed[]; /* 0x003d6630 */
extern u32 TriStripPrologue[];          /* 0x003c0140 */
extern u32 TriStripClipper[];           /* 0x003c0600 */
extern u32 TriStripWireframe[];         /* 0x003c15e0 */
extern u32 TriStripWireframeCompressed[]; /* 0x003c23f0 */
extern u32 Lines[];                     /* 0x003c4d60 */
extern u32 StripLitCode[];              /* 0x003e6d60 */
extern u32 StripOptCode[];              /* 0x003e6d60 */
extern u32 StripOptFogCode[];           /* 0x003e6d60 */
extern u32 StripFogCullCode[];          /* 0x003f2100 */
extern u32 StripOptTexXformCode[];      /* 0x003ef480 */
extern u32 StripUnlitCode[];            /* 0x003ec830 */
extern u32 StripPrelitCode[];           /* 0x003ee3a0 */
extern u32 EnvmapCode[];                /* 0x003ea880 */
extern u32 Envmap2Code[];               /* 0x003ea880 */
extern u32 SpecularMapCode[];           /* 0x003e8a50 */
extern u32 Diffuse[];                   /* 0x003e6d60 */
extern u32 DiffuseTexTrans[];           /* 0x003ef480 */
extern u32 Prelit[];                    /* 0x003ee3a0 */
extern u32 SpecularMap[];               /* 0x003e8a50 */
extern u32 EnvironmentMap[];            /* 0x003ea880 */
extern u32 ProjtexConstlit[];           /* 0x003d3630 */
extern u32 TexTransConstlit[];          /* 0x003f12a0 */
extern u32 NopLoop[];                   /* 0x003bab00 */
extern u32 TexGenMatrixRow1[];          /* 0x0000001c */
extern u32 TexGenMatrixRow2[];          /* 0x0000001d */
extern u32 TexGenMatrixRow3[];          /* 0x0000001e */
extern u32 TexGenMatrixRow4[];          /* 0x0000001f */
extern u32 VertexColorScale[];          /* 0x0000003b */
extern u32 BumpDepth[];                 /* 0x0000003a */
extern u32 Specular[];                  /* 0x0000003a */
extern u32 AmbientColor[];              /* 0x0000001b */

/* 0x001ad460 (2484 B) the microprograms, by their code's address */
NamedTable *MicroProgramStringTable_ctor(NamedTable *volatile self)
{
    NamedTable_ctor(self);
    self->vtbl = MicroProgramStringTable_vtable;
    NT_ADD(self, "KickGSCode", KickGSCode);
    NT_ADD(self, "EcoSystemCode2D", EcoSystemCode2D);
    NT_ADD(self, "TerrainRendererClipCode", TerrainRendererClipCode);
    NT_ADD(self, "ParticleCode", ParticleCode);
    NT_ADD(self, "StripPreambleCode", StripPreambleCode);
    NT_ADD(self, "ScissorCoreCode", ScissorCoreCode);
    NT_ADD(self, "TerrainScisPreambleCode", TerrainScisPreambleCode);
    NT_ADD(self, "TerrainScissorCode", TerrainScissorCode);
    NT_ADD(self, "TerrainShadowScisCode", TerrainShadowScisCode);
    NT_ADD(self, "TerrainRendererHalfResCode", TerrainRendererHalfResCode);
    NT_ADD(self, "ScreenObjectRendererCode", ScreenObjectRendererCode);
    NT_ADD(self, "ParticlePhysics", ParticlePhysics);
    NT_ADD(self, "CubeSubdiv", CubeSubdiv);
    NT_ADD(self, "Water", Water);
    NT_ADD(self, "ScreenObject", ScreenObject);
    NT_ADD(self, "ProjectedShadow", ProjectedShadow);
    NT_ADD(self, "ShadowReceiver", ShadowReceiver);
    NT_ADD(self, "DiffuseCompressed", DiffuseCompressed);
    NT_ADD(self, "PrelitCompressed", PrelitCompressed);
    NT_ADD(self, "EnvironmentMapCompressed", EnvironmentMapCompressed);
    NT_ADD(self, "PrelitReflXYEnvmapCompressed", PrelitReflXYEnvmapCompressed);
    NT_ADD(self, "PrelitReflXZEnvmapCompressed", PrelitReflXZEnvmapCompressed);
    NT_ADD(self, "PrelitReflYZEnvmapCompressed", PrelitReflYZEnvmapCompressed);
    NT_ADD(self, "SpecularMapCompressed", SpecularMapCompressed);
    NT_ADD(self, "SpecularMapDualCompressed", SpecularMapDualCompressed);
    NT_ADD(self, "DiffuseTexTransCompressed", DiffuseTexTransCompressed);
    NT_ADD(self, "RefractionCompressed", RefractionCompressed);
    NT_ADD(self, "DiffuseScaledTexTransCompressed", DiffuseScaledTexTransCompressed);
    NT_ADD(self, "PrelitScaledTexTransCompressed", PrelitScaledTexTransCompressed);
    NT_ADD(self, "TexTransformPrelitCompressed", TexTransformPrelitCompressed);
    NT_ADD(self, "SpecularCompressed", SpecularCompressed);
    NT_ADD(self, "DiffuseScaledCompressed", DiffuseScaledCompressed);
    NT_ADD(self, "PreLitScaledCompressed", PreLitScaledCompressed);
    NT_ADD(self, "TriStripSpecularCompressed", TriStripSpecularCompressed);
    NT_ADD(self, "TriStripDiffuseScaledCompressed", TriStripDiffuseScaledCompressed);
    NT_ADD(self, "TriStripPreLitScaledCompressed", TriStripPreLitScaledCompressed);
    NT_ADD(self, "DualDiffuseCompressed", DualDiffuseCompressed);
    NT_ADD(self, "DualDiffuseScaledCompressed", DualDiffuseScaledCompressed);
    NT_ADD(self, "DualPrelitCompressed", DualPrelitCompressed);
    NT_ADD(self, "DualPrelitScaledCompressed", DualPrelitScaledCompressed);
    NT_ADD(self, "DualSpecularMapCompressed", DualSpecularMapCompressed);
    NT_ADD(self, "DualProjtexPrelitCompressed", DualProjtexPrelitCompressed);
    NT_ADD(self, "DualGlossyRefractionCompressed", DualGlossyRefractionCompressed);
    NT_ADD(self, "BackfaceCullCompressed", BackfaceCullCompressed);
    NT_ADD(self, "NormEnvmapCompressed", NormEnvmapCompressed);
    NT_ADD(self, "EmbossCompressed", EmbossCompressed);
    NT_ADD(self, "ChameleonCompressed", ChameleonCompressed);
    NT_ADD(self, "ColorCodedCompressed", ColorCodedCompressed);
    NT_ADD(self, "StripDisplaced", StripDisplaced);
    NT_ADD(self, "ProjtexPrelit", ProjtexPrelit);
    NT_ADD(self, "DualProjtexPrelit", DualProjtexPrelit);
    NT_ADD(self, "ProjtexConstlitCompressed", ProjtexConstlitCompressed);
    NT_ADD(self, "TextransConstlitCompressed", TextransConstlitCompressed);
    NT_ADD(self, "TriStripPrologue", TriStripPrologue);
    NT_ADD(self, "TriStripClipper", TriStripClipper);
    NT_ADD(self, "TriStripWireframe", TriStripWireframe);
    NT_ADD(self, "TriStripWireframeCompressed", TriStripWireframeCompressed);
    NT_ADD(self, "Lines", Lines);
    NT_ADD(self, "StripLitCode", StripLitCode);
    NT_ADD(self, "StripOptCode", StripOptCode);
    NT_ADD(self, "StripOptFogCode", StripOptFogCode);
    NT_ADD(self, "StripFogCullCode", StripFogCullCode);
    NT_ADD(self, "StripOptTexXformCode", StripOptTexXformCode);
    NT_ADD(self, "StripUnlitCode", StripUnlitCode);
    NT_ADD(self, "StripPrelitCode", StripPrelitCode);
    NT_ADD(self, "EnvmapCode", EnvmapCode);
    NT_ADD(self, "Envmap2Code", Envmap2Code);
    NT_ADD(self, "SpecularMapCode", SpecularMapCode);
    NT_ADD(self, "Diffuse", Diffuse);
    NT_ADD(self, "DiffuseTexTrans", DiffuseTexTrans);
    NT_ADD(self, "Prelit", Prelit);
    NT_ADD(self, "SpecularMap", SpecularMap);
    NT_ADD(self, "EnvironmentMap", EnvironmentMap);
    NT_ADD(self, "ProjtexConstlit", ProjtexConstlit);
    NT_ADD(self, "TexTransConstlit", TexTransConstlit);
    NT_ADD(self, "NopLoop", NopLoop);
    return self;
}

/* 0x001ade20 (276 B) the VU1 data words: the texture-generation matrix
   rows, the vertex colour scale, the bump depth (and specular, the same
   word) and the ambient colour */
NamedTable *Vu1OffsetStringTable_ctor(NamedTable *volatile self)
{
    NamedTable_ctor(self);
    self->vtbl = Vu1OffsetStringTable_vtable;
    NT_ADD(self, "TexGenMatrixRow1", 0x1c);
    NT_ADD(self, "TexGenMatrixRow2", 0x1d);
    NT_ADD(self, "TexGenMatrixRow3", 0x1e);
    NT_ADD(self, "TexGenMatrixRow4", 0x1f);
    NT_ADD(self, "VertexColorScale", 0x3b);
    NT_ADD(self, "BumpDepth", 0x3a);
    NT_ADD(self, "Specular", 0x3a);
    NT_ADD(self, "AmbientColor", 0x1b);
    return self;
}

/* 0x001adf40 (96 B) vtable slot 0 */
NamedTable *Vu1OffsetStringTable_dtor(NamedTable *self, short flag)
{
    if (self != NULL) {
        self->vtbl = Vu1OffsetStringTable_vtable;
        NamedTable_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001adfa0 (96 B) vtable slot 0 */
NamedTable *MicroProgramStringTable_dtor(NamedTable *self, short flag)
{
    if (self != NULL) {
        self->vtbl = MicroProgramStringTable_vtable;
        NamedTable_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422ff8 */
static const void *StringTable_typeinfo_bases[] = {          /* 0x00423010 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *StringTable_typeinfo[2] = { "StringTable", StringTable_typeinfo_bases };         /* 0x00423020 */
static const void *Vu1OffsetStringTable_typeinfo_bases[] = { /* 0x00423030 */
    (void *)BaseObject_typeinfo, 0, (void *)StringTable_typeinfo, 0, 0, 0,
};
static const void *Vu1OffsetStringTable_typeinfo[2] = { "Vu1OffsetStringTable", Vu1OffsetStringTable_typeinfo_bases }; /* 0x00423048 */
static const void *MicroProgramStringTable_typeinfo_bases[] = { /* 0x00423070 */
    (void *)BaseObject_typeinfo, 0, (void *)StringTable_typeinfo, 0, 0, 0,
};
static const void *MicroProgramStringTable_typeinfo[2] = { "MicroProgramStringTable", MicroProgramStringTable_typeinfo_bases }; /* 0x00423088 */
s64 BaseObject_RefCount(struct BaseObject *);
void NamedTable_Acquire(struct NamedTable *, int, unsigned int);
s32 NamedTable_Add(struct NamedTable *, char const *, void *);
void NamedTable_AddRef(struct NamedTable *, int);
s32 NamedTable_LoadWords(struct NamedTable *, char const *);
void *Vu1OffsetStringTable_vtable[] = {       /* 0x00454650 */
    (void *)Vu1OffsetStringTable_typeinfo, 0, (void *)Vu1OffsetStringTable_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)NamedTable_LoadWords,
    (void *)NamedTable_Acquire, (void *)NamedTable_AddRef, (void *)NamedTable_Add,
};
void *MicroProgramStringTable_vtable[] = {    /* 0x00454680 */
    (void *)MicroProgramStringTable_typeinfo, 0, (void *)MicroProgramStringTable_dtor,
    (void *)BaseObject_AddRef, (void *)BaseObject_Release, (void *)BaseObject_RefCount,
    (void *)NamedTable_LoadWords, (void *)NamedTable_Acquire, (void *)NamedTable_AddRef,
    (void *)NamedTable_Add,
};
