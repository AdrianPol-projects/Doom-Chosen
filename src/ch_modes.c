//
// Doom Chosen: match types for deathmatch (MIT license, see chosen/LICENSE).
//
//   Gun Game           every kill gives the next weapon (pistol, shotgun, chaingun, super shotgun in
//                      DOOM II, rocket launcher, plasma gun, BFG, chainsaw, fist); a fist kill wins.
//   Last Man Standing  3 lives each; who is out stays down; the last one left wins the round.
//
// Everything is worked out from the players' frag counts, which are game state: so every machine
// of a network game - and every rollback resimulation - gets the same result, with nothing kept
// on the side. Winning a round clears the frags, which starts the next one.
//

#include <string.h>

#include "ch_bot.h"
#include "ch_modes.h"
#include "d_player.h"
#include "doomdef.h"
#include "doomstat.h"
#include "d_items.h"
#include "d_rollback.h"
#include "hu_message.h"
#include "m_misc.h"

int ch_match;          // the menu's choice (Create Game)
int ch_match_running;  // the game's (from the game settings)

static const weapontype_t order_doom2[] = {wp_pistol, wp_shotgun, wp_chaingun, wp_supershotgun, wp_missile, wp_plasma,
                                           wp_bfg, wp_chainsaw, wp_fist};
static const weapontype_t order_doom1[] = {wp_pistol, wp_shotgun, wp_chaingun, wp_missile, wp_plasma, wp_bfg,
                                           wp_chainsaw, wp_fist};
static const int kLives = 3;

static boolean Active(int match)
{
    return netgame && deathmatch && ch_match_running == match;
}

static int Kills(int i)
{
    int n = 0;
    for (int j = 0; j < MAXPLAYERS; j++)
    {
        if (j != i)
        {
            n += players[i].frags[j];
        }
    }
    return n;
}

static int Deaths(int i)
{
    int n = 0;
    for (int j = 0; j < MAXPLAYERS; j++)
    {
        n += players[j].frags[i];
    }
    return n;
}

static void ClearFrags(void)
{
    for (int i = 0; i < MAXPLAYERS; i++)
    {
        memset(players[i].frags, 0, sizeof(players[i].frags));
    }
}

static void Announce(const char *text, int player)
{
    static const char *const names[] = {"Green", "Indigo", "Brown", "Red"};
    if (!rollback_resim)
    {
        displaymsg(text, CH_IsBot(player) ? "Bot" : names[player & 3]);
    }
}

// a player died without a player to blame (slime, a fall, a crusher): in Last Man Standing that
// costs a life like a suicide
void CH_ModeWorldDeath(player_t *player)
{
    if (Active(CH_MATCH_LASTMAN) && player)
    {
        player->frags[player - players]++;
    }
}

boolean CH_ModeMayRespawn(player_t *player)
{
    return !Active(CH_MATCH_LASTMAN) || Deaths(player - players) < kLives;
}

// every tic, before the players move (G_Ticker)
void CH_ModeTick(void)
{
    if (Active(CH_MATCH_GUNGAME))
    {
        const weapontype_t *order = gamemode == commercial ? order_doom2 : order_doom1;
        int steps = gamemode == commercial ? arrlen(order_doom2) : arrlen(order_doom1);

        for (int i = 0; i < MAXPLAYERS; i++)
        {
            if (playeringame[i] && Kills(i) >= steps)
            {
                Announce("%s wins the Gun Game!", i);
                ClearFrags();
                break;
            }
        }
        for (int i = 0; i < MAXPLAYERS; i++)
        {
            player_t *p = &players[i];
            if (!playeringame[i] || p->playerstate != PST_LIVE)
            {
                continue;
            }
            int level = Kills(i);
            weapontype_t w = order[level < steps ? level : steps - 1];
            for (int k = 0; k < NUMWEAPONS; k++)
            {
                p->weaponowned[k] = k == wp_fist || k == (int)w;
            }
            ammotype_t a = weaponinfo[w].ammo;
            if (a != am_noammo && p->ammo[a] < p->maxammo[a] / 2)
            {
                p->ammo[a] = p->maxammo[a] / 2;
            }
            if (p->readyweapon != w && p->readyweapon != wp_fist && p->pendingweapon == wp_nochange)
            {
                p->pendingweapon = w;
            }
            if (p->pendingweapon != wp_nochange && !p->weaponowned[p->pendingweapon])
            {
                p->pendingweapon = w;
            }
        }
    }

    if (Active(CH_MATCH_LASTMAN))
    {
        int in = 0, left = 0, winner = -1;
        for (int i = 0; i < MAXPLAYERS; i++)
        {
            if (playeringame[i])
            {
                in++;
                if (Deaths(i) < kLives)
                {
                    left++;
                    winner = i;
                }
            }
        }
        if (in > 1 && left <= 1)
        {
            if (winner >= 0)
            {
                Announce("%s wins the round!", winner);
            }
            ClearFrags();
        }
    }
}
