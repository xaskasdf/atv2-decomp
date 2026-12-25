// cc: 2.96 -O2 -G0
/* Medius client library 1.41.0022: registration of the messages, and what is done when one arrives. */
#include "medius.h"

int MsgTypeBegin(void); /* 0x003a5440 */
int MsgTypeAddField(void *base, void *field, int size, int count); /* 0x003a5468 */
int MsgTypeEnd(int *type, int msgClass, void *handler); /* 0x003a5998 */
void MediusSetServerAddress(NetAddress *address); /* 0x003abef8 */
extern char g_mediusSessionKey[]; /* 0x0041d368 */
int g_typeWorldReport; /* 0x005255ec */
int g_typePlayerReport; /* 0x005255f0 */
int g_typeEndGameReport; /* 0x005255f4 */
int g_typeSystemMessage; /* 0x005255f8 */
int g_typeSessionBeginRequest; /* 0x005255fc */
int g_typeSessionBeginResponse; /* 0x00525600 */
int g_typeSessionEndRequest; /* 0x00525604 */
int g_typeSessionEndResponse; /* 0x00525608 */
int g_typeAccountGetIDRequest; /* 0x0052560c */
int g_typeAccountGetIDResponse; /* 0x00525610 */
int g_typeAccountLoginRequest; /* 0x00525614 */
int g_typeAccountLoginResponse; /* 0x00525618 */
int g_typeAccountLogoutRequest; /* 0x0052561c */
int g_typeAccountLogoutResponse; /* 0x00525620 */
int g_typeAccountRegistrationRequest; /* 0x00525624 */
int g_typeAccountRegistrationResponse; /* 0x00525628 */
int g_typeAccountGetProfileRequest; /* 0x0052562c */
int g_typeAccountGetProfileResponse; /* 0x00525630 */
int g_typeAccountUpdateProfileRequest; /* 0x00525634 */
int g_typeAccountUpdateProfileResponse; /* 0x00525638 */
int g_typeAccountUpdatePasswordRequest; /* 0x0052563c */
int g_typeAccountUpdatePasswordResponse; /* 0x00525640 */
int g_typeAccountUpdateStatsRequest; /* 0x00525644 */
int g_typeAccountUpdateStatsResponse; /* 0x00525648 */
int g_typeAccountDeleteRequest; /* 0x0052564c */
int g_typeAccountDeleteResponse; /* 0x00525650 */
int g_typeAnonymousLoginRequest; /* 0x00525654 */
int g_typeAnonymousLoginResponse; /* 0x00525658 */
int g_typeCreateChannelRequest; /* 0x0052565c */
int g_typeCreateChannelResponse; /* 0x00525660 */
int g_typeCreateGameRequest; /* 0x00525664 */
int g_typeCreateGameResponse; /* 0x00525668 */
int g_typeCreateWorldRequest; /* 0x0052566c */
int g_typeCreateWorldResponse; /* 0x00525670 */
int g_typeJoinGameRequest; /* 0x00525674 */
int g_typeJoinGameResponse; /* 0x00525678 */
int g_typeJoinChannelRequest; /* 0x0052567c */
int g_typeJoinChannelResponse; /* 0x00525680 */
int g_typeGetWorldsRequest; /* 0x00525684 */
int g_typeSwitchSessionRequest; /* 0x00525688 */
int g_typeGameListRequest; /* 0x0052568c */
int g_typeGameListResponse; /* 0x00525690 */
int g_typeChannelListRequest; /* 0x00525694 */
int g_typeChannelListResponse; /* 0x00525698 */
int g_typeChannelPlayerListRequest; /* 0x0052569c */
int g_typeChannelPlayerListResponse; /* 0x005256a0 */
int g_typeGamePlayerListRequest; /* 0x005256a4 */
int g_typeGamePlayerListResponse; /* 0x005256a8 */
int g_typePlayerInfoRequest; /* 0x005256ac */
int g_typePlayerInfoResponse; /* 0x005256b0 */
int g_typeGameInfoRequest; /* 0x005256b4 */
int g_typeGameInfoResponse; /* 0x005256b8 */
int g_typeChannelInfoRequest; /* 0x005256bc */
int g_typeChannelInfoResponse; /* 0x005256c0 */
int g_typeFindWorldByNameRequest; /* 0x005256c4 */
int g_typeFindWorldByNameResponse; /* 0x005256c8 */
int g_typeFindPlayerRequest; /* 0x005256cc */
int g_typeFindPlayerResponse; /* 0x005256d0 */
int g_typeChatMessage; /* 0x005256d4 */
int g_typeChatForwardMessage; /* 0x005256d8 */
int g_typeBuddyListRequest; /* 0x005256dc */
int g_typeBuddyListResponse; /* 0x005256e0 */
int g_typeBuddyAddRequest; /* 0x005256e4 */
int g_typeBuddyAddResponse; /* 0x005256e8 */
int g_typeBuddyAddForwardRequest; /* 0x005256ec */
int g_typeBuddyAddForwardResponse; /* 0x005256f0 */
int g_typeBuddyRemoveRequest; /* 0x005256f4 */
int g_typeBuddyRemoveResponse; /* 0x005256f8 */
int g_typeBuddyAddConfirmRequest; /* 0x005256fc */
int g_typeBuddyAddConfirmResponse; /* 0x00525700 */
int g_typePolicyRequest; /* 0x00525704 */
int g_typePolicyResponse; /* 0x00525708 */
int g_typeUserStateUpdate; /* 0x0052570c */
int g_typeAnnouncementRequest; /* 0x00525710 */
int g_typeAllAnnouncementsRequest; /* 0x00525714 */
int g_typeAnnouncementResponse; /* 0x00525718 */
int g_typeSetGameListFilterRequest; /* 0x0052571c */
int g_typeSetGameListFilterResponse; /* 0x00525720 */
int g_typeClearGameListFilterRequest; /* 0x00525724 */
int g_typeClearGameListFilterResponse; /* 0x00525728 */
int g_typeGetGameListFilterRequest; /* 0x0052572c */
int g_typeGetGameListFilterResponse; /* 0x00525730 */
int g_typeGetMyIPRequest; /* 0x00525734 */
int g_typeGetMyIPResponse; /* 0x00525738 */
int g_typeVersionServerRequest; /* 0x0052573c */
int g_typeVersionServerResponse; /* 0x00525740 */
int g_typeCreateClanRequest; /* 0x00525744 */
int g_typeCreateClanResponse; /* 0x00525748 */
int g_typeDisbandClanRequest; /* 0x0052574c */
int g_typeDisbandClanResponse; /* 0x00525750 */
int g_typeGetClanByIDRequest; /* 0x00525754 */
int g_typeGetClanByIDResponse; /* 0x00525758 */
int g_typeGetClanByNameRequest; /* 0x0052575c */
int g_typeGetClanByNameResponse; /* 0x00525760 */
int g_typeTransferClanLeadershipRequest; /* 0x00525764 */
int g_typeTransferClanLeadershipResponse; /* 0x00525768 */
int g_typeInviteToClanRequest; /* 0x0052576c */
int g_typeInviteToClanResponse; /* 0x00525770 */
int g_typeRemoveFromClanRequest; /* 0x00525774 */
int g_typeRemoveFromClanResponse; /* 0x00525778 */
int g_typeAnswerClanInvitationRequest; /* 0x0052577c */
int g_typeAnswerClanInvitationResponse; /* 0x00525780 */
int g_typeCheckClanInvitationsRequest; /* 0x00525784 */
int g_typeCheckClanInvitationsResponse; /* 0x00525788 */
int g_typeClanInvitationsSentRequest; /* 0x0052578c */
int g_typeClanInvitationsSentResponse; /* 0x00525790 */
int g_typeRespondToClanInvitationRequest; /* 0x00525794 */
int g_typeRespondToClanInvitationResponse; /* 0x00525798 */
int g_typeRevokeClanInvitationRequest; /* 0x0052579c */
int g_typeRevokeClanInvitationResponse; /* 0x005257a0 */
int g_typeSendClanMessageRequest; /* 0x005257a4 */
int g_typeSendClanMessageResponse; /* 0x005257a8 */
int g_typeGetClanMessagesRequest; /* 0x005257ac */
int g_typeGetClanMessagesResponse; /* 0x005257b0 */
int g_typeModifyClanMessageRequest; /* 0x005257b4 */
int g_typeModifyClanMessageResponse; /* 0x005257b8 */
int g_typeAnswerClanChallengeRequest; /* 0x005257bc */
int g_typeAnswerClanChallengeResponse; /* 0x005257c0 */
int g_typeRevokeClanChallengeRequest; /* 0x005257c4 */
int g_typeRevokeClanChallengeResponse; /* 0x005257c8 */
int g_typeRequestClanChallengeRequest; /* 0x005257cc */
int g_typeRequestClanChallengeResponse; /* 0x005257d0 */
int g_typeConfirmClanChallengeRequest; /* 0x005257d4 */
int g_typeConfirmClanChallengeResponse; /* 0x005257d8 */
int g_typeMyClansRequest; /* 0x005257dc */
int g_typeMyClansResponse; /* 0x005257e0 */
int g_typeClanChallengesRequest; /* 0x005257e4 */
int g_typeClanChallengesResponse; /* 0x005257e8 */
int g_typeDeleteClanMessageRequest; /* 0x005257ec */
int g_typeDeleteClanMessageResponse; /* 0x005257f0 */
int g_typeMyClanMessagesRequest; /* 0x005257f4 */
int g_typeMyClanMessagesResponse; /* 0x005257f8 */
int g_typeUpdateClanLadderRequest; /* 0x005257fc */
int g_typeUpdateClanLadderResponse; /* 0x00525800 */
int g_typeUpdateClanStatsRequest; /* 0x00525804 */
int g_typeUpdateClanStatsResponse; /* 0x00525808 */
int g_typeGetWorldSecurityLevelRequest; /* 0x0052580c */
int g_typeGetWorldSecurityLevelResponse; /* 0x00525810 */
int g_typeSetLobbyFilterRequest; /* 0x00525814 */
int g_typeSetLobbyFilterResponse; /* 0x00525818 */
int g_typeLocationsRequest; /* 0x0052581c */
int g_typeLocationsResponse; /* 0x00525820 */
int g_typePickLocationRequest; /* 0x00525824 */
int g_typePickLocationResponse; /* 0x00525828 */
int g_typeIgnoreListRequest; /* 0x0052582c */
int g_typeIgnoreListResponse; /* 0x00525830 */
int g_typeLadderPositionRequest; /* 0x00525834 */
int g_typeLadderPositionResponse; /* 0x00525838 */
int g_typeLadderListRequest; /* 0x0052583c */
int g_typeLadderListResponse; /* 0x00525840 */
int g_typeIgnoreAddRequest; /* 0x00525844 */
int g_typeIgnoreAddResponse; /* 0x00525848 */
int g_typeKeyLookupRequest; /* 0x0052584c */
int g_typeKeyLookupResponse; /* 0x00525850 */
int g_typeServerNotice; /* 0x00525854 */
int g_typeTotalUsersRequest; /* 0x00525858 */
int g_typeTotalUsersResponse; /* 0x0052585c */
int g_typeTotalGamesRequest; /* 0x00525860 */
int g_typeTotalGamesResponse; /* 0x00525864 */
int g_typeUniverseListRequest; /* 0x00525868 */
int g_typeUniverseListResponse; /* 0x0052586c */
int g_typeTotalRankingsRequest; /* 0x00525870 */
int g_typeTotalRankingsResponse; /* 0x00525874 */
extern Callback g_onSystemMessage; /* 0x0041d384 */
extern Callback g_onSessionBeginResponse; /* 0x0041d388 */
extern Callback g_onSessionEndResponse; /* 0x0041d38c */
extern Callback g_onAccountGetIDResponse; /* 0x0041d390 */
extern Callback g_onAccountLoginResponse; /* 0x0041d394 */
extern Callback g_onAccountLogoutResponse; /* 0x0041d398 */
extern Callback g_onAccountRegistrationResponse; /* 0x0041d39c */
extern Callback g_onAccountUpdateProfileResponse; /* 0x0041d3a0 */
extern Callback g_onAccountUpdatePasswordResponse; /* 0x0041d3a4 */
extern Callback g_onAccountUpdateStatsResponse; /* 0x0041d3a8 */
extern Callback g_onAccountGetProfileResponse; /* 0x0041d3ac */
extern Callback g_onAccountDeleteResponse; /* 0x0041d3b0 */
extern Callback g_onAnonymousLoginResponse; /* 0x0041d3b4 */
extern Callback g_onChannelPlayerListResponse; /* 0x0041d3b8 */
extern Callback g_onGamePlayerListResponse; /* 0x0041d3bc */
extern Callback g_onCreateChannelResponse; /* 0x0041d3c0 */
extern Callback g_onCreateGameResponse; /* 0x0041d3c4 */
extern Callback g_onCreateWorldResponse; /* 0x0041d3c8 */
extern Callback g_onJoinGameResponse; /* 0x0041d3cc */
extern Callback g_onJoinChannelResponse; /* 0x0041d3d0 */
extern Callback g_onGameListResponse; /* 0x0041d3d4 */
extern Callback g_onChannelListResponse; /* 0x0041d3d8 */
extern Callback g_onPlayerInfoResponse; /* 0x0041d3dc */
extern Callback g_onGameInfoResponse; /* 0x0041d3e0 */
extern Callback g_onChannelInfoResponse; /* 0x0041d3e4 */
extern Callback g_onFindWorldByNameResponse; /* 0x0041d3e8 */
extern Callback g_onFindPlayerResponse; /* 0x0041d3ec */
extern Callback g_onChatForwardMessage; /* 0x0041d3f0 */
extern Callback g_onBuddyListResponse; /* 0x0041d3f4 */
extern Callback g_onBuddyAddResponse; /* 0x0041d3f8 */
extern Callback g_onBuddyRemoveResponse; /* 0x0041d3fc */
extern Callback g_onBuddyAddForwardRequest; /* 0x0041d400 */
extern Callback g_onBuddyAddConfirmResponse; /* 0x0041d404 */
extern Callback g_onPolicyResponse; /* 0x0041d408 */
extern Callback g_onAnnouncementResponse; /* 0x0041d40c */
extern Callback g_onSetGameListFilterResponse; /* 0x0041d410 */
extern Callback g_onClearGameListFilterResponse; /* 0x0041d414 */
extern Callback g_onGetGameListFilterResponse; /* 0x0041d418 */
extern Callback g_onVersionServerResponse; /* 0x0041d41c */
extern Callback g_onGetMyIPResponse; /* 0x0041d420 */
extern Callback g_onGetWorldSecurityLevelResponse; /* 0x0041d424 */
extern Callback g_onSetLobbyFilterResponse; /* 0x0041d428 */
extern Callback g_onLocationsResponse; /* 0x0041d42c */
extern Callback g_onPickLocationResponse; /* 0x0041d430 */
extern Callback g_onLadderPositionResponse; /* 0x0041d434 */
extern Callback g_onLadderListResponse; /* 0x0041d438 */
extern Callback g_onIgnoreAddResponse; /* 0x0041d43c */
extern Callback g_onKeyLookupResponse; /* 0x0041d440 */
extern Callback g_onServerNotice; /* 0x0041d444 */
extern Callback g_onTotalUsersResponse; /* 0x0041d448 */
extern Callback g_onTotalGamesResponse; /* 0x0041d44c */
extern Callback g_onUniverseListResponse; /* 0x0041d450 */
extern Callback g_onTotalRankingsResponse; /* 0x0041d454 */
Callback g_onCreateClanResponse; /* 0x00525878 */
Callback g_onDisbandClanResponse; /* 0x0052587c */
Callback g_onGetClanByNameResponse; /* 0x00525880 */
Callback g_onGetClanByIDResponse; /* 0x00525884 */
Callback g_onTransferClanLeadershipResponse; /* 0x00525888 */
Callback g_onInviteToClanResponse; /* 0x0052588c */
Callback g_onRemoveFromClanResponse; /* 0x00525890 */
Callback g_onAnswerClanInvitationResponse; /* 0x00525894 */
Callback g_onCheckClanInvitationsResponse; /* 0x00525898 */
Callback g_onClanInvitationsSentResponse; /* 0x0052589c */
Callback g_onRespondToClanInvitationResponse; /* 0x005258a0 */
Callback g_onRevokeClanInvitationResponse; /* 0x005258a4 */
Callback g_onGetClanMessagesResponse; /* 0x005258a8 */
Callback g_onModifyClanMessageResponse; /* 0x005258ac */
Callback g_onAnswerClanChallengeResponse; /* 0x005258b0 */
Callback g_onRevokeClanChallengeResponse; /* 0x005258b4 */
Callback g_onSendClanMessageResponse; /* 0x005258b8 */
Callback g_onRequestClanChallengeResponse; /* 0x005258bc */
Callback g_onConfirmClanChallengeResponse; /* 0x005258c0 */
Callback g_onClanChallengesResponse; /* 0x005258c4 */
Callback g_onMyClansResponse; /* 0x005258c8 */
Callback g_onDeleteClanMessageResponse; /* 0x005258cc */
Callback g_onMyClanMessagesResponse; /* 0x005258d0 */
Callback g_onUpdateClanLadderResponse; /* 0x005258d4 */
Callback g_onUpdateClanStatsResponse; /* 0x005258d8 */
Callback g_onIgnoreListResponse; /* 0x005258dc */

