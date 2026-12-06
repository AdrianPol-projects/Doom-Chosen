//
// Doom Chosen: online lobbies in the Multiplayer menu (MIT license, see chosen/LICENSE).
// See ch_online.h; the lobby protocol is in chosen/chosen_online.cpp.
//

#include "ch_modes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ch_bot.h"
#include "ch_online.h"
#include "chosen/chosen_online.h"
#include "d_player.h"
#include "doomdef.h"
#include "doomstat.h"
#include "hu_message.h"
#include "i_printf.h"
#include "m_config.h"
#include "m_argv.h"
#include "m_misc.h"
#include "mp_start.h"
#include "nw_client.h"
#include "p_mobj.h"
#include "nw_sdl.h"
#include "nw_server.h"

static const char *online_server = "";
static const char *online_key = "";
static const char *online_password = "";
static boolean online_lobby;
static int online_join_policy;  // 0 anybody can join the running game, 1 the host lets each in, 2 locked
static const char *const join_policies[] = {"open", "ask", "closed"};

void CH_BindVariables(void)
{
    M_BindStr("online_server", &online_server, "", wad_no,
              "Relay server for online lobbies (empty: the public one, " CHOSEN_PUBLIC_SERVER ")");
    M_BindStr("online_key", &online_key, "", wad_no, "Key of the relay server (a public server needs none)");
    M_BindStr("online_password", &online_password, "", wad_no, "Password of a private online lobby");
    M_BindBool("online_lobby", &online_lobby, NULL, true, wad_no,
               "Create Game also opens a lobby on the relay server (no port forwarding)");
    M_BindNum("online_join_policy", &online_join_policy, NULL, 0, 0, 2, wad_no,
              "Who may join your lobby's running game (0 anybody, 1 you let each player in, 2 locked)");
    M_BindNum("bots", &ch_bots, NULL, 0, 0, MAXPLAYERS - 1, wad_no, "Bots in new network games");
    M_BindNum("match", &ch_match, NULL, 0, 0, 2, wad_no,
              "Match type of new deathmatch network games (0 deathmatch, 1 gun game, 2 last man standing)");
    M_BindNum("bot_skill", &ch_bot_skill, NULL, 1, 0, 3, wad_no, "Skill of the bots (0 easy - 3 nightmare)");
}

// ---- the engine's side for chosen_online ----

static void Print(const char *line)
{
    I_Printf(VB_INFO, "%s", line);
}

static void Chat(const char *who, const char *text)
{
    if (who[0])
    {
        displaymsg("%s: %s", who, text);
    }
    else
    {
        displaymsg("%s", text);
    }
}

static const char *PlayerName(void)
{
    return nw_player_name;
}

// everybody in a lobby needs the same game: the IWAD's mission
static const char *GameDir(void)
{
    switch (gamemission)
    {
        case doom:
            return gamemode == shareware ? "doom1" : "doom";
        case doom2:
            return "doom2";
        case pack_tnt:
            return "tnt";
        case pack_plut:
            return "plutonia";
        case pack_chex:
        case pack_chex3v:
            return "chex";
        case pack_hacx:
            return "hacx";
        case pack_rekkr:
            return "rekkr";
        case pack_freedoom:
            return gamemode == commercial ? "freedoom2" : "freedoom1";
        default:
            return "doom";
    }
}

static void HostStart(const char *map, int max_players, int bots)
{
    // the server is already running: Create Game started it
}

static void ConnectTo(int port)
{
    char address[32];
    M_snprintf(address, sizeof(address), "127.0.0.1:%d", port);
    MP_RequestJoin(address);
}

static void JsonString(char **p, char *end, const char *text)
{
    *p += M_snprintf(*p, end - *p, "\"");
    for (; *text && *p < end - 3; text++)
    {
        if (*text == '"' || *text == '\\')
        {
            *(*p)++ = '\\';
        }
        if ((unsigned char)*text >= 32 && (unsigned char)*text < 127)
        {
            *(*p)++ = *text;
        }
    }
    *p += M_snprintf(*p, end - *p, "\"");
}

