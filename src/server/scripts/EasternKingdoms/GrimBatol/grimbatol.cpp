/*
* Copyright (C) 2010-2011 Project Trinity <http://www.projecttrinity.org/>
*
* This program is free software; you can redistribute it and/or modify it
* under the terms of the GNU General Public License as published by the
* Free Software Foundation; either version 2 of the License, or (at your
* option) any later version.
*
* This program is distributed in the hope that it will be useful, but WITHOUT
* ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
* FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
* more details.
*
* You should have received a copy of the GNU General Public License along
* with this program. If not, see <http://www.gnu.org/licenses/>.
*/

/*
 * Grim Batol - Battered Red Drake ride (fixed version)
 *
 * What was wrong in the old script:
 *  1) uiPoint was never initialised -> the first MovePoint() used a random
 *     waypoint index (garbage memory) => the drake flew to "an unknown place".
 *  2) GoToTheNextPoint() was called BEFORE checking uiPoint >= 25, so at the end
 *     of the route RedDrakeLandInstance[25] (out of bounds) was read => again an
 *     unknown destination.
 *  3) The global sDrakeSays was reset by the constructor of every drake that
 *     spawned, so the "freed" yells were wrong.
 *  4) The net NPC compared float positions with == to find its drake.
 *  5) The drake never lifted off and never returned the player to the start.
 *
 * Flow now:  mount -> lift off (+12y) -> 25 waypoint loop (outwards, then back)
 *            -> fly to the original spawn spot -> drop the player -> despawn.
 *  The player uses the vehicle action bar spell (Engulfing Flames, 74039).
 */

#include "ScriptMgr.h"
#include "grim_batol.h"
#include "Vehicle.h"

enum Texts
{
    SAY_FREE_DRAGON_0 = 0,
    SAY_FREE_DRAGON_1 = 1,
    SAY_FREE_DRAGON_2 = 2,
    SAY_FREE_DRAGON_3 = 3,
    SAY_FREE_DRAGON_4 = 4,
    SAY_FREE_DRAGON_5 = 5,
    SAY_DRAGON_FREE   = 6,
    SAY_REMOVE_NET    = 7,
};

enum Spells
{
    SPELL_NET             = 79377,
    SPELL_ENGULFING_FLAMES = 74039, // vehicle action bar spell (creature_template.spell1)
};

enum Creatures
{
    NPC_NET         = 42570,
    NPC_RED_DRAKE   = 39294, // normal
    NPC_RED_DRAKE_H = 48523, // heroic
};

enum DrakePoints
{
    POINT_TAKEOFF  = 100,
    POINT_WP_BASE  = 200, // + waypoint index
    POINT_LANDING  = 300,
};

enum DrakeStates
{
    STATE_IDLE = 0,
    STATE_TAKEOFF,
    STATE_PATH,
    STATE_LANDING,
    STATE_DONE,
};

#define DRAKE_WP_COUNT        25
#define DRAKE_TAKEOFF_HEIGHT  12.0f
#define DRAKE_FLIGHT_SPEED    2.0f

static const Position RedDrakeLandInstance[DRAKE_WP_COUNT] =
{
    {-505.096f, -346.693f, 295.148f},
    {-566.881f, -348.535f, 304.804f},
    {-642.781f, -383.608f, 306.45f},
    {-722.426f, -460.139f, 324.362f},
    {-735.085f, -514.648f, 327.044f},
    {-719.083f, -607.351f, 315.022f},
    {-683.708f, -645.474f, 317.541f},
    {-620.409f, -694.036f, 296.418f},
    {-544.672f, -704.941f, 302.507f},
    {-485.056f, -698.166f, 321.069f},
    {-423.972f, -669.439f, 295.727f},
    {-403.6f, -670.734f, 290.807f},   // far end of the route
    {-395.438f, -697.2f, 286.55f},
    {-431.827f, -720.217f, 304.647f},
    {-487.154f, -736.53f, 301.165f},
    {-570.273f, -736.688f, 298.638f},
    {-666.459f, -692.118f, 303.875f},
    {-693.671f, -661.456f, 305.498f},
    {-728.92f, -603.343f, 316.247f},
    {-735.455f, -552.554f, 323.006f},
    {-731.263f, -501.56f, 319.229f},
    {-685.958f, -401.127f, 317.204f},
    {-633.514f, -355.87f, 303.427f},
    {-550.539f, -345.475f, 290.205f},
    {-460.16f, -330.359f, 277.596f},
};