int OnWorldReport(int connection, int context, int from, WorldReport *message); /* 0x003aabe0 */
int OnPlayerReport(int connection, int context, int from, PlayerReport *message); /* 0x003aabe8 */
int OnEndGameReport(int connection, int context, int from, EndGameReport *message); /* 0x003aabf0 */
int OnSessionBeginRequest(int connection, int context, int from, SessionBeginRequest *message); /* 0x003aabf8 */
int OnSessionBeginResponse(int connection, int context, int from, SessionBeginResponse *message); /* 0x003aac00 */
int OnSessionEndRequest(int connection, int context, int from, SessionEndRequest *message); /* 0x003aac88 */
int OnSessionEndResponse(int connection, int context, int from, SessionEndResponse *message); /* 0x003aac90 */
int OnAccountLoginRequest(int connection, int context, int from, AccountLoginRequest *message); /* 0x003aacd8 */
int OnAccountLoginResponse(int connection, int context, int from, AccountLoginResponse *message); /* 0x003aace0 */
int OnAccountRegistrationRequest(int connection, int context, int from, AccountRegistrationRequest *message); /* 0x003aad98 */
int OnAccountRegistrationResponse(int connection, int context, int from, AccountRegistrationResponse *message); /* 0x003aada0 */
int OnAccountGetProfileRequest(int connection, int context, int from, AccountGetProfileRequest *message); /* 0x003aadd0 */
int OnAccountGetProfileResponse(int connection, int context, int from, AccountGetProfileResponse *message); /* 0x003aadd8 */
int OnAccountUpdateProfileRequest(int connection, int context, int from, AccountUpdateProfileRequest *message); /* 0x003aae08 */
int OnAccountUpdateProfileResponse(int connection, int context, int from, AccountUpdateProfileResponse *message); /* 0x003aae10 */
int OnAccountUpdatePasswordRequest(int connection, int context, int from, AccountUpdatePasswordRequest *message); /* 0x003aae40 */
int OnAccountUpdatePasswordResponse(int connection, int context, int from, AccountUpdatePasswordResponse *message); /* 0x003aae48 */
int OnAccountUpdateStatsRequest(int connection, int context, int from, AccountUpdateStatsRequest *message); /* 0x003aae78 */
int OnAccountUpdateStatsResponse(int connection, int context, int from, AccountUpdateStatsResponse *message); /* 0x003aae80 */
int OnAccountDeleteRequest(int connection, int context, int from, AccountDeleteRequest *message); /* 0x003abae8 */
int OnAccountDeleteResponse(int connection, int context, int from, AccountDeleteResponse *message); /* 0x003abaf0 */
int OnAccountLogoutRequest(int connection, int context, int from, AccountLogoutRequest *message); /* 0x003aad60 */
int OnAccountLogoutResponse(int connection, int context, int from, AccountLogoutResponse *message); /* 0x003aad68 */
int OnAccountGetIDRequest(int connection, int context, int from, AccountGetIDRequest *message); /* 0x003abb20 */
int OnAccountGetIDResponse(int connection, int context, int from, AccountGetIDResponse *message); /* 0x003abb28 */
int OnAnonymousLoginRequest(int connection, int context, int from, AnonymousLoginRequest *message); /* 0x003aaeb0 */
int OnAnonymousLoginResponse(int connection, int context, int from, AnonymousLoginResponse *message); /* 0x003aaeb8 */
int OnGetMyIPRequest(int connection, int context, int from, GetMyIPRequest *message); /* 0x003aba08 */
int OnGetMyIPResponse(int connection, int context, int from, GetMyIPResponse *message); /* 0x003aba10 */
int OnCreateChannelRequest(int connection, int context, int from, CreateChannelRequest *message); /* 0x003aaee8 */
int OnCreateChannelResponse(int connection, int context, int from, CreateChannelResponse *message); /* 0x003aaef0 */
int OnCreateGameRequest(int connection, int context, int from, CreateGameRequest *message); /* 0x003aaf20 */
int OnCreateGameResponse(int connection, int context, int from, CreateGameResponse *message); /* 0x003aaf28 */
int OnCreateWorldRequest(int connection, int context, int from, CreateWorldRequest *message); /* 0x003aaf58 */
int OnCreateWorldResponse(int connection, int context, int from, CreateWorldResponse *message); /* 0x003aaf60 */
int OnJoinGameRequest(int connection, int context, int from, JoinGameRequest *message); /* 0x003aaf90 */
int OnJoinGameResponse(int connection, int context, int from, JoinGameResponse *message); /* 0x003aaf98 */
int OnJoinChannelRequest(int connection, int context, int from, JoinChannelRequest *message); /* 0x003aafc8 */
int OnJoinChannelResponse(int connection, int context, int from, JoinChannelResponse *message); /* 0x003aafd0 */
int OnGetWorldsRequest(int connection, int context, int from, GetWorldsRequest *message); /* 0x003ab000 */
int OnSwitchSessionRequest(int connection, int context, int from, SwitchSessionRequest *message); /* 0x003ab008 */
int OnGameListRequest(int connection, int context, int from, GameListRequest *message); /* 0x003ab010 */
int OnGameListResponse(int connection, int context, int from, GameListResponse *message); /* 0x003ab018 */
int OnChannelListRequest(int connection, int context, int from, ChannelListRequest *message); /* 0x003ab048 */
int OnChannelListResponse(int connection, int context, int from, ChannelListResponse *message); /* 0x003ab050 */
int OnChannelPlayerListRequest(int connection, int context, int from, ChannelPlayerListRequest *message); /* 0x003ab080 */
int OnChannelPlayerListResponse(int connection, int context, int from, ChannelPlayerListResponse *message); /* 0x003ab088 */
int OnGamePlayerListRequest(int connection, int context, int from, GamePlayerListRequest *message); /* 0x003ab0b8 */
int OnGamePlayerListResponse(int connection, int context, int from, GamePlayerListResponse *message); /* 0x003ab0c0 */
int OnPlayerInfoRequest(int connection, int context, int from, PlayerInfoRequest *message); /* 0x003ab0f0 */
int OnPlayerInfoResponse(int connection, int context, int from, PlayerInfoResponse *message); /* 0x003ab0f8 */
int OnGameInfoRequest(int connection, int context, int from, GameInfoRequest *message); /* 0x003ab128 */
int OnGameInfoResponse(int connection, int context, int from, GameInfoResponse *message); /* 0x003ab130 */
int OnChannelInfoRequest(int connection, int context, int from, ChannelInfoRequest *message); /* 0x003ab160 */
int OnChannelInfoResponse(int connection, int context, int from, ChannelInfoResponse *message); /* 0x003ab168 */
int OnFindWorldByNameRequest(int connection, int context, int from, FindWorldByNameRequest *message); /* 0x003ab198 */
int OnFindWorldByNameResponse(int connection, int context, int from, FindWorldByNameResponse *message); /* 0x003ab1a0 */
int OnFindPlayerRequest(int connection, int context, int from, FindPlayerRequest *message); /* 0x003ab1d0 */
int OnFindPlayerResponse(int connection, int context, int from, FindPlayerResponse *message); /* 0x003ab1d8 */
int OnChatMessage(int connection, int context, int from, ChatMessage *message); /* 0x003ab218 */
int OnChatForwardMessage(int connection, int context, int from, ChatForwardMessage *message); /* 0x003ab220 */
int OnBuddyListRequest(int connection, int context, int from, BuddyListRequest *message); /* 0x003ab250 */
int OnBuddyListResponse(int connection, int context, int from, BuddyListResponse *message); /* 0x003ab258 */
int OnBuddyAddRequest(int connection, int context, int from, BuddyAddRequest *message); /* 0x003ab288 */
int OnBuddyAddResponse(int connection, int context, int from, BuddyAddResponse *message); /* 0x003ab290 */
int OnBuddyRemoveRequest(int connection, int context, int from, BuddyRemoveRequest *message); /* 0x003ab2c0 */
int OnBuddyRemoveResponse(int connection, int context, int from, BuddyRemoveResponse *message); /* 0x003ab2c8 */
int OnBuddyAddConfirmRequest(int connection, int context, int from, BuddyAddConfirmRequest *message); /* 0x003ab2f8 */
int OnBuddyAddConfirmResponse(int connection, int context, int from, BuddyAddConfirmResponse *message); /* 0x003ab300 */
int OnBuddyAddForwardRequest(int connection, int context, int from, BuddyAddForwardRequest *message); /* 0x003ab330 */
int OnBuddyAddForwardResponse(int connection, int context, int from, BuddyAddForwardResponse *message); /* 0x003ab360 */
int OnPolicyRequest(int connection, int context, int from, PolicyRequest *message); /* 0x003ab368 */
int OnPolicyResponse(int connection, int context, int from, PolicyResponse *message); /* 0x003ab370 */
int OnUserStateUpdate(int connection, int context, int from, UserStateUpdate *message); /* 0x003ab3a0 */
int OnSystemMessage(int connection, int context, int from, SystemMessage *message); /* 0x003aabb0 */
int OnAnnouncementRequest(int connection, int context, int from, AnnouncementRequest *message); /* 0x003ab3a8 */
int OnAllAnnouncementsRequest(int connection, int context, int from, AllAnnouncementsRequest *message); /* 0x003ab3b0 */
int OnAnnouncementResponse(int connection, int context, int from, AnnouncementResponse *message); /* 0x003ab3b8 */
int OnSetGameListFilterRequest(int connection, int context, int from, SetGameListFilterRequest *message); /* 0x003ab3e8 */
int OnSetGameListFilterResponse(int connection, int context, int from, SetGameListFilterResponse *message); /* 0x003ab3f0 */
int OnClearGameListFilterRequest(int connection, int context, int from, ClearGameListFilterRequest *message); /* 0x003ab420 */
int OnClearGameListFilterResponse(int connection, int context, int from, ClearGameListFilterResponse *message); /* 0x003ab428 */
int OnGetGameListFilterRequest(int connection, int context, int from, GetGameListFilterRequest *message); /* 0x003ab458 */
int OnGetGameListFilterResponse(int connection, int context, int from, GetGameListFilterResponse *message); /* 0x003ab460 */
int OnCreateClanRequest(int connection, int context, int from, CreateClanRequest *message); /* 0x003ab490 */
int OnCreateClanResponse(int connection, int context, int from, CreateClanResponse *message); /* 0x003ab498 */
int OnDisbandClanRequest(int connection, int context, int from, DisbandClanRequest *message); /* 0x003ab4c8 */
int OnDisbandClanResponse(int connection, int context, int from, DisbandClanResponse *message); /* 0x003ab4d0 */
int OnGetClanByIDRequest(int connection, int context, int from, GetClanByIDRequest *message); /* 0x003ab500 */
int OnGetClanByIDResponse(int connection, int context, int from, GetClanByIDResponse *message); /* 0x003ab508 */
int OnGetClanByNameRequest(int connection, int context, int from, GetClanByNameRequest *message); /* 0x003ab538 */
int OnGetClanByNameResponse(int connection, int context, int from, GetClanByNameResponse *message); /* 0x003ab540 */
int OnTransferClanLeadershipRequest(int connection, int context, int from, TransferClanLeadershipRequest *message); /* 0x003ab570 */
int OnTransferClanLeadershipResponse(int connection, int context, int from, TransferClanLeadershipResponse *message); /* 0x003ab578 */
int OnInviteToClanRequest(int connection, int context, int from, InviteToClanRequest *message); /* 0x003ab5a8 */
int OnInviteToClanResponse(int connection, int context, int from, InviteToClanResponse *message); /* 0x003ab5b0 */
int OnRemoveFromClanRequest(int connection, int context, int from, RemoveFromClanRequest *message); /* 0x003ab5e0 */
int OnRemoveFromClanResponse(int connection, int context, int from, RemoveFromClanResponse *message); /* 0x003ab5e8 */
int OnAnswerClanInvitationRequest(int connection, int context, int from, AnswerClanInvitationRequest *message); /* 0x003ab618 */
int OnAnswerClanInvitationResponse(int connection, int context, int from, AnswerClanInvitationResponse *message); /* 0x003ab620 */
int OnCheckClanInvitationsRequest(int connection, int context, int from, CheckClanInvitationsRequest *message); /* 0x003ab650 */
int OnCheckClanInvitationsResponse(int connection, int context, int from, CheckClanInvitationsResponse *message); /* 0x003ab658 */
int OnRespondToClanInvitationRequest(int connection, int context, int from, RespondToClanInvitationRequest *message); /* 0x003ab6c0 */
int OnRespondToClanInvitationResponse(int connection, int context, int from, RespondToClanInvitationResponse *message); /* 0x003ab6c8 */
int OnRevokeClanInvitationRequest(int connection, int context, int from, RevokeClanInvitationRequest *message); /* 0x003ab6f8 */
int OnRevokeClanInvitationResponse(int connection, int context, int from, RevokeClanInvitationResponse *message); /* 0x003ab700 */
int OnSendClanMessageRequest(int connection, int context, int from, SendClanMessageRequest *message); /* 0x003ab730 */
int OnSendClanMessageResponse(int connection, int context, int from, SendClanMessageResponse *message); /* 0x003ab738 */
int OnGetClanMessagesRequest(int connection, int context, int from, GetClanMessagesRequest *message); /* 0x003ab768 */
int OnGetClanMessagesResponse(int connection, int context, int from, GetClanMessagesResponse *message); /* 0x003ab770 */
int OnModifyClanMessageRequest(int connection, int context, int from, ModifyClanMessageRequest *message); /* 0x003ab7a0 */
int OnModifyClanMessageResponse(int connection, int context, int from, ModifyClanMessageResponse *message); /* 0x003ab7a8 */
int OnAnswerClanChallengeRequest(int connection, int context, int from, AnswerClanChallengeRequest *message); /* 0x003ab7d8 */
int OnAnswerClanChallengeResponse(int connection, int context, int from, AnswerClanChallengeResponse *message); /* 0x003ab7e0 */
int OnRevokeClanChallengeRequest(int connection, int context, int from, RevokeClanChallengeRequest *message); /* 0x003ab810 */
int OnRevokeClanChallengeResponse(int connection, int context, int from, RevokeClanChallengeResponse *message); /* 0x003ab818 */
int OnRequestClanChallengeRequest(int connection, int context, int from, RequestClanChallengeRequest *message); /* 0x003ab848 */
int OnRequestClanChallengeResponse(int connection, int context, int from, RequestClanChallengeResponse *message); /* 0x003ab850 */
int OnConfirmClanChallengeRequest(int connection, int context, int from, ConfirmClanChallengeRequest *message); /* 0x003ab880 */
int OnConfirmClanChallengeResponse(int connection, int context, int from, ConfirmClanChallengeResponse *message); /* 0x003ab888 */
int OnUpdateClanLadderRequest(int connection, int context, int from, UpdateClanLadderRequest *message); /* 0x003ab998 */
int OnUpdateClanLadderResponse(int connection, int context, int from, UpdateClanLadderResponse *message); /* 0x003ab9a0 */
int OnClanInvitationsSentRequest(int connection, int context, int from, ClanInvitationsSentRequest *message); /* 0x003ab688 */
int OnClanInvitationsSentResponse(int connection, int context, int from, ClanInvitationsSentResponse *message); /* 0x003ab690 */
int OnMyClansRequest(int connection, int context, int from, MyClansRequest *message); /* 0x003ab8b8 */
int OnMyClansResponse(int connection, int context, int from, MyClansResponse *message); /* 0x003ab8c0 */
int OnMyClanMessagesRequest(int connection, int context, int from, MyClanMessagesRequest *message); /* 0x003ab960 */
int OnMyClanMessagesResponse(int connection, int context, int from, MyClanMessagesResponse *message); /* 0x003ab968 */
int OnDeleteClanMessageRequest(int connection, int context, int from, DeleteClanMessageRequest *message); /* 0x003ab928 */
int OnDeleteClanMessageResponse(int connection, int context, int from, DeleteClanMessageResponse *message); /* 0x003ab930 */
int OnClanChallengesRequest(int connection, int context, int from, ClanChallengesRequest *message); /* 0x003ab8f0 */
int OnClanChallengesResponse(int connection, int context, int from, ClanChallengesResponse *message); /* 0x003ab8f8 */
int OnUpdateClanStatsRequest(int connection, int context, int from, UpdateClanStatsRequest *message); /* 0x003ab9d0 */
int OnUpdateClanStatsResponse(int connection, int context, int from, UpdateClanStatsResponse *message); /* 0x003ab9d8 */
int OnVersionServerRequest(int connection, int context, int from, VersionServerRequest *message); /* 0x003aba40 */
int OnVersionServerResponse(int connection, int context, int from, VersionServerResponse *message); /* 0x003aba48 */
int OnGetWorldSecurityLevelRequest(int connection, int context, int from, GetWorldSecurityLevelRequest *message); /* 0x003aba78 */
int OnGetWorldSecurityLevelResponse(int connection, int context, int from, GetWorldSecurityLevelResponse *message); /* 0x003aba80 */
int OnSetLobbyFilterRequest(int connection, int context, int from, SetLobbyFilterRequest *message); /* 0x003abab0 */
int OnSetLobbyFilterResponse(int connection, int context, int from, SetLobbyFilterResponse *message); /* 0x003abab8 */
int OnLocationsRequest(int connection, int context, int from, LocationsRequest *message); /* 0x003abb58 */
int OnLocationsResponse(int connection, int context, int from, LocationsResponse *message); /* 0x003abb60 */
int OnPickLocationRequest(int connection, int context, int from, PickLocationRequest *message); /* 0x003abb90 */
int OnPickLocationResponse(int connection, int context, int from, PickLocationResponse *message); /* 0x003abb98 */
int OnIgnoreListRequest(int connection, int context, int from, IgnoreListRequest *message); /* 0x003abbc8 */
int OnIgnoreListResponse(int connection, int context, int from, IgnoreListResponse *message); /* 0x003abbd0 */
int OnLadderPositionRequest(int connection, int context, int from, LadderPositionRequest *message); /* 0x003abc00 */
int OnLadderPositionResponse(int connection, int context, int from, LadderPositionResponse *message); /* 0x003abc08 */
int OnLadderListRequest(int connection, int context, int from, LadderListRequest *message); /* 0x003abc38 */
int OnLadderListResponse(int connection, int context, int from, LadderListResponse *message); /* 0x003abc40 */
int OnIgnoreAddRequest(int connection, int context, int from, IgnoreAddRequest *message); /* 0x003abc70 */
int OnIgnoreAddResponse(int connection, int context, int from, IgnoreAddResponse *message); /* 0x003abc78 */
int OnKeyLookupRequest(int connection, int context, int from, KeyLookupRequest *message); /* 0x003abca8 */
int OnKeyLookupResponse(int connection, int context, int from, KeyLookupResponse *message); /* 0x003abcb0 */
int OnServerNotice(int connection, int context, int from, ServerNotice *message); /* 0x003abce0 */
int OnTotalUsersRequest(int connection, int context, int from, TotalUsersRequest *message); /* 0x003abd10 */
int OnTotalUsersResponse(int connection, int context, int from, TotalUsersResponse *message); /* 0x003abd18 */
int OnTotalGamesRequest(int connection, int context, int from, TotalGamesRequest *message); /* 0x003abd48 */
int OnTotalGamesResponse(int connection, int context, int from, TotalGamesResponse *message); /* 0x003abd50 */
int OnUniverseListRequest(int connection, int context, int from, UniverseListRequest *message); /* 0x003abd80 */
int OnUniverseListResponse(int connection, int context, int from, UniverseListResponse *message); /* 0x003abd88 */
int OnTotalRankingsRequest(int connection, int context, int from, TotalRankingsRequest *message); /* 0x003abdb8 */
int OnTotalRankingsResponse(int connection, int context, int from, TotalRankingsResponse *message); /* 0x003abdc0 */