// the dashboard's stats (the format of NotBlood Chosen's online.cpp)
static const char *Stats(void)
{
    static char buf[4096];
    char *p = buf, *end = buf + sizeof(buf) - 64;
    static const char *const names[] = {"Green", "Indigo", "Brown", "Red"};

    if (gamestate != GS_LEVEL)
    {
        return NULL;
    }
    p += M_snprintf(p, end - p, "{\"v\":1,\"mode\":\"%s\",\"level\":", deathmatch ? "Deathmatch" : "Co-op");
    JsonString(&p, end, MapName(gameepisode, gamemap));
    p += M_snprintf(p, end - p, ",\"diff\":\"\",\"players\":[");
    for (int i = 0, first = 1; i < MAXPLAYERS && p < end - 400; i++)
    {
        player_t *pl = &players[i];
        int frags = 0;
        if (!playeringame[i])
        {
            continue;
        }
        for (int j = 0; j < MAXPLAYERS; j++)
        {
            frags += j == i ? -pl->frags[j] : pl->frags[j];
        }
        p += M_snprintf(p, end - p, "%s{\"id\":%d,\"name\":", first ? "" : ",", i + 1);
        first = 0;
        JsonString(&p, end, CH_IsBot(i) ? "Bot" : names[i]);
        p += M_snprintf(p, end - p,
                        ",\"alive\":%d,\"health\":%d,\"armor\":[%d,0,0],\"weapon\":\"\",\"wid\":%d,\"ammo\":0,"
                        "\"weapons\":[],\"keys\":[],\"items\":[],\"powerups\":[],\"frags\":%d,\"deaths\":0,\"ping\":0",
                        pl->playerstate != PST_DEAD, pl->health, pl->armorpoints, pl->readyweapon, frags);
        if (pl->mo)
        {
            p += M_snprintf(p, end - p, ",\"x\":%d,\"y\":%d,\"z\":%d,\"ang\":%d", pl->mo->x >> FRACBITS,
                            pl->mo->y >> FRACBITS, pl->mo->z >> FRACBITS, (int)(pl->mo->angle >> 21));
        }
        p += M_snprintf(p, end - p, "}");
    }
    M_snprintf(p, end + 60 - p, "],\"enemies\":[]}");
    return buf;
}

static void Command(int argc, const char *a0, const char *a1, const char *a2, const char *a3, const char *a4)
{
    const char *argv[5] = {a0, a1, a2, a3, a4};
    Chosen_SetServer(online_server);
    Chosen_SetKey(online_key);
    Chosen_SetPassword(online_password);
    Chosen_SetJoinPolicy(join_policies[online_join_policy]);
    Chosen_Command(argc, argv);
}

void CH_OnlineInit(void)
{
    static const chosen_engine_t engine = {
        CHOSEN_NAME, CHOSEN_VERSION, CHOSEN_PUBLIC_SERVER, "MAP01", MAXPLAYERS,
        Print, PlayerName, GameDir, NW_SDL_Port, HostStart, ConnectTo, Chat, Stats,
    };
    Chosen_Init(&engine);

    // -online_key KEY: the server key (the web version passes the one its server's page remembers)
    int k = M_CheckParmWithArgs("-online_key", 1);
    if (k)
    {
        online_key = myargv[k + 1];
    }

    // -online_join "lobby": straight into a lobby (the server's web page links games this way)
    int p = M_CheckParmWithArgs("-online_join", 1);
    if (p)
    {
        CH_JoinLobby(myargv[p + 1]);
    }
}

void CH_OnlineFrame(void)
{
    // the menu's "Join During Game" changed while hosting: the relay hears it
    if (strcmp(Chosen_GetJoinPolicy(), join_policies[online_join_policy]))
    {
        Chosen_SetJoinPolicy(join_policies[online_join_policy]);
    }
    Chosen_Frame();
}

const char *CH_JoinRequest(void)
{
    return Chosen_JoinRequest();
}

void CH_AnswerJoin(boolean yes)
{
    Chosen_AnswerJoin(yes);
}

void CH_HostLobby(void)
{
    char players[8], bots[8];
    if (!online_lobby)
    {
        return;
    }
    M_snprintf(players, sizeof(players), "%d", MAXPLAYERS);
    M_snprintf(bots, sizeof(bots), "%d", ch_bots);
    Command(5, "online_host", nw_servername && nw_servername[0] ? nw_servername : nw_player_name, "-", players, bots);
}

void CH_LeaveLobby(void)
{
    if (Chosen_InLobby() || Chosen_Busy())
    {
        Command(1, "online_leave", NULL, NULL, NULL, NULL);
    }
}

void CH_ListLobbies(void)
{
    Command(1, "online_list", NULL, NULL, NULL, NULL);
}

boolean CH_ListDone(void)
{
    return !Chosen_Busy();
}

static void Field(const char *line, int n, char *out, int size)
{
    while (n-- > 0 && (line = strchr(line, '\t')))
    {
        line++;
    }
    if (!line)
    {
        out[0] = '\0';
        return;
    }
    int len = (int)strcspn(line, "\t\n");
    M_snprintf(out, size, "%.*s", len, line);
}

boolean CH_GetLobby(int index, char *name, int name_size, char *host, int host_size, int *players, int *max_players,
                    boolean *locked)
{
    const char *line = Chosen_Lobbies();
    char num[16];

    while (index-- > 0 && line && *line)
    {
        line = strchr(line, '\n');
        line = line ? line + 1 : NULL;
    }
    if (!line || !*line)
    {
        return false;
    }
    Field(line, 0, name, name_size);
    Field(line, 1, host, host_size);
    Field(line, 2, num, sizeof(num));
    *players = atoi(num);
    Field(line, 3, num, sizeof(num));
    *max_players = atoi(num);
    Field(line, 5, num, sizeof(num));
    *locked = num[0] == '1';
    return true;
}

void CH_JoinLobby(const char *name)
{
    Command(2, "online_join", name, NULL, NULL, NULL);
}

const char *CH_OnlineState(void)
{
    return Chosen_State();
}

boolean CH_InLobby(void)
{
    return Chosen_InLobby() || Chosen_Busy();
}
