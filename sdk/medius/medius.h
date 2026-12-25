/* Medius client library 1.41.0022: messages between the client and the lobby server.
   The strings of the library name the errors, the version and little else. Names of the messages and of their members are ours,
   inferred from sizes, layouts and the way the callbacks are set; offsets and sizes come from the code which registers them. */
#ifndef SDK_MEDIUS_MEDIUS_H
#define SDK_MEDIUS_MEDIUS_H
#define MESSAGE_ID_SIZE 21
#define SESSION_KEY_SIZE 17

typedef struct {
    int type;
    char name[16];
    int port;
} NetAddress;

typedef struct {
    NetAddress address[2];
} NetAddressList;

typedef struct {
    int type;
    NetAddressList addressList;
    int worldID;
    int serverKey[16];
    char sessionKey[SESSION_KEY_SIZE];
    char accessKey[SESSION_KEY_SIZE];
} ConnectInfo;

/* the names are those of the strings of the library */
typedef enum {
    MediusBeginSessionFailed = -1000,
    MediusAccountAlreadyExists = -999,
    MediusAccountNotFound = -998,
    MediusAccountLoggedIn = -997,
    MediusEndSessionFailed = -996,
    MediusLoginFailed = -995,
    MediusRegistrationFailed = -994,
    MediusIncorrectLoginStep = -993,
    MediusAlreadyLeaderOfClan = -992,
    MediusWMError = -991,
    MediusNotClanLeader = -990,
    MediusPlayerNotPrivileged = -989,
    MediusDBError = -988,
    MediusDMEError = -987,
    MediusExceedsMaxWorlds = -986,
    MediusRequestDenied = -985,
    MediusSetGameListFilterFailed = -984,
    MediusClearGameListFilterFailed = -983,
    MediusGetGameListFilterFailed = -982,
    MediusNumFiltersAtMax = -981,
    MediusFilterNotFound = -980,
    MediusInvalidRequestMsg = -979,
    MediusInvalidPassword = -978,
    MediusGameNotFound = -977,
    MediusChannelNotFound = -976,
    MediusGameNameExists = -975,
    MediusChannelNameExists = -974,
    MediusGameNameNotFound = -973,
    MediusPlayerBanned = -972,
    MediusClanNotFound = -971,
    MediusClanNameInUse = -970,
    MediusSessionKeyInvalid = -969,
    MediusTextStringInvalid = -968,
    MediusFilterFailed = -967,
    MediusFail = -966,
    MediusSuccess = 0,
    MediusNoResult = 1,
    MediusRequestAccepted = 2,
    MediusWorldCreatedSizeReduced = 3,
    MediusPass = 4,
} MediusCallbackStatus;

typedef enum {
    MediusErrorNone = 0,
    MediusErrorInitializing = -1,
    MediusErrorConnecting = -2,
    MediusErrorDisconnecting = -3,
    MediusErrorClosing = -4,
    MediusErrorSendingMessage = -5,
    MediusErrorFileNotFound = -6,
    MediusErrorDeviceNotFound = -7,
    MediusErrorDirectoryNotFound = -8,
    MediusErrorGeneral = -10,
    MediusErrorSessionInactive = -11,
    MediusErrorItemNotFound = -12,
    MediusErrorItemAlreadyExists = -13,
    MediusErrorNoResult = -14,
    MediusErrorNotInitialized = -15,
    MediusErrorNotConnected = -16,
    MediusErrorAlreadyConnected = -17,
} MediusErrorCode;

typedef struct {                /* 384 bytes */
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
    int playerCount;
    char gameName[64];
    char gameStats[256];
    int minPlayers;
    int maxPlayers;
    int gameLevel;
    int playerSkill;
    int rulesSet;
    int genericField1;
    int genericField2;
    int genericField3;
    int worldStatus;
} WorldReport;

typedef struct {                /* 280 bytes */
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
    char stats[256];
} PlayerReport;

