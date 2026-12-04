//
//  Copyright (C) 2026 Roman Fomin
//
//  This program is free software; you can redistribute it and/or
//  modify it under the terms of the GNU General Public License
//  as published by the Free Software Foundation; either version 2
//  of the License, or (at your option) any later version.
//
//  This program is distributed in the hope that it will be useful,
//  but WITHOUT ANY WARRANTY; without even the implied warranty of
//  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//  GNU General Public License for more details.

#include "ch_online.h"
#include "doomdef.h"
#include "doomstat.h"
#include "mn_container.h"
#include "mn_multiplayer.h"
#include "nw_defs.h"

#define MN_LAYOUT {.max_width = MN_PX(500), .items_min_width = MN_PX(250)}

#define MN_NUM(lbl, key, sfx, desc)   \
    {.label = (lbl),                  \
     .cfg = (key),                    \
     .type = ItemType_Number,         \
     .suffix = (sfx),                 \
     .description = (desc)}

#define MN_ACTION(lbl, act, desc) \
    {.label = (lbl),              \
     .type = ItemType_Action,     \
     .action = (act),             \
     .description = (desc)}

#define MN_TOGGLE_INV(lbl, key, desc) \
    {.label = (lbl),                  \
     .cfg = (key),                    \
     .type = ItemType_Toggle,         \
     .flags = MN_ITEM_INVERTED,       \
     .description = (desc)}

// The skill names follow the current IWAD, as the setup tool does.

static const char *doom_skills[] = {
    "I'm too young to die.", "Hey, not too rough.", "Hurt me plenty.",
    "Ultra-Violence.", "NIGHTMARE!",
};

static const char *chex_skills[] = {
    "Easy does it", "Not so sticky", "Gobs of goo", "Extreme ooze",
    "SUPER SLIMEY!",
};

static const char *hacx_skills[] = {
    "Please don't shoot!", "Aggrh, I need health!", "Let's rip them apart!",
    "I am immortal", "INSANITY!",
};

static const char *rekkr_skills[] = {
    "Scrapper", "Brawler", "Fighter", "Wrecker", "BERSERKER",
};

static const char *freedoom_skills[] = {
    "Please don't kill me!", "Will this hurt?", "Bring on the pain.",
    "Extreme carnage.", "MAYHEM!",
};

static void MP_GetSkillStrings(mn_item_t *item)
{
    const char **skills = doom_skills;

    switch (gamemission)
    {
        case pack_chex:
        case pack_chex3v:
            skills = chex_skills;
            break;

        case pack_hacx:
            skills = hacx_skills;
            break;

        case pack_rekkr:
            skills = rekkr_skills;
            break;

        case pack_freedoom:
            skills = freedoom_skills;
            break;

        default:
            break;
    }

    item->choices = skills;
    item->num_choices = 5;
}

static const char *game_type_strings[] = {
    "Co-operative", "Deathmatch", "Deathmatch 2.0", "Deathmatch 3.0",
};

static const char *bot_skill_strings[] = {"Easy", "Normal", "Hard", "Nightmare"};
static const char *match_strings[] = {"Deathmatch", "Gun Game", "Last Man Standing"};
static const char *join_policy_strings[] = {"Anybody", "Host Lets In", "Locked"};
static const char *continue_strings[] = {"New Game", "Save Slot 1", "Save Slot 2", "Save Slot 3", "Save Slot 4",
                                         "Save Slot 5", "Save Slot 6", "Save Slot 7", "Save Slot 8"};

