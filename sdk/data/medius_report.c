// cc: 2.96 -O2 -G0 -fdata-sections
/* Medius: the game server's side */
typedef void (*Callback)(void);
typedef void (*ConnectCallback)(void);
typedef void (*JoinCallback)(void);

int g_typeServerReport = 0; /* 0x0041d468 */
int g_typeServerAuthenticationRequest = 0; /* 0x0041d46c */
int g_typeServerAuthenticationResponse = 0; /* 0x0041d470 */
int g_typeServerSessionBeginRequest = 0; /* 0x0041d474 */
int g_typeServerSessionBeginResponse = 0; /* 0x0041d478 */
int g_typeServerSessionEndRequest = 0; /* 0x0041d47c */
int g_typeServerSessionEndResponse = 0; /* 0x0041d480 */
int g_typeServerCreateGameRequest = 0; /* 0x0041d484 */
int g_typeServerCreateGameResponse = 0; /* 0x0041d488 */
int g_typeServerJoinGameRequest = 0; /* 0x0041d48c */
int g_typeServerJoinGameResponse = 0; /* 0x0041d490 */
int g_typeServerEndGameRequest = 0; /* 0x0041d494 */
int g_typeServerEndGameResponse = 0; /* 0x0041d498 */
int g_typeServerWorldStatusRequest = 0; /* 0x0041d49c */
int g_typeServerWorldStatusResponse = 0; /* 0x0041d4a0 */
int g_typeServerCreateGameOnMeRequest = 0; /* 0x0041d4a4 */
int g_typeServerCreateGameOnMeResponse = 0; /* 0x0041d4a8 */
int g_typeServerEndGameOnMeRequest = 0; /* 0x0041d4ac */
int g_typeServerEndGameOnMeResponse = 0; /* 0x0041d4b0 */
int g_typeServerWorldReportOnMe = 0; /* 0x0041d4b4 */
int g_typeServerMoveGameOnMeRequest = 0; /* 0x0041d4b8 */
int g_typeServerMoveGameOnMeResponse = 0; /* 0x0041d4bc */
int g_reportConnection = 0; /* 0x0041d4c0 */
Callback g_onAuthentication = 0; /* 0x0041d4c4 */
Callback g_onSessionBegin = 0; /* 0x0041d4c8 */
Callback g_onSessionEnd = 0; /* 0x0041d4cc */
Callback g_onCreateGame = 0; /* 0x0041d4d0 */
JoinCallback g_onJoinGame = 0; /* 0x0041d4d4 */
Callback g_onEndGame = 0; /* 0x0041d4d8 */
Callback g_onWorldStatus = 0; /* 0x0041d4dc */
Callback g_onCreateGameOnMe = 0; /* 0x0041d4e0 */
Callback g_onEndGameOnMe = 0; /* 0x0041d4e4 */
Callback g_onMoveGameOnMe = 0; /* 0x0041d4e8 */
int g_reportMaxClients = 256; /* 0x0041d4ec */
int g_reportPendingType = 16777215; /* 0x0041d4f0 */
int g_serverType = 16777215; /* 0x0041d4f4 */
int g_reportServerPort = 0; /* 0x0041d4f8 */
short g_reportInitialized = 0; /* 0x0041d4fc */
int g_startedNetwork = 1; /* 0x0041d500 */
ConnectCallback g_reportOnConnect = 0; /* 0x0041d504 */
