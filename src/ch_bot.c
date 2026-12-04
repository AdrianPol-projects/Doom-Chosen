//
// Doom Chosen: computer players (MIT license, see chosen/LICENSE). See ch_bot.h.
//
// Every tic a bot looks for the nearest enemy it can see (players in deathmatch, monsters in
// co-op), turns towards it at a speed that depends on its skill, fires when it faces it and
// strafes. Without an enemy it walks to the nearest item it can see, in co-op it follows the
// first player, otherwise it roams: it walks ahead and turns where the way is blocked, and presses
// use at walls (doors, lifts). Dead bots press use to come back.
//

#include "ch_modes.h"
#include <stdlib.h>

#include "ch_bot.h"
#include "d_event.h"
#include "d_items.h"
#include "d_player.h"
#include "d_think.h"
#include "doomdef.h"
#include "doomstat.h"
#include "info.h"
#include "m_fixed.h"
#include "p_map.h"
#include "p_maputl.h"
#include "p_mobj.h"
#include "p_tick.h"
#include "r_main.h"
#include "tables.h"

int ch_bots;
int ch_bot_skill = 1;

static boolean bot_slot[MAXPLAYERS];

void CH_BotSetup(int num_players, int packed)
{
    int bots = packed & 15;
    ch_bot_skill = (packed >> 4) & 3;
    ch_match_running = (packed >> 6) & 3;
    for (int i = 0; i < MAXPLAYERS; i++)
    {
        bot_slot[i] = i >= num_players && i < num_players + bots;
        if (bot_slot[i])
        {
            playeringame[i] = true;
        }
    }
}

int CH_BotPacked(void)
{
    return (ch_bots & 15) | ((ch_bot_skill & 3) << 4) | ((ch_match & 3) << 6);
}

boolean CH_IsBot(int player)
{
    return netgame && player >= 0 && player < MAXPLAYERS && bot_slot[player];
}

// a number that changes every few seconds and differs between bots: their "mood"
static int Phase(int player, int period)
{
    return (gametic / period + player * 7) & 0xffff;
}

static fixed_t Dist(const mobj_t *a, const mobj_t *b)
{
    return P_AproxDistance(b->x - a->x, b->y - a->y);
}

static boolean IsEnemy(int player, const mobj_t *mo)
{
    if (!mo || mo->health <= 0 || !(mo->flags & MF_SHOOTABLE))
    {
        return false;
    }
    if (mo->player)
    {
        return deathmatch && mo->player != &players[player];
    }
    return !deathmatch && (mo->flags & MF_COUNTKILL) && !(mo->flags & MF_FRIEND);
}

static mobj_t *FindEnemy(int player)
{
    mobj_t *self = players[player].mo, *best = NULL;
    fixed_t bestdist = 2048 * FRACUNIT;

    if (deathmatch)
    {
        for (int i = 0; i < MAXPLAYERS; i++)
        {
            mobj_t *mo = playeringame[i] ? players[i].mo : NULL;
            fixed_t d;
            if (IsEnemy(player, mo) && (d = Dist(self, mo)) < bestdist && P_CheckSight(self, mo))
            {
                best = mo;
                bestdist = d;
            }
        }
        return best;
    }

    for (thinker_t *th = thinkerclasscap[th_enemies].cnext; th != &thinkerclasscap[th_enemies]; th = th->cnext)
    {
        mobj_t *mo = (mobj_t *)th;
        fixed_t d;
        if (th->function.p1 == (actionf_p1)P_MobjThinker && IsEnemy(player, mo) && (d = Dist(self, mo)) < bestdist
            && P_CheckSight(self, mo))
        {
            best = mo;
            bestdist = d;
        }
    }
    return best;
}

static mobj_t *FindItem(int player)
{
    mobj_t *self = players[player].mo, *best = NULL;
    fixed_t bestdist = 1024 * FRACUNIT;

    for (thinker_t *th = thinkerclasscap[th_misc].cnext; th != &thinkerclasscap[th_misc]; th = th->cnext)
    {
        mobj_t *mo = (mobj_t *)th;
        fixed_t d;
        if (th->function.p1 != (actionf_p1)P_MobjThinker || !(mo->flags & MF_SPECIAL))
        {
            continue;
        }
        // not up a wall or down a pit
        if (abs(mo->z - self->z) > 48 * FRACUNIT)
        {
            continue;
        }
        if ((d = Dist(self, mo)) < bestdist && P_CheckSight(self, mo))
        {
            best = mo;
            bestdist = d;
        }
    }
    return best;
}

// can the bot walk a step of `dist` towards `angle`? (a check only: nothing is picked up)
static boolean PathClear(mobj_t *mo, angle_t angle, fixed_t dist)
{
    fixed_t x = mo->x + FixedMul(dist, finecosine[angle >> ANGLETOFINESHIFT]);
    fixed_t y = mo->y + FixedMul(dist, finesine[angle >> ANGLETOFINESHIFT]);
    int flags = mo->flags;
    boolean ok;

    mo->flags &= ~MF_PICKUP;
    ok = P_CheckPosition(mo, x, y);
    mo->flags = flags;

    return ok && tmceilingz - tmfloorz >= mo->height && tmfloorz - mo->z <= 24 * FRACUNIT
           && mo->z - tmfloorz <= 96 * FRACUNIT;
}

static short TurnTowards(const mobj_t *mo, angle_t want, int skill)
{
    static const int max_turn[4] = {5, 8, 12, 18};   // degrees per tic
    int delta = (int)(want - mo->angle);             // the shortest way round
    int limit = (int)(ANG1 * max_turn[skill]);

    if (delta > limit)
    {
        delta = limit;
    }
    else if (delta < -limit)
    {
        delta = -limit;
    }
    return (short)(delta >> 16);
}