/* 0x003a5ae8 (20632 B) describes every message of the library */
int MediusRegisterMessages(void)
{
    SystemMessage systemMessage;
    WorldReport worldReport;
    PlayerReport playerReport;
    EndGameReport endGameReport;
    SessionBeginRequest sessionBeginRequest;
    SessionBeginResponse sessionBeginResponse;
    SessionEndRequest sessionEndRequest;
    SessionEndResponse sessionEndResponse;
    AccountGetProfileRequest accountGetProfileRequest;
    AccountGetProfileResponse accountGetProfileResponse;
    AccountLoginRequest accountLoginRequest;
    AccountLoginResponse loginResponse;
    AccountRegistrationRequest accountRegistrationRequest;
    AccountRegistrationResponse accountRegistrationResponse;
    AccountUpdateProfileRequest accountUpdateProfileRequest;
    AccountUpdatePasswordRequest accountUpdatePasswordRequest;
    AccountUpdateStatsRequest accountUpdateStatsRequest;
    AccountDeleteRequest accountDeleteRequest;
    AccountLogoutRequest accountLogoutRequest;
    AccountUpdateProfileResponse statusResponse;
    AnonymousLoginRequest anonymousLoginRequest;
    ChannelPlayerListRequest channelPlayerListRequest;
    ChannelPlayerListResponse channelPlayerListResponse;
    GamePlayerListRequest gamePlayerListRequest;
    GamePlayerListResponse gamePlayerListResponse;
    CreateChannelRequest createChannelRequest;
    CreateChannelResponse createChannelResponse;
    CreateGameRequest createGameRequest;
    CreateGameResponse createGameResponse;
    CreateWorldRequest createWorldRequest;
    CreateWorldResponse createWorldResponse;
    JoinGameRequest joinGameRequest;
    JoinGameResponse joinGameResponse;
    JoinChannelRequest joinChannelRequest;
    JoinChannelResponse joinChannelResponse;
    GetWorldsRequest getWorldsRequest;
    SwitchSessionRequest switchSessionRequest;
    GameListRequest gameListRequest;
    GameListResponse gameListResponse;
    ChannelListRequest channelListRequest;
    ChannelListResponse channelListResponse;
    PlayerInfoRequest playerInfoRequest;
    PlayerInfoResponse playerInfoResponse;
    GameInfoRequest gameInfoRequest;
    GameInfoResponse gameInfoResponse;
    ChannelInfoRequest channelInfoRequest;
    ChannelInfoResponse channelInfoResponse;
    FindWorldByNameRequest findWorldByNameRequest;
    FindWorldByNameResponse findWorldByNameResponse;
    FindPlayerRequest findPlayerRequest;
    FindPlayerResponse findPlayerResponse;
    ChatMessage chatMessage;
    ChatForwardMessage chatForwardMessage;
    BuddyListRequest buddyListRequest;
    BuddyListResponse buddyListResponse;
    BuddyAddRequest buddyAddRequest;
    BuddyAddResponse buddyAddResponse;
    BuddyRemoveRequest buddyRemoveRequest;
    BuddyRemoveResponse buddyRemoveResponse;
    BuddyAddConfirmRequest buddyAddConfirmRequest;
    BuddyAddConfirmResponse buddyAddConfirmResponse;
    BuddyAddForwardRequest buddyAddForwardRequest;
    BuddyAddForwardResponse buddyAddForwardResponse;
    PolicyRequest policyRequest;
    PolicyResponse policyResponse;
    UserStateUpdate userStateUpdate;
    AnnouncementRequest announcementRequest;
    AllAnnouncementsRequest allAnnouncementsRequest;
    AnnouncementResponse announcementResponse;
    SetGameListFilterRequest setGameListFilterRequest;
    SetGameListFilterResponse setGameListFilterResponse;
    ClearGameListFilterRequest clearGameListFilterRequest;
    ClearGameListFilterResponse clearGameListFilterResponse;
    GetGameListFilterRequest getGameListFilterRequest;
    GetGameListFilterResponse getGameListFilterResponse;
    GetMyIPRequest getMyIPRequest;
    GetMyIPResponse getMyIPResponse;
    CreateClanRequest createClanRequest;
    CreateClanResponse createClanResponse;
    DisbandClanRequest disbandClanRequest;
    DisbandClanResponse disbandClanResponse;
    GetClanByIDRequest getClanByIDRequest;
    GetClanByIDResponse getClanByIDResponse;
    GetClanByNameRequest getClanByNameRequest;
    GetClanByNameResponse getClanByNameResponse;
    TransferClanLeadershipRequest transferClanLeadershipRequest;
    TransferClanLeadershipResponse transferClanLeadershipResponse;
    InviteToClanRequest inviteToClanRequest;
    InviteToClanResponse inviteToClanResponse;
    RemoveFromClanRequest removeFromClanRequest;
    RemoveFromClanResponse removeFromClanResponse;
    AnswerClanInvitationRequest answerClanInvitationRequest;
    AnswerClanInvitationResponse answerClanInvitationResponse;
    CheckClanInvitationsRequest checkClanInvitationsRequest;
    CheckClanInvitationsResponse checkClanInvitationsResponse;
    RespondToClanInvitationRequest respondToClanInvitationRequest;
    RespondToClanInvitationResponse respondToClanInvitationResponse;
    RevokeClanInvitationRequest revokeClanInvitationRequest;
    RevokeClanInvitationResponse revokeClanInvitationResponse;
    SendClanMessageRequest sendClanMessageRequest;
    SendClanMessageResponse sendClanMessageResponse;
    GetClanMessagesRequest getClanMessagesRequest;
    GetClanMessagesResponse getClanMessagesResponse;
    ModifyClanMessageRequest modifyClanMessageRequest;
    ModifyClanMessageResponse modifyClanMessageResponse;
    AnswerClanChallengeRequest answerClanChallengeRequest;
    AnswerClanChallengeResponse answerClanChallengeResponse;
    RevokeClanChallengeRequest revokeClanChallengeRequest;
    RevokeClanChallengeResponse revokeClanChallengeResponse;
    RequestClanChallengeRequest requestClanChallengeRequest;
    RequestClanChallengeResponse requestClanChallengeResponse;
    ConfirmClanChallengeRequest confirmClanChallengeRequest;
    ConfirmClanChallengeResponse confirmClanChallengeResponse;
    UpdateClanLadderRequest updateClanLadderRequest;
    UpdateClanLadderResponse updateClanLadderResponse;
    ClanInvitationsSentRequest clanInvitationsSentRequest;
    ClanInvitationsSentResponse clanInvitationsSentResponse;
    MyClansRequest myClansRequest;
    MyClansResponse myClansResponse;
    MyClanMessagesRequest myClanMessagesRequest;
    MyClanMessagesResponse myClanMessagesResponse;
    DeleteClanMessageRequest deleteClanMessageRequest;
    DeleteClanMessageResponse deleteClanMessageResponse;
    UpdateClanStatsRequest updateClanStatsRequest;
    UpdateClanStatsResponse updateClanStatsResponse;
    ClanChallengesRequest clanChallengesRequest;
    ClanChallengesResponse clanChallengesResponse;
    VersionServerRequest versionServerRequest;
    VersionServerResponse versionServerResponse;
    GetWorldSecurityLevelRequest getWorldSecurityLevelRequest;
    GetWorldSecurityLevelResponse getWorldSecurityLevelResponse;
    SetLobbyFilterRequest setLobbyFilterRequest;
    SetLobbyFilterResponse setLobbyFilterResponse;
    AccountGetIDRequest accountGetIDRequest;
    AccountGetIDResponse accountGetIDResponse;
    LocationsRequest locationsRequest;
    LocationsResponse locationsResponse;
    PickLocationRequest pickLocationRequest;
    PickLocationResponse pickLocationResponse;
    IgnoreListRequest ignoreListRequest;
    IgnoreListResponse ignoreListResponse;
    LadderPositionRequest ladderPositionRequest;
    LadderPositionResponse ladderPositionResponse;
    LadderListRequest ladderListRequest;
    LadderListResponse ladderListResponse;
    IgnoreAddRequest ignoreAddRequest;
    IgnoreAddResponse ignoreAddResponse;
    KeyLookupRequest keyLookupRequest;
    KeyLookupResponse keyLookupResponse;
    ServerNotice serverNotice;
    TotalUsersRequest totalUsersRequest;
    TotalUsersResponse totalUsersResponse;
    TotalGamesRequest totalGamesRequest;
    TotalGamesResponse totalGamesResponse;
    TotalRankingsRequest totalRankingsRequest;
    TotalRankingsResponse totalRankingsResponse;
    UniverseListRequest universeListRequest;
    UniverseListResponse universeListResponse;

    MsgTypeBegin();
    FIELD(worldReport, sessionKey, 1, 17);
    FIELD(worldReport, worldID, 4, 1);
    FIELD(worldReport, playerCount, 4, 1);
    FIELD(worldReport, gameName, 1, 64);
    FIELD(worldReport, gameStats, 1, 256);
    FIELD(worldReport, minPlayers, 4, 1);
    FIELD(worldReport, maxPlayers, 4, 1);
    FIELD(worldReport, gameLevel, 4, 1);
    FIELD(worldReport, playerSkill, 4, 1);
    FIELD(worldReport, rulesSet, 4, 1);
    FIELD(worldReport, genericField1, 4, 1);
    FIELD(worldReport, genericField2, 4, 1);
    FIELD(worldReport, genericField3, 4, 1);
    FIELD(worldReport, worldStatus, 4, 1);
    MsgTypeEnd(&g_typeWorldReport, 1, OnWorldReport);

    MsgTypeBegin();
    FIELD(playerReport, sessionKey, 1, 17);
    FIELD(playerReport, worldID, 4, 1);
    FIELD(playerReport, stats, 1, 256);
    MsgTypeEnd(&g_typePlayerReport, 1, OnPlayerReport);

    MsgTypeBegin();
    FIELD(endGameReport, sessionKey, 1, 17);
    FIELD(endGameReport, worldID, 4, 1);
    FIELD(endGameReport, winningTeam, 1, 64);
    FIELD(endGameReport, winningPlayer, 1, 32);
    FIELD(endGameReport, finalScore, 4, 1);
    MsgTypeEnd(&g_typeEndGameReport, 1, OnEndGameReport);

    MsgTypeBegin();
    FIELD(sessionBeginRequest, messageID, 1, 21);
    FIELD(sessionBeginRequest, connectionClass, 4, 1);
    MsgTypeEnd(&g_typeSessionBeginRequest, 1, OnSessionBeginRequest);

    MsgTypeBegin();
    FIELD(sessionBeginResponse, messageID, 1, 21);
    FIELD(sessionBeginResponse, status, 4, 1);
    FIELD(sessionBeginResponse, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeSessionBeginResponse, 1, OnSessionBeginResponse);

    MsgTypeBegin();
    FIELD(sessionEndRequest, messageID, 1, 21);
    FIELD(sessionEndRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeSessionEndRequest, 1, OnSessionEndRequest);

    MsgTypeBegin();
    FIELD(sessionEndResponse, messageID, 1, 21);
    FIELD(sessionEndResponse, status, 4, 1);
    MsgTypeEnd(&g_typeSessionEndResponse, 1, OnSessionEndResponse);

    MsgTypeBegin();
    FIELD(accountLoginRequest, messageID, 1, 21);
    FIELD(accountLoginRequest, sessionKey, 1, 17);
    FIELD(accountLoginRequest, username, 1, 32);
    FIELD(accountLoginRequest, password, 1, 32);
    MsgTypeEnd(&g_typeAccountLoginRequest, 1, OnAccountLoginRequest);

    MsgTypeBegin();
    FIELD(loginResponse, messageID, 1, 21);
    FIELD(loginResponse, status, 4, 1);
    FIELD(loginResponse, accountID, 4, 1);
    FIELD(loginResponse, accountType, 4, 1);
    FIELD(loginResponse, worldID, 4, 1);
    FIELD(loginResponse, connectInfo.type, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[0].type, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[0].name, 16, 16);
    FIELD(loginResponse, connectInfo.addressList.address[0].port, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[1].type, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[1].name, 16, 16);
    FIELD(loginResponse, connectInfo.addressList.address[1].port, 4, 1);
    FIELD(loginResponse, connectInfo.worldID, 4, 1);
    FIELD(loginResponse, connectInfo.serverKey, 4, 16);
    FIELD(loginResponse, connectInfo.sessionKey, 1, 17);
    FIELD(loginResponse, connectInfo.accessKey, 1, 17);
    MsgTypeEnd(&g_typeAccountLoginResponse, 1, OnAccountLoginResponse);

    MsgTypeBegin();
    FIELD(accountRegistrationRequest, messageID, 1, 21);
    FIELD(accountRegistrationRequest, sessionKey, 1, 17);
    FIELD(accountRegistrationRequest, accountType, 4, 1);
    FIELD(accountRegistrationRequest, accountName, 1, 32);
    FIELD(accountRegistrationRequest, password, 1, 32);
    MsgTypeEnd(&g_typeAccountRegistrationRequest, 1, OnAccountRegistrationRequest);

    MsgTypeBegin();
    FIELD(accountRegistrationResponse, messageID, 1, 21);
    FIELD(accountRegistrationResponse, status, 4, 1);
    FIELD(accountRegistrationResponse, accountID, 4, 1);
    MsgTypeEnd(&g_typeAccountRegistrationResponse, 1, OnAccountRegistrationResponse);

    MsgTypeBegin();
    FIELD(accountGetProfileRequest, messageID, 1, 21);
    FIELD(accountGetProfileRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeAccountGetProfileRequest, 1, OnAccountGetProfileRequest);

    MsgTypeBegin();
    FIELD(accountGetProfileResponse, messageID, 1, 21);
    FIELD(accountGetProfileResponse, status, 4, 1);
    FIELD(accountGetProfileResponse, accountID, 4, 1);
    FIELD(accountGetProfileResponse, age, 2, 1);
    FIELD(accountGetProfileResponse, gender, 2, 1);
    FIELD(accountGetProfileResponse, area, 2, 1);
    FIELD(accountGetProfileResponse, firstName, 1, 32);
    FIELD(accountGetProfileResponse, lastName, 1, 32);
    FIELD(accountGetProfileResponse, street1, 1, 32);
    FIELD(accountGetProfileResponse, street2, 1, 32);
    FIELD(accountGetProfileResponse, city, 1, 32);
    FIELD(accountGetProfileResponse, stateName, 1, 32);
    FIELD(accountGetProfileResponse, country, 1, 32);
    FIELD(accountGetProfileResponse, state, 1, 3);
    FIELD(accountGetProfileResponse, zipCode, 1, 32);
    FIELD(accountGetProfileResponse, phone, 1, 32);
    FIELD(accountGetProfileResponse, email, 1, 16);
    FIELD(accountGetProfileResponse, extra, 1, 80);
    MsgTypeEnd(&g_typeAccountGetProfileResponse, 1, OnAccountGetProfileResponse);

    MsgTypeBegin();
    FIELD(accountUpdateProfileRequest, messageID, 1, 21);
    FIELD(accountUpdateProfileRequest, sessionKey, 1, 17);
    FIELD(accountUpdateProfileRequest, age, 2, 1);
    FIELD(accountUpdateProfileRequest, gender, 2, 1);
    FIELD(accountUpdateProfileRequest, area, 2, 1);
    FIELD(accountUpdateProfileRequest, firstName, 1, 32);
    FIELD(accountUpdateProfileRequest, lastName, 1, 32);
    FIELD(accountUpdateProfileRequest, street1, 1, 32);
    FIELD(accountUpdateProfileRequest, street2, 1, 32);
    FIELD(accountUpdateProfileRequest, city, 1, 32);
    FIELD(accountUpdateProfileRequest, stateName, 1, 32);
    FIELD(accountUpdateProfileRequest, country, 1, 32);
    FIELD(accountUpdateProfileRequest, state, 1, 3);
    FIELD(accountUpdateProfileRequest, zipCode, 1, 32);
    FIELD(accountUpdateProfileRequest, phone, 1, 32);
    FIELD(accountUpdateProfileRequest, email, 1, 16);
    FIELD(accountUpdateProfileRequest, extra, 1, 80);
    MsgTypeEnd(&g_typeAccountUpdateProfileRequest, 1, OnAccountUpdateProfileRequest);

    MsgTypeBegin();
    FIELD(statusResponse, messageID, 1, 21);
    FIELD(statusResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAccountUpdateProfileResponse, 1, OnAccountUpdateProfileResponse);

    MsgTypeBegin();
    FIELD(accountUpdatePasswordRequest, messageID, 1, 21);
    FIELD(accountUpdatePasswordRequest, sessionKey, 1, 17);
    FIELD(accountUpdatePasswordRequest, oldPassword, 1, 32);
    FIELD(accountUpdatePasswordRequest, newPassword, 1, 32);
    MsgTypeEnd(&g_typeAccountUpdatePasswordRequest, 1, OnAccountUpdatePasswordRequest);

    MsgTypeBegin();
    FIELD(statusResponse, messageID, 1, 21);
    FIELD(statusResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAccountUpdatePasswordResponse, 1, OnAccountUpdatePasswordResponse);

    MsgTypeBegin();
    FIELD(accountUpdateStatsRequest, messageID, 1, 21);
    FIELD(accountUpdateStatsRequest, sessionKey, 1, 17);
    FIELD(accountUpdateStatsRequest, stats, 1, 256);
    MsgTypeEnd(&g_typeAccountUpdateStatsRequest, 1, OnAccountUpdateStatsRequest);

    MsgTypeBegin();
    FIELD(statusResponse, messageID, 1, 21);
    FIELD(statusResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAccountUpdateStatsResponse, 1, OnAccountUpdateStatsResponse);

    MsgTypeBegin();
    FIELD(accountDeleteRequest, messageID, 1, 21);
    FIELD(accountDeleteRequest, sessionKey, 1, 17);
    FIELD(accountDeleteRequest, masterPassword, 1, 32);
    MsgTypeEnd(&g_typeAccountDeleteRequest, 1, OnAccountDeleteRequest);

    MsgTypeBegin();
    FIELD(statusResponse, messageID, 1, 21);
    FIELD(statusResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAccountDeleteResponse, 1, OnAccountDeleteResponse);

    MsgTypeBegin();
    FIELD(accountLogoutRequest, messageID, 1, 21);
    FIELD(accountLogoutRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeAccountLogoutRequest, 1, OnAccountLogoutRequest);

    MsgTypeBegin();
    FIELD(statusResponse, messageID, 1, 21);
    FIELD(statusResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAccountLogoutResponse, 1, OnAccountLogoutResponse);

    MsgTypeBegin();
    FIELD(accountGetIDRequest, messageID, 1, 21);
    FIELD(accountGetIDRequest, sessionKey, 1, 17);
    FIELD(accountGetIDRequest, accountName, 1, 32);
    MsgTypeEnd(&g_typeAccountGetIDRequest, 1, OnAccountGetIDRequest);

    MsgTypeBegin();
    FIELD(accountGetIDResponse, messageID, 1, 21);
    FIELD(accountGetIDResponse, accountID, 4, 1);
    FIELD(accountGetIDResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAccountGetIDResponse, 1, OnAccountGetIDResponse);

    MsgTypeBegin();
    FIELD(anonymousLoginRequest, messageID, 1, 21);
    FIELD(anonymousLoginRequest, sessionKey, 1, 17);
    FIELD(anonymousLoginRequest, displayName, 1, 32);
    FIELD(anonymousLoginRequest, displayStats, 1, 32);
    MsgTypeEnd(&g_typeAnonymousLoginRequest, 1, OnAnonymousLoginRequest);

    MsgTypeBegin();
    FIELD(loginResponse, messageID, 1, 21);
    FIELD(loginResponse, status, 4, 1);
    FIELD(loginResponse, accountID, 4, 1);
    FIELD(loginResponse, accountType, 4, 1);
    FIELD(loginResponse, worldID, 4, 1);
    FIELD(loginResponse, connectInfo.type, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[0].type, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[0].name, 16, 16);
    FIELD(loginResponse, connectInfo.addressList.address[0].port, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[1].type, 4, 1);
    FIELD(loginResponse, connectInfo.addressList.address[1].name, 16, 16);
    FIELD(loginResponse, connectInfo.addressList.address[1].port, 4, 1);
    FIELD(loginResponse, connectInfo.worldID, 4, 1);
    FIELD(loginResponse, connectInfo.serverKey, 4, 16);
    FIELD(loginResponse, connectInfo.sessionKey, 1, 17);
    FIELD(loginResponse, connectInfo.accessKey, 1, 17);
    MsgTypeEnd(&g_typeAnonymousLoginResponse, 1, OnAnonymousLoginResponse);

    MsgTypeBegin();
    FIELD(getMyIPRequest, messageID, 1, 21);
    FIELD(getMyIPRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeGetMyIPRequest, 1, OnGetMyIPRequest);

    MsgTypeBegin();
    FIELD(getMyIPResponse, messageID, 1, 21);
    FIELD(getMyIPResponse, ip, 1, 20);
    FIELD(getMyIPResponse, status, 4, 1);
    MsgTypeEnd(&g_typeGetMyIPResponse, 1, OnGetMyIPResponse);

    MsgTypeBegin();
    FIELD(createChannelRequest, messageID, 1, 21);
    FIELD(createChannelRequest, sessionKey, 1, 17);
    FIELD(createChannelRequest, applicationID, 4, 1);
    FIELD(createChannelRequest, minPlayers, 4, 1);
    FIELD(createChannelRequest, maxPlayers, 4, 1);
    FIELD(createChannelRequest, gameLevel, 4, 1);
    FIELD(createChannelRequest, channelName, 1, 64);
    FIELD(createChannelRequest, password, 1, 32);
    FIELD(createChannelRequest, genericField1, 4, 1);
    FIELD(createChannelRequest, genericField2, 4, 1);
    FIELD(createChannelRequest, genericField3, 4, 1);
    FIELD(createChannelRequest, genericField4, 4, 1);
    FIELD(createChannelRequest, genericFieldFilter, 4, 1);
    FIELD(createChannelRequest, channelType, 4, 1);
    MsgTypeEnd(&g_typeCreateChannelRequest, 1, OnCreateChannelRequest);

    MsgTypeBegin();
    FIELD(createChannelResponse, messageID, 1, 21);
    FIELD(createChannelResponse, status, 4, 1);
    FIELD(createChannelResponse, worldID, 4, 1);
    MsgTypeEnd(&g_typeCreateChannelResponse, 1, OnCreateChannelResponse);

    MsgTypeBegin();
    FIELD(createGameRequest, messageID, 1, 21);
    FIELD(createGameRequest, sessionKey, 1, 17);
    FIELD(createGameRequest, minPlayers, 4, 1);
    FIELD(createGameRequest, maxPlayers, 4, 1);
    FIELD(createGameRequest, gameLevel, 4, 1);
    FIELD(createGameRequest, playerSkill, 4, 1);
    FIELD(createGameRequest, gameName, 1, 64);
    FIELD(createGameRequest, password, 1, 32);
    FIELD(createGameRequest, genericField1, 4, 1);
    FIELD(createGameRequest, genericField2, 4, 1);
    FIELD(createGameRequest, genericField3, 4, 1);
    FIELD(createGameRequest, rulesSet, 4, 1);
    FIELD(createGameRequest, genericField4, 4, 1);
    FIELD(createGameRequest, genericField5, 4, 1);
    FIELD(createGameRequest, hostType, 4, 1);
    FIELD(createGameRequest, addressList.address[0].type, 4, 1);
    FIELD(createGameRequest, addressList.address[0].name, 1, 16);
    FIELD(createGameRequest, addressList.address[0].port, 4, 1);
    FIELD(createGameRequest, addressList.address[1].type, 4, 1);
    FIELD(createGameRequest, addressList.address[1].name, 1, 16);
    FIELD(createGameRequest, addressList.address[1].port, 4, 1);
    MsgTypeEnd(&g_typeCreateGameRequest, 1, OnCreateGameRequest);

    MsgTypeBegin();
    FIELD(createGameResponse, messageID, 1, 21);
    FIELD(createGameResponse, status, 4, 1);
    FIELD(createGameResponse, worldID, 4, 1);
    MsgTypeEnd(&g_typeCreateGameResponse, 1, OnCreateGameResponse);

    MsgTypeBegin();
    FIELD(createWorldRequest, messageID, 1, 21);
    FIELD(createWorldRequest, sessionKey, 1, 17);
    FIELD(createWorldRequest, applicationID, 4, 1);
    FIELD(createWorldRequest, maxPlayers, 4, 1);
    FIELD(createWorldRequest, worldName, 1, 64);
    FIELD(createWorldRequest, password, 1, 32);
    MsgTypeEnd(&g_typeCreateWorldRequest, 1, OnCreateWorldRequest);

    MsgTypeBegin();
    FIELD(createWorldResponse, messageID, 1, 21);
    FIELD(createWorldResponse, status, 4, 1);
    FIELD(createWorldResponse, worldID, 4, 1);
    MsgTypeEnd(&g_typeCreateWorldResponse, 1, OnCreateWorldResponse);

    MsgTypeBegin();
    FIELD(joinGameRequest, messageID, 1, 21);
    FIELD(joinGameRequest, sessionKey, 1, 17);
    FIELD(joinGameRequest, worldID, 4, 1);
    FIELD(joinGameRequest, joinType, 4, 1);
    FIELD(joinGameRequest, addressList.address[0].type, 4, 1);
    FIELD(joinGameRequest, addressList.address[0].name, 16, 16);
    FIELD(joinGameRequest, addressList.address[0].port, 4, 1);
    FIELD(joinGameRequest, addressList.address[1].type, 4, 1);
    FIELD(joinGameRequest, addressList.address[1].name, 16, 16);
    MsgTypeEnd(&g_typeJoinGameRequest, 1, OnJoinGameRequest);

    MsgTypeBegin();
    FIELD(joinGameResponse, messageID, 1, 21);
    FIELD(joinGameResponse, status, 4, 1);
    FIELD(joinGameResponse, hostType, 4, 1);
    FIELD(joinGameResponse, connectInfo.type, 4, 1);
    FIELD(joinGameResponse, connectInfo.addressList.address[0].type, 4, 1);
    FIELD(joinGameResponse, connectInfo.addressList.address[0].name, 16, 16);
    FIELD(joinGameResponse, connectInfo.addressList.address[0].port, 4, 1);
    FIELD(joinGameResponse, connectInfo.addressList.address[1].type, 4, 1);
    FIELD(joinGameResponse, connectInfo.addressList.address[1].name, 16, 16);
    FIELD(joinGameResponse, connectInfo.addressList.address[1].port, 4, 1);
    FIELD(joinGameResponse, connectInfo.worldID, 4, 1);
    FIELD(joinGameResponse, connectInfo.serverKey, 4, 16);
    FIELD(joinGameResponse, connectInfo.sessionKey, 1, 17);
    FIELD(joinGameResponse, connectInfo.accessKey, 1, 17);
    MsgTypeEnd(&g_typeJoinGameResponse, 1, OnJoinGameResponse);

    MsgTypeBegin();
    FIELD(joinChannelRequest, messageID, 1, 21);
    FIELD(joinChannelRequest, sessionKey, 1, 17);
    FIELD(joinChannelRequest, worldID, 4, 1);
    MsgTypeEnd(&g_typeJoinChannelRequest, 1, OnJoinChannelRequest);

    MsgTypeBegin();
    FIELD(joinChannelResponse, messageID, 1, 21);
    FIELD(joinChannelResponse, status, 4, 1);
    FIELD(joinChannelResponse, connectInfo.addressList.address[0].type, 4, 1);
    FIELD(joinChannelResponse, connectInfo.addressList.address[0].name, 16, 16);
    FIELD(joinChannelResponse, connectInfo.addressList.address[0].port, 4, 1);
    FIELD(joinChannelResponse, connectInfo.addressList.address[1].type, 4, 1);
    FIELD(joinChannelResponse, connectInfo.addressList.address[1].name, 16, 16);
    FIELD(joinChannelResponse, connectInfo.addressList.address[1].port, 4, 1);
    FIELD(joinChannelResponse, connectInfo.worldID, 4, 1);
    FIELD(joinChannelResponse, connectInfo.serverKey, 4, 16);
    FIELD(joinChannelResponse, connectInfo.sessionKey, 1, 17);
    FIELD(joinChannelResponse, connectInfo.accessKey, 1, 17);
    MsgTypeEnd(&g_typeJoinChannelResponse, 1, OnJoinChannelResponse);

    MsgTypeBegin();
    FIELD(getWorldsRequest, messageID, 1, 21);
    FIELD(getWorldsRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeGetWorldsRequest, 1, OnGetWorldsRequest);

    MsgTypeBegin();
    FIELD(switchSessionRequest, messageID, 1, 21);
    FIELD(switchSessionRequest, sessionKey, 1, 17);
    FIELD(switchSessionRequest, otherSessionKey, 1, 17);
    FIELD(switchSessionRequest, worldID, 4, 1);
    MsgTypeEnd(&g_typeSwitchSessionRequest, 1, OnSwitchSessionRequest);

    MsgTypeBegin();
    FIELD(gameListRequest, messageID, 1, 21);
    FIELD(gameListRequest, sessionKey, 1, 17);
    FIELD(gameListRequest, applicationID, 4, 1);
    FIELD(gameListRequest, pageID, 2, 1);
    FIELD(gameListRequest, pageSize, 2, 1);
    MsgTypeEnd(&g_typeGameListRequest, 1, OnGameListRequest);

    MsgTypeBegin();
    FIELD(gameListResponse, messageID, 1, 21);
    FIELD(gameListResponse, status, 4, 1);
    FIELD(gameListResponse, worldID, 4, 1);
    FIELD(gameListResponse, gameName, 1, 64);
    FIELD(gameListResponse, worldStatus, 4, 1);
    FIELD(gameListResponse, hostType, 4, 1);
    FIELD(gameListResponse, playerCount, 4, 1);
    FIELD(gameListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeGameListResponse, 1, OnGameListResponse);

    MsgTypeBegin();
    FIELD(channelListRequest, messageID, 1, 21);
    FIELD(channelListRequest, sessionKey, 1, 17);
    FIELD(channelListRequest, pageID, 2, 1);
    FIELD(channelListRequest, pageSize, 2, 1);
    MsgTypeEnd(&g_typeChannelListRequest, 1, OnChannelListRequest);

    MsgTypeBegin();
    FIELD(channelListResponse, messageID, 1, 21);
    FIELD(channelListResponse, status, 4, 1);
    FIELD(channelListResponse, worldID, 4, 1);
    FIELD(channelListResponse, channelName, 1, 64);
    FIELD(channelListResponse, playerCount, 4, 1);
    FIELD(channelListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeChannelListResponse, 1, OnChannelListResponse);

    MsgTypeBegin();
    FIELD(channelPlayerListRequest, messageID, 1, 21);
    FIELD(channelPlayerListRequest, sessionKey, 1, 17);
    FIELD(channelPlayerListRequest, worldID, 4, 1);
    MsgTypeEnd(&g_typeChannelPlayerListRequest, 1, OnChannelPlayerListRequest);

    MsgTypeBegin();
    FIELD(channelPlayerListResponse, messageID, 1, 21);
    FIELD(channelPlayerListResponse, status, 4, 1);
    FIELD(channelPlayerListResponse, accountID, 4, 1);
    FIELD(channelPlayerListResponse, playerStatus, 4, 1);
    FIELD(channelPlayerListResponse, accountName, 1, 32);
    FIELD(channelPlayerListResponse, stats, 1, 256);
    FIELD(channelPlayerListResponse, connectionClass, 4, 1);
    FIELD(channelPlayerListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeChannelPlayerListResponse, 1, OnChannelPlayerListResponse);

    MsgTypeBegin();
    FIELD(gamePlayerListRequest, messageID, 1, 21);
    FIELD(gamePlayerListRequest, sessionKey, 1, 17);
    FIELD(gamePlayerListRequest, worldID, 4, 1);
    MsgTypeEnd(&g_typeGamePlayerListRequest, 1, OnGamePlayerListRequest);

    MsgTypeBegin();
    FIELD(gamePlayerListResponse, messageID, 1, 21);
    FIELD(gamePlayerListResponse, status, 4, 1);
    FIELD(gamePlayerListResponse, accountID, 4, 1);
    FIELD(gamePlayerListResponse, accountName, 1, 32);
    FIELD(gamePlayerListResponse, stats, 1, 256);
    FIELD(gamePlayerListResponse, connectionClass, 4, 1);
    FIELD(gamePlayerListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeGamePlayerListResponse, 1, OnGamePlayerListResponse);

    MsgTypeBegin();
    FIELD(playerInfoRequest, messageID, 1, 21);
    FIELD(playerInfoRequest, sessionKey, 1, 17);
    FIELD(playerInfoRequest, accountID, 4, 1);
    MsgTypeEnd(&g_typePlayerInfoRequest, 1, OnPlayerInfoRequest);

    MsgTypeBegin();
    FIELD(playerInfoResponse, messageID, 1, 21);
    FIELD(playerInfoResponse, status, 4, 1);
    FIELD(playerInfoResponse, applicationID, 4, 1);
    FIELD(playerInfoResponse, accountName, 1, 32);
    FIELD(playerInfoResponse, playerStatus, 4, 1);
    FIELD(playerInfoResponse, stats, 1, 256);
    FIELD(playerInfoResponse, connectionClass, 4, 1);
    MsgTypeEnd(&g_typePlayerInfoResponse, 1, OnPlayerInfoResponse);

    MsgTypeBegin();
    FIELD(gameInfoRequest, messageID, 1, 21);
    FIELD(gameInfoRequest, sessionKey, 1, 17);
    FIELD(gameInfoRequest, worldID, 4, 1);
    MsgTypeEnd(&g_typeGameInfoRequest, 1, OnGameInfoRequest);

    MsgTypeBegin();
    FIELD(gameInfoResponse, messageID, 1, 21);
    FIELD(gameInfoResponse, status, 4, 1);
    FIELD(gameInfoResponse, applicationID, 4, 1);
    FIELD(gameInfoResponse, minPlayers, 4, 1);
    FIELD(gameInfoResponse, maxPlayers, 4, 1);
    FIELD(gameInfoResponse, gameLevel, 4, 1);
    FIELD(gameInfoResponse, playerSkill, 4, 1);
    FIELD(gameInfoResponse, playerCount, 4, 1);
    FIELD(gameInfoResponse, gameStats, 1, 256);
    FIELD(gameInfoResponse, gameName, 1, 64);
    FIELD(gameInfoResponse, rulesSet, 4, 1);
    FIELD(gameInfoResponse, genericField1, 4, 1);
    FIELD(gameInfoResponse, genericField2, 4, 1);
    FIELD(gameInfoResponse, genericField3, 4, 1);
    FIELD(gameInfoResponse, worldStatus, 4, 1);
    FIELD(gameInfoResponse, hostType, 4, 1);
    MsgTypeEnd(&g_typeGameInfoResponse, 1, OnGameInfoResponse);

    MsgTypeBegin();
    FIELD(channelInfoRequest, messageID, 1, 21);
    FIELD(channelInfoRequest, sessionKey, 1, 17);
    FIELD(channelInfoRequest, worldID, 4, 1);
    MsgTypeEnd(&g_typeChannelInfoRequest, 1, OnChannelInfoRequest);

    MsgTypeBegin();
    FIELD(channelInfoResponse, messageID, 1, 21);
    FIELD(channelInfoResponse, status, 4, 1);
    FIELD(channelInfoResponse, channelName, 1, 64);
    FIELD(channelInfoResponse, playerCount, 4, 1);
    FIELD(channelInfoResponse, maxPlayers, 4, 1);
    MsgTypeEnd(&g_typeChannelInfoResponse, 1, OnChannelInfoResponse);

    MsgTypeBegin();
    FIELD(findWorldByNameRequest, messageID, 1, 21);
    FIELD(findWorldByNameRequest, sessionKey, 1, 17);
    FIELD(findWorldByNameRequest, worldName, 1, 64);
    FIELD(findWorldByNameRequest, findType, 4, 1);
    MsgTypeEnd(&g_typeFindWorldByNameRequest, 1, OnFindWorldByNameRequest);

    MsgTypeBegin();
    FIELD(findWorldByNameResponse, messageID, 1, 21);
    FIELD(findWorldByNameResponse, status, 4, 1);
    FIELD(findWorldByNameResponse, applicationID, 4, 1);
    FIELD(findWorldByNameResponse, applicationName, 1, 32);
    FIELD(findWorldByNameResponse, worldType, 4, 1);
    FIELD(findWorldByNameResponse, worldID, 4, 1);
    FIELD(findWorldByNameResponse, worldName, 1, 32);
    FIELD(findWorldByNameResponse, worldStatus, 4, 1);
    FIELD(findWorldByNameResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeFindWorldByNameResponse, 1, OnFindWorldByNameResponse);

    MsgTypeBegin();
    FIELD(findPlayerRequest, messageID, 1, 21);
    FIELD(findPlayerRequest, sessionKey, 1, 17);
    FIELD(findPlayerRequest, searchType, 4, 1);
    FIELD(findPlayerRequest, accountID, 4, 1);
    FIELD(findPlayerRequest, accountName, 1, 32);
    MsgTypeEnd(&g_typeFindPlayerRequest, 1, OnFindPlayerRequest);

    MsgTypeBegin();
    FIELD(findPlayerResponse, messageID, 1, 21);
    FIELD(findPlayerResponse, status, 4, 1);
    FIELD(findPlayerResponse, applicationID, 4, 1);
    FIELD(findPlayerResponse, applicationName, 1, 32);
    FIELD(findPlayerResponse, applicationType, 4, 1);
    FIELD(findPlayerResponse, worldID, 4, 1);
    FIELD(findPlayerResponse, accountID, 4, 1);
    FIELD(findPlayerResponse, accountName, 1, 32);
    MsgTypeEnd(&g_typeFindPlayerResponse, 1, OnFindPlayerResponse);

    MsgTypeBegin();
    FIELD(chatMessage, messageID, 1, 21);
    FIELD(chatMessage, sessionKey, 1, 17);
    FIELD(chatMessage, messageType, 4, 1);
    FIELD(chatMessage, targetID, 4, 1);
    FIELD(chatMessage, text, 1, 64);
    MsgTypeEnd(&g_typeChatMessage, 1, OnChatMessage);

    MsgTypeBegin();
    FIELD(chatForwardMessage, messageID, 1, 21);
    FIELD(chatForwardMessage, accountID, 4, 1);
    FIELD(chatForwardMessage, accountName, 1, 32);
    FIELD(chatForwardMessage, messageType, 4, 1);
    FIELD(chatForwardMessage, text, 1, 64);
    MsgTypeEnd(&g_typeChatForwardMessage, 1, OnChatForwardMessage);

    MsgTypeBegin();
    FIELD(buddyListRequest, messageID, 1, 21);
    FIELD(buddyListRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeBuddyListRequest, 1, OnBuddyListRequest);

    MsgTypeBegin();
    FIELD(buddyListResponse, messageID, 1, 21);
    FIELD(buddyListResponse, status, 4, 1);
    FIELD(buddyListResponse, accountID, 4, 1);
    FIELD(buddyListResponse, accountName, 1, 32);
    FIELD(buddyListResponse, playerStatus, 4, 1);
    FIELD(buddyListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeBuddyListResponse, 1, OnBuddyListResponse);

    MsgTypeBegin();
    FIELD(buddyAddRequest, messageID, 1, 21);
    FIELD(buddyAddRequest, sessionKey, 1, 17);
    FIELD(buddyAddRequest, accountID, 4, 1);
    MsgTypeEnd(&g_typeBuddyAddRequest, 1, OnBuddyAddRequest);

    MsgTypeBegin();
    FIELD(buddyAddResponse, messageID, 1, 21);
    FIELD(buddyAddResponse, status, 4, 1);
    MsgTypeEnd(&g_typeBuddyAddResponse, 1, OnBuddyAddResponse);

    MsgTypeBegin();
    FIELD(buddyRemoveRequest, messageID, 1, 21);
    FIELD(buddyRemoveRequest, sessionKey, 1, 17);
    FIELD(buddyRemoveRequest, accountID, 4, 1);
    MsgTypeEnd(&g_typeBuddyRemoveRequest, 1, OnBuddyRemoveRequest);

    MsgTypeBegin();
    FIELD(buddyRemoveResponse, messageID, 1, 21);
    FIELD(buddyRemoveResponse, status, 4, 1);
    MsgTypeEnd(&g_typeBuddyRemoveResponse, 1, OnBuddyRemoveResponse);

    MsgTypeBegin();
    FIELD(buddyAddConfirmRequest, messageID, 1, 21);
    FIELD(buddyAddConfirmRequest, sessionKey, 1, 17);
    FIELD(buddyAddConfirmRequest, accountID, 4, 1);
    MsgTypeEnd(&g_typeBuddyAddConfirmRequest, 1, OnBuddyAddConfirmRequest);

    MsgTypeBegin();
    FIELD(buddyAddConfirmResponse, messageID, 1, 21);
    FIELD(buddyAddConfirmResponse, status, 4, 1);
    FIELD(buddyAddConfirmResponse, accountID, 4, 1);
    FIELD(buddyAddConfirmResponse, accountName, 1, 32);
    MsgTypeEnd(&g_typeBuddyAddConfirmResponse, 1, OnBuddyAddConfirmResponse);

    MsgTypeBegin();
    FIELD(buddyAddForwardRequest, messageID, 1, 21);
    FIELD(buddyAddForwardRequest, accountID, 4, 1);
    FIELD(buddyAddForwardRequest, accountName, 1, 32);
    MsgTypeEnd(&g_typeBuddyAddForwardRequest, 1, OnBuddyAddForwardRequest);

    MsgTypeBegin();
    FIELD(buddyAddForwardResponse, messageID, 1, 21);
    FIELD(buddyAddForwardResponse, status, 4, 1);
    FIELD(buddyAddForwardResponse, sessionKey, 1, 17);
    FIELD(buddyAddForwardResponse, accountID, 4, 1);
    MsgTypeEnd(&g_typeBuddyAddForwardResponse, 1, OnBuddyAddForwardResponse);

    MsgTypeBegin();
    FIELD(policyRequest, messageID, 1, 21);
    FIELD(policyRequest, sessionKey, 1, 17);
    FIELD(policyRequest, policy, 4, 1);
    MsgTypeEnd(&g_typePolicyRequest, 1, OnPolicyRequest);

    MsgTypeBegin();
    FIELD(policyResponse, messageID, 1, 21);
    FIELD(policyResponse, status, 4, 1);
    FIELD(policyResponse, text, 1, 256);
    FIELD(policyResponse, endOfText, 1, 1);
    MsgTypeEnd(&g_typePolicyResponse, 1, OnPolicyResponse);

    MsgTypeBegin();
    FIELD(userStateUpdate, sessionKey, 1, 17);
    FIELD(userStateUpdate, userAction, 4, 1);
    MsgTypeEnd(&g_typeUserStateUpdate, 1, OnUserStateUpdate);

    MsgTypeBegin();
    FIELD(systemMessage, severity, 4, 1);
    FIELD(systemMessage, text, 1, 256);
    MsgTypeEnd(&g_typeSystemMessage, 1, OnSystemMessage);

    MsgTypeBegin();
    FIELD(announcementRequest, messageID, 1, 21);
    FIELD(announcementRequest, sessionKey, 1, 17);
    FIELD(announcementRequest, applicationID, 4, 1);
    MsgTypeEnd(&g_typeAnnouncementRequest, 1, OnAnnouncementRequest);

    MsgTypeBegin();
    FIELD(allAnnouncementsRequest, messageID, 1, 21);
    FIELD(allAnnouncementsRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeAllAnnouncementsRequest, 1, OnAllAnnouncementsRequest);

    MsgTypeBegin();
    FIELD(announcementResponse, messageID, 1, 21);
    FIELD(announcementResponse, status, 4, 1);
    FIELD(announcementResponse, announcementID, 4, 1);
    FIELD(announcementResponse, text, 1, 1000);
    FIELD(announcementResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeAnnouncementResponse, 1, OnAnnouncementResponse);

    MsgTypeBegin();
    FIELD(setGameListFilterRequest, messageID, 1, 21);
    FIELD(setGameListFilterRequest, sessionKey, 1, 17);
    FIELD(setGameListFilterRequest, filterField, 4, 1);
    FIELD(setGameListFilterRequest, comparison, 4, 1);
    FIELD(setGameListFilterRequest, baselineValue, 4, 1);
    MsgTypeEnd(&g_typeSetGameListFilterRequest, 1, OnSetGameListFilterRequest);

    MsgTypeBegin();
    FIELD(setGameListFilterResponse, messageID, 1, 21);
    FIELD(setGameListFilterResponse, status, 4, 1);
    MsgTypeEnd(&g_typeSetGameListFilterResponse, 1, OnSetGameListFilterResponse);

    MsgTypeBegin();
    FIELD(clearGameListFilterRequest, messageID, 1, 21);
    FIELD(clearGameListFilterRequest, sessionKey, 1, 17);
    FIELD(clearGameListFilterRequest, filterID, 4, 1);
    MsgTypeEnd(&g_typeClearGameListFilterRequest, 1, OnClearGameListFilterRequest);

    MsgTypeBegin();
    FIELD(clearGameListFilterResponse, messageID, 1, 21);
    FIELD(clearGameListFilterResponse, status, 4, 1);
    MsgTypeEnd(&g_typeClearGameListFilterResponse, 1, OnClearGameListFilterResponse);

    MsgTypeBegin();
    FIELD(getGameListFilterRequest, messageID, 1, 21);
    FIELD(getGameListFilterRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeGetGameListFilterRequest, 1, OnGetGameListFilterRequest);

    MsgTypeBegin();
    FIELD(getGameListFilterResponse, messageID, 1, 21);
    FIELD(getGameListFilterResponse, status, 4, 1);
    FIELD(getGameListFilterResponse, filterField, 4, 1);
    FIELD(getGameListFilterResponse, comparison, 4, 1);
    FIELD(getGameListFilterResponse, baselineValue, 4, 1);
    MsgTypeEnd(&g_typeGetGameListFilterResponse, 1, OnGetGameListFilterResponse);

    MsgTypeBegin();
    FIELD(createClanRequest, messageID, 1, 21);
    FIELD(createClanRequest, sessionKey, 1, 17);
    FIELD(createClanRequest, applicationID, 4, 1);
    FIELD(getClanByIDResponse, clanName, 1, 32);     /* [sic] of another message: clanName is at 44 here */
    MsgTypeEnd(&g_typeCreateClanRequest, 1, OnCreateClanRequest);

    MsgTypeBegin();
    FIELD(createClanResponse, messageID, 1, 21);
    FIELD(createClanResponse, status, 4, 1);
    FIELD(createClanResponse, clanID, 4, 1);
    MsgTypeEnd(&g_typeCreateClanResponse, 1, OnCreateClanResponse);

    MsgTypeBegin();
    FIELD(disbandClanRequest, messageID, 1, 21);
    FIELD(disbandClanRequest, sessionKey, 1, 17);
    FIELD(disbandClanRequest, clanID, 4, 1);
    MsgTypeEnd(&g_typeDisbandClanRequest, 1, OnDisbandClanRequest);

    MsgTypeBegin();
    FIELD(disbandClanResponse, messageID, 1, 21);
    FIELD(disbandClanResponse, status, 4, 1);
    MsgTypeEnd(&g_typeDisbandClanResponse, 1, OnDisbandClanResponse);

    MsgTypeBegin();
    FIELD(getClanByIDRequest, messageID, 1, 21);
    FIELD(getClanByIDRequest, sessionKey, 1, 17);
    FIELD(getClanByIDRequest, clanID, 4, 1);
    MsgTypeEnd(&g_typeGetClanByIDRequest, 1, OnGetClanByIDRequest);

    MsgTypeBegin();
    FIELD(getClanByIDResponse, messageID, 1, 21);
    FIELD(getClanByIDResponse, status, 4, 1);
    FIELD(getClanByIDResponse, applicationID, 4, 1);
    FIELD(getClanByIDResponse, clanName, 1, 32);
    FIELD(getClanByIDResponse, leaderID, 4, 1);
    FIELD(getClanByIDResponse, leaderName, 1, 32);
    FIELD(getClanByIDResponse, stats, 1, 256);
    FIELD(getClanByIDResponse, clanStatus, 4, 1);
    MsgTypeEnd(&g_typeGetClanByIDResponse, 1, OnGetClanByIDResponse);

    MsgTypeBegin();
    FIELD(getClanByNameRequest, messageID, 1, 21);
    FIELD(getClanByNameRequest, sessionKey, 1, 17);
    FIELD(getClanByNameRequest, applicationID, 4, 1);
    FIELD(getClanByNameRequest, clanName, 1, 32);
    MsgTypeEnd(&g_typeGetClanByNameRequest, 1, OnGetClanByNameRequest);

    MsgTypeBegin();
    FIELD(getClanByNameResponse, messageID, 1, 21);
    FIELD(getClanByNameResponse, status, 4, 1);
    FIELD(getClanByNameResponse, clanID, 4, 1);
    FIELD(getClanByNameResponse, leaderID, 4, 1);
    FIELD(getClanByNameResponse, leaderName, 1, 32);
    FIELD(getClanByNameResponse, stats, 1, 256);
    FIELD(getClanByNameResponse, clanStatus, 4, 1);
    MsgTypeEnd(&g_typeGetClanByNameResponse, 1, OnGetClanByNameResponse);

    MsgTypeBegin();
    FIELD(transferClanLeadershipRequest, messageID, 1, 21);
    FIELD(transferClanLeadershipRequest, sessionKey, 1, 17);
    FIELD(transferClanLeadershipRequest, newLeaderID, 4, 1);
    FIELD(transferClanLeadershipRequest, newLeaderName, 1, 32);
    MsgTypeEnd(&g_typeTransferClanLeadershipRequest, 1, OnTransferClanLeadershipRequest);

    MsgTypeBegin();
    FIELD(transferClanLeadershipResponse, messageID, 1, 21);
    FIELD(transferClanLeadershipResponse, status, 4, 1);
    MsgTypeEnd(&g_typeTransferClanLeadershipResponse, 1, OnTransferClanLeadershipResponse);

    MsgTypeBegin();
    FIELD(inviteToClanRequest, messageID, 1, 21);
    FIELD(inviteToClanRequest, sessionKey, 1, 17);
    FIELD(inviteToClanRequest, accountID, 4, 1);
    FIELD(inviteToClanRequest, text, 1, 200);
    MsgTypeEnd(&g_typeInviteToClanRequest, 1, OnInviteToClanRequest);

    MsgTypeBegin();
    FIELD(inviteToClanResponse, messageID, 1, 21);
    FIELD(inviteToClanResponse, status, 4, 1);
    MsgTypeEnd(&g_typeInviteToClanResponse, 1, OnInviteToClanResponse);

    MsgTypeBegin();
    FIELD(removeFromClanRequest, messageID, 1, 21);
    FIELD(removeFromClanRequest, sessionKey, 1, 17);
    FIELD(removeFromClanRequest, accountID, 4, 1);
    FIELD(removeFromClanRequest, clanID, 4, 1);
    MsgTypeEnd(&g_typeRemoveFromClanRequest, 1, OnRemoveFromClanRequest);

    MsgTypeBegin();
    FIELD(removeFromClanResponse, messageID, 1, 21);
    FIELD(removeFromClanResponse, status, 4, 1);
    MsgTypeEnd(&g_typeRemoveFromClanResponse, 1, OnRemoveFromClanResponse);

    MsgTypeBegin();
    FIELD(answerClanInvitationRequest, messageID, 1, 21);
    FIELD(answerClanInvitationRequest, sessionKey, 1, 17);
    FIELD(answerClanInvitationRequest, invitationID, 4, 1);
    FIELD(answerClanInvitationRequest, text, 1, 200);
    MsgTypeEnd(&g_typeAnswerClanInvitationRequest, 1, OnAnswerClanInvitationRequest);

    MsgTypeBegin();
    FIELD(answerClanInvitationResponse, messageID, 1, 21);
    FIELD(answerClanInvitationResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAnswerClanInvitationResponse, 1, OnAnswerClanInvitationResponse);

    MsgTypeBegin();
    FIELD(checkClanInvitationsRequest, messageID, 1, 21);
    FIELD(checkClanInvitationsRequest, sessionKey, 1, 17);
    FIELD(checkClanInvitationsRequest, start, 4, 1);
    FIELD(checkClanInvitationsRequest, pageSize, 4, 1);
    MsgTypeEnd(&g_typeCheckClanInvitationsRequest, 1, OnCheckClanInvitationsRequest);

    MsgTypeBegin();
    FIELD(checkClanInvitationsResponse, messageID, 1, 21);
    FIELD(checkClanInvitationsResponse, status, 4, 1);
    FIELD(checkClanInvitationsResponse, invitationID, 4, 1);
    FIELD(checkClanInvitationsResponse, clanID, 4, 1);
    FIELD(checkClanInvitationsResponse, responseStatus, 4, 1);
    FIELD(checkClanInvitationsResponse, text, 1, 200);
    FIELD(checkClanInvitationsResponse, leaderID, 4, 1);
    FIELD(checkClanInvitationsResponse, leaderName, 1, 32);
    FIELD(checkClanInvitationsResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeCheckClanInvitationsResponse, 1, OnCheckClanInvitationsResponse);

    MsgTypeBegin();
    FIELD(respondToClanInvitationRequest, messageID, 1, 21);
    FIELD(respondToClanInvitationRequest, sessionKey, 1, 17);
    FIELD(respondToClanInvitationRequest, invitationID, 4, 1);
    FIELD(respondToClanInvitationRequest, response, 4, 1);
    FIELD(respondToClanInvitationRequest, text, 1, 200);
    MsgTypeEnd(&g_typeRespondToClanInvitationRequest, 1, OnRespondToClanInvitationRequest);

    MsgTypeBegin();
    FIELD(respondToClanInvitationResponse, messageID, 1, 21);
    FIELD(respondToClanInvitationResponse, status, 4, 1);
    MsgTypeEnd(&g_typeRespondToClanInvitationResponse, 1, OnRespondToClanInvitationResponse);

    MsgTypeBegin();
    FIELD(revokeClanInvitationRequest, messageID, 1, 21);
    FIELD(revokeClanInvitationRequest, sessionKey, 1, 17);
    FIELD(revokeClanInvitationRequest, accountID, 4, 1);
    MsgTypeEnd(&g_typeRevokeClanInvitationRequest, 1, OnRevokeClanInvitationRequest);

    MsgTypeBegin();
    FIELD(revokeClanInvitationResponse, messageID, 1, 21);
    FIELD(revokeClanInvitationResponse, status, 4, 1);
    MsgTypeEnd(&g_typeRevokeClanInvitationResponse, 1, OnRevokeClanInvitationResponse);

    MsgTypeBegin();
    FIELD(sendClanMessageRequest, messageID, 1, 21);
    FIELD(sendClanMessageRequest, sessionKey, 1, 17);
    FIELD(sendClanMessageRequest, clanID, 4, 1);
    FIELD(sendClanMessageRequest, text, 1, 200);
    MsgTypeEnd(&g_typeSendClanMessageRequest, 1, OnSendClanMessageRequest);

    MsgTypeBegin();
    FIELD(sendClanMessageResponse, messageID, 1, 21);
    FIELD(sendClanMessageResponse, status, 4, 1);
    MsgTypeEnd(&g_typeSendClanMessageResponse, 1, OnSendClanMessageResponse);

    MsgTypeBegin();
    FIELD(getClanMessagesRequest, messageID, 1, 21);
    FIELD(getClanMessagesRequest, sessionKey, 1, 17);
    FIELD(getClanMessagesRequest, clanID, 4, 1);
    FIELD(getClanMessagesRequest, start, 4, 1);
    FIELD(getClanMessagesRequest, pageSize, 4, 1);
    MsgTypeEnd(&g_typeGetClanMessagesRequest, 1, OnGetClanMessagesRequest);

    MsgTypeBegin();
    FIELD(getClanMessagesResponse, messageID, 1, 21);
    FIELD(getClanMessagesResponse, status, 4, 1);
    FIELD(getClanMessagesResponse, clanMessageID, 4, 1);
    FIELD(getClanMessagesResponse, text, 1, 200);
    FIELD(getClanMessagesResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeGetClanMessagesResponse, 1, OnGetClanMessagesResponse);

    MsgTypeBegin();
    FIELD(modifyClanMessageRequest, messageID, 1, 21);
    FIELD(modifyClanMessageRequest, sessionKey, 1, 17);
    FIELD(modifyClanMessageRequest, text, 1, 200);
    MsgTypeEnd(&g_typeModifyClanMessageRequest, 1, OnModifyClanMessageRequest);

    MsgTypeBegin();
    FIELD(modifyClanMessageResponse, messageID, 1, 21);
    FIELD(modifyClanMessageResponse, messageID, 21, 1);
    FIELD(modifyClanMessageResponse, status, 4, 1);
    MsgTypeEnd(&g_typeModifyClanMessageResponse, 1, OnModifyClanMessageResponse);

    MsgTypeBegin();
    FIELD(answerClanChallengeRequest, messageID, 1, 21);
    FIELD(answerClanChallengeRequest, sessionKey, 1, 17);
    FIELD(answerClanChallengeRequest, challengeID, 4, 1);
    FIELD(answerClanChallengeRequest, text, 1, 200);
    MsgTypeEnd(&g_typeAnswerClanChallengeRequest, 1, OnAnswerClanChallengeRequest);

    MsgTypeBegin();
    FIELD(answerClanChallengeResponse, messageID, 1, 21);
    FIELD(answerClanChallengeResponse, status, 4, 1);
    MsgTypeEnd(&g_typeAnswerClanChallengeResponse, 1, OnAnswerClanChallengeResponse);

    MsgTypeBegin();
    FIELD(revokeClanChallengeRequest, messageID, 1, 21);
    FIELD(revokeClanChallengeRequest, sessionKey, 1, 17);
    FIELD(revokeClanChallengeRequest, challengeID, 4, 1);
    MsgTypeEnd(&g_typeRevokeClanChallengeRequest, 1, OnRevokeClanChallengeRequest);

    MsgTypeBegin();
    FIELD(revokeClanChallengeResponse, messageID, 1, 21);
    FIELD(revokeClanChallengeResponse, status, 4, 1);
    MsgTypeEnd(&g_typeRevokeClanChallengeResponse, 1, OnRevokeClanChallengeResponse);

    MsgTypeBegin();
    FIELD(requestClanChallengeRequest, messageID, 1, 21);
    FIELD(requestClanChallengeRequest, sessionKey, 1, 17);
    FIELD(requestClanChallengeRequest, challengerClanID, 4, 1);
    FIELD(requestClanChallengeRequest, againstClanID, 4, 1);
    FIELD(requestClanChallengeRequest, text, 1, 200);
    MsgTypeEnd(&g_typeRequestClanChallengeRequest, 1, OnRequestClanChallengeRequest);

    MsgTypeBegin();
    FIELD(requestClanChallengeResponse, messageID, 1, 21);
    FIELD(requestClanChallengeResponse, status, 4, 1);
    MsgTypeEnd(&g_typeRequestClanChallengeResponse, 1, OnRequestClanChallengeResponse);

    MsgTypeBegin();
    FIELD(confirmClanChallengeRequest, messageID, 1, 21);
    FIELD(confirmClanChallengeRequest, sessionKey, 1, 17);
    FIELD(confirmClanChallengeRequest, challengeID, 4, 1);
    MsgTypeEnd(&g_typeConfirmClanChallengeRequest, 1, OnConfirmClanChallengeRequest);

    MsgTypeBegin();
    FIELD(confirmClanChallengeResponse, messageID, 1, 21);
    FIELD(confirmClanChallengeResponse, status, 4, 1);
    MsgTypeEnd(&g_typeConfirmClanChallengeResponse, 1, OnConfirmClanChallengeResponse);

    MsgTypeBegin();
    FIELD(updateClanLadderRequest, messageID, 1, 21);
    FIELD(updateClanLadderRequest, sessionKey, 1, 17);
    FIELD(updateClanLadderRequest, clanID, 4, 1);
    FIELD(updateClanLadderRequest, ladderID, 4, 1);
    FIELD(updateClanLadderRequest, score, 4, 1);
    FIELD(updateClanLadderRequest, options, 4, 1);
    MsgTypeEnd(&g_typeUpdateClanLadderRequest, 1, OnUpdateClanLadderRequest);

    MsgTypeBegin();
    FIELD(updateClanLadderResponse, messageID, 1, 21);
    FIELD(updateClanLadderResponse, status, 4, 1);
    FIELD(updateClanLadderResponse, position, 4, 1);
    FIELD(updateClanLadderResponse, total, 4, 1);
    FIELD(updateClanLadderResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeUpdateClanLadderResponse, 1, OnUpdateClanLadderResponse);

    MsgTypeBegin();
    FIELD(clanInvitationsSentRequest, messageID, 1, 21);
    FIELD(clanInvitationsSentRequest, sessionKey, 1, 17);
    FIELD(clanInvitationsSentRequest, start, 4, 1);
    FIELD(clanInvitationsSentRequest, pageSize, 4, 1);
    MsgTypeEnd(&g_typeClanInvitationsSentRequest, 1, OnClanInvitationsSentRequest);

    MsgTypeBegin();
    FIELD(clanInvitationsSentResponse, messageID, 1, 21);
    FIELD(clanInvitationsSentResponse, status, 4, 1);
    FIELD(clanInvitationsSentResponse, accountName, 1, 32);
    FIELD(clanInvitationsSentResponse, text, 1, 200);
    FIELD(clanInvitationsSentResponse, responseStatus, 4, 1);
    FIELD(clanInvitationsSentResponse, responseTime, 4, 1);
    FIELD(clanInvitationsSentResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeClanInvitationsSentResponse, 1, OnClanInvitationsSentResponse);

    MsgTypeBegin();
    FIELD(myClansRequest, messageID, 1, 21);
    FIELD(myClansRequest, sessionKey, 1, 17);
    FIELD(myClansRequest, start, 4, 1);
    FIELD(myClansRequest, pageSize, 4, 1);
    MsgTypeEnd(&g_typeMyClansRequest, 1, OnMyClansRequest);

    MsgTypeBegin();
    FIELD(myClansResponse, messageID, 1, 21);
    FIELD(myClansResponse, status, 4, 1);
    FIELD(myClansResponse, clanID, 4, 1);
    FIELD(myClansResponse, applicationID, 4, 1);
    FIELD(myClansResponse, clanName, 1, 32);
    FIELD(myClansResponse, leaderID, 4, 1);
    FIELD(myClansResponse, leaderName, 1, 32);
    FIELD(myClansResponse, stats, 1, 256);
    FIELD(myClansResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeMyClansResponse, 1, OnMyClansResponse);

    MsgTypeBegin();
    FIELD(myClanMessagesRequest, messageID, 1, 21);
    FIELD(myClanMessagesRequest, sessionKey, 1, 17);
    FIELD(myClanMessagesRequest, start, 4, 1);
    FIELD(myClanMessagesRequest, pageSize, 4, 1);
    MsgTypeEnd(&g_typeMyClanMessagesRequest, 1, OnMyClanMessagesRequest);

    MsgTypeBegin();
    FIELD(myClanMessagesResponse, messageID, 1, 21);
    FIELD(myClanMessagesResponse, status, 4, 1);
    FIELD(myClanMessagesResponse, clanMessageID, 4, 1);
    FIELD(myClanMessagesResponse, text, 1, 200);
    FIELD(myClanMessagesResponse, messageStatus, 4, 1);
    FIELD(myClanMessagesResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeMyClanMessagesResponse, 1, OnMyClanMessagesResponse);

    MsgTypeBegin();
    FIELD(deleteClanMessageRequest, messageID, 1, 21);
    FIELD(deleteClanMessageRequest, sessionKey, 1, 17);
    FIELD(deleteClanMessageRequest, clanMessageID, 4, 1);
    MsgTypeEnd(&g_typeDeleteClanMessageRequest, 1, OnDeleteClanMessageRequest);

    MsgTypeBegin();
    FIELD(deleteClanMessageResponse, messageID, 1, 21);
    FIELD(deleteClanMessageResponse, status, 4, 1);
    MsgTypeEnd(&g_typeDeleteClanMessageResponse, 1, OnDeleteClanMessageResponse);

    MsgTypeBegin();
    FIELD(clanChallengesRequest, messageID, 1, 21);
    FIELD(clanChallengesRequest, sessionKey, 1, 17);
    FIELD(clanChallengesRequest, clanID, 4, 1);
    FIELD(clanChallengesRequest, start, 4, 1);
    FIELD(clanChallengesRequest, pageSize, 4, 1);
    FIELD(clanChallengesRequest, challengeStatus, 4, 1);
    FIELD(clanChallengesRequest, order, 4, 1);
    MsgTypeEnd(&g_typeClanChallengesRequest, 1, OnClanChallengesRequest);

    MsgTypeBegin();
    FIELD(clanChallengesResponse, messageID, 1, 21);
    FIELD(clanChallengesResponse, status, 4, 1);
    FIELD(clanChallengesResponse, challengeID, 4, 1);
    FIELD(clanChallengesResponse, challengerClanID, 4, 1);
    FIELD(clanChallengesResponse, againstClanID, 4, 1);
    FIELD(clanChallengesResponse, challengeStatus, 4, 1);
    FIELD(clanChallengesResponse, requestText, 1, 200);
    FIELD(clanChallengesResponse, responseText, 1, 200);
    FIELD(clanChallengesResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeClanChallengesResponse, 1, OnClanChallengesResponse);

    MsgTypeBegin();
    FIELD(updateClanStatsRequest, messageID, 1, 21);
    FIELD(updateClanStatsRequest, sessionKey, 1, 17);
    FIELD(updateClanStatsRequest, clanID, 4, 1);
    FIELD(updateClanStatsRequest, stats, 256, 256);
    MsgTypeEnd(&g_typeUpdateClanStatsRequest, 1, OnUpdateClanStatsRequest);

    MsgTypeBegin();
    FIELD(updateClanStatsResponse, messageID, 1, 21);
    FIELD(updateClanStatsResponse, status, 4, 1);
    MsgTypeEnd(&g_typeUpdateClanStatsResponse, 1, OnUpdateClanStatsResponse);

    MsgTypeBegin();
    FIELD(versionServerRequest, messageID, 1, 21);
    FIELD(versionServerRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeVersionServerRequest, 1, OnVersionServerRequest);

    MsgTypeBegin();
    FIELD(versionServerResponse, messageID, 1, 21);
    FIELD(versionServerResponse, version, 1, 56);
    MsgTypeEnd(&g_typeVersionServerResponse, 1, OnVersionServerResponse);

    MsgTypeBegin();
    FIELD(getWorldSecurityLevelRequest, messageID, 1, 21);
    FIELD(getWorldSecurityLevelRequest, sessionKey, 1, 17);
    FIELD(getWorldSecurityLevelRequest, worldID, 4, 1);
    FIELD(getWorldSecurityLevelRequest, worldType, 4, 1);
    MsgTypeEnd(&g_typeGetWorldSecurityLevelRequest, 1, OnGetWorldSecurityLevelRequest);

    MsgTypeBegin();
    FIELD(getWorldSecurityLevelResponse, messageID, 1, 21);
    FIELD(getWorldSecurityLevelResponse, status, 4, 1);
    FIELD(getWorldSecurityLevelResponse, worldID, 4, 1);
    FIELD(getWorldSecurityLevelResponse, worldType, 4, 1);
    FIELD(getWorldSecurityLevelResponse, securityLevel, 4, 1);
    MsgTypeEnd(&g_typeGetWorldSecurityLevelResponse, 1, OnGetWorldSecurityLevelResponse);

    MsgTypeBegin();
    FIELD(setLobbyFilterRequest, messageID, 1, 21);
    FIELD(setLobbyFilterRequest, sessionKey, 1, 17);
    FIELD(setLobbyFilterRequest, filterType, 4, 1);
    FIELD(setLobbyFilterRequest, filterMaskLevel, 4, 1);
    FIELD(setLobbyFilterRequest, filterMask1, 4, 1);
    FIELD(setLobbyFilterRequest, filterMask2, 4, 1);
    MsgTypeEnd(&g_typeSetLobbyFilterRequest, 1, OnSetLobbyFilterRequest);

    MsgTypeBegin();
    FIELD(setLobbyFilterResponse, messageID, 1, 21);
    FIELD(setLobbyFilterResponse, status, 4, 1);
    MsgTypeEnd(&g_typeSetLobbyFilterResponse, 1, OnSetLobbyFilterResponse);

    MsgTypeBegin();
    FIELD(locationsRequest, messageID, 1, 21);
    FIELD(locationsRequest, sessionKey, 1, 17);
    MsgTypeEnd(&g_typeLocationsRequest, 1, OnLocationsRequest);

    MsgTypeBegin();
    FIELD(locationsResponse, messageID, 1, 21);
    FIELD(locationsResponse, status, 4, 1);
    FIELD(locationsResponse, locationName, 64, 64);
    FIELD(locationsResponse, locationID, 4, 1);
    FIELD(locationsResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeLocationsResponse, 1, OnLocationsResponse);

    MsgTypeBegin();
    FIELD(pickLocationRequest, messageID, 1, 21);
    FIELD(pickLocationRequest, sessionKey, 1, 17);
    FIELD(pickLocationRequest, locationID, 4, 1);
    MsgTypeEnd(&g_typePickLocationRequest, 1, OnPickLocationRequest);

    MsgTypeBegin();
    FIELD(pickLocationResponse, messageID, 1, 21);
    FIELD(pickLocationResponse, status, 4, 1);
    MsgTypeEnd(&g_typePickLocationResponse, 1, OnPickLocationResponse);

    MsgTypeBegin();
    FIELD(ignoreListRequest, messageID, 1, 21);
    FIELD(ignoreListRequest, sessionKey, 1, 17);
    FIELD(ignoreListRequest, listType, 4, 1);
    MsgTypeEnd(&g_typeIgnoreListRequest, 1, OnIgnoreListRequest);

    MsgTypeBegin();
    FIELD(ignoreListResponse, messageID, 1, 21);
    FIELD(ignoreListResponse, status, 4, 1);
    FIELD(ignoreListResponse, accountName, 1, 32);
    FIELD(ignoreListResponse, accountID, 4, 1);
    FIELD(ignoreListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeIgnoreListResponse, 1, OnIgnoreListResponse);

    MsgTypeBegin();
    FIELD(ladderPositionRequest, messageID, 1, 21);
    FIELD(ladderPositionRequest, sessionKey, 1, 17);
    FIELD(ladderPositionRequest, accountID, 4, 1);
    FIELD(ladderPositionRequest, ladderID, 4, 1);
    FIELD(ladderPositionRequest, start, 4, 1);
    FIELD(ladderPositionRequest, options, 4, 1);
    MsgTypeEnd(&g_typeLadderPositionRequest, 1, OnLadderPositionRequest);

    MsgTypeBegin();
    FIELD(ladderPositionResponse, messageID, 1, 21);
    FIELD(ladderPositionResponse, status, 4, 1);
    FIELD(ladderPositionResponse, position, 4, 1);
    MsgTypeEnd(&g_typeLadderPositionResponse, 1, OnLadderPositionResponse);

    MsgTypeBegin();
    FIELD(ladderListRequest, messageID, 1, 21);
    FIELD(ladderListRequest, sessionKey, 1, 17);
    FIELD(ladderListRequest, ladderID, 4, 1);
    FIELD(ladderListRequest, start, 4, 1);
    FIELD(ladderListRequest, pageSize, 4, 1);
    FIELD(ladderListRequest, options, 4, 1);
    FIELD(ladderListRequest, direction, 4, 1);
    MsgTypeEnd(&g_typeLadderListRequest, 1, OnLadderListRequest);

    MsgTypeBegin();
    FIELD(ladderListResponse, messageID, 1, 21);
    FIELD(ladderListResponse, status, 4, 1);
    FIELD(ladderListResponse, accountName, 1, 32);
    FIELD(ladderListResponse, position, 4, 1);
    FIELD(ladderListResponse, score, 1, 1);
    FIELD(ladderListResponse, endOfList, 4, 1);
    MsgTypeEnd(&g_typeLadderListResponse, 1, OnLadderListResponse);

    MsgTypeBegin();
    FIELD(ignoreAddRequest, messageID, 1, 21);
    FIELD(ignoreAddRequest, sessionKey, 1, 17);
    FIELD(ignoreAddRequest, accountID, 4, 1);
    MsgTypeEnd(&g_typeIgnoreAddRequest, 1, OnIgnoreAddRequest);

    MsgTypeBegin();
    FIELD(ignoreAddResponse, messageID, 1, 21);
    FIELD(ignoreAddResponse, status, 4, 1);
    MsgTypeEnd(&g_typeIgnoreAddResponse, 1, OnIgnoreAddResponse);

    MsgTypeBegin();
    FIELD(keyLookupRequest, messageID, 1, 21);
    FIELD(keyLookupRequest, sessionKey, 1, 17);
    FIELD(keyLookupRequest, keyType, 4, 1);
    FIELD(keyLookupRequest, keyName, 1, 64);
    MsgTypeEnd(&g_typeKeyLookupRequest, 1, OnKeyLookupRequest);

    MsgTypeBegin();
    FIELD(keyLookupResponse, messageID, 1, 21);
    FIELD(keyLookupResponse, keyName, 1, 64);
    FIELD(keyLookupResponse, status, 4, 1);
    MsgTypeEnd(&g_typeKeyLookupResponse, 1, OnKeyLookupResponse);

    MsgTypeBegin();
    FIELD(serverNotice, code, 4, 1);
    FIELD(serverNotice, value, 4, 1);
    MsgTypeEnd(&g_typeServerNotice, 1, OnServerNotice);

    MsgTypeBegin();
    FIELD(totalUsersRequest, messageID, 1, 21);
    FIELD(totalUsersRequest, sessionKey, 1, 17);
    FIELD(totalUsersRequest, applicationID, 4, 1);
    MsgTypeEnd(&g_typeTotalUsersRequest, 1, OnTotalUsersRequest);

    MsgTypeBegin();
    FIELD(totalUsersResponse, messageID, 1, 21);
    FIELD(totalUsersResponse, status, 4, 1);
    FIELD(totalUsersResponse, total, 4, 1);
    MsgTypeEnd(&g_typeTotalUsersResponse, 1, OnTotalUsersResponse);

    MsgTypeBegin();
    FIELD(totalGamesRequest, messageID, 1, 21);
    FIELD(totalGamesRequest, sessionKey, 1, 17);
    FIELD(totalGamesRequest, applicationID, 4, 1);
    MsgTypeEnd(&g_typeTotalGamesRequest, 1, OnTotalGamesRequest);

    MsgTypeBegin();
    FIELD(totalGamesResponse, messageID, 1, 21);
    FIELD(totalGamesResponse, status, 4, 1);
    FIELD(totalGamesResponse, total, 4, 1);
    MsgTypeEnd(&g_typeTotalGamesResponse, 1, OnTotalGamesResponse);

    MsgTypeBegin();
    FIELD(universeListRequest, messageID, 1, 21);
    FIELD(universeListRequest, sessionKey, 1, 17);
    FIELD(universeListRequest, infoType, 4, 1);
    MsgTypeEnd(&g_typeUniverseListRequest, 1, OnUniverseListRequest);

    MsgTypeBegin();
    FIELD(universeListResponse, messageID, 1, 21);
    FIELD(universeListResponse, status, 4, 1);
    FIELD(universeListResponse, universeID, 4, 1);
    FIELD(universeListResponse, universeName, 1, 32);
    FIELD(universeListResponse, endOfList, 1, 1);
    MsgTypeEnd(&g_typeUniverseListResponse, 1, OnUniverseListResponse);

    MsgTypeBegin();
    FIELD(totalRankingsRequest, messageID, 1, 21);
    FIELD(totalRankingsRequest, sessionKey, 1, 17);
    FIELD(totalRankingsRequest, rankingType, 4, 1);
    MsgTypeEnd(&g_typeTotalRankingsRequest, 1, OnTotalRankingsRequest);

    MsgTypeBegin();
    FIELD(totalRankingsResponse, messageID, 1, 21);
    FIELD(totalRankingsResponse, status, 4, 1);
    FIELD(totalRankingsResponse, total, 4, 1);
    FIELD(totalRankingsResponse, channelTotal, 4, 1);
    MsgTypeEnd(&g_typeTotalRankingsResponse, 1, OnTotalRankingsResponse);

    return 0;
}

