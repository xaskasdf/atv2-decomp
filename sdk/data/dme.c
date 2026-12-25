// cc: 2.96 -O2 -G0 -fdata-sections
/* DME: the session, its objects and its messages */
typedef unsigned char u8;
typedef unsigned int u32;
typedef struct PoolItem PoolItem;
typedef void (*ConnectCallback)(void);
typedef void (*MasterCallback)(void);
typedef void (*NewMasterCallback)(void);

u8 g_objectsReady = 0; /* 0x0041d2e0 */
u32 g_objectConnection = 4; /* 0x0041d2e8 */
u8 g_objectsJoined = 0; /* 0x0041d2ec */
int g_dmeInitialized = 0; /* 0x0041d2f0 */
u32 g_pingTime = 0; /* 0x0041d2f4 */
int g_numObjects = 0; /* 0x0041d2f8 */
ConnectCallback g_onConnect = 0; /* 0x0041d2fc */
ConnectCallback g_onEvent = 0; /* 0x0041d300 */
NewMasterCallback g_onNewMaster = 0; /* 0x0041d304 */
u8 g_directActive = 0; /* 0x0041d308 */
u32 g_lastTime = 0; /* 0x0041d30c */
u8 g_messageError = 0; /* 0x0041d310 */
u8 g_connecting = 0; /* 0x0041d311 */
u8 g_joined = 0; /* 0x0041d312 */
int g_sendBufferSize = 8192; /* 0x0041d314 */
int g_receiveBufferSize = 8192; /* 0x0041d318 */
char g_version[16] = "1.23.0003"; /* 0x0041d320 */
char g_versionId[] = "dme version: 1.23.0003"; /* 0x0041d330 */
u8 g_triesActive = 0; /* 0x0041d347 */
PoolItem *g_pool = 0; /* 0x0041d348 */