typedef struct {                /* 124 bytes */
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
    char winningTeam[64];
    char winningPlayer[32];
    int finalScore;
} EndGameReport;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int connectionClass;
} SessionBeginRequest;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char sessionKey[17];
} SessionBeginResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} SessionEndRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} SessionEndResponse;

typedef struct {                /* 102 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char username[32];
    char password[32];
} AccountLoginRequest;

typedef struct {                /* 196 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    int accountType;
    int worldID;
    ConnectInfo connectInfo;
} AccountLoginResponse;

typedef struct {                /* 108 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountType;
    char accountName[32];
    char password[32];
} AccountRegistrationRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
} AccountRegistrationResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} AccountGetProfileRequest;

typedef struct {                /* 460 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    char accountName[32];
    short age;
    short gender;
    short area;
    char firstName[32];
    char lastName[32];
    char street1[32];
    char street2[32];
    char city[32];
    char stateName[32];
    char country[32];
    char state[3];
    char zipCode[32];
    char phone[32];
    char email[16];
    char extra[80];
} AccountGetProfileResponse;

typedef struct {                /* 432 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    short age;
    short gender;
    short area;
    char firstName[32];
    char lastName[32];
    char street1[32];
    char street2[32];
    char city[32];
    char stateName[32];
    char country[32];
    char state[3];
    char zipCode[32];
    char phone[32];
    char email[16];
    char extra[80];
} AccountUpdateProfileRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AccountUpdateProfileResponse;

typedef struct {                /* 102 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char oldPassword[32];
    char newPassword[32];
} AccountUpdatePasswordRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AccountUpdatePasswordResponse;

typedef struct {                /* 294 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char stats[256];
} AccountUpdateStatsRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AccountUpdateStatsResponse;

typedef struct {                /* 70 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char masterPassword[32];
} AccountDeleteRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AccountDeleteResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} AccountLogoutRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AccountLogoutResponse;

typedef struct {                /* 70 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char accountName[32];
} AccountGetIDRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int accountID;
    int status;
} AccountGetIDResponse;

typedef struct {                /* 326 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char displayName[32];
    char displayStats[256];
} AnonymousLoginRequest;

typedef struct {                /* 196 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    int accountType;
    int worldID;
    ConnectInfo connectInfo;
} AnonymousLoginResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} GetMyIPRequest;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char ip[20];
    int status;
} GetMyIPResponse;

typedef struct {                /* 176 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    int minPlayers;
    int maxPlayers;
    int gameLevel;
    char channelName[64];
    char password[32];
    int genericField1;
    int genericField2;
    int genericField3;
    int genericField4;
    int genericFieldFilter;
    int channelType;
} CreateChannelRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int worldID;
} CreateChannelResponse;

typedef struct {                /* 236 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    int unused44;
    int minPlayers;
    int maxPlayers;
    int gameLevel;
    int playerSkill;
    char gameName[64];
    char password[32];
    int genericField1;
    int genericField2;
    int genericField3;
    int rulesSet;
    int genericField4;
    int genericField5;
    int hostType;
    NetAddressList addressList;
} CreateGameRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int worldID;
} CreateGameResponse;

typedef struct {                /* 144 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    int maxPlayers;
    char worldName[64];
    char password[32];
} CreateWorldRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int worldID;
} CreateWorldResponse;

typedef struct {                /* 128 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
    char password[32];
    int joinType;
    NetAddressList addressList;
} JoinGameRequest;

typedef struct {                /* 188 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int hostType;
    ConnectInfo connectInfo;
} JoinGameResponse;

typedef struct {                /* 76 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
    char password[32];
} JoinChannelRequest;

typedef struct {                /* 184 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    ConnectInfo connectInfo;
} JoinChannelResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} GetWorldsRequest;

typedef struct {                /* 60 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char otherSessionKey[17];
    int worldID;
} SwitchSessionRequest;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    short pageID;
    short pageSize;
} GameListRequest;

typedef struct {                /* 112 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int worldID;
    char gameName[64];
    int worldStatus;
    int hostType;
    int playerCount;
    char endOfList;
} GameListResponse;

typedef struct {                /* 42 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    short pageID;
    short pageSize;
} ChannelListRequest;

typedef struct {                /* 104 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int worldID;
    char channelName[64];
    int playerCount;
    char endOfList;
} ChannelListResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
} ChannelPlayerListRequest;

typedef struct {                /* 332 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    int playerStatus;
    char accountName[32];
    char stats[256];
    int connectionClass;
    char endOfList;
} ChannelPlayerListResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
} GamePlayerListRequest;

typedef struct {                /* 328 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    char accountName[32];
    char stats[256];
    int connectionClass;
    char endOfList;
} GamePlayerListResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
} PlayerInfoRequest;

typedef struct {                /* 328 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char accountName[32];
    int applicationID;
    int playerStatus;
    int connectionClass;
    char stats[256];
} PlayerInfoResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
} GameInfoRequest;

typedef struct {                /* 396 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int applicationID;
    int minPlayers;
    int maxPlayers;
    int gameLevel;
    int playerSkill;
    int playerCount;
    char gameStats[256];
    char gameName[64];
    int rulesSet;
    int genericField1;
    int genericField2;
    int genericField3;
    int worldStatus;
    int hostType;
} GameInfoResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
} ChannelInfoRequest;

typedef struct {                /* 100 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char channelName[64];
    int playerCount;
    int maxPlayers;
} ChannelInfoResponse;

typedef struct {                /* 108 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char worldName[64];
    int findType;
} FindWorldByNameRequest;

typedef struct {                /* 144 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int applicationID;
    char applicationName[32];
    int worldType;
    int worldID;
    char worldName[64];
    int worldStatus;
    char endOfList;
} FindWorldByNameResponse;

typedef struct {                /* 80 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int searchType;
    int accountID;
    char accountName[32];
} FindPlayerRequest;

typedef struct {                /* 112 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int applicationID;
    char applicationName[32];
    int applicationType;
    int worldID;
    int accountID;
    char accountName[32];
    char endOfList;
} FindPlayerResponse;

typedef struct {                /* 112 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int messageType;
    int targetID;
    char text[64];
} ChatMessage;

typedef struct {                /* 128 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int accountID;
    char accountName[32];
    int messageType;
    char text[64];
} ChatForwardMessage;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} BuddyListRequest;

typedef struct {                /* 72 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    char accountName[32];
    int playerStatus;
    char endOfList;
} BuddyListResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
} BuddyAddRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} BuddyAddResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
} BuddyRemoveRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} BuddyRemoveResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
} BuddyAddConfirmRequest;

typedef struct {                /* 64 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    char accountName[32];
} BuddyAddConfirmResponse;

typedef struct {                /* 60 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int accountID;
    char accountName[32];
} BuddyAddForwardRequest;

typedef struct {                /* 52 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char sessionKey[17];
    int accountID;
} BuddyAddForwardResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int policy;
} PolicyRequest;

typedef struct {                /* 288 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char text[256];
    char endOfText;
} PolicyResponse;

typedef struct {                /* 24 bytes */
    char sessionKey[SESSION_KEY_SIZE];
    int userAction;
} UserStateUpdate;