/* 0x003aab80 (8 B) */
void Unused1(void)
{
}

/* 0x003aab88 (8 B) */
void Unused2(void)
{
}

/* 0x003aab90 (8 B) */
void Unused3(void)
{
}

/* 0x003aab98 (8 B) */
void Unused4(void)
{
}

/* 0x003aaba0 (8 B) */
void Unused5(void)
{
}

/* 0x003aaba8 (8 B) */
void Unused6(void)
{
}

/* 0x003aabb0 (48 B) */
int OnSystemMessage(int connection, int context, int from, SystemMessage *message)
{
    if (g_onSystemMessage) g_onSystemMessage(connection, context, from, message);
    return sizeof(SystemMessage);
}

/* 0x003aabe0 (8 B) */
int OnWorldReport(int connection, int context, int from, WorldReport *message)
{
    return sizeof(WorldReport);
}

/* 0x003aabe8 (8 B) */
int OnPlayerReport(int connection, int context, int from, PlayerReport *message)
{
    return sizeof(PlayerReport);
}

/* 0x003aabf0 (8 B) */
int OnEndGameReport(int connection, int context, int from, EndGameReport *message)
{
    return sizeof(EndGameReport);
}

/* 0x003aabf8 (8 B) */
int OnSessionBeginRequest(int connection, int context, int from, SessionBeginRequest *message)
{
    return sizeof(SessionBeginRequest);
}