static boolean HasAmmo(const player_t *p, weapontype_t w)
{
    ammotype_t a = weaponinfo[w].ammo;
    return p->weaponowned[w] && (a == am_noammo || p->ammo[a] >= (w == wp_bfg ? 40 : w == wp_supershotgun ? 2 : 1));
}

static int BestWeapon(const player_t *p, fixed_t dist)
{
    boolean far = dist > 300 * FRACUNIT;
    const weapontype_t order_far[] = {wp_plasma, wp_bfg, wp_missile, wp_chaingun, wp_supershotgun, wp_shotgun, wp_pistol,
                                      wp_chainsaw, wp_fist};
    const weapontype_t order_near[] = {wp_supershotgun, wp_plasma, wp_chaingun, wp_shotgun, wp_chainsaw, wp_pistol, wp_fist};
    const weapontype_t *order = far ? order_far : order_near;
    int n = far ? arrlen(order_far) : arrlen(order_near);

    for (int i = 0; i < n; i++)
    {
        if ((order[i] != wp_supershotgun || ALLOW_SSG) && HasAmmo(p, order[i]))
        {
            return order[i];
        }
    }
    return wp_fist;
}

void CH_BotThink(int player, ticcmd_t *cmd)
{
    player_t *p = &players[player];
    mobj_t *mo = p->mo;
    int skill = ch_bot_skill;
    mobj_t *enemy, *goal;
    angle_t want;

    cmd->forwardmove = cmd->sidemove = 0;
    cmd->angleturn = 0;
    cmd->buttons = 0;
    cmd->chatchar = 0;
    cmd->pitch = 0;

    if (!mo || gamestate != GS_LEVEL)
    {
        return;
    }
    if (p->playerstate == PST_DEAD)
    {
        // back in after a moment
        if (gametic % 35 == (player * 5) % 35)
        {
            cmd->buttons = BT_USE;
        }
        return;
    }

    enemy = FindEnemy(player);

    if (enemy)
    {
        fixed_t dist = Dist(mo, enemy);
        int w = BestWeapon(p, dist);
        int aimerr = (3 - skill) * 3;   // degrees the bot is allowed to be off when it fires
        int off;

        want = R_PointToAngle2(mo->x, mo->y, enemy->x, enemy->y);
        // weaker bots aim a little beside the target, wandering over time
        want += (angle_t)((Phase(player, 20) % 5 - 2) * aimerr / 2) * ANG1;
        cmd->angleturn = TurnTowards(mo, want, skill);
        off = abs((int)(want - mo->angle - ((angle_t)cmd->angleturn << 16)));

        // reaction: easy bots fire less often
        if (off < (int)(ANG1 * (6 + aimerr)) && (gametic + player) % (4 - skill + 1) != 0)
        {
            cmd->buttons |= BT_ATTACK;
        }
        if (w != p->readyweapon && p->pendingweapon == wp_nochange && (gametic + player * 3) % 18 == 0)
        {
            if (demo_compatibility && w == wp_supershotgun)
            {
                w = wp_shotgun;
            }
            cmd->buttons |= BT_CHANGE | ((w << BT_WEAPONSHIFT) & BT_WEAPONMASK);
        }

        // keep a fighting distance and strafe around
        cmd->forwardmove = dist > 512 * FRACUNIT ? 50 : dist < 160 * FRACUNIT ? -40 : 0;
        if (w == wp_fist || w == wp_chainsaw)
        {
            cmd->forwardmove = 50;
        }
        cmd->sidemove = (Phase(player, 25 + skill * 5) & 1) ? 40 : -40;
        if (!PathClear(mo, mo->angle + (cmd->sidemove > 0 ? -ANG90 : ANG90), 48 * FRACUNIT))
        {
            cmd->sidemove = -cmd->sidemove;
        }
        return;
    }

    // nothing to fight: an item, the leader in co-op, or roam
    goal = FindItem(player);
    if (!goal && !deathmatch && player != 0 && playeringame[0] && players[0].mo && players[0].health > 0
        && Dist(mo, players[0].mo) > 256 * FRACUNIT && P_CheckSight(mo, players[0].mo))
    {
        goal = players[0].mo;
    }

    want = goal ? R_PointToAngle2(mo->x, mo->y, goal->x, goal->y) : mo->angle;

    if (!goal || !PathClear(mo, want, 64 * FRACUNIT))
    {
        // walk on; where it is blocked try other directions, in an order that changes over time
        static const int tries[] = {0, 45, -45, 90, -90, 135, -135, 180};
        int sign = (Phase(player, 70) & 1) ? 1 : -1;
        int i;

        for (i = 0; i < arrlen(tries); i++)
        {
            angle_t a = mo->angle + (angle_t)(sign * tries[i]) * ANG1;
            if (PathClear(mo, a, 64 * FRACUNIT))
            {
                want = a;
                break;
            }
        }
        if (i > 0)
        {
            // a wall ahead: it may be a door or a switch
            if ((gametic + player) % 12 == 0)
            {
                cmd->buttons |= BT_USE;
            }
        }
        if (i == arrlen(tries))
        {
            want = mo->angle + ANG90;
        }
    }

    cmd->angleturn = TurnTowards(mo, want, 3);
    cmd->forwardmove = abs((int)(want - mo->angle)) < (int)ANG45 ? 50 : 15;
}
