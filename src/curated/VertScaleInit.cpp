/* VertScaleInit.cpp - a static initializer with no code of its own: __sinit 0x0044f6a0 (48 B) stores
 * 1 / g_meshVertScale into a float nothing reads. Its object links between QuadzillaEventEnduro's and
 * UIGlobalManager's (their initializers 0x0044f620 / 0x0044f6d0 around it, its .bss 0x004a7970 after
 * Enduro's statics); the file name is ours. A data-only TU (config/data_only_tus.txt), mapped in
 * config/sinit_map.csv.
 */
#include "types.h"

extern float g_meshVertScale;                   /* 0x00408608: 32767, packed vertices' scale */

static float s_invMeshVertScale = 1.0f / g_meshVertScale;      /* 0x004a7970 (not used) */
