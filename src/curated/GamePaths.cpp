/* GamePaths.cpp - the game's directory buffers: 49 char[260] (16-byte aligned, 0x110 apart) at
 * 0x00405150-0x00408338 holding the paths the loaders prepend; the event, scene and settings code rewrite
 * some at run time. A data-only TU (no code, so no file name in the image: the name is ours) whose .data
 * lies between fastmath's and MicroProgramStringTable's; it is compiled and checked by tools/data_audit.py
 * (config/data_only_tus.txt). The buffers nothing else names (skies, UIPages, Resource, pageA/B) are named
 * here after their contents.
 */
#include "types.h"

char g_startAppDir[260] = "StartApp\\";             /* 0x00405150 */
char g_startEvtDir[260] = "StartEvt\\";             /* 0x00405260 */
char g_animPath[260] = "anim\\";                    /* 0x00405370 */
char g_audioBase[260] = "audio\\";                  /* 0x00405480 */
char g_audioDir[260] = "audio\\";                   /* 0x00405590 */
char g_quadDir[260] = "quad\\";                     /* 0x004056a0 */
char g_bikesADir[260] = "quad\\BikesA\\";           /* 0x004057b0 */
char g_bikesBDir[260] = "quad\\BikesB\\";           /* 0x004058c0 */
char g_riderDir[260] = "rider\\";                   /* 0x004059d0 */
char g_collisionDir[260] = "geometry\\";            /* 0x00405ae0 */
char g_overlaysDir[260] = "ui\\ingame\\Overlays\\"; /* 0x00405bf0 */
char g_ecoGeometryPath[260] = "eco\\";              /* 0x00405d00 */
char g_ecoTexturePath[260] = "eco\\textures\\";     /* 0x00405e10 */
char g_fontPath[260] = "Fonts\\";                   /* 0x00405f20 */
char g_rootDir[260] = "";                           /* 0x00406030 */
char g_particleDir[260] = "particle\\";             /* 0x00406140 */
char g_tracksDir[260] = "tracks\\";                 /* 0x00406250 */
char g_trackPath[260] = "tracks\\";                 /* 0x00406360 */
char g_tracksADir[260] = "tracks\\TracksA\\";       /* 0x00406470 */
char g_tracksBDir[260] = "tracks\\TracksB\\";       /* 0x00406580 */
char g_skiesDir[260] = "skies\\";                   /* 0x00406690 */
char g_geometryDir[260] = "geometry\\";             /* 0x004067a0 */
char g_geometryPath[260] = "geometry\\";            /* 0x004068b0 */
char g_textureDir[260] = "textures\\";              /* 0x004069c0 */
char g_texturePath[260] = "textures\\";             /* 0x00406ad0 */
char g_sceneTextureDir[260] = "textures\\";         /* 0x00406be0 */
char g_uiTextureDir[260] = "ui\\frontend\\textures\\"; /* 0x00406cf0 */
char g_uiGeometryDir[260] = "ui\\frontend\\geometry\\"; /* 0x00406e00 */
char g_uiAnimDir[260] = "ui\\frontend\\anim\\";     /* 0x00406f10 */
char g_uiPagesDir[260] = "ui\\frontend\\UIPages\\"; /* 0x00407020 */
char g_uiResourceDir[260] = "ui\\Resource\\";       /* 0x00407130 */
char g_tpDir[260] = "ui\\Resource\\tp\\";           /* 0x00407240 */
char g_quadResDir[260] = "ui\\Resource\\quad\\";    /* 0x00407350 */
char g_uiPageADir[260] = "ui\\Resource\\pageA\\";   /* 0x00407460 */
char g_uiPageBDir[260] = "ui\\Resource\\pageB\\";   /* 0x00407570 */
char g_uiDir[260] = "ui\\frontend\\";               /* 0x00407680 */
char g_loadIconDir[260] = "ui\\loadicon\\";         /* 0x00407790 */
char g_loadIconEnvADir[260] = "ui\\loadicon\\EnvA\\"; /* 0x004078a0 */
char g_loadIconEnvBDir[260] = "ui\\loadicon\\EnvB\\"; /* 0x004079b0 */
char g_loadIconEnvCDir[260] = "ui\\loadicon\\EnvC\\"; /* 0x00407ac0 */
char g_loadIconFreeDir[260] = "ui\\loadicon\\Free\\"; /* 0x00407bd0 */
char g_loadIconGameDir[260] = "ui\\loadicon\\Game\\"; /* 0x00407ce0 */
char g_loadIconNatDir[260] = "ui\\loadicon\\Nat\\"; /* 0x00407df0 */
char g_loadIconSXDir[260] = "ui\\loadicon\\SX\\";   /* 0x00407f00 */
char g_loadIconTrnDir[260] = "ui\\loadicon\\Trn\\"; /* 0x00408010 */
char g_dataDir[260] = "";                           /* 0x00408120 */
char g_trackName[260] = "";                         /* 0x00408230 */
