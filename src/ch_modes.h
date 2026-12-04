//
// Doom Chosen: match types for deathmatch (MIT license, see chosen/LICENSE). See ch_modes.c.
//

#ifndef CH_MODES_H
#define CH_MODES_H

#include "doomtype.h"

struct player_s;

enum
{
    CH_MATCH_DEATHMATCH,
    CH_MATCH_GUNGAME,
    CH_MATCH_LASTMAN,
};

extern int ch_match;          // the menu's choice (Create Game)
extern int ch_match_running;  // the running game's (game settings)

void CH_ModeTick(void);                                  // G_Ticker, every tic
void CH_ModeWorldDeath(struct player_s *player);         // P_KillMobj: a death without a player to blame
boolean CH_ModeMayRespawn(struct player_s *player);      // P_DeathThink

#endif