/* 0x003aac00 (48 B) */
int OnSessionBeginResponse(int connection, int context, int from, SessionBeginResponse *message)
{
    if (message->status == 0) strncpy(g_mediusSessionKey, message->sessionKey, SESSION_KEY_SIZE);
    if (g_onSessionBeginResponse) g_onSessionBeginResponse(connection, context, from, message);
    return sizeof(SessionBeginResponse);
}

/* 0x003aac88 (8 B) */
int OnSessionEndRequest(int connection, int context, int from, SessionEndRequest *message)
{
    return sizeof(SessionEndRequest);
}

/* 0x003aac90 (48 B) */
int OnSessionEndResponse(int connection, int context, int from, SessionEndResponse *message)
{
    if (message->status == 0) g_mediusSessionKey[0] = 0;
    if (g_onSessionEndResponse) g_onSessionEndResponse(connection, context, from, message);
    return sizeof(SessionEndResponse);
}

/* 0x003aacd8 (8 B) */
int OnAccountLoginRequest(int connection, int context, int from, AccountLoginRequest *message)
{
    return sizeof(AccountLoginRequest);
}

/* 0x003aace0 (48 B) */
int OnAccountLoginResponse(int connection, int context, int from, AccountLoginResponse *message)
{
    if (message->status == 0) MediusSetServerAddress(&message->connectInfo.addressList.address[1]);
    if (g_onAccountLoginResponse) g_onAccountLoginResponse(connection, context, from, message);
    return sizeof(AccountLoginResponse);
}

