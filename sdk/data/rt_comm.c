// cc: 2.96 -O2 -G0 -fdata-sections
/* rt_comm (packets, windows, sequences) and the SHA-1 of SCE-RT */
typedef unsigned char u8;
typedef unsigned int u32;
typedef struct Sequence Sequence;
typedef struct Window Window;

u32 g_ackInterval = 500; /* 0x0041d250 */
u32 g_peerTimeout = 45000; /* 0x0041d254 */
Sequence *g_sequences[2] = {0}; /* 0x0041d258 */
u32 g_sequenceCount[2] = {0}; /* 0x0041d260 */
Window *g_windows[2] = {0}; /* 0x0041d268 */
int g_windowCount[2] = {0}; /* 0x0041d270 */
u32 g_packetSize = 0; /* 0x0041d278 */
u8 g_commOpen = 0; /* 0x0041d27c */
/* SHA-1: the state at the start (FIPS 180-1) */
u32 g_shaInitial[5] = {
    0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0,
}; /* 0x0041d280 */