typedef struct {                /* 260 bytes */
    int severity;
    char text[256];
} SystemMessage;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
} AnnouncementRequest;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
} AllAnnouncementsRequest;

typedef struct {                /* 1036 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int announcementID;
    char text[1000];
    char endOfList;
} AnnouncementResponse;

typedef struct {                /* 52 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int filterField;
    int comparison;
    int baselineValue;
} SetGameListFilterRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} SetGameListFilterResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int filterID;
} ClearGameListFilterRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} ClearGameListFilterResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} GetGameListFilterRequest;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int filterField;
    int comparison;
    int baselineValue;
    int endOfList;
} GetGameListFilterResponse;

typedef struct {                /* 76 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    char clanName[32];
} CreateClanRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int clanID;
} CreateClanResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanID;
} DisbandClanRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} DisbandClanResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    int clanID;
} GetClanByIDRequest;

typedef struct {                /* 360 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int applicationID;
    char clanName[32];
    int leaderID;
    char leaderName[32];
    char stats[256];
    int clanStatus;
} GetClanByIDResponse;

typedef struct {                /* 76 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
    char clanName[32];
} GetClanByNameRequest;

typedef struct {                /* 328 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int clanID;
    int leaderID;
    char leaderName[32];
    char stats[256];
    int clanStatus;
} GetClanByNameResponse;

typedef struct {                /* 76 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int newLeaderID;
    char newLeaderName[32];
} TransferClanLeadershipRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} TransferClanLeadershipResponse;

typedef struct {                /* 244 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
    char text[200];
} InviteToClanRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} InviteToClanResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
    int clanID;
} RemoveFromClanRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} RemoveFromClanResponse;

typedef struct {                /* 244 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int invitationID;
    char text[200];
} AnswerClanInvitationRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AnswerClanInvitationResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int start;
    int pageSize;
} CheckClanInvitationsRequest;

typedef struct {                /* 280 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int invitationID;
    int clanID;
    int responseStatus;
    char text[200];
    int leaderID;
    char leaderName[32];
    char endOfList;
} CheckClanInvitationsResponse;

typedef struct {                /* 248 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int invitationID;
    int response;
    char text[200];
} RespondToClanInvitationRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} RespondToClanInvitationResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
} RevokeClanInvitationRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} RevokeClanInvitationResponse;

typedef struct {                /* 244 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanID;
    char text[200];
} SendClanMessageRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} SendClanMessageResponse;

typedef struct {                /* 52 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanID;
    int start;
    int pageSize;
} GetClanMessagesRequest;

typedef struct {                /* 236 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int clanMessageID;
    char text[200];
    char endOfList;
} GetClanMessagesResponse;

typedef struct {                /* 238 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    char text[200];
} ModifyClanMessageRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} ModifyClanMessageResponse;

typedef struct {                /* 244 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int challengeID;
    char text[200];
} AnswerClanChallengeRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} AnswerClanChallengeResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int challengeID;
} RevokeClanChallengeRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} RevokeClanChallengeResponse;

typedef struct {                /* 248 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int challengerClanID;
    int againstClanID;
    char text[200];
} RequestClanChallengeRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} RequestClanChallengeResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int challengeID;
} ConfirmClanChallengeRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} ConfirmClanChallengeResponse;

typedef struct {                /* 56 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanID;
    int ladderID;
    int score;
    int options;
} UpdateClanLadderRequest;

typedef struct {                /* 40 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int position;
    int total;
    char endOfList;
} UpdateClanLadderResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int start;
    int pageSize;
} ClanInvitationsSentRequest;

typedef struct {                /* 276 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int accountID;
    char accountName[32];
    char text[200];
    int responseStatus;
    int responseTime;
    char endOfList;
} ClanInvitationsSentResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int start;
    int pageSize;
} MyClansRequest;

typedef struct {                /* 368 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int clanID;
    int applicationID;
    char clanName[32];
    int leaderID;
    char leaderName[32];
    char stats[256];
    int clanStatus;
    char endOfList;
} MyClansResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int start;
    int pageSize;
} MyClanMessagesRequest;

typedef struct {                /* 240 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int clanMessageID;
    char text[200];
    int messageStatus;
    char endOfList;
} MyClanMessagesResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanMessageID;
} DeleteClanMessageRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} DeleteClanMessageResponse;

typedef struct {                /* 60 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanID;
    int start;
    int pageSize;
    int challengeStatus;
    int order;
} ClanChallengesRequest;

typedef struct {                /* 448 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int challengeID;
    int challengerClanID;
    int againstClanID;
    int challengeStatus;
    char requestText[200];
    char responseText[200];
    char endOfList;
} ClanChallengesResponse;

typedef struct {                /* 300 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int clanID;
    char stats[256];
} UpdateClanStatsRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} UpdateClanStatsResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} VersionServerRequest;

typedef struct {                /* 77 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char version[56];
} VersionServerResponse;

typedef struct {                /* 48 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int worldID;
    int worldType;
} GetWorldSecurityLevelRequest;

typedef struct {                /* 40 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int worldID;
    int worldType;
    int securityLevel;
} GetWorldSecurityLevelResponse;

typedef struct {                /* 56 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int filterMask1;            /* nothing in this program reads or writes the four words: their names are a guess */
    int filterMask2;
    int filterType;
    int filterMaskLevel;
} SetLobbyFilterRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} SetLobbyFilterResponse;

