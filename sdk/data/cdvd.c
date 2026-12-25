// cc: 2.96 -O2 -G0 -fdata-sections
/* libcdvd */
#include "../include/cdvd.h"

char s_libcdvdVersion[16] = "PsIIlibcdvd 2530"; /* 0x00412940 */
int g_debug = 0; /* 0x00412950 */
int g_cbThread = 0; /* 0x00412954 */
int g_scmdCur = 0; /* 0x00412958 */
int g_ncmdCur = 0; /* 0x0041295c */
volatile int g_cbSema = -1; /* 0x00412960 */
int g_poffBusy = 0; /* 0x00412964 */
volatile int g_ncmdSema = -1; /* 0x00412968 */
volatile int g_scmdSema = -1; /* 0x0041296c */
volatile int g_cbBusy = 0; /* 0x00412970 */
volatile int g_noFlush = 0; /* 0x00412974 */
int g_ncmdBind = -1; /* 0x00412978 */
int g_poffInit = -1; /* 0x0041297c */
int g_searchBind = -1; /* 0x00412980 */
int g_readyBind = -1; /* 0x00412984 */
int g_scmdBind = -1; /* 0x00412988 */
int g_initBind = -1; /* 0x0041298c */
int g_initCount = 0; /* 0x00412990 */
volatile int g_cbFunc = 0; /* 0x00412994 */
volatile int g_cbFuncNum = 0; /* 0x00412998 */
int g_ncmdRecv[32] __attribute__((aligned(64))) = { 0 }; /* 0x004129c0 */
/* the arguments of any N command */
NcmdArg g_ncmdArg __attribute__((aligned(64))) = { 0 }; /* 0x00412a40 */
ReadEnds g_readEnds __attribute__((aligned(64))) = { 0 }; /* 0x00413a40 */
int g_readPos = 0; /* 0x00413b00 */
struct ClientData g_ncmdClient = { { 0 } }; /* 0x00413b10 */
int g_scmdRecv[272] __attribute__((aligned(64))) = { 0 }; /* 0x00413b40 */
int g_scmdArg[258] __attribute__((aligned(64))) = { 0 }; /* 0x00413f80 */
struct ClientData g_scmdClient = { { 0 } }; /* 0x00414388 */
int g_streaming = 0; /* 0x004143b0 */
