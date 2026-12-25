/* Medius Game Communication Library (MGCL) 1.41.0018: messages between a game which serves others and the server of Medius.
   Names are ours, inferred from sizes, layouts and the texts of errors; offsets and sizes come from the code which registers them. */
#ifndef SDK_MEDIUS_REPORT_H
#define SDK_MEDIUS_REPORT_H
#include "medius.h"

typedef struct {                /* 32 bytes */
    char sessionKey[SESSION_KEY_SIZE];
    short maxWorlds;
    short maxPlayersPerWorld;
    short activeWorldCount;
    short totalActivePlayers;
    int alertLevel;
} ServerReport;

typedef struct {                /* 76 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int trustLevel;
    NetAddressList addressList;
} ServerAuthenticationRequest;

typedef struct {                /* 180 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
    ConnectInfo connectInfo;
} ServerAuthenticationResponse;

typedef struct {                /* 56 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int locationID;
    int applicationID;
    int serverType;
    char serverVersion[16];
    int port;
} ServerSessionBeginRequest;

typedef struct {                /* 180 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
    ConnectInfo connectInfo;
} ServerSessionBeginResponse;

typedef struct {                /* 21 bytes */
    char messageID[MESSAGE_ID_SIZE];
} ServerSessionEndRequest;

typedef struct {                /* 22 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
} ServerSessionEndResponse;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int applicationID;
    int maxPlayers;
} ServerCreateGameRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
    int worldID;
} ServerCreateGameResponse;

typedef struct {                /* 180 bytes */
    char messageID[MESSAGE_ID_SIZE];
    ConnectInfo connectInfo;
} ServerJoinGameRequest;

typedef struct {                /* 104 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
    char accessKey[17];
    int serverKey[16];
} ServerJoinGameResponse;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int worldID;
    char brutal;
} ServerEndGameRequest;

typedef struct {                /* 22 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
} ServerEndGameResponse;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int worldID;
} ServerWorldStatusRequest;

typedef struct {                /* 40 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int applicationID;
    int maxPlayers;
    int playerCount;
    char confirmation;
} ServerWorldStatusResponse;

typedef struct {                /* 468 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char gameName[64];
    char gameStats[256];
    char gamePassword[32];
    int applicationID;
    int minPlayers;
    int maxPlayers;
    int gameLevel;
    int playerSkill;
    int rulesSet;
    int genericField1;
    int genericField2;
    int genericField3;
    int hostType;
    NetAddressList addressList;
    int worldID;
} ServerCreateGameOnMeRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
    int worldID;
} ServerCreateGameOnMeResponse;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int worldID;
} ServerEndGameOnMeRequest;

typedef struct {                /* 22 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
} ServerEndGameOnMeResponse;

typedef struct {                /* 424 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char gameName[64];
    char gameStats[256];
    char gamePassword[32];
    int applicationID;
    int minPlayers;
    int maxPlayers;
    int gameLevel;
    int playerSkill;
    int rulesSet;
    int genericField1;
    int genericField2;
    int genericField3;
    int playerCount;
    int worldStatus;
    int worldID;
} ServerWorldReportOnMe;

typedef struct {                /* 80 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int currentWorldID;
    int newWorldID;
    NetAddressList addressList;
} ServerMoveGameOnMeRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char confirmation;
    int worldID;
} ServerMoveGameOnMeResponse;

#endif