/* 0x003aad60 (8 B) */
int OnAccountLogoutRequest(int connection, int context, int from, AccountLogoutRequest *message)
{
    return sizeof(AccountLogoutRequest);
}

/* 0x003aad68 (48 B) */
int OnAccountLogoutResponse(int connection, int context, int from, AccountLogoutResponse *message)
{
    if (g_onAccountLogoutResponse) g_onAccountLogoutResponse(connection, context, from, message);
    return sizeof(AccountLogoutResponse);
}

/* 0x003aad98 (8 B) */
int OnAccountRegistrationRequest(int connection, int context, int from, AccountRegistrationRequest *message)
{
    return sizeof(AccountRegistrationRequest);
}

/* 0x003aada0 (48 B) */
int OnAccountRegistrationResponse(int connection, int context, int from, AccountRegistrationResponse *message)
{
    if (g_onAccountRegistrationResponse) g_onAccountRegistrationResponse(connection, context, from, message);
    return sizeof(AccountRegistrationResponse);
}

/* 0x003aadd0 (8 B) */
int OnAccountGetProfileRequest(int connection, int context, int from, AccountGetProfileRequest *message)
{
    return sizeof(AccountGetProfileRequest);
}

/* 0x003aadd8 (48 B) */
int OnAccountGetProfileResponse(int connection, int context, int from, AccountGetProfileResponse *message)
{
    if (g_onAccountGetProfileResponse) g_onAccountGetProfileResponse(connection, context, from, message);
    return sizeof(AccountGetProfileResponse);
}

