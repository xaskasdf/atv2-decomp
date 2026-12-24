/* LoadModule.cpp - curated reconstruction of the IOP module loader's TU
 * (0x333bf0-0x333c8f, no asserts; our name): the IRX modules loaded from
 * the disc's MODULES directory (the start-up's and the network's).
 * ProjectedScreen.cpp ends before it; ConstrainedParticlePhysics.cpp
 * follows.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"         /* snprintf */

extern int   sceSifLoadModule(const char *path, int argLen, const char *args);  /* 0x00361f58 */
extern int   sceSifLoadStartModule(const char *path, int argLen, const char *args,
                                   int *result);                                /* 0x00361f78 */

/* 0x00333bf0 (140 B) "cdrom0:\MODULES\<name>;1" loaded with args, started
   for its result when wanted */
int LoadModuleArgs(const char *name, s32 argLen, const char *args, int *result)
{
    char path[0x104];

    snprintf(path, sizeof(path), "%s%s%s", "cdrom0:\\MODULES\\", name, ";1");
    if (result != NULL)
        return sceSifLoadStartModule(path, argLen, args, result);
    return sceSifLoadModule(path, argLen, args);
}

/* 0x00333c80 (16 B) without arguments (the result pointer is left as the
   caller's register, as the original) */
int LoadModule(const char *name)
{
    return LoadModuleArgs(name, 0, NULL, NULL);
}