static mn_item_t create_items[] = {
    MN_CHOICE("Game Type", "deathmatch", game_type_strings, 15,
              "Game Type:\n\nCo-operative: Play the level together.\n\n"
              "Deathmatch: Fight other players.\n\n"
              "Deathmatch 2.0: Weapons stay, items respawn.\n\n"
              "Deathmatch 3.0: Weapons stay, items respawn, no ammo pickups."),
    {.label = "Skill",
     .cfg = "skill",
     .type = ItemType_Choice,
     .get_choices = MP_GetSkillStrings,
     .choice_size = 18,
     .description = "Skill level for the new game."},
    MN_NUM("Episode", "episode", NULL,
           "Episode to start on (ignored for DOOM II and its add-ons)."),
    MN_NUM("Level Warp", "map", NULL, "Map to start on."),
    MN_CHOICE("Continue", "mp_continue", continue_strings, 12,
              "Continue:\n\nLoad a save slot on every machine when the game starts: "
              "saving in a network game saves on every player's machine at once, so "
              "everybody who played then has it."),
    MN_GAP(6),
    MN_TITLE("Rules"),
    MN_NUM("Time Limit", "timelimit", "min",
           "Levels will end after this many minutes (0 = No limit)."),
    MN_TOGGLE_INV("Monsters Enabled", "nomonsters",
                  "Monsters Enabled:\n\nSpawn monsters in the level."),
    MN_TOGGLE("  Fast Monsters", "fastparm",
              "Fast Monsters:\n\nMonsters move and attack faster."),
    MN_TOGGLE("  Respawning Monsters", "respawnparm",
              "Respawning Monsters:\n\nKilled monsters come back to life."),
    MN_GAP(6),
    MN_TITLE("Server"),
    MN_TEXT("Server Name", "servername", MAXPLAYERNAME - 1,
            "Server Name:\n\nName shown in server lists."),
    MN_TOGGLE_INV("Register with Master Server", "privateserver",
                  "Register with Master Server:\n\n"
                  "Make the server publicly visible on the Internet."),
    MN_TOGGLE("Online Lobby", "online_lobby",
              "Online Lobby:\n\nOpen a lobby on the Doom Chosen relay server "
              "(see the Online tab), so friends join from Find Online Lobbies "
              "without port forwarding."),
    MN_CHOICE("Join During Game", "online_join_policy", join_policy_strings, 14,
              "Join During Game:\n\nWho may join your lobby's running game. Anybody; "
              "Host Lets In: Online tab > Let Waiting Player In; Locked: nobody."),
    MN_GAP(6),
    MN_TITLE("Bots"),
    MN_NUM("Bots", "bots", NULL,
           "Bots:\n\nComputer players for the free player slots (4 players "
           "at most). Start a game alone with bots for a match against them."),
    MN_CHOICE("Bot Skill", "bot_skill", bot_skill_strings, 10,
              "Bot Skill:\n\nHow fast the bots turn, aim and shoot."),
    MN_CHOICE("Match", "match", match_strings, 18,
              "Match:\n\nDeathmatch games only. Gun Game: every kill gives the next "
              "weapon, a fist kill wins. Last Man Standing: 3 lives each, the last "
              "one left wins the round."),
    MN_GAP(6),
    MN_ACTION("Start Game", MP_CreateGame,
              "Start a server with the currently loaded WADs."),
};

static mn_item_t online_items[] = {
    MN_TEXT("Server", "online_server", 40,
            "Server:\n\nThe relay server for online lobbies. Empty: the public "
            "one, " CHOSEN_PUBLIC_SERVER ", which also shows the games live "
            "in a web browser."),
    MN_TEXT("Key", "online_key", 40,
            "Key:\n\nThe key of your own relay server (NotBlood Chosen's "
            "server/). The public server needs none."),
    MN_TEXT("Lobby Password", "online_password", 20,
            "Lobby Password:\n\nA private lobby: whoever hosts and whoever "
            "joins sets the same password."),
    MN_GAP(6),
    MN_ACTION("Find Online Lobbies", MP_FindOnlineLobbies,
              "List the lobbies on the relay server and join one."),
    MN_GAP(6),
    MN_ACTION("Let Waiting Player In", MP_AllowJoin,
              "Your lobby (Join During Game: Host Lets In): let the player who "
              "asked in."),
    MN_ACTION("Turn Waiting Player Away", MP_DenyJoin,
              "Your lobby: the player who asked stays out."),
};

static mn_item_t join_items[] = {
    MN_GAP(12),
    MN_ACTION("Find Server on Internet", MP_FindInternetServers,
              "Search the master server for compatible servers."),
    MN_GAP(3),
    MN_ACTION("Find Server on Local Network", MP_FindLANServers,
              "Search the local network for compatible servers."),
    MN_GAP(3),
    MN_ACTION("Find Online Lobbies", MP_FindOnlineLobbies,
              "Doom Chosen lobbies on the relay server: no port forwarding."),
};

static mn_page_t multiplayer_pages[] = {
    MN_TAB("Create Game", create_items),
    MN_TAB("Join Game", join_items),
    MN_TAB("Online", online_items),
};

mn_menu_t multiplayer_menu = {
    .title_patch = "",
    .title_text = "Multiplayer",
    .background = "FLOOR4_6",
    .flags = MN_MENU_HINTS | MN_MENU_CENTER_LAYOUT,
    .layout = MN_LAYOUT,
    .pages = multiplayer_pages,
    .num_pages = arrlen(multiplayer_pages),
};