class npc_battered_red_drake: public CreatureScript
{
    public:
    npc_battered_red_drake() : CreatureScript("npc_battered_red_drake") { }

    struct npc_battered_red_drakeAI : public VehicleAI
    {
        npc_battered_red_drakeAI(Creature *c) : VehicleAI(c)
        {
            // Remember the spawn spot: the ride ends exactly here.
            homeX = me->GetPositionX();
            homeY = me->GetPositionY();
            homeZ = me->GetPositionZ();
            ResetRideState();
        }

        uint8  uiPoint;
        uint8  state;
        uint32 moveTimer;
        uint32 dropTimer;
        bool   rideStarted;
        float  homeX, homeY, homeZ;

        void ResetRideState()
        {
            uiPoint = 0;
            state = STATE_IDLE;
            moveTimer = 0;
            dropTimer = 0;
            rideStarted = false;
        }

        void Reset()
        {
            ResetRideState();
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->CastSpell(me, SPELL_NET, false);
        }

        void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply)
        {
            if (!who || who->GetTypeId() != TYPEID_PLAYER)
                return;

            if (apply)
            {
                // still trapped in the net -> refuse the rider
                if (me->HasAura(SPELL_NET))
                {
                    Talk(SAY_REMOVE_NET);
                    who->ExitVehicle();
                    return;
                }

                if (rideStarted)
                    return;

                rideStarted = true;
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK); // nobody else can click it now
                me->SetCanFly(true);
                me->SetSpeed(MOVE_FLIGHT, DRAKE_FLIGHT_SPEED);
                Talk(SAY_DRAGON_FREE);

                // lift the player a bit before the route starts
                state = STATE_TAKEOFF;
                me->GetMotionMaster()->MovePoint(POINT_TAKEOFF, homeX, homeY, homeZ + DRAKE_TAKEOFF_HEIGHT);
            }
            else
            {
                // the rider left (died / logged out / dismounted) in the middle of the flight
                if (rideStarted && state != STATE_DONE && state != STATE_IDLE)
                {
                    state = STATE_DONE;
                    me->GetMotionMaster()->Clear();
                    me->StopMoving();
                    me->DespawnOrUnsummon(3000);
                }
            }
        }

        void MovementInform(uint32 type, uint32 id)
        {
            if (type != POINT_MOTION_TYPE)
                return;

            switch (state)
            {
                case STATE_TAKEOFF:
                    if (id == POINT_TAKEOFF)
                    {
                        state = STATE_PATH;
                        uiPoint = 0;
                        moveTimer = 1; // start the route from UpdateAI
                    }
                    break;
                case STATE_PATH:
                    if (id == uint32(POINT_WP_BASE + uiPoint))
                    {
                        ++uiPoint;
                        if (uiPoint >= DRAKE_WP_COUNT)
                            state = STATE_LANDING;
                        moveTimer = 1;
                    }
                    break;
                case STATE_LANDING:
                    if (id == POINT_LANDING)
                    {
                        state = STATE_DONE;
                        dropTimer = 1500;
                    }
                    break;
                default:
                    break;
            }
        }

        void DoNextMove()
        {
            if (state == STATE_PATH && uiPoint < DRAKE_WP_COUNT)
                me->GetMotionMaster()->MovePoint(POINT_WP_BASE + uiPoint, RedDrakeLandInstance[uiPoint]);
            else if (state == STATE_LANDING)
                me->GetMotionMaster()->MovePoint(POINT_LANDING, homeX, homeY, homeZ);
        }

        void UpdateAI(uint32 const diff)
        {
            if (moveTimer)
            {
                if (moveTimer <= diff)
                {
                    moveTimer = 0;
                    DoNextMove();
                }
                else
                    moveTimer -= diff;
            }

            if (dropTimer)
            {
                if (dropTimer <= diff)
                {
                    dropTimer = 0;
                    if (me->GetVehicleKit())
                        if (Unit* player = me->GetVehicleKit()->GetPassenger(0))
                            player->ExitVehicle();

                    me->DespawnOrUnsummon(4000);
                }
                else
                    dropTimer -= diff;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_battered_red_drakeAI (creature);
    }
};

