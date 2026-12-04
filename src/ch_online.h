//
// Doom Chosen: online lobbies in the Multiplayer menu (MIT license, see chosen/LICENSE).
//
// Create Game with "Online Lobby" on opens a lobby on the relay server (online_server, empty: the
// public one) for the server it starts; Join Game > Find Online Lobbies lists the lobbies and
// joins one through the relay's tunnel. Nobody forwards ports.
//

#ifndef CH_ONLINE_H
#define CH_ONLINE_H

#include "doomtype.h"

#define CHOSEN_NAME "Doom Chosen"
#define CHOSEN_VERSION "1.3"
#ifndef CHOSEN_PUBLIC_SERVER
#define CHOSEN_PUBLIC_SERVER "doom.pi-mole.com"
#endif

void CH_BindVariables(void);   // config: online_server, online_key, online_lobby, bots, bot_skill
void CH_OnlineInit(void);
void CH_OnlineFrame(void);      // every frame (MP_StartTick)

// Create Game was chosen: opens the lobby when "Online Lobby" is on
void CH_HostLobby(void);
// the network game ends
void CH_LeaveLobby(void);

// Find Online Lobbies: starts listing; CH_ListDone() once the answer is in
void CH_ListLobbies(void);
boolean CH_ListDone(void);
// the lobbies of the list, one at a time (false after the last)
boolean CH_GetLobby(int index, char *name, int name_size, char *host, int host_size, int *players, int *max_players,
                    boolean *locked);
void CH_JoinLobby(const char *name);
// host, "Join During Game: Host Lets In": the oldest player waiting ("" when nobody waits), the answer
const char *CH_JoinRequest(void);
void CH_AnswerJoin(boolean yes);

const char *CH_OnlineState(void);   // the last message, for the wait screen
boolean CH_InLobby(void);

#endif