typedef struct {                /* 38 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
} LocationsRequest;

typedef struct {                /* 100 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char locationName[64];
    int locationID;
    char endOfList;
} LocationsResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int locationID;
} PickLocationRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} PickLocationResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int listType;
} IgnoreListRequest;

typedef struct {                /* 68 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char accountName[32];
    int accountID;
    char endOfList;
} IgnoreListResponse;

typedef struct {                /* 56 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
    int ladderID;
    int start;
    int options;
} LadderPositionRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int position;
} LadderPositionResponse;

typedef struct {                /* 60 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int ladderID;
    int start;
    int pageSize;
    int options;
    int direction;
} LadderListRequest;

typedef struct {                /* 72 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    char accountName[32];
    int position;
    int endOfList;
    char score;
} LadderListResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int accountID;
} IgnoreAddRequest;

typedef struct {                /* 28 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
} IgnoreAddResponse;

typedef struct {                /* 108 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int keyType;
    char keyName[64];
} KeyLookupRequest;

typedef struct {                /* 92 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char keyName[64];
    int status;
} KeyLookupResponse;

typedef struct {                /* 8 bytes */
    int code;
    int value;
} ServerNotice;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
} TotalUsersRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int total;
} TotalUsersResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int applicationID;
} TotalGamesRequest;