class npc_net_red_dragon: public CreatureScript
{
    public:
    npc_net_red_dragon() : CreatureScript("npc_net_red_dragon") { }

    struct npc_net_red_dragonAI : ScriptedAI
    {
        npc_net_red_dragonAI(Creature *c) : ScriptedAI(c)
        {
           SetCombatMovement(false);
        }

        Creature* FindTrappedDrake()
        {
            // closest netted drake (normal or heroic entry) standing under the net
            Creature* best = NULL;
            float bestDist = 6.0f;
            uint32 entries[2] = { NPC_RED_DRAKE, NPC_RED_DRAKE_H };
            for (uint8 i = 0; i < 2; ++i)
            {
                std::list<Creature*> drakes;
                me->GetCreatureListWithEntryInGrid(drakes, entries[i], bestDist);
                for (std::list<Creature*>::const_iterator itr = drakes.begin(); itr != drakes.end(); ++itr)
                {
                    if (!(*itr)->isAlive() || !(*itr)->HasAura(SPELL_NET))
                        continue;
                    float d = me->GetDistance(*itr);
                    if (d <= bestDist)
                    {
                        bestDist = d;
                        best = *itr;
                    }
                }
            }
            return best;
        }

        // how many drakes of this room are already free (decides which yell is used)
        uint32 CountFreeDrakes(Creature* except)
        {
            uint32 count = 0;
            uint32 entries[2] = { NPC_RED_DRAKE, NPC_RED_DRAKE_H };
            for (uint8 i = 0; i < 2; ++i)
            {
                std::list<Creature*> drakes;
                me->GetCreatureListWithEntryInGrid(drakes, entries[i], 500.0f);
                for (std::list<Creature*>::const_iterator itr = drakes.begin(); itr != drakes.end(); ++itr)
                    if (*itr != except && (*itr)->isAlive() && !(*itr)->HasAura(SPELL_NET))
                        ++count;
            }
            return count;
        }

        void JustDied(Unit* /*killer*/)
        {
            Creature* pRedDrake = FindTrappedDrake();
            if (!pRedDrake)
                return;

            uint32 freed = CountFreeDrakes(pRedDrake);

            pRedDrake->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            pRedDrake->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            pRedDrake->RemoveAurasDueToSpell(SPELL_NET);

            if (!pRedDrake->AI())
                return;

            switch (freed)
            {
                case 0: pRedDrake->AI()->Talk(SAY_FREE_DRAGON_0); break;
                case 1: pRedDrake->AI()->Talk(SAY_FREE_DRAGON_1); break;
                case 2: pRedDrake->AI()->Talk(SAY_FREE_DRAGON_2); break;
                case 3: pRedDrake->AI()->Talk(SAY_FREE_DRAGON_3); break;
                default:
                    pRedDrake->AI()->Talk(urand(0, 1) ? SAY_FREE_DRAGON_4 : SAY_FREE_DRAGON_5);
                    break;
            }
        }

        void UpdateAI(uint32 const /*diff*/)
        {
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_net_red_dragonAI (creature);
    }
};

void AddSC_grimbatol()
{
    new npc_battered_red_drake();
    new npc_net_red_dragon();
}
