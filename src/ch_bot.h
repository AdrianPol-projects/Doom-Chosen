//
// Doom Chosen: computer players (MIT license, see chosen/LICENSE).
//
// A bot is a player slot of a network game without a person behind it. Its ticcmd is made inside
// G_Ticker from the game state only (no memory of its own, no random numbers outside the game),
// so every machine of the game - and every rollback resimulation - makes the same moves.
//

#ifndef CH_BOT_H
#define CH_BOT_H

#include "d_ticcmd.h"
#include "doomtype.h"

// bots per game (players + bots <= MAXPLAYERS) and their skill (0 easy .. 3 nightmare)
extern int ch_bots;
extern int ch_bot_skill;

// game settings of a network game: slots num_players.. become bots ("packed" = bots | skill << 4 | match << 6)
void CH_BotSetup(int num_players, int packed);
int CH_BotPacked(void);   // ch_bots and ch_bot_skill for the game settings

boolean CH_IsBot(int player);

// the bot's input for this tic
void CH_BotThink(int player, ticcmd_t *cmd);

#endif