typedef struct {                /* 32 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int total;
} TotalGamesResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int infoType;
} UniverseListRequest;

typedef struct {                /* 68 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int universeID;
    char universeName[32];
    char endOfList;
} UniverseListResponse;

typedef struct {                /* 44 bytes */
    char messageID[MESSAGE_ID_SIZE];
    char sessionKey[SESSION_KEY_SIZE];
    int rankingType;
} TotalRankingsRequest;

typedef struct {                /* 36 bytes */
    char messageID[MESSAGE_ID_SIZE];
    int status;
    int total;
    int channelTotal;
} TotalRankingsResponse;

typedef void (*Callback)(int connection, int context, int from, void *message);

/* ---- the DME library, as the two Medius libraries use it. Its sources have the same names. */
typedef struct {
    int version;
    int appId;
    int allocator;
    int port;
} DmeInitParams;

typedef struct {
    int version;
    int error;
    char text[16];
} DmeInitResult;

typedef struct {
    int version;
    int maxClients;
    ConnectInfo info;
    void (*onConnect)(int connection, int result, int reason, int error);
    void *onEvent;
    void *onJoin;
    void *onLeave;
} DmeConnectParams;

typedef struct {
    int version;
    int error;
    int connection;
} DmeResult;

typedef struct {                /* where is the server which tells us our address as the others see it */
    int version;
    void (*callback)(void *answer);
    NetAddress server;
} DmeNatParams;

typedef struct {
    int found;
    int failed;
    NetAddressList address;
} NatAnswer;

typedef struct {
    int version;
    NetAddressList address;
} DmePeerParams;

#define FIELD(message, member, size, count) MsgTypeAddField(&(message), &(message).member, size, count)

int printf(const char *, ...);
int strcmp(const char *, const char *);
char *strncpy(char *, const char *, unsigned int);
char *strstr(const char *, const char *);
unsigned int strlen(const char *);
void *memcpy(void *, const void *, unsigned int);
void *memset(void *, int, unsigned int);
int atoi(const char *);

#endif