/* 0x003aae08 (8 B) */
int OnAccountUpdateProfileRequest(int connection, int context, int from, AccountUpdateProfileRequest *message)
{
    return sizeof(AccountUpdateProfileRequest);
}

/* 0x003aae10 (48 B) */
int OnAccountUpdateProfileResponse(int connection, int context, int from, AccountUpdateProfileResponse *message)
{
    if (g_onAccountUpdateProfileResponse) g_onAccountUpdateProfileResponse(connection, context, from, message);
    return sizeof(AccountUpdateProfileResponse);
}

/* 0x003aae40 (8 B) */
int OnAccountUpdatePasswordRequest(int connection, int context, int from, AccountUpdatePasswordRequest *message)
{
    return sizeof(AccountUpdatePasswordRequest);
}

/* 0x003aae48 (48 B) */
int OnAccountUpdatePasswordResponse(int connection, int context, int from, AccountUpdatePasswordResponse *message)
{
    if (g_onAccountUpdatePasswordResponse) g_onAccountUpdatePasswordResponse(connection, context, from, message);
    return sizeof(AccountUpdatePasswordResponse);
}

/* 0x003aae78 (8 B) */
int OnAccountUpdateStatsRequest(int connection, int context, int from, AccountUpdateStatsRequest *message)
{
    return sizeof(AccountUpdateStatsRequest);
}

/* 0x003aae80 (48 B) */
int OnAccountUpdateStatsResponse(int connection, int context, int from, AccountUpdateStatsResponse *message)
{
    if (g_onAccountUpdateStatsResponse) g_onAccountUpdateStatsResponse(connection, context, from, message);
    return sizeof(AccountUpdateStatsResponse);
}

/* 0x003aaeb0 (8 B) */
int OnAnonymousLoginRequest(int connection, int context, int from, AnonymousLoginRequest *message)
{
    return sizeof(AnonymousLoginRequest);
}

/* 0x003aaeb8 (48 B) */
int OnAnonymousLoginResponse(int connection, int context, int from, AnonymousLoginResponse *message)
{
    if (g_onAnonymousLoginResponse) g_onAnonymousLoginResponse(connection, context, from, message);
    return sizeof(AnonymousLoginResponse);
}

/* 0x003aaee8 (8 B) */
int OnCreateChannelRequest(int connection, int context, int from, CreateChannelRequest *message)
{
    return sizeof(CreateChannelRequest);
}

/* 0x003aaef0 (48 B) */
int OnCreateChannelResponse(int connection, int context, int from, CreateChannelResponse *message)
{
    if (g_onCreateChannelResponse) g_onCreateChannelResponse(connection, context, from, message);
    return sizeof(CreateChannelResponse);
}

/* 0x003aaf20 (8 B) */
int OnCreateGameRequest(int connection, int context, int from, CreateGameRequest *message)
{
    return sizeof(CreateGameRequest);
}

/* 0x003aaf28 (48 B) */
int OnCreateGameResponse(int connection, int context, int from, CreateGameResponse *message)
{
    if (g_onCreateGameResponse) g_onCreateGameResponse(connection, context, from, message);
    return sizeof(CreateGameResponse);
}

/* 0x003aaf58 (8 B) */
int OnCreateWorldRequest(int connection, int context, int from, CreateWorldRequest *message)
{
    return sizeof(CreateWorldRequest);
}

/* 0x003aaf60 (48 B) */
int OnCreateWorldResponse(int connection, int context, int from, CreateWorldResponse *message)
{
    if (g_onCreateWorldResponse) g_onCreateWorldResponse(connection, context, from, message);
    return sizeof(CreateWorldResponse);
}

/* 0x003aaf90 (8 B) */
int OnJoinGameRequest(int connection, int context, int from, JoinGameRequest *message)
{
    return sizeof(JoinGameRequest);
}

/* 0x003aaf98 (48 B) */
int OnJoinGameResponse(int connection, int context, int from, JoinGameResponse *message)
{
    if (g_onJoinGameResponse) g_onJoinGameResponse(connection, context, from, message);
    return sizeof(JoinGameResponse);
}

/* 0x003aafc8 (8 B) */
int OnJoinChannelRequest(int connection, int context, int from, JoinChannelRequest *message)
{
    return sizeof(JoinChannelRequest);
}

/* 0x003aafd0 (48 B) */
int OnJoinChannelResponse(int connection, int context, int from, JoinChannelResponse *message)
{
    if (g_onJoinChannelResponse) g_onJoinChannelResponse(connection, context, from, message);
    return sizeof(JoinChannelResponse);
}

/* 0x003ab000 (8 B) */
int OnGetWorldsRequest(int connection, int context, int from, GetWorldsRequest *message)
{
    return sizeof(GetWorldsRequest);
}

/* 0x003ab008 (8 B) */
int OnSwitchSessionRequest(int connection, int context, int from, SwitchSessionRequest *message)
{
    return sizeof(SwitchSessionRequest);
}

/* 0x003ab010 (8 B) */
int OnGameListRequest(int connection, int context, int from, GameListRequest *message)
{
    return sizeof(GameListRequest);
}

/* 0x003ab018 (48 B) */
int OnGameListResponse(int connection, int context, int from, GameListResponse *message)
{
    if (g_onGameListResponse) g_onGameListResponse(connection, context, from, message);
    return sizeof(GameListResponse);
}

/* 0x003ab048 (8 B) */
int OnChannelListRequest(int connection, int context, int from, ChannelListRequest *message)
{
    return sizeof(ChannelListRequest);
}

/* 0x003ab050 (48 B) */
int OnChannelListResponse(int connection, int context, int from, ChannelListResponse *message)
{
    if (g_onChannelListResponse) g_onChannelListResponse(connection, context, from, message);
    return sizeof(ChannelListResponse);
}

/* 0x003ab080 (8 B) */
int OnChannelPlayerListRequest(int connection, int context, int from, ChannelPlayerListRequest *message)
{
    return sizeof(ChannelPlayerListRequest);
}

/* 0x003ab088 (48 B) */
int OnChannelPlayerListResponse(int connection, int context, int from, ChannelPlayerListResponse *message)
{
    if (g_onChannelPlayerListResponse) g_onChannelPlayerListResponse(connection, context, from, message);
    return sizeof(ChannelPlayerListResponse);
}

/* 0x003ab0b8 (8 B) */
int OnGamePlayerListRequest(int connection, int context, int from, GamePlayerListRequest *message)
{
    return sizeof(GamePlayerListRequest);
}

/* 0x003ab0c0 (48 B) */
int OnGamePlayerListResponse(int connection, int context, int from, GamePlayerListResponse *message)
{
    if (g_onGamePlayerListResponse) g_onGamePlayerListResponse(connection, context, from, message);
    return sizeof(GamePlayerListResponse);
}

/* 0x003ab0f0 (8 B) */
int OnPlayerInfoRequest(int connection, int context, int from, PlayerInfoRequest *message)
{
    return sizeof(PlayerInfoRequest);
}

/* 0x003ab0f8 (48 B) */
int OnPlayerInfoResponse(int connection, int context, int from, PlayerInfoResponse *message)
{
    if (g_onPlayerInfoResponse) g_onPlayerInfoResponse(connection, context, from, message);
    return sizeof(PlayerInfoResponse);
}

/* 0x003ab128 (8 B) */
int OnGameInfoRequest(int connection, int context, int from, GameInfoRequest *message)
{
    return sizeof(GameInfoRequest);
}

/* 0x003ab130 (48 B) */
int OnGameInfoResponse(int connection, int context, int from, GameInfoResponse *message)
{
    if (g_onGameInfoResponse) g_onGameInfoResponse(connection, context, from, message);
    return sizeof(GameInfoResponse);
}

/* 0x003ab160 (8 B) */
int OnChannelInfoRequest(int connection, int context, int from, ChannelInfoRequest *message)
{
    return sizeof(ChannelInfoRequest);
}

/* 0x003ab168 (48 B) */
int OnChannelInfoResponse(int connection, int context, int from, ChannelInfoResponse *message)
{
    if (g_onChannelInfoResponse) g_onChannelInfoResponse(connection, context, from, message);
    return sizeof(ChannelInfoResponse);
}

/* 0x003ab198 (8 B) */
int OnFindWorldByNameRequest(int connection, int context, int from, FindWorldByNameRequest *message)
{
    return sizeof(FindWorldByNameRequest);
}

/* 0x003ab1a0 (48 B) */
int OnFindWorldByNameResponse(int connection, int context, int from, FindWorldByNameResponse *message)
{
    if (g_onFindWorldByNameResponse) g_onFindWorldByNameResponse(connection, context, from, message);
    return sizeof(FindWorldByNameResponse);
}

/* 0x003ab1d0 (8 B) */
int OnFindPlayerRequest(int connection, int context, int from, FindPlayerRequest *message)
{
    return sizeof(FindPlayerRequest);
}

/* 0x003ab1d8 (48 B) */
int OnFindPlayerResponse(int connection, int context, int from, FindPlayerResponse *message)
{
    if (g_onFindPlayerResponse) g_onFindPlayerResponse(connection, context, from, message);
    return sizeof(FindPlayerResponse);
}

/* 0x003ab208 (8 B) of a message which is not registered */
int SizeOfMessage116(void)
{
    return 116;
}

/* 0x003ab210 (8 B) of a message which is not registered */
int SizeOfMessage28(void)
{
    return 28;
}

/* 0x003ab218 (8 B) */
int OnChatMessage(int connection, int context, int from, ChatMessage *message)
{
    return sizeof(ChatMessage);
}

/* 0x003ab220 (48 B) */
int OnChatForwardMessage(int connection, int context, int from, ChatForwardMessage *message)
{
    if (g_onChatForwardMessage) g_onChatForwardMessage(connection, context, from, message);
    return sizeof(ChatForwardMessage);
}

/* 0x003ab250 (8 B) */
int OnBuddyListRequest(int connection, int context, int from, BuddyListRequest *message)
{
    return sizeof(BuddyListRequest);
}

/* 0x003ab258 (48 B) */
int OnBuddyListResponse(int connection, int context, int from, BuddyListResponse *message)
{
    if (g_onBuddyListResponse) g_onBuddyListResponse(connection, context, from, message);
    return sizeof(BuddyListResponse);
}

/* 0x003ab288 (8 B) */
int OnBuddyAddRequest(int connection, int context, int from, BuddyAddRequest *message)
{
    return sizeof(BuddyAddRequest);
}

/* 0x003ab290 (48 B) */
int OnBuddyAddResponse(int connection, int context, int from, BuddyAddResponse *message)
{
    if (g_onBuddyAddResponse) g_onBuddyAddResponse(connection, context, from, message);
    return sizeof(BuddyAddResponse);
}

/* 0x003ab2c0 (8 B) */
int OnBuddyRemoveRequest(int connection, int context, int from, BuddyRemoveRequest *message)
{
    return sizeof(BuddyRemoveRequest);
}

/* 0x003ab2c8 (48 B) */
int OnBuddyRemoveResponse(int connection, int context, int from, BuddyRemoveResponse *message)
{
    if (g_onBuddyRemoveResponse) g_onBuddyRemoveResponse(connection, context, from, message);
    return sizeof(BuddyRemoveResponse);
}

/* 0x003ab2f8 (8 B) */
int OnBuddyAddConfirmRequest(int connection, int context, int from, BuddyAddConfirmRequest *message)
{
    return sizeof(BuddyAddConfirmRequest);
}

/* 0x003ab300 (48 B) */
int OnBuddyAddConfirmResponse(int connection, int context, int from, BuddyAddConfirmResponse *message)
{
    if (g_onBuddyAddConfirmResponse) g_onBuddyAddConfirmResponse(connection, context, from, message);
    return sizeof(BuddyAddConfirmResponse);
}

/* 0x003ab330 (48 B) */
int OnBuddyAddForwardRequest(int connection, int context, int from, BuddyAddForwardRequest *message)
{
    if (g_onBuddyAddForwardRequest) g_onBuddyAddForwardRequest(connection, context, from, message);
    return sizeof(BuddyAddForwardRequest);
}

/* 0x003ab360 (8 B) */
int OnBuddyAddForwardResponse(int connection, int context, int from, BuddyAddForwardResponse *message)
{
    return sizeof(BuddyAddForwardResponse);
}

/* 0x003ab368 (8 B) */
int OnPolicyRequest(int connection, int context, int from, PolicyRequest *message)
{
    return sizeof(PolicyRequest);
}

/* 0x003ab370 (48 B) */
int OnPolicyResponse(int connection, int context, int from, PolicyResponse *message)
{
    if (g_onPolicyResponse) g_onPolicyResponse(connection, context, from, message);
    return sizeof(PolicyResponse);
}

/* 0x003ab3a0 (8 B) */
int OnUserStateUpdate(int connection, int context, int from, UserStateUpdate *message)
{
    return sizeof(UserStateUpdate);
}

/* 0x003ab3a8 (8 B) */
int OnAnnouncementRequest(int connection, int context, int from, AnnouncementRequest *message)
{
    return sizeof(AnnouncementRequest);
}

/* 0x003ab3b0 (8 B) */
int OnAllAnnouncementsRequest(int connection, int context, int from, AllAnnouncementsRequest *message)
{
    return sizeof(AllAnnouncementsRequest);
}

/* 0x003ab3b8 (48 B) */
int OnAnnouncementResponse(int connection, int context, int from, AnnouncementResponse *message)
{
    if (g_onAnnouncementResponse) g_onAnnouncementResponse(connection, context, from, message);
    return sizeof(AnnouncementResponse);
}

/* 0x003ab3e8 (8 B) */
int OnSetGameListFilterRequest(int connection, int context, int from, SetGameListFilterRequest *message)
{
    return sizeof(SetGameListFilterRequest);
}

/* 0x003ab3f0 (48 B) */
int OnSetGameListFilterResponse(int connection, int context, int from, SetGameListFilterResponse *message)
{
    if (g_onSetGameListFilterResponse) g_onSetGameListFilterResponse(connection, context, from, message);
    return sizeof(SetGameListFilterResponse);
}

/* 0x003ab420 (8 B) */
int OnClearGameListFilterRequest(int connection, int context, int from, ClearGameListFilterRequest *message)
{
    return sizeof(ClearGameListFilterRequest);
}

/* 0x003ab428 (48 B) */
int OnClearGameListFilterResponse(int connection, int context, int from, ClearGameListFilterResponse *message)
{
    if (g_onClearGameListFilterResponse) g_onClearGameListFilterResponse(connection, context, from, message);
    return sizeof(ClearGameListFilterResponse);
}

/* 0x003ab458 (8 B) */
int OnGetGameListFilterRequest(int connection, int context, int from, GetGameListFilterRequest *message)
{
    return sizeof(GetGameListFilterRequest);
}

/* 0x003ab460 (48 B) */
int OnGetGameListFilterResponse(int connection, int context, int from, GetGameListFilterResponse *message)
{
    if (g_onGetGameListFilterResponse) g_onGetGameListFilterResponse(connection, context, from, message);
    return sizeof(GetGameListFilterResponse);
}

/* 0x003ab490 (8 B) */
int OnCreateClanRequest(int connection, int context, int from, CreateClanRequest *message)
{
    return sizeof(CreateClanRequest);
}

/* 0x003ab498 (48 B) */
int OnCreateClanResponse(int connection, int context, int from, CreateClanResponse *message)
{
    if (g_onCreateClanResponse) g_onCreateClanResponse(connection, context, from, message);
    return sizeof(CreateClanResponse);
}

/* 0x003ab4c8 (8 B) */
int OnDisbandClanRequest(int connection, int context, int from, DisbandClanRequest *message)
{
    return sizeof(DisbandClanRequest);
}

/* 0x003ab4d0 (48 B) */
int OnDisbandClanResponse(int connection, int context, int from, DisbandClanResponse *message)
{
    if (g_onDisbandClanResponse) g_onDisbandClanResponse(connection, context, from, message);
    return sizeof(DisbandClanResponse);
}

/* 0x003ab500 (8 B) */
int OnGetClanByIDRequest(int connection, int context, int from, GetClanByIDRequest *message)
{
    return sizeof(GetClanByIDRequest);
}

/* 0x003ab508 (48 B) */
int OnGetClanByIDResponse(int connection, int context, int from, GetClanByIDResponse *message)
{
    if (g_onGetClanByIDResponse) g_onGetClanByIDResponse(connection, context, from, message);
    return sizeof(GetClanByIDResponse);
}

/* 0x003ab538 (8 B) */
int OnGetClanByNameRequest(int connection, int context, int from, GetClanByNameRequest *message)
{
    return sizeof(GetClanByNameRequest);
}

/* 0x003ab540 (48 B) */
int OnGetClanByNameResponse(int connection, int context, int from, GetClanByNameResponse *message)
{
    if (g_onGetClanByNameResponse) g_onGetClanByNameResponse(connection, context, from, message);
    return sizeof(GetClanByNameResponse);
}

/* 0x003ab570 (8 B) */
int OnTransferClanLeadershipRequest(int connection, int context, int from, TransferClanLeadershipRequest *message)
{
    return sizeof(TransferClanLeadershipRequest);
}

/* 0x003ab578 (48 B) */
int OnTransferClanLeadershipResponse(int connection, int context, int from, TransferClanLeadershipResponse *message)
{
    if (g_onTransferClanLeadershipResponse) g_onTransferClanLeadershipResponse(connection, context, from, message);
    return sizeof(TransferClanLeadershipResponse);
}

/* 0x003ab5a8 (8 B) */
int OnInviteToClanRequest(int connection, int context, int from, InviteToClanRequest *message)
{
    return sizeof(InviteToClanRequest);
}

/* 0x003ab5b0 (48 B) */
int OnInviteToClanResponse(int connection, int context, int from, InviteToClanResponse *message)
{
    if (g_onInviteToClanResponse) g_onInviteToClanResponse(connection, context, from, message);
    return sizeof(InviteToClanResponse);
}

/* 0x003ab5e0 (8 B) */
int OnRemoveFromClanRequest(int connection, int context, int from, RemoveFromClanRequest *message)
{
    return sizeof(RemoveFromClanRequest);
}

/* 0x003ab5e8 (48 B) */
int OnRemoveFromClanResponse(int connection, int context, int from, RemoveFromClanResponse *message)
{
    if (g_onRemoveFromClanResponse) g_onRemoveFromClanResponse(connection, context, from, message);
    return sizeof(RemoveFromClanResponse);
}

/* 0x003ab618 (8 B) */
int OnAnswerClanInvitationRequest(int connection, int context, int from, AnswerClanInvitationRequest *message)
{
    return sizeof(AnswerClanInvitationRequest);
}

/* 0x003ab620 (48 B) */
int OnAnswerClanInvitationResponse(int connection, int context, int from, AnswerClanInvitationResponse *message)
{
    if (g_onAnswerClanInvitationResponse) g_onAnswerClanInvitationResponse(connection, context, from, message);
    return sizeof(AnswerClanInvitationResponse);
}

/* 0x003ab650 (8 B) */
int OnCheckClanInvitationsRequest(int connection, int context, int from, CheckClanInvitationsRequest *message)
{
    return sizeof(CheckClanInvitationsRequest);
}

/* 0x003ab658 (48 B) */
int OnCheckClanInvitationsResponse(int connection, int context, int from, CheckClanInvitationsResponse *message)
{
    if (g_onCheckClanInvitationsResponse) g_onCheckClanInvitationsResponse(connection, context, from, message);
    return sizeof(CheckClanInvitationsResponse);
}

/* 0x003ab688 (8 B) */
int OnClanInvitationsSentRequest(int connection, int context, int from, ClanInvitationsSentRequest *message)
{
    return sizeof(ClanInvitationsSentRequest);
}

/* 0x003ab690 (48 B) */
int OnClanInvitationsSentResponse(int connection, int context, int from, ClanInvitationsSentResponse *message)
{
    if (g_onClanInvitationsSentResponse) g_onClanInvitationsSentResponse(connection, context, from, message);
    return sizeof(ClanInvitationsSentResponse);
}

/* 0x003ab6c0 (8 B) */
int OnRespondToClanInvitationRequest(int connection, int context, int from, RespondToClanInvitationRequest *message)
{
    return sizeof(RespondToClanInvitationRequest);
}

/* 0x003ab6c8 (48 B) */
int OnRespondToClanInvitationResponse(int connection, int context, int from, RespondToClanInvitationResponse *message)
{
    if (g_onRespondToClanInvitationResponse) g_onRespondToClanInvitationResponse(connection, context, from, message);
    return sizeof(RespondToClanInvitationResponse);
}

/* 0x003ab6f8 (8 B) */
int OnRevokeClanInvitationRequest(int connection, int context, int from, RevokeClanInvitationRequest *message)
{
    return sizeof(RevokeClanInvitationRequest);
}

/* 0x003ab700 (48 B) */
int OnRevokeClanInvitationResponse(int connection, int context, int from, RevokeClanInvitationResponse *message)
{
    if (g_onRevokeClanInvitationResponse) g_onRevokeClanInvitationResponse(connection, context, from, message);
    return sizeof(RevokeClanInvitationResponse);
}

/* 0x003ab730 (8 B) */
int OnSendClanMessageRequest(int connection, int context, int from, SendClanMessageRequest *message)
{
    return sizeof(SendClanMessageRequest);
}

/* 0x003ab738 (48 B) */
int OnSendClanMessageResponse(int connection, int context, int from, SendClanMessageResponse *message)
{
    if (g_onSendClanMessageResponse) g_onSendClanMessageResponse(connection, context, from, message);
    return sizeof(SendClanMessageResponse);
}

/* 0x003ab768 (8 B) */
int OnGetClanMessagesRequest(int connection, int context, int from, GetClanMessagesRequest *message)
{
    return sizeof(GetClanMessagesRequest);
}

/* 0x003ab770 (48 B) */
int OnGetClanMessagesResponse(int connection, int context, int from, GetClanMessagesResponse *message)
{
    if (g_onGetClanMessagesResponse) g_onGetClanMessagesResponse(connection, context, from, message);
    return sizeof(GetClanMessagesResponse);
}

/* 0x003ab7a0 (8 B) */
int OnModifyClanMessageRequest(int connection, int context, int from, ModifyClanMessageRequest *message)
{
    return sizeof(ModifyClanMessageRequest);
}

/* 0x003ab7a8 (48 B) */
int OnModifyClanMessageResponse(int connection, int context, int from, ModifyClanMessageResponse *message)
{
    if (g_onModifyClanMessageResponse) g_onModifyClanMessageResponse(connection, context, from, message);
    return sizeof(ModifyClanMessageResponse);
}

/* 0x003ab7d8 (8 B) */
int OnAnswerClanChallengeRequest(int connection, int context, int from, AnswerClanChallengeRequest *message)
{
    return sizeof(AnswerClanChallengeRequest);
}

/* 0x003ab7e0 (48 B) */
int OnAnswerClanChallengeResponse(int connection, int context, int from, AnswerClanChallengeResponse *message)
{
    if (g_onAnswerClanChallengeResponse) g_onAnswerClanChallengeResponse(connection, context, from, message);
    return sizeof(AnswerClanChallengeResponse);
}

/* 0x003ab810 (8 B) */
int OnRevokeClanChallengeRequest(int connection, int context, int from, RevokeClanChallengeRequest *message)
{
    return sizeof(RevokeClanChallengeRequest);
}

/* 0x003ab818 (48 B) */
int OnRevokeClanChallengeResponse(int connection, int context, int from, RevokeClanChallengeResponse *message)
{
    if (g_onRevokeClanChallengeResponse) g_onRevokeClanChallengeResponse(connection, context, from, message);
    return sizeof(RevokeClanChallengeResponse);
}

/* 0x003ab848 (8 B) */
int OnRequestClanChallengeRequest(int connection, int context, int from, RequestClanChallengeRequest *message)
{
    return sizeof(RequestClanChallengeRequest);
}

/* 0x003ab850 (48 B) */
int OnRequestClanChallengeResponse(int connection, int context, int from, RequestClanChallengeResponse *message)
{
    if (g_onRequestClanChallengeResponse) g_onRequestClanChallengeResponse(connection, context, from, message);
    return sizeof(RequestClanChallengeResponse);
}

/* 0x003ab880 (8 B) */
int OnConfirmClanChallengeRequest(int connection, int context, int from, ConfirmClanChallengeRequest *message)
{
    return sizeof(ConfirmClanChallengeRequest);
}

/* 0x003ab888 (48 B) */
int OnConfirmClanChallengeResponse(int connection, int context, int from, ConfirmClanChallengeResponse *message)
{
    if (g_onConfirmClanChallengeResponse) g_onConfirmClanChallengeResponse(connection, context, from, message);
    return sizeof(ConfirmClanChallengeResponse);
}

/* 0x003ab8b8 (8 B) */
int OnMyClansRequest(int connection, int context, int from, MyClansRequest *message)
{
    return sizeof(MyClansRequest);
}

/* 0x003ab8c0 (48 B) */
int OnMyClansResponse(int connection, int context, int from, MyClansResponse *message)
{
    if (g_onMyClansResponse) g_onMyClansResponse(connection, context, from, message);
    return sizeof(MyClansResponse);
}

/* 0x003ab8f0 (8 B) */
int OnClanChallengesRequest(int connection, int context, int from, ClanChallengesRequest *message)
{
    return sizeof(ClanChallengesRequest);
}

/* 0x003ab8f8 (48 B) */
int OnClanChallengesResponse(int connection, int context, int from, ClanChallengesResponse *message)
{
    if (g_onClanChallengesResponse) g_onClanChallengesResponse(connection, context, from, message);
    return sizeof(ClanChallengesResponse);
}

/* 0x003ab928 (8 B) */
int OnDeleteClanMessageRequest(int connection, int context, int from, DeleteClanMessageRequest *message)
{
    return sizeof(DeleteClanMessageRequest);
}

/* 0x003ab930 (48 B) */
int OnDeleteClanMessageResponse(int connection, int context, int from, DeleteClanMessageResponse *message)
{
    if (g_onDeleteClanMessageResponse) g_onDeleteClanMessageResponse(connection, context, from, message);
    return sizeof(DeleteClanMessageResponse);
}

/* 0x003ab960 (8 B) */
int OnMyClanMessagesRequest(int connection, int context, int from, MyClanMessagesRequest *message)
{
    return sizeof(MyClanMessagesRequest);
}

/* 0x003ab968 (48 B) */
int OnMyClanMessagesResponse(int connection, int context, int from, MyClanMessagesResponse *message)
{
    if (g_onMyClanMessagesResponse) g_onMyClanMessagesResponse(connection, context, from, message);
    return sizeof(MyClanMessagesResponse);
}

/* 0x003ab998 (8 B) */
int OnUpdateClanLadderRequest(int connection, int context, int from, UpdateClanLadderRequest *message)
{
    return sizeof(UpdateClanLadderRequest);
}

/* 0x003ab9a0 (48 B) */
int OnUpdateClanLadderResponse(int connection, int context, int from, UpdateClanLadderResponse *message)
{
    if (g_onUpdateClanLadderResponse) g_onUpdateClanLadderResponse(connection, context, from, message);
    return sizeof(UpdateClanLadderResponse);
}

/* 0x003ab9d0 (8 B) */
int OnUpdateClanStatsRequest(int connection, int context, int from, UpdateClanStatsRequest *message)
{
    return sizeof(UpdateClanStatsRequest);
}

/* 0x003ab9d8 (48 B) */
int OnUpdateClanStatsResponse(int connection, int context, int from, UpdateClanStatsResponse *message)
{
    if (g_onUpdateClanStatsResponse) g_onUpdateClanStatsResponse(connection, context, from, message);
    return sizeof(UpdateClanStatsResponse);
}

/* 0x003aba08 (8 B) */
int OnGetMyIPRequest(int connection, int context, int from, GetMyIPRequest *message)
{
    return sizeof(GetMyIPRequest);
}

/* 0x003aba10 (48 B) */
int OnGetMyIPResponse(int connection, int context, int from, GetMyIPResponse *message)
{
    if (g_onGetMyIPResponse) g_onGetMyIPResponse(connection, context, from, message);
    return sizeof(GetMyIPResponse);
}

/* 0x003aba40 (8 B) */
int OnVersionServerRequest(int connection, int context, int from, VersionServerRequest *message)
{
    return sizeof(VersionServerRequest);
}

/* 0x003aba48 (48 B) */
int OnVersionServerResponse(int connection, int context, int from, VersionServerResponse *message)
{
    if (g_onVersionServerResponse) g_onVersionServerResponse(connection, context, from, message);
    return sizeof(VersionServerResponse);
}

/* 0x003aba78 (8 B) */
int OnGetWorldSecurityLevelRequest(int connection, int context, int from, GetWorldSecurityLevelRequest *message)
{
    return sizeof(GetWorldSecurityLevelRequest);
}

/* 0x003aba80 (48 B) */
int OnGetWorldSecurityLevelResponse(int connection, int context, int from, GetWorldSecurityLevelResponse *message)
{
    if (g_onGetWorldSecurityLevelResponse) g_onGetWorldSecurityLevelResponse(connection, context, from, message);
    return sizeof(GetWorldSecurityLevelResponse);
}

/* 0x003abab0 (8 B) */
int OnSetLobbyFilterRequest(int connection, int context, int from, SetLobbyFilterRequest *message)
{
    return sizeof(SetLobbyFilterRequest);
}

/* 0x003abab8 (48 B) */
int OnSetLobbyFilterResponse(int connection, int context, int from, SetLobbyFilterResponse *message)
{
    if (g_onSetLobbyFilterResponse) g_onSetLobbyFilterResponse(connection, context, from, message);
    return sizeof(SetLobbyFilterResponse);
}

/* 0x003abae8 (8 B) */
int OnAccountDeleteRequest(int connection, int context, int from, AccountDeleteRequest *message)
{
    return sizeof(AccountDeleteRequest);
}

/* 0x003abaf0 (48 B) */
int OnAccountDeleteResponse(int connection, int context, int from, AccountDeleteResponse *message)
{
    if (g_onAccountDeleteResponse) g_onAccountDeleteResponse(connection, context, from, message);
    return sizeof(AccountDeleteResponse);
}

/* 0x003abb20 (8 B) */
int OnAccountGetIDRequest(int connection, int context, int from, AccountGetIDRequest *message)
{
    return sizeof(AccountGetIDRequest);
}

/* 0x003abb28 (48 B) */
int OnAccountGetIDResponse(int connection, int context, int from, AccountGetIDResponse *message)
{
    if (g_onAccountGetIDResponse) g_onAccountGetIDResponse(connection, context, from, message);
    return sizeof(AccountGetIDResponse);
}

/* 0x003abb58 (8 B) */
int OnLocationsRequest(int connection, int context, int from, LocationsRequest *message)
{
    return sizeof(LocationsRequest);
}

/* 0x003abb60 (48 B) */
int OnLocationsResponse(int connection, int context, int from, LocationsResponse *message)
{
    if (g_onLocationsResponse) g_onLocationsResponse(connection, context, from, message);
    return sizeof(LocationsResponse);
}

/* 0x003abb90 (8 B) */
int OnPickLocationRequest(int connection, int context, int from, PickLocationRequest *message)
{
    return sizeof(PickLocationRequest);
}

/* 0x003abb98 (48 B) */
int OnPickLocationResponse(int connection, int context, int from, PickLocationResponse *message)
{
    if (g_onPickLocationResponse) g_onPickLocationResponse(connection, context, from, message);
    return sizeof(PickLocationResponse);
}

/* 0x003abbc8 (8 B) */
int OnIgnoreListRequest(int connection, int context, int from, IgnoreListRequest *message)
{
    return sizeof(IgnoreListRequest);
}

/* 0x003abbd0 (48 B) */
int OnIgnoreListResponse(int connection, int context, int from, IgnoreListResponse *message)
{
    if (g_onIgnoreListResponse) g_onIgnoreListResponse(connection, context, from, message);
    return sizeof(IgnoreListResponse);
}

/* 0x003abc00 (8 B) */
int OnLadderPositionRequest(int connection, int context, int from, LadderPositionRequest *message)
{
    return sizeof(LadderPositionRequest);
}

/* 0x003abc08 (48 B) */
int OnLadderPositionResponse(int connection, int context, int from, LadderPositionResponse *message)
{
    if (g_onLadderPositionResponse) g_onLadderPositionResponse(connection, context, from, message);
    return sizeof(LadderPositionResponse);
}

/* 0x003abc38 (8 B) */
int OnLadderListRequest(int connection, int context, int from, LadderListRequest *message)
{
    return sizeof(LadderListRequest);
}

/* 0x003abc40 (48 B) */
int OnLadderListResponse(int connection, int context, int from, LadderListResponse *message)
{
    if (g_onLadderListResponse) g_onLadderListResponse(connection, context, from, message);
    return sizeof(LadderListResponse);
}

/* 0x003abc70 (8 B) */
int OnIgnoreAddRequest(int connection, int context, int from, IgnoreAddRequest *message)
{
    return sizeof(IgnoreAddRequest);
}

/* 0x003abc78 (48 B) */
int OnIgnoreAddResponse(int connection, int context, int from, IgnoreAddResponse *message)
{
    if (g_onIgnoreAddResponse) g_onIgnoreAddResponse(connection, context, from, message);
    return sizeof(IgnoreAddResponse);
}

/* 0x003abca8 (8 B) */
int OnKeyLookupRequest(int connection, int context, int from, KeyLookupRequest *message)
{
    return sizeof(KeyLookupRequest);
}

/* 0x003abcb0 (48 B) */
int OnKeyLookupResponse(int connection, int context, int from, KeyLookupResponse *message)
{
    if (g_onKeyLookupResponse) g_onKeyLookupResponse(connection, context, from, message);
    return sizeof(KeyLookupResponse);
}

/* 0x003abce0 (48 B) */
int OnServerNotice(int connection, int context, int from, ServerNotice *message)
{
    if (g_onServerNotice) g_onServerNotice(connection, context, from, message);
    return sizeof(ServerNotice);
}

/* 0x003abd10 (8 B) */
int OnTotalUsersRequest(int connection, int context, int from, TotalUsersRequest *message)
{
    return sizeof(TotalUsersRequest);
}

/* 0x003abd18 (48 B) */
int OnTotalUsersResponse(int connection, int context, int from, TotalUsersResponse *message)
{
    if (g_onTotalUsersResponse) g_onTotalUsersResponse(connection, context, from, message);
    return sizeof(TotalUsersResponse);
}

/* 0x003abd48 (8 B) */
int OnTotalGamesRequest(int connection, int context, int from, TotalGamesRequest *message)
{
    return sizeof(TotalGamesRequest);
}

/* 0x003abd50 (48 B) */
int OnTotalGamesResponse(int connection, int context, int from, TotalGamesResponse *message)
{
    if (g_onTotalGamesResponse) g_onTotalGamesResponse(connection, context, from, message);
    return sizeof(TotalGamesResponse);
}

/* 0x003abd80 (8 B) */
int OnUniverseListRequest(int connection, int context, int from, UniverseListRequest *message)
{
    return sizeof(UniverseListRequest);
}

/* 0x003abd88 (48 B) */
int OnUniverseListResponse(int connection, int context, int from, UniverseListResponse *message)
{
    if (g_onUniverseListResponse) g_onUniverseListResponse(connection, context, from, message);
    return sizeof(UniverseListResponse);
}

/* 0x003abdb8 (8 B) */
int OnTotalRankingsRequest(int connection, int context, int from, TotalRankingsRequest *message)
{
    return sizeof(TotalRankingsRequest);
}

/* 0x003abdc0 (48 B) */
int OnTotalRankingsResponse(int connection, int context, int from, TotalRankingsResponse *message)
{
    if (g_onTotalRankingsResponse) g_onTotalRankingsResponse(connection, context, from, message);
    return sizeof(TotalRankingsResponse);
}
