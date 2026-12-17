/*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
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

#include "ScriptPCH.h"
#include "Group.h"
#include "well_of_eternity.h"
#include "woe_debuglog.h"

#define MAX_DOOMGUARDS 15

enum ScriptedTextNozdormu
{
    SAY_NOZDORMU_EVENT_1        = 0,
    SAY_NOZDORMU_INTRO_1        = 1,
    SAY_NOZDORMU_INTRO_2        = 2,
    SAY_NOZDORMU_INTRO_3        = 3,
    SAY_NOZDORMU_INTRO_4        = 4,

    SAY_ILLIDAN_HIDE            = 0,
    SAY_ILLIDAN_1_AGGRO         = 1,
    SAY_ILLIDAN_1_NEAR          = 2,
    SAY_ILLIDAN_1_OUTRO_1       = 3,
    SAY_ILLIDAN_1_OUTRO_2       = 4,
    SAY_ILLIDAN_1_SPELL         = 5,
    SAY_ILLIDAN_1_MOVE          = 13,
    SAY_ILLIDAN_1_INTRO         = 24,
    SAY_ILLIDAN_1_SHADOWS       = 6,
    SAY_ILLIDAN_1_CLEAR         = 22,
    SAY_ILLIDAN_1_TOO_EASY      = 23,
    SAY_ILLIDAN_1_ATTACK        = 26,
    SAY_ILLIDAN_1_FIRST_KILL    = 27,
    SAY_ILLIDAN_1_WAIT_1        = 28,
    SAY_ILLIDAN_1_WAIT_2        = 29,
    SAY_ILLIDAN_1_STRENGTH      = 31,
    SAY_PEROTHARN_PORTALS       = 13,
    SAY_PEROTHARN_APPEARS       = 9,

    SAY_ILLIDAN_2_INTRO_1       = 4,
    SAY_ILLIDAN_2_INTRO_2       = 5,
    SAY_ILLIDAN_2_INTRO_3       = 6,
    SAY_ILLIDAN_2_DEMONS        = 8,
    SAY_ILLIDAN_2_ELEMENTAL_1   = 9,
    SAY_ILLIDAN_2_ELEMENTAL_2   = 10,
    SAY_ILLIDAN_2_ELEMENTAL_3   = 11,
    SAY_ILLIDAN_2_ELEMENTAL_4   = 12,
    SAY_ILLIDAN_2_VAROTHEN      = 14,
    SAY_ILLIDAN_2_SWORD         = 15,
    SAY_ILLIDAN_2_BUFF_1        = 16,
    SAY_ILLIDAN_2_BUFF_2        = 17,
    SAY_ILLIDAN_2_BUFF_3        = 18,
    SAY_ILLIDAN_2_SPELL         = 19,

    SAY_MALFURION_INTRO_1       = 4,
    SAY_MALFURION_INTRO_2       = 5,

    SAY_TYRANDE_INTRO_1         = 3,
    SAY_TYRANDE_INTRO_2         = 4,
    SAY_TYRANDE_ELEMENTAL       = 5,
    SAY_TYRANDE_DEMONS          = 7,
    SAY_TYRANDE_ELUNE           = 8,
    SAY_TYRANDE_CONTINUE        = 9,
    SAY_TYRANDE_ARROWS          = 10,
    SAY_TYRANDE_NO_1            = 11,
    SAY_TYRANDE_NO_2            = 12,
    SAY_TYRANDE_MALFURION       = 13,
    SAY_TYRANDE_MANY_DEMONS     = 14,
};

enum Spells
{
    // Legion Demon
    SPELL_STRIKE_FEAR           = 103913,
    SPELL_CRUSHING_LEAP         = 108474,
    SPELL_CRUSHING_LEAP_DMG     = 108479,
    SPELL_CRUSHING_LEAP_VISUAL  = 108481,

    // Illidan 1
    SPELL_RETURN_TO_THE_SHADOWS = 105635,
    SPELL_SHADOW_CLOAK          = 103004,
    SPELL_SHADOW_WALK_AURA      = 102994,
    SPELL_SHADOW_WALK_DUMMY     = 103020,
    SPELL_SHADOWCLOAK_ILLIDAN   = 105915,

    // Eternal Champion
    SPELL_QUEENS_BLADE          = 102260,
    SPELL_SHIMMERING_STRIKE     = 102257,

    // Eye of Legion
    SPELL_FEL_FLAMES            = 102356,

    // Enchanted Highmistress
    SPELL_FIREBALL              = 102265,
    SPELL_FIREBOMB              = 102263,
    SPELL_FROSTBOLT             = 102266,
    SPELL_BLIZZARD              = 102267,

    // Royal Handmaiden
    SPELL_SWEET_LULLABY         = 120245,

    // Illidan 2
    SPELL_WATERS_OF_ETERNITY    = 103952,
    SPELL_TAUNT                 = 104461,
    SPELL_DEMON_RUSH            = 104205,
    SPELL_DARKLANCE             = 104394,
    SPELL_AURA_OF_IMMOLATION    = 104379,
    SPELL_GIFT_OF_SARGERAS      = 104998,
    SPELL_GIFT_OF_SARGERAS_AOE  = 105009,

    // Tyrande
    SPELL_BLESSING_OF_ELUNE     = 103917,
    SPELL_HAND_OF_ELUNE         = 105072,
    SPELL_WRATH_OF_ELUNE_1      = 105073, // 30k damage
    SPELL_WRATH_OF_ELUNE_2      = 105075, // 300k damage
    SPELL_LUNAR_SHOT_1          = 104214, // 30k damage, single
    SPELL_LUNAR_SHOT_2          = 104313, // 300k damage, single
    SPELL_LUNAR_SHOT_3          = 104688, // 300k damage, aoe

    // Abyssal Doombringer
    SPELL_ABYSSAL_FLAMES        = 103992,

    // Doomguard Debilitator
    SPELL_DEBILITATING_FLAY         = 104678,
};

enum Events
{
    // Nozdormu
    EVENT_NOZDORMU_TALK_1   = 1,
    EVENT_NOZDORMU_TALK_2   = 2,
    EVENT_NOZDORMU_TALK_3   = 3,
    EVENT_NOZDORMU_TALK_4   = 4,

    // Legion Demon
    EVENT_STRIKE_FEAR       = 5,
    EVENT_CRUSHING_LEAP     = 6,

    // Illidan 1
    EVENT_ILLIDAN_MOVE_1_3  = 7,
    EVENT_ILLIDAN_MOVE_1_4  = 8,
    EVENT_ILLIDAN_MOVE_1_5  = 9,
    EVENT_ILLIDAN_MOVE_1_6  = 10,
    EVENT_ILLIDAN_START_1_1 = 11,
    EVENT_ILLIDAN_START_1_2 = 12,
    EVENT_ILLIDAN_START_1_3 = 13,
    EVENT_ILLIDAN_OUTRO_1_1 = 14,
    EVENT_ILLIDAN_OUTRO_1_2 = 15,

    // Eternal Champion
    EVENT_QUEENS_BLADE      = 16,
    EVENT_SHIMMERING_STRIKE = 17,

    // Eye of Legion
    EVENT_FEL_FLAMES        = 18,

    // Enchanted Highmistress
    EVENT_FIREBALL          = 20,
    EVENT_FIREBOMB          = 21,
    EVENT_FROSTBOLT         = 22,
    EVENT_BLIZZARD          = 23,

    // Royal Handmaiden
    EVENT_SWEET_LULLABY     = 24,

    // Illidan 2
    EVENT_MALFURION_INTRO_1         = 25,
    EVENT_MALFURION_INTRO_2         = 26,
    EVENT_ILLIDAN_INTRO_2_2         = 27,
    EVENT_TYRANDE_INTRO_1           = 28,
    EVENT_ILLIDAN_INTRO_2_3         = 29,
    EVENT_TYRANDE_INTRO_2           = 30,
    EVENT_ILLIDAN_MOVE_2_1          = 31,
    EVENT_ILLIDAN_MOVE_2_2          = 32,
    EVENT_ILLIDAN_MOVE_2_3          = 33,
    EVENT_ILLIDAN_MOVE_2_4          = 34,
    EVENT_ILLIDAN_MOVE_2_5          = 35,
    EVENT_ILLIDAN_MOVE_2_6          = 36,
    EVENT_ILLIDAN_NEAR_ELEMENTAL_1  = 37,
    EVENT_ILLIDAN_NEAR_ELEMENTAL_2  = 38,
    EVENT_TYRANDE_NEAR_ELEMENTAL_1  = 39,
    EVENT_ILLIDAN_NEAR_ELEMENTAL_3  = 40,
    EVENT_ILLIDAN_NEAR_ELEMENTAL_4  = 41,
    EVENT_ILLIDAN_NEAR_ELEMENTAL_5  = 42,
    EVENT_ILLIDAN_MOVE_2_7          = 43,
    EVENT_ILLIDAN_MOVE_2_8          = 44,
    EVENT_ILLIDAN_MOVE_2_9          = 45,
    EVENT_TYRANDE_MOVE_1            = 46,
    EVENT_TYRANDE_MOVE_2            = 47,
    EVENT_TYRANDE_SHOT              = 48,
    EVENT_HAND_OF_ELUNE             = 49,

    // Abyssal Doombringer
    EVENT_ABYSSAL_FLAMES            = 49,
    // Illidan 1 - second pass
    EVENT_ILLIDAN_START_1_4         = 50,
    EVENT_ILLIDAN_WAIT_TALK         = 51,
    EVENT_ILLIDAN_CHECK_TARGET      = 52,
    // Illidan 2 - combat
    EVENT_ILLIDAN_2_TAUNT           = 53,
    EVENT_ILLIDAN_2_DARKLANCE       = 54,
    EVENT_ILLIDAN_2_CHECK_TARGET    = 55,
    // Illidan 1 - courtyard escort
    EVENT_ILLIDAN_FOLLOW            = 56,
    EVENT_ILLIDAN_SMOKE_CHECK       = 57,
    EVENT_ILLIDAN_SMOKE_END         = 58,
    EVENT_ILLIDAN_CRYSTAL_HINT      = 59,
    EVENT_ILLIDAN_ENGAGE_CHECK      = 60,
    EVENT_ILLIDAN_CHATTER           = 61,
    EVENT_TYRANDE_OUTRO             = 62,
    EVENT_ILLIDAN_DUMP              = 63, // debug: positions of the marching demons
    EVENT_ILLIDAN_CRYSTAL_POLL      = 64,
    EVENT_ILLIDAN_ARRIVE            = 65,
    EVENT_ILLIDAN_PARADE            = 66, // the parade controller (every second)
    EVENT_ILLIDAN_ESCORT_TICK       = 67, // the escort (every second)
    EVENT_ILLIDAN_STAGE             = 68, // next stage of the escort
    EVENT_ILLIDAN_BOSS_ATTACK       = 69, // Peroth'arn attacks the party after he appears
    EVENT_ILLIDAN_ATTACK_MANNOROTH  = 70,
    EVENT_NOZDORMU_END              = 71,
    EVENT_ILLIDAN_MOVE_2_10         = 72, // the very last step: next to Mannoroth
};

enum Adds
{
    NPC_NOZDORMU                    = 55624,
    NPC_LEGION_DEMON                = 55503,

    // legion demon 54500
    // guardian demon 54927
    // stalker after illidan's shadowcloak (visual) 55154 with 102951 aura
    // portal stalkers 54513 with auras 102456 101856
    // portal stalker 55965
    // stalker near illidan and portals 56389 (green mark)  with aura 105924
    // stalker 54506 after peroth'arn has aura 102456 (portal status: active) while demons are coming

    NPC_GUARDIAN_DEMON              = 54927,
    NPC_DREADLORD_DEFENDER          = 55656,
    GO_PORTAL_ENERGY_FOCUS          = 209366,
    SPELL_DEMON_GRIP                = 102561,

    NPC_ETERNAL_CHAMPION            = 54612,
    NPC_EYE_OF_LEGION               = 54747,
    NPC_ENCHANTED_HIGHMISTRESS_1    = 56579,
    NPC_ENCHANTED_HIGHMISTRESS_2    = 54589,
    NPC_ROYAL_HANDMAIDEN            = 54645,

    // isera 55393
    // alextraza 55394
    // bronze dragon 55391
    // shadowbat 57458
    // nozdormu 56102
    // soridormi 55395
    // red dragon 55366
    // green dragon 55390
    // the dragon soul 55078 aura 102845
    // portal to twisting nether 56087 aura 102918
    // shadowbat + highguard elite 55463 + 55426
};

enum Points
{
    POINT_ILLIDAN_1_1   = 1,
    POINT_ILLIDAN_1_2   = 2,
    POINT_ILLIDAN_1_3   = 3,
    POINT_ILLIDAN_1_4   = 4,
    POINT_ILLIDAN_1_5   = 5,
    POINT_ILLIDAN_1_6   = 6,
    POINT_ILLIDAN_2_1   = 7,
    POINT_ILLIDAN_2_2   = 8,
    POINT_ILLIDAN_2_3   = 9,
    POINT_ILLIDAN_2_4   = 10,
    POINT_ILLIDAN_2_5   = 11,
    POINT_ILLIDAN_2_6   = 12,
    POINT_ILLIDAN_2_7   = 13,
    POINT_ILLIDAN_2_8   = 14,
    POINT_ILLIDAN_2_9   = 15,
    POINT_ILLIDAN_2_10  = 16,
    POINT_TYRANDE_1     = 17,
    POINT_TYRANDE_2     = 18,
    POINT_TYRANDE_3     = 19,
};

enum Actions
{
    ACTION_PEROTHARN_DEAD       = 1,
    ACTION_DOOMGUARD_DIED       = 2,
    ACTION_DOOMBRINGER_DIED     = 3,
    ACTION_TYRANDE_MOVE_1       = 4,
    ACTION_TYRANDE_MOVE_2       = 5,
    ACTION_MANNOROTH_AGGRO      = 6,
    ACTION_MANNOROTH_RESET      = 7,
    ACTION_DEBILITATING_OFF     = 8,
    ACTION_MANNOROTH_SARGERAS   = 9,
    ACTION_MANNOROTH_INFERNO    = 10,
    ACTION_MANNOROTH_END        = 11,
    // Illidan 1 (sent by Peroth'arn)
    ACTION_ILLIDAN_1_ENGAGE     = 20,
    ACTION_ILLIDAN_1_HIDE       = 21,
    ACTION_ILLIDAN_1_RETURN     = 22,
    ACTION_ILLIDAN_1_RESET      = 23,
    ACTION_ILLIDAN_1_PORTAL     = 24, // a portal energy focus was destroyed
    ACTION_ILLIDAN_1_START      = 25, // gossip: the escort begins
    ACTION_ILLIDAN_1_FINAL      = 26, // the third crystal was destroyed: dismiss the parade, wake Peroth'arn
    ACTION_MARCHER_LEAVE        = 30, // sent to the marching demons when the last portal is down
};

/*
{3294.199951f, -4981.970215f, 181.160004f, 0.8f} // illidan near 1 portal
{3444.979980f, -4886.339844f, 181.160004f, 4.0f} // illidan near 2 portal
{3471.120117f, -4839.830078f, 194.214996f, 2.0f} // illidan near 3 portal

*/

const Position illidan1Pos[6] =
{
    {3191.901123f, -4890.239258f, 194.357269f, 0.0f},
    {3217.059814f, -4902.321777f, 194.179321f, 0.0f},
    {3242.290527f, -4901.905273f, 180.980728f, 0.0f},
    {3286.567139f, -4898.600098f, 181.077377f, 0.0f},
    {3327.890137f, -4892.302246f, 181.077682f, 0.0f},
    {3362.441162f, -4934.355957f, 181.077682f, 0.0f},
};

const Position illidan2Pos[10] =
{
    {3159.834961f, -5572.989746f, 18.292067f, 0.0f},
    {3168.384766f, -5581.995605f, 18.055605f, 0.0f},
    {3177.702148f, -5598.211426f, 17.121992f, 0.0f},
    {3184.541748f, -5616.823242f, 17.969137f, 0.0f},
    {3192.839844f, -5638.349121f, 18.085392f, 0.0f},
    {3205.317871f, -5666.366211f, 18.083393f, 0.0f},  // near elemental
    {3219.282227f, -5683.890137f, 18.111153f, 0.0f},  // attack elemental
    {3259.732178f, -5703.202637f, 17.23f,     6.15f}, // after elemental
    {3281.667236f, -5706.658203f, 16.42f,     6.09f}, // near varo'then
    {3339.285889f, -5730.857910f, 15.23f,     5.64f}  // near mannoroth
};

const Position tyrandePos ={3310.190674f, -5691.714355f, 14.78f, 1.78f};

class npc_well_of_eternity_nozdormu : public CreatureScript
{
public:
    npc_well_of_eternity_nozdormu() : CreatureScript("npc_well_of_eternity_nozdormu") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_nozdormuAI(pCreature);
    }

    struct npc_well_of_eternity_nozdormuAI : public ScriptedAI
    {
        npc_well_of_eternity_nozdormuAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
            bTalk = false;
            pInstance = me->GetInstanceScript();
            npc_id = ((me->GetPositionX() > 3200.0f) ? 1 : 0);
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
            if (npc_id == 1)
                if (pInstance && pInstance->GetData(DATA_EVENT_NOZDORMU) == DONE)
                    me->DespawnOrUnsummon(500);

        }

        void MoveInLineOfSight(Unit* who)
        {
            if (npc_id != 1 || bTalk || !pInstance)
                return;

            if (who->GetTypeId() != TYPEID_PLAYER)
                return;

            if (who->ToPlayer()->isBeingLoaded() || who->ToPlayer()->IsBeingTeleported())
                return;

            if (me->GetDistance(who) > 5.0f)
                return;

            bTalk = true;

            events.ScheduleEvent(EVENT_NOZDORMU_TALK_1, 5000);

            pInstance->SetData(DATA_EVENT_NOZDORMU, IN_PROGRESS);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!bTalk)
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_NOZDORMU_TALK_1:
                    WOE_TALK(SAY_NOZDORMU_INTRO_1);
                    events.ScheduleEvent(EVENT_NOZDORMU_TALK_2, 12000);
                    break;
                case EVENT_NOZDORMU_TALK_2:
                    WOE_TALK(SAY_NOZDORMU_INTRO_2);
                    events.ScheduleEvent(EVENT_NOZDORMU_TALK_3, 7000);
                    break;
                case EVENT_NOZDORMU_TALK_3:
                    WOE_TALK(SAY_NOZDORMU_INTRO_3);
                    events.ScheduleEvent(EVENT_NOZDORMU_TALK_4, 14000);
                    break;
                case EVENT_NOZDORMU_TALK_4:
                    WOE_TALK(SAY_NOZDORMU_INTRO_4);
                    if (pInstance)
                        pInstance->SetData(DATA_EVENT_NOZDORMU, DONE);
                    me->DespawnOrUnsummon(500);
                    break;
                }
            }
        }

    private:
        bool bTalk;
        uint8 npc_id;
        EventMap events;
        InstanceScript* pInstance;
    };
};

class npc_well_of_eternity_legion_demon : public CreatureScript
{
public:
    npc_well_of_eternity_legion_demon() : CreatureScript("npc_well_of_eternity_legion_demon") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_legion_demonAI(pCreature);
    }

    struct npc_well_of_eternity_legion_demonAI : public ScriptedAI
    {
        npc_well_of_eternity_legion_demonAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
            me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
            pInstance = me->GetInstanceScript();
            npc_id = ((me->GetPositionX() <= 3200.0f) ? 1 : 0);
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
            if (npc_id == 1)
                if (pInstance && pInstance->GetData(DATA_EVENT_DEMON) == DONE)
                    me->DespawnOrUnsummon(500);
        }

        void EnterCombat(Unit* who)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", who ? WoeStr(who->GetName()) : "?");
            events.ScheduleEvent(EVENT_STRIKE_FEAR, urand(5000, 7000));
            events.ScheduleEvent(EVENT_CRUSHING_LEAP, urand(8000, 12000));
        }

        void SpellHit(Unit* who, const SpellInfo* spellInfo)
        {
            WOE_LOG(me, "SPELLHIT by %s spell=%u", who ? WoeStr(who->GetName()) : "?", spellInfo->Id);
            if (spellInfo->Id == SPELL_ARCHIVED_DEMON_1)
                WOE_DOCAST(who, SPELL_ARCHIVED_DEMON_2, true);
        }

        void MovementInform(uint32 type, uint32 data)
        {
            if (me->GetEntry() != 54927) // not the 14 marching demons (too chatty)
                WOE_LOG(me, "MOVEINFORM type=%u point=%u", type, data);
            if (data == EVENT_JUMP)
            {
                WOE_DOCASTAOE(SPELL_CRUSHING_LEAP_DMG, true);
                WOE_DOCASTAOE(SPELL_CRUSHING_LEAP_VISUAL, true);
            }
        }

        void JustDied(Unit* /*who*/)
        {
            WOE_LOG(me, "JUST DIED");
            if (npc_id)
                if (pInstance)
                    pInstance->SetData(DATA_EVENT_DEMON, DONE);

            // Quest
            if (!pInstance)
                return;

            Map::PlayerList const &PlayerList = pInstance->instance->GetPlayers();
            if (!PlayerList.isEmpty())
                for (Map::PlayerList::const_iterator i = PlayerList.begin(); i != PlayerList.end(); ++i)
                    if (Player* pPlayer = i->getSource())
                        if (me->GetDistance(pPlayer) <= 50.0f && pPlayer->GetQuestStatus(QUEST_DOCUMENTING_THE_TIMEWAYS) == QUEST_STATUS_INCOMPLETE)
                            pPlayer->CastSpell(me, SPELL_ARCHIVED_DEMON_1, true);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_STRIKE_FEAR:
                    WOE_DOCASTAOE(SPELL_STRIKE_FEAR);
                    events.ScheduleEvent(EVENT_STRIKE_FEAR, urand(10000, 15000));
                    break;
                case EVENT_CRUSHING_LEAP:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 1, 40.0f, true))
                        WOE_DOCAST(pTarget, SPELL_CRUSHING_LEAP);
                    events.ScheduleEvent(EVENT_CRUSHING_LEAP, urand(15000, 20000));
                    break;
                default:
                    break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        uint8 npc_id;
        EventMap events;
        InstanceScript* pInstance;
    };
};

// ---------------------------------------------------------------------------------------------
//  COURTYARD OF LIGHTS - geometry and constants
//  The guardian demons come down the stairs (west), meet in the middle of the courtyard and split
//  into a plus: two groups go NORTH (left), two go EAST (straight on), two go SOUTH (right).
//  All coordinates are approximate - stand on the spot, type .gps and fix the numbers if a demon
//  or Illidan ever walks into a wall.
// ---------------------------------------------------------------------------------------------
enum CourtyardData
{
    DATA_LANE                       = 1,    // SetData() on a marching demon: which lane it walks into
    DATA_WP                         = 2,    // SetData() on a marching demon: waypoint to start from
    MARCH_COLUMN_SIZE               = 6,    // demons per column
    MARCH_COLUMN_DELAY              = 5000, // a new column comes down the stairs every 5 s
    MARCH_PREFILL                   = 8,    // columns already on the stairs when the parade starts
    LANE_NORTH                      = 0,    // left
    LANE_EAST                       = 1,    // straight on
    LANE_SOUTH                      = 2,    // right (smoked in by Illidan)
    POINT_MARCH_BASE                = 40,   // 40 + waypoint index
    POINT_MARCH_LEAVE               = 50,
    POINT_ESCORT_BASE               = 100,  // Illidan's escort legs: 100 + index inside the leg
    MARCH_GROUPS                    = 3,   // right (east), left (south) and straight on (north)
    MARCH_PER_GROUP                 = 2,
    NPC_WOE_SMOKE_STALKER           = 9100010,  // invisible stalker (cloned from a bunny by WoE_all_in_one.sql)
    SPELL_SMOKE_AURA                = 102951,   // visual: black smoke on the stalker
    ACTION_MARCHER_SOUTH_BLOCKED    = 31
};

// stairs: top, middle, bottom
const Position courtStairs[3] =
{
    {3191.901123f, -4890.239258f, 194.357269f, 0.0f},
    {3217.059814f, -4902.321777f, 194.179321f, 0.0f},
    {3242.290527f, -4901.905273f, 180.980728f, 0.0f}
};

const Position courtApproach = {3286.567139f, -4898.600098f, 181.077377f, 0.0f};
// the middle of the courtyard: the marching demons meet here and split (point given by the server owner)
const Position courtCenter   = {3337.593506f, -4892.218262f, 181.076385f, 2.240071f};

// lane[x][0] = first point after the middle, lane[x][1] = end of the lane
const Position courtLane[3][2] =
{
    { {3333.0f, -4868.0f, 181.16f, 0.0f}, {3333.0f, -4846.0f, 181.16f, 0.0f} },   // north (left)
    { {3390.0f, -4889.0f, 181.16f, 0.0f}, {3432.0f, -4886.5f, 181.16f, 0.0f} },   // east  (straight)
    { {3332.0f, -4925.0f, 181.16f, 0.0f}, {3306.0f, -4966.0f, 181.16f, 0.0f} }    // south (right)
};

// group g walks into lane marchGroupLane[g]
const uint8 marchGroupLane[MARCH_GROUPS] = { LANE_NORTH, LANE_EAST, LANE_SOUTH };

// where the demons appear: they march in rows, one row behind the other, from here to courtCenter
const Position courtDemonStart = {3391.521240f, -4978.815918f, 196.783279f, 2.061001f};
// halfway between courtDemonStart and courtCenter
const Position courtDemonMid   = {3364.557373f, -4935.517090f, 188.929832f, 2.061001f};

// a point of the demon route: f = 0 is the middle of the courtyard, f = 1 is where the demons appear
static Position CourtRoutePoint(float f)
{
    Position p;
    p.Relocate(courtCenter.GetPositionX() + (courtDemonStart.GetPositionX() - courtCenter.GetPositionX()) * f,
               courtCenter.GetPositionY() + (courtDemonStart.GetPositionY() - courtCenter.GetPositionY()) * f,
               courtCenter.GetPositionZ() + (courtDemonStart.GetPositionZ() - courtCenter.GetPositionZ()) * f,
               courtDemonStart.GetOrientation());
    return p;
}

// black smoke on the demon route: Illidan stands at f = 0.30 and casts it; the smoke lies along f = 0.15 .. 0.60
const float courtSmokeRoute[4] = { 0.15f, 0.30f, 0.45f, 0.60f };

// does the smoke close the south lane (the demons of the south group vanish in it)? 1 = yes, 0 = the smoke is only a visual
#define WOE_SMOKE_CLOSES_SOUTH 0

// Illidan's escort: the demon route (smoke) -> crystal 1 (south) -> crystal 2 (east) -> crystal 3 (upstairs, north east)
// the last point is on the demon route (30% of the way from the middle to where the demons appear)
const Position legToSmoke[5] =
{
    {3217.059814f, -4902.321777f, 194.179321f, 0.0f},
    {3242.290527f, -4901.905273f, 180.980728f, 0.0f},
    {3286.567139f, -4898.600098f, 181.077377f, 0.0f},
    {3337.593506f, -4892.218262f, 181.076385f, 0.0f},
    {3353.771830f, -4918.197560f, 185.788453f, 2.061001f}
};

const Position legToCrystal1[4] =
{
    {3333.0f,      -4892.0f,      181.16f, 0.0f},
    {3332.0f,      -4925.0f,      181.16f, 0.0f},
    {3306.0f,      -4966.0f,      181.16f, 0.0f},
    {3294.199951f, -4981.970215f, 181.16f, 0.8f}
};

const Position legToCrystal2[6] =
{
    {3306.0f,      -4966.0f,      181.16f, 0.0f},
    {3332.0f,      -4925.0f,      181.16f, 0.0f},
    {3333.0f,      -4892.0f,      181.16f, 0.0f},
    {3390.0f,      -4889.0f,      181.16f, 0.0f},
    {3432.0f,      -4886.5f,      181.16f, 0.0f},
    {3444.979980f, -4886.339844f, 181.16f, 4.0f}
};

const Position legToCrystal3[2] =
{
    {3458.0f,      -4862.0f,      188.5f,  0.0f},
    {3471.120117f, -4839.830078f, 194.215f, 2.0f}
};

// ---------------------------------------------------------------------------------------------
//  Portal Energy Focus: the crystals are decoration; using one just makes it disappear.
// ---------------------------------------------------------------------------------------------
static bool WoeUseCrystal(GameObject* go, Player* /*player*/)
{
    if (go->GetPhaseMask() != 1)
        return true;

    WOE_LOGG(go, "USE: crystal destroyed (decoration only, the event is driven by the defenders)");
    go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
    go->SetGoState(GO_STATE_ACTIVE);
    go->SetPhaseMask(2, true);
    return true;
}

// ---------------------------------------------------------------------------------------------
//  The third Dreadlord Defender is dead: every demon of the courtyard vanishes at once and
//  Peroth'arn steps out in the middle. Called from the defenders themselves AND from Illidan's poll
//  of the three defenders. Safe to call several times (DATA_PORTALS = 3 marks "done").
// ---------------------------------------------------------------------------------------------
static void WoeCourtyardFinished(Creature* source)
{
    InstanceScript* pInstance = source->GetInstanceScript();
    if (!pInstance || pInstance->GetData(DATA_PORTALS) >= 3)
        return;

    pInstance->SetData(DATA_PORTALS, 3);
    WOE_LOG(source, "COURTYARD FINISHED: all three defenders are dead -> every demon vanishes, Peroth'arn appears");

    // 1) the whole parade vanishes
    std::list<Creature*> marchers;
    GetCreatureListWithEntryInGrid(marchers, source, NPC_GUARDIAN_DEMON, 800.0f);
    for (std::list<Creature*>::const_iterator itr = marchers.begin(); itr != marchers.end(); ++itr)
        if ((*itr)->isAlive())
            (*itr)->AI()->DoAction(ACTION_MARCHER_LEAVE);

    // 2) smoke and the remaining guards of the plaza (Corrupted Arcanists) vanish too
    static const uint32 vanishEntries[2] = { NPC_WOE_SMOKE_STALKER, 55654 };
    for (uint8 e = 0; e < 2; ++e)
    {
        std::list<Creature*> others;
        GetCreatureListWithEntryInGrid(others, source, vanishEntries[e], 800.0f);
        for (std::list<Creature*>::const_iterator itr = others.begin(); itr != others.end(); ++itr)
        {
            (*itr)->SetRespawnDelay(DAY);
            (*itr)->DespawnOrUnsummon(300);
        }
    }

    // 3) the crystals disappear as well (cosmetic)
    static const uint32 crystalGuids[6] = { 59292, 59293, 59294, 156898, 156899, 156900 };
    for (uint8 i = 0; i < 6; ++i)
        if (GameObject* pCrystal = ObjectAccessor::GetGameObject(*source, MAKE_NEW_GUID(crystalGuids[i], GO_PORTAL_ENERGY_FOCUS, HIGHGUID_GAMEOBJECT)))
            pCrystal->SetPhaseMask(2, true);

    // 4) Illidan leads the sequence; without him Peroth'arn simply appears
    if (Creature* pIllidan = source->FindNearestCreature(NPC_ILLIDAN_1, 800.0f, true))
    {
        pIllidan->AI()->DoAction(ACTION_ILLIDAN_1_FINAL);
        return;
    }

    WOE_LOG(source, "Illidan not found -> Peroth'arn appears without him");
    pInstance->SetData(DATA_EVENT_ILLIDAN_1, SPECIAL);
    if (Creature* pBoss = ObjectAccessor::GetCreature(*source, pInstance->GetData64(DATA_PEROTHARN)))
    {
        WOE_TALK_TO(pBoss, SAY_PEROTHARN_PORTALS);
        WOE_TALK_TO(pBoss, SAY_PEROTHARN_APPEARS);
        pBoss->AI()->DoAction(1); // ACTION_START
    }
}

// waypoint of a marching demon: 0 = halfway down the stairs, 1 = the middle, 2/3 = lane
static const Position& MarchWaypoint(uint8 wp, uint8 lane)
{
    switch (wp)
    {
        case 0:  return courtDemonMid;
        case 1:  return courtCenter;
        case 2:  return courtLane[lane][0];
        default: return courtLane[lane][1];
    }
}

class npc_well_of_eternity_illidan_1 : public CreatureScript
{
public:
    npc_well_of_eternity_illidan_1() : CreatureScript("npc_well_of_eternity_illidan_1") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_illidan_1AI(pCreature);
    }

    // Illidan waits at the entrance; talking to him starts the escort
    bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 /*sender*/, uint32 /*action*/)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        pPlayer->CLOSE_GOSSIP_MENU();

        pCreature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

        if (InstanceScript* pInstance = pCreature->GetInstanceScript())
            pInstance->SetData(DATA_EVENT_ILLIDAN_1, IN_PROGRESS);

        WOE_TALK_TO(pCreature, SAY_ILLIDAN_1_MOVE);
        pCreature->AI()->DoAction(ACTION_ILLIDAN_1_START);
        return true;
    }

    struct npc_well_of_eternity_illidan_1AI : public ScriptedAI
    {
        enum Stage
        {
            ES_IDLE         = 0,
            ES_WALK_SMOKE   = 1,
            ES_SMOKE        = 2,
            ES_WALK_P1      = 3,
            ES_FIGHT_P1     = 4,
            ES_WALK_P2      = 5,
            ES_FIGHT_P2     = 6,
            ES_WALK_P3      = 7,
            ES_FIGHT_P3     = 8,
            ES_WALK_EXTRA   = 9
        };

        npc_well_of_eternity_illidan_1AI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
            me->SetReactState(REACT_PASSIVE);
            bGreeted = false;
            bEscort = false;
            bFinal = false;
            bFighting = false;
            bEngaged = false;
            bWaiting = false;
            bBossReady = false;
            bSeq = false;
            bMoving = false;
            bHold = false;
            bSouthBlocked = false;
            stage = ES_IDLE;
            legPts = NULL;
            legCount = 0;
            legIdx = 0;
            moveGuard = 0;
            fightGUID = 0;
            crystalWait = 0;
            defMask = 0;
            bPrefilled = false;
            columnIdx = 0;
            columnTimer = 0;
            phase = 0;
            bPhaseDone = false;
            bExtraTried = false;
            phaseTimer = 0;
            pInstance = me->GetInstanceScript();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            // a Reset() in the middle of the escort (end of a fight, respawn of a neighbour...) must NOT wipe the escort events
            if (bEscort || bFinal)
                return;
            events.Reset();
            if (pInstance)
            {
                uint32 state = pInstance->GetData(DATA_EVENT_ILLIDAN_1);
                if (state == DONE)
                {
                    me->DespawnOrUnsummon(500);
                    return;
                }
            }
            events.ScheduleEvent(EVENT_ILLIDAN_PARADE, 3000);
            events.ScheduleEvent(EVENT_ILLIDAN_ESCORT_TICK, 1000);
        }

        // he must never run "home" when a fight resets: that would wipe the scripted events and his position
        void EnterEvadeMode()
        { WOE_LOG(me, "EVADE requested -> ignored, the script keeps the fight"); }

        void DamageTaken(Unit* /*who*/, uint32 &damage)
        {
            // scripted escort NPC: he survives everything
            if (damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
        }

        // standing at the entrance he only greets the party
        void MoveInLineOfSight(Unit* who)
        {
            if (bGreeted || bEscort || !who || who->GetTypeId() != TYPEID_PLAYER)
                return;

            if (me->GetDistance(who) > 30.0f)
                return;

            bGreeted = true;
            WOE_TALK(SAY_ILLIDAN_1_INTRO);
        }

        // ---------- helpers ------------------------------------------------
        bool HasPlayersNear(float range)
        {
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && !player->isGameMaster() && me->GetDistance(player) <= range)
                        return true;
            return false;
        }

        Creature* GetBoss()
        {
            if (!pInstance)
                return NULL;
            return ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_PEROTHARN));
        }

        // nobody is hidden any more: this only strips the cloak from older runs / saved auras
        void RemoveCloaks()
        {
            me->RemoveAurasDueToSpell(SPELL_SHADOWCLOAK_ILLIDAN);
            me->RemoveAurasDueToSpell(SPELL_RETURN_TO_THE_SHADOWS);
            me->RemoveAurasDueToSpell(SPELL_SHADOW_WALK_AURA);
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    player->RemoveAurasDueToSpell(SPELL_SHADOWCLOAK_ILLIDAN);
        }

        // ---------- the parade of guardian demons ----------------------------
        // one column of 6 demons (2 wide, 3 deep) at the fraction f of the way from the top of the stairs to the middle
        void SpawnColumn(uint8 lane, float f)
        {
            // walking direction: from where the demons appear to the middle of the courtyard
            float dirx = courtCenter.GetPositionX() - courtDemonStart.GetPositionX();
            float diry = courtCenter.GetPositionY() - courtDemonStart.GetPositionY();
            float dirlen = sqrt(dirx * dirx + diry * diry);
            const float fx = dirx / dirlen, fy = diry / dirlen;
            float bx = courtDemonStart.GetPositionX() + (courtCenter.GetPositionX() - courtDemonStart.GetPositionX()) * f;
            float by = courtDemonStart.GetPositionY() + (courtCenter.GetPositionY() - courtDemonStart.GetPositionY()) * f;
            float bz = courtDemonStart.GetPositionZ() + (courtCenter.GetPositionZ() - courtDemonStart.GetPositionZ()) * f;
            for (uint8 k = 0; k < MARCH_COLUMN_SIZE; ++k)
            {
                float side = (k % 2) ? 1.8f : -1.8f;
                float back = (k / 2) * 3.0f;
                float x = bx - fx * back + (-fy) * side;
                float y = by - fy * back + fx * side;
                if (Creature* pDemon = me->SummonCreature(NPC_GUARDIAN_DEMON, x, y, bz, courtDemonStart.GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                {
                    pDemon->AI()->SetData(DATA_LANE, lane);
                    if (f > 0.0f)
                        pDemon->AI()->SetData(DATA_WP, 1); // already on the stairs: head for the middle
                }
            }
        }

        // the endless parade: a column every 5 seconds, the lanes in turn (left, straight, right)
        void ParadeTick()
        {
            if (bFinal || !pInstance)
                return;

            uint32 state = pInstance->GetData(DATA_EVENT_ILLIDAN_1);
            if (state == SPECIAL || state == DONE || pInstance->GetData(DATA_PORTALS) >= 3)
                return;

            if (me->GetMap()->GetPlayers().isEmpty())
                return;

            if (!bPrefilled)
            {
                bPrefilled = true;
                for (uint8 k = 0; k < MARCH_PREFILL; ++k)
                    SpawnColumn(columnIdx++ % 3, 0.08f + k * 0.11f);
                columnTimer = MARCH_COLUMN_DELAY;
                return;
            }

            if (columnTimer > 1000)
            {
                columnTimer -= 1000;
                return;
            }

            columnTimer = MARCH_COLUMN_DELAY;
            SpawnColumn(columnIdx++ % 3, 0.0f);
        }

        // ---------- the escort ------------------------------------------------
        void StartLeg(const Position* pts, uint8 count, uint8 walkStage)
        {
            legPts = pts;
            legCount = count;
            legIdx = 0;
            stage = walkStage;
            bHold = false;
            WOE_LOG(me, "LEG start: stage=%u points=%u", (uint32)stage, (uint32)count);
            if (!HasPlayersNear(40.0f))
            {
                bMoving = true;
                bHold = true; // wait for the party first
                return;
            }
            MoveToLegPoint();
        }

        void MoveToLegPoint()
        {
            if (!legPts || legIdx >= legCount)
                return;

            bMoving = true;
            moveGuard = 45000;
            me->SetWalk(true);
            me->SetSpeed(MOVE_WALK, 1.8f, true);
            me->GetMotionMaster()->MovePoint(POINT_ESCORT_BASE + legIdx, legPts[legIdx]);
        }

        void OnLegPoint()
        {
            ++legIdx;
            if (legIdx < legCount)
            {
                if (!HasPlayersNear(40.0f))
                {
                    bHold = true; // he never runs away from the party
                    return;
                }
                MoveToLegPoint();
                return;
            }

            bMoving = false;
            OnLegDone();
        }

        // arrived at a crystal: the text is said ONCE per crystal
        void BeginPhase(uint8 newPhase, uint8 textId)
        {
            phase = newPhase;
            bPhaseDone = false;
            bExtraTried = false;
            phaseTimer = 0;
            crystalWait = 0;
            fightGUID = 0;
            WOE_TALK(textId);
        }

        void OnLegDone()
        {
            WOE_LOG(me, "LEG done: stage=%u", (uint32)stage);
            switch (stage)
            {
                case ES_WALK_SMOKE:
                    stage = ES_SMOKE;
                    DoSmoke();
                    events.RescheduleEvent(EVENT_ILLIDAN_STAGE, 5000);
                    break;
                case ES_WALK_P1:
                    stage = ES_FIGHT_P1;
                    BeginPhase(1, 42);
                    break;
                case ES_WALK_P2:
                    stage = ES_FIGHT_P2;
                    BeginPhase(2, 44);
                    break;
                case ES_WALK_P3:
                    stage = ES_FIGHT_P3;
                    BeginPhase(3, 46);
                    break;
                case ES_WALK_EXTRA:
                    // he walked to a defender that was too far away: same phase, no new text
                    stage = (uint8)(ES_FIGHT_P1 + (phase - 1) * 2);
                    phaseTimer = 0;
                    crystalWait = 0;
                    fightGUID = 0;
                    break;
                default:
                    break;
            }
        }

        // the next part of the escort (every stage waits a few seconds before the next walk starts)
        void AdvanceStage()
        {
            if (bFinal)
                return;

            switch (stage)
            {
                case ES_IDLE:
                    StartLeg(legToSmoke, 5, ES_WALK_SMOKE);
                    break;
                case ES_SMOKE:
                    StartLeg(legToCrystal1, 4, ES_WALK_P1);
                    break;
                case ES_FIGHT_P1:
                    StartLeg(legToCrystal2, 6, ES_WALK_P2);
                    break;
                case ES_FIGHT_P2:
                    StartLeg(legToCrystal3, 2, ES_WALK_P3);
                    break;
                case ES_FIGHT_P3:
                    // the third crystal is broken and nothing is left alive: the courtyard is finished (safe to call twice)
                    WoeCourtyardFinished(me);
                    break;
                default:
                    break;
            }
        }

        // Illidan stands on the demon route and casts the black smoke there
        void DoSmoke()
        {
            WOE_LOG(me, "SMOKE: cast on the demon route");
            WOE_TALK(41);

            for (uint8 i = 0; i < 4; ++i)
            {
                Position sp = CourtRoutePoint(courtSmokeRoute[i]);
                if (Creature* pStalker = me->SummonCreature(NPC_WOE_SMOKE_STALKER, sp, TEMPSUMMON_TIMED_DESPAWN, 1800000))
                {
                    if (i == 1)
                        me->CastSpell(pStalker, SPELL_SMOKE_AURA, true); // Illidan's own cast, at his feet
                    else
                        pStalker->CastSpell(pStalker, SPELL_SMOKE_AURA, true);
                }
            }

#if WOE_SMOKE_CLOSES_SOUTH
            bSouthBlocked = true;
            if (pInstance)
                pInstance->SetData(DATA_SOUTH_BLOCKED, 1);

            // the south group walks into the smoke: two more clouds at the start of that lane
            for (uint8 i = 0; i < 2; ++i)
                if (Creature* pStalker = me->SummonCreature(NPC_WOE_SMOKE_STALKER, courtLane[LANE_SOUTH][i], TEMPSUMMON_TIMED_DESPAWN, 1800000))
                    pStalker->CastSpell(pStalker, SPELL_SMOKE_AURA, true);

            std::list<Creature*> marchers;
            GetCreatureListWithEntryInGrid(marchers, me, NPC_GUARDIAN_DEMON, 800.0f);
            for (std::list<Creature*>::const_iterator itr = marchers.begin(); itr != marchers.end(); ++itr)
                if ((*itr)->isAlive())
                    (*itr)->AI()->DoAction(ACTION_MARCHER_SOUTH_BLOCKED);
#endif
        }

        // ---------- fighting ----------------------------------------------------
        void BeginFight(Unit* enemy)
        {
            if (!enemy)
                return;
            bFighting = true;
            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(enemy);
        }

        void EndFight()
        {
            bFighting = false;
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            if (bMoving && !bHold)
                MoveToLegPoint();
        }

        // while he walks he attacks what is fighting the party (and, once the south is closed, what stands in his way)
        void EngageNearby()
        {
            if (bFighting || bFinal)
                return;

            bool proactive = (stage >= ES_WALK_P1);
            Unit* enemy = me->SelectNearestTarget(proactive ? 20.0f : 25.0f);
            if (!enemy || enemy->GetTypeId() != TYPEID_UNIT)
                return;

            if (!proactive && !(enemy->isInCombat() && enemy->GetVictim() && enemy->GetVictim()->GetTypeId() == TYPEID_PLAYER))
                return;

            WOE_LOG(me, "ENGAGE %s [%u]", WoeStr(enemy->GetName()), enemy->GetEntry());
            BeginFight(enemy);
        }

        void CheckFightEnd()
        {
            Unit* victim = me->GetVictim();
            if (victim && victim->isAlive())
                return;

            Unit* enemy = me->SelectNearestTarget(25.0f);
            if (enemy && enemy->GetTypeId() == TYPEID_UNIT && (enemy->isInCombat() || stage >= ES_WALK_P1))
            {
                AttackStart(enemy);
                return;
            }

            EndFight();
        }

        // Illidan stands next to a crystal: he attacks its Dreadlord Defender and breaks the crystal when it is dead.
        // Every crystal is handled exactly once (bPhaseDone): no text and no stage can be repeated.
        void CrystalTick()
        {
            if (bPhaseDone)
                return;

            ++phaseTimer;

            Creature* pDefender = NULL;
            if (fightGUID)
                pDefender = ObjectAccessor::GetCreature(*me, fightGUID);

            if (!fightGUID)
            {
                pDefender = me->FindNearestCreature(NPC_DREADLORD_DEFENDER, 45.0f, true);
                if (pDefender)
                {
                    fightGUID = pDefender->GetGUID();
                    BeginFight(pDefender);
                    return;
                }

                if (phaseTimer < 6)
                    return; // give the defender a few seconds (it may be on its way back)

                // nobody alive close by: is there a living defender somewhere else? go there ONCE
                Creature* pFar = me->FindNearestCreature(NPC_DREADLORD_DEFENDER, 600.0f, true);
                if (pFar)
                {
                    if (!bExtraTried)
                    {
                        bExtraTried = true;
                        extraLeg[0].Relocate(pFar->GetPositionX(), pFar->GetPositionY(), pFar->GetPositionZ());
                        StartLeg(extraLeg, 1, ES_WALK_EXTRA);
                    }
                    return; // otherwise wait: the party will deal with it
                }

                CrystalCleared();
                return;
            }

            if (!pDefender || !pDefender->isAlive())
            {
                CrystalCleared();
                return;
            }

            if (me->GetVictim() != pDefender)
            {
                if (!bFighting)
                    BeginFight(pDefender);
                else
                    AttackStart(pDefender);
            }
        }

        void CrystalCleared()
        {
            if (bPhaseDone)
                return;
            bPhaseDone = true;

            fightGUID = 0;
            crystalWait = 0;
            if (bFighting)
                EndFight();

            if (GameObject* pCrystal = me->FindNearestGameObject(GO_PORTAL_ENERGY_FOCUS, 60.0f))
                WoeUseCrystal(pCrystal, NULL);

            if (phase == 1)
                WOE_TALK(43);
            else if (phase == 2)
                WOE_TALK(45);
            else if (phase == 3)
                WOE_TALK(47);

            events.RescheduleEvent(EVENT_ILLIDAN_STAGE, 4000); // happens once: bPhaseDone blocks every further call
        }

        void EscortTick()
        {
            if (!bEscort || bFinal)
                return;

            if (bFighting)
                CheckFightEnd();
            else if (stage >= ES_WALK_SMOKE)
                EngageNearby();

            if (stage == ES_FIGHT_P1 || stage == ES_FIGHT_P2 || stage == ES_FIGHT_P3)
                CrystalTick();

            // he waited for the party: go on as soon as somebody is close again
            if (bHold && !bFighting && HasPlayersNear(40.0f))
            {
                bHold = false;
                MoveToLegPoint();
            }

            // failsafe: never stay stuck on the way
            if (bMoving && !bFighting && !bHold)
            {
                if (moveGuard <= 1000)
                {
                    WOE_LOG(me, "MOVE GUARD: teleporting to the leg point %u", (uint32)legIdx);
                    if (legPts && legIdx < legCount)
                        me->NearTeleportTo(legPts[legIdx].GetPositionX(), legPts[legIdx].GetPositionY(), legPts[legIdx].GetPositionZ(), legPts[legIdx].GetOrientation());
                    OnLegPoint();
                }
                else
                    moveGuard -= 1000;
            }

            // he is a story character: after a fight he is whole again
            if (!bFighting && me->GetHealth() < me->GetMaxHealth())
                me->SetHealth(me->GetMaxHealth());
        }

        void StartAttack()
        {
            Creature* pBoss = GetBoss();
            if (!pBoss || !pBoss->isAlive())
                return;

            bEngaged = true;
            bWaiting = false;
            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(pBoss);
        }

        void StopAttack()
        {
            bEngaged = false;
            bFighting = false;
            me->AttackStop();
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            me->SetReactState(REACT_PASSIVE);
        }

        // the last defender is down: the parade is gone and Illidan walks to the middle, Peroth'arn steps out there
        void StartFinal()
        {
            bFinal = true;
            bEscort = false;
            bMoving = false;
            bHold = false;
            events.CancelEvent(EVENT_ILLIDAN_PARADE);
            events.CancelEvent(EVENT_ILLIDAN_ESCORT_TICK);
            events.CancelEvent(EVENT_ILLIDAN_STAGE);
            events.CancelEvent(EVENT_ILLIDAN_CHATTER);
            RemoveCloaks();
            StopAttack();

            WOE_TALK(21); // "The demons should all be leaving. We will be at the palace in no time."

            me->SetWalk(true);
            me->SetSpeed(MOVE_WALK, 1.8f, true);
            me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_1_5, illidan1Pos[4]);
            events.ScheduleEvent(EVENT_ILLIDAN_ARRIVE, 8000); // failsafe: never wait longer than 8 s for the walk
        }

        // Illidan stands in the middle of the courtyard: Peroth'arn complains, Illidan speaks, the boss steps out
        void BeginBossSequence()
        {
            if (bSeq)
                return;
            bSeq = true;
            WOE_LOG(me, "BOSS SEQUENCE starts");
            if (Creature* pPerotharn = GetBoss())
                WOE_TALK_TO(pPerotharn, SAY_PEROTHARN_PORTALS);
            events.ScheduleEvent(EVENT_ILLIDAN_START_1_1, 2500);
        }

        void MovementInform(uint32 type, uint32 data)
        {
            WOE_LOG(me, "MOVEINFORM type=%u point=%u", type, data);
            if (type != POINT_MOTION_TYPE)
                return;

            if (data >= POINT_ESCORT_BASE && data < POINT_ESCORT_BASE + 20)
            {
                if (bMoving && !bFinal && !bFighting)
                    OnLegPoint();
                return;
            }

            switch (data)
            {
                case POINT_ILLIDAN_1_5:
                    BeginBossSequence();
                    break;
                case POINT_ILLIDAN_1_6:
                    me->DespawnOrUnsummon(500);
                    break;
                default:
                    break;
            }
        }

        void DoAction(const int32 action)
        {
            WOE_LOG(me, "DOACTION %d", (int)action);
            switch (action)
            {
            case ACTION_ILLIDAN_1_START:
                bEscort = true;
                stage = ES_IDLE;
                me->SetReactState(REACT_PASSIVE);
                RemoveCloaks();
                WOE_TALK(40);
                events.RescheduleEvent(EVENT_ILLIDAN_STAGE, 4500); // ES_IDLE -> the walk to the smoke point
                events.ScheduleEvent(EVENT_ILLIDAN_CRYSTAL_POLL, 2000);
                events.ScheduleEvent(EVENT_ILLIDAN_CHATTER, urand(40000, 55000));
                break;
            case ACTION_ILLIDAN_1_PORTAL:
                break;
            case ACTION_ILLIDAN_1_FINAL:
                if (!bFinal)
                    StartFinal();
                break;
            case ACTION_PEROTHARN_DEAD:
                events.CancelEvent(EVENT_ILLIDAN_WAIT_TALK);
                events.CancelEvent(EVENT_ILLIDAN_CHECK_TARGET);
                bWaiting = false;
                RemoveCloaks();
                StopAttack();
                events.ScheduleEvent(EVENT_ILLIDAN_OUTRO_1_1, 6000);
                break;
            case ACTION_ILLIDAN_1_ENGAGE:
                events.CancelEvent(EVENT_ILLIDAN_WAIT_TALK);
                StartAttack();
                events.RescheduleEvent(EVENT_ILLIDAN_CHECK_TARGET, 2000);
                break;
            case ACTION_ILLIDAN_1_HIDE:
                // Drain Essence was broken: Illidan only warns the party (nobody is made invisible any more)
                events.CancelEvent(EVENT_ILLIDAN_CHECK_TARGET);
                StopAttack();
                WOE_TALK(SAY_ILLIDAN_HIDE);
                break;
            case ACTION_ILLIDAN_1_RETURN:
                RemoveCloaks();
                WOE_TALK(SAY_ILLIDAN_1_STRENGTH);
                StartAttack();
                events.RescheduleEvent(EVENT_ILLIDAN_CHECK_TARGET, 2000);
                break;
            case ACTION_ILLIDAN_1_RESET:
                // wipe: stop fighting, wait for the party to pull again
                if (!bBossReady)
                    break;
                events.CancelEvent(EVENT_ILLIDAN_CHECK_TARGET);
                RemoveCloaks();
                StopAttack();
                bWaiting = true;
                events.RescheduleEvent(EVENT_ILLIDAN_WAIT_TALK, 15000);
                break;
            default:
                break;
            }
        }

        void UpdateAI(const uint32 diff)
        {
            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                // ---- the parade ----
                case EVENT_ILLIDAN_PARADE:
                    ParadeTick();
                    events.ScheduleEvent(EVENT_ILLIDAN_PARADE, 1000);
                    break;
                // ---- the escort through the courtyard of lights ----
                case EVENT_ILLIDAN_ESCORT_TICK:
                    EscortTick();
                    events.ScheduleEvent(EVENT_ILLIDAN_ESCORT_TICK, 1000);
                    break;
                case EVENT_ILLIDAN_STAGE:
                    WOE_LOG(me, "EVENT STAGE (stage=%u)", (uint32)stage);
                    AdvanceStage();
                    break;
                case EVENT_ILLIDAN_CRYSTAL_POLL:
                    // watches the three Dreadlord Defenders by their DB guids (works with SmartAI or the C++ AI)
                    if (bEscort && !bFinal)
                    {
                        static const uint32 defenderGuids[3] = { 254791, 254796, 254797 };
                        for (uint8 i = 0; i < 3; ++i)
                            if (!(defMask & (1 << i)))
                                if (Creature* pDefender = ObjectAccessor::GetCreature(*me, MAKE_NEW_GUID(defenderGuids[i], NPC_DREADLORD_DEFENDER, HIGHGUID_UNIT)))
                                    if (!pDefender->isAlive())
                                    {
                                        defMask |= (1 << i);
                                        WOE_LOG(me, "POLL: defender guid %u is dead (mask=%u)", defenderGuids[i], defMask);
                                    }

                        uint32 deadCount = ((defMask & 1) ? 1 : 0) + ((defMask & 2) ? 1 : 0) + ((defMask & 4) ? 1 : 0);
                        if (pInstance && pInstance->GetData(DATA_DEFENDERS) > deadCount)
                            deadCount = pInstance->GetData(DATA_DEFENDERS);

                        if (deadCount >= 3)
                            WoeCourtyardFinished(me);

                        events.ScheduleEvent(EVENT_ILLIDAN_CRYSTAL_POLL, 1000);
                    }
                    break;
                case EVENT_ILLIDAN_CHATTER:
                    if (bEscort && !bFinal && !bFighting && stage >= ES_WALK_SMOKE)
                    {
                        static const uint8 chatter[4] = { 48, 49, 50, 51 };
                        WOE_TALK(chatter[urand(0, 3)]);
                    }
                    events.ScheduleEvent(EVENT_ILLIDAN_CHATTER, urand(45000, 70000));
                    break;
                // ---- Peroth'arn appears ----
                case EVENT_ILLIDAN_ARRIVE:
                    if (!bSeq)
                    {
                        WOE_LOG(me, "ARRIVE failsafe: placing Illidan in the middle of the courtyard");
                        me->NearTeleportTo(illidan1Pos[4].GetPositionX(), illidan1Pos[4].GetPositionY(), illidan1Pos[4].GetPositionZ(), illidan1Pos[4].GetOrientation());
                        BeginBossSequence();
                    }
                    break;
                case EVENT_ILLIDAN_MOVE_1_6:
                    me->GetMotionMaster()->MovePoint(POINT_ILLIDAN_1_6, illidan1Pos[5]);
                    break;
                case EVENT_ILLIDAN_START_1_1:
                    WOE_TALK(SAY_ILLIDAN_1_CLEAR);
                    events.ScheduleEvent(EVENT_ILLIDAN_START_1_3, 3000);
                    break;
                case EVENT_ILLIDAN_START_1_3:
                    WOE_TALK(SAY_ILLIDAN_1_TOO_EASY);
                    events.ScheduleEvent(EVENT_ILLIDAN_START_1_4, 3000);
                    break;
                case EVENT_ILLIDAN_START_1_4:
                    WOE_TALK(SAY_ILLIDAN_1_NEAR);
                    events.ScheduleEvent(EVENT_ILLIDAN_START_1_2, 3500);
                    break;
                case EVENT_ILLIDAN_START_1_2:
                    // Peroth'arn steps out of the shadows and attacks the party at once: the first boss fight begins
                    if (pInstance)
                        pInstance->SetData(DATA_EVENT_ILLIDAN_1, SPECIAL);
                    if (Creature* pPerotharn = GetBoss())
                    {
                        WOE_TALK_TO(pPerotharn, SAY_PEROTHARN_APPEARS);
                        pPerotharn->AI()->DoAction(1); // ACTION_START
                    }
                    bBossReady = true;
                    bWaiting = true;
                    WOE_TALK(SAY_ILLIDAN_1_FIRST_KILL);
                    events.ScheduleEvent(EVENT_ILLIDAN_BOSS_ATTACK, 2500);
                    events.ScheduleEvent(EVENT_ILLIDAN_WAIT_TALK, 20000);
                    break;
                case EVENT_ILLIDAN_BOSS_ATTACK:
                    if (Creature* pBoss = GetBoss())
                    {
                        if (pBoss->isAlive() && !pBoss->isInCombat())
                        {
                            Player* pNearest = NULL;
                            float best = 9999.0f;
                            Map::PlayerList const& players = me->GetMap()->GetPlayers();
                            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                                if (Player* player = itr->getSource())
                                    if (player->isAlive() && !player->isGameMaster() && pBoss->GetDistance(player) < best)
                                    {
                                        best = pBoss->GetDistance(player);
                                        pNearest = player;
                                    }
                            if (pNearest)
                                pBoss->AI()->AttackStart(pNearest);
                        }
                    }
                    break;
                case EVENT_ILLIDAN_WAIT_TALK:
                    if (bWaiting && !bEngaged)
                    {
                        static const uint8 waitTexts[3] = { SAY_ILLIDAN_1_ATTACK, SAY_ILLIDAN_1_WAIT_1, SAY_ILLIDAN_1_WAIT_2 };
                        WOE_TALK(waitTexts[urand(0, 2)]);
                        events.ScheduleEvent(EVENT_ILLIDAN_WAIT_TALK, urand(20000, 30000));
                    }
                    break;
                case EVENT_ILLIDAN_CHECK_TARGET:
                    if (bEngaged)
                    {
                        Creature* pBoss = GetBoss();
                        if (pBoss && pBoss->isAlive() && pBoss->isInCombat() && me->GetVictim() != pBoss)
                            AttackStart(pBoss);
                        events.ScheduleEvent(EVENT_ILLIDAN_CHECK_TARGET, 2000);
                    }
                    break;
                case EVENT_ILLIDAN_OUTRO_1_1:
                    WOE_TALK(SAY_ILLIDAN_1_OUTRO_1);
                    events.ScheduleEvent(EVENT_ILLIDAN_OUTRO_1_2, 5000);
                    break;
                case EVENT_ILLIDAN_OUTRO_1_2:
                    WOE_TALK(SAY_ILLIDAN_1_OUTRO_2);
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_1_6, 2000);
                    break;
                default:
                    break;
                }
            }

            // he fights next to the party (helping in the courtyard, tanking Peroth'arn)
            if ((bEngaged || bFighting) && UpdateVictim())
                DoMeleeAttackIfReady();
        }

    private:
        bool bGreeted;
        bool bEscort;
        bool bFinal;
        bool bFighting;
        bool bEngaged;
        bool bWaiting;
        bool bBossReady;
        bool bSeq;
        bool bMoving;
        bool bHold;
        bool bSouthBlocked;
        uint8 stage;
        const Position* legPts;
        Position extraLeg[1];
        uint8 legCount;
        uint8 legIdx;
        uint32 moveGuard;
        uint64 fightGUID;
        uint8 crystalWait;
        uint32 defMask;
        bool bPrefilled;
        uint32 columnIdx;
        uint32 columnTimer;
        uint8 phase;
        bool bPhaseDone;
        bool bExtraTried;
        uint32 phaseTimer;
        EventMap events;
        InstanceScript* pInstance;
    };
};

class npc_well_of_eternity_eternal_champion : public CreatureScript
{
public:
    npc_well_of_eternity_eternal_champion() : CreatureScript("npc_well_of_eternity_eternal_champion") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_eternal_championAI(pCreature);
    }

    struct npc_well_of_eternity_eternal_championAI : public ScriptedAI
    {
        npc_well_of_eternity_eternal_championAI(Creature* pCreature) : ScriptedAI(pCreature)
        { }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterCombat(Unit* who)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", who ? WoeStr(who->GetName()) : "?");
            events.ScheduleEvent(EVENT_QUEENS_BLADE, urand(2000, 6000));
            events.ScheduleEvent(EVENT_SHIMMERING_STRIKE, urand(9000, 12000));
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_QUEENS_BLADE:
                    WOE_DOCASTVICTIM(SPELL_QUEENS_BLADE);
                    events.ScheduleEvent(EVENT_QUEENS_BLADE, urand(6000, 8000));
                    break;
                case EVENT_SHIMMERING_STRIKE:
                    WOE_DOCASTAOE(SPELL_SHIMMERING_STRIKE);
                    events.ScheduleEvent(EVENT_SHIMMERING_STRIKE, urand(12000, 15000));
                    break;
                default:
                    break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap events;
    };
};

class npc_well_of_eternity_eye_of_legion : public CreatureScript
{
public:
    npc_well_of_eternity_eye_of_legion() : CreatureScript("npc_well_of_eternity_eye_of_legion") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_eye_of_legionAI(pCreature);
    }

    struct npc_well_of_eternity_eye_of_legionAI : public ScriptedAI
    {
        npc_well_of_eternity_eye_of_legionAI(Creature* pCreature) : ScriptedAI(pCreature)
        { }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterCombat(Unit* who)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", who ? WoeStr(who->GetName()) : "?");
            events.ScheduleEvent(EVENT_FEL_FLAMES, urand(2000, 10000));
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_FEL_FLAMES:
                    WOE_DOCASTVICTIM(SPELL_FEL_FLAMES);
                    events.ScheduleEvent(EVENT_FEL_FLAMES, urand(10000, 15000));
                    break;
                default:
                    break;
                }
            }
            DoMeleeAttackIfReady();
        }

    private:
        EventMap events;
    };
};

class npc_well_of_eternity_enchanted_highmistress : public CreatureScript
{
public:
    npc_well_of_eternity_enchanted_highmistress() : CreatureScript("npc_well_of_eternity_enchanted_highmistress") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_enchanted_highmistressAI(pCreature);
    }

    struct npc_well_of_eternity_enchanted_highmistressAI : public ScriptedAI
    {
        npc_well_of_eternity_enchanted_highmistressAI(Creature* pCreature) : ScriptedAI(pCreature) { }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterCombat(Unit* who)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", who ? WoeStr(who->GetName()) : "?");
            if (me->GetEntry() == NPC_ENCHANTED_HIGHMISTRESS_1)
            {
                events.ScheduleEvent(EVENT_FIREBALL, 1);
                events.ScheduleEvent(EVENT_FIREBOMB, urand(7000, 12000));
            } else if (me->GetEntry() == NPC_ENCHANTED_HIGHMISTRESS_2)
            {
                events.ScheduleEvent(EVENT_FROSTBOLT, 1);
                events.ScheduleEvent(EVENT_BLIZZARD, urand(7000, 12000));
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_FIREBALL:
                    WOE_DOCASTVICTIM(SPELL_FIREBALL);
                    events.ScheduleEvent(EVENT_FIREBALL, 2000);
                    break;
                case EVENT_FIREBOMB:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_FIREBOMB);
                    events.ScheduleEvent(EVENT_FIREBOMB, urand(10000, 15000));
                    break;
                case EVENT_FROSTBOLT:
                    WOE_DOCASTVICTIM(SPELL_FROSTBOLT);
                    events.ScheduleEvent(EVENT_FROSTBOLT, 2000);
                    break;
                case EVENT_BLIZZARD:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_BLIZZARD);
                    events.ScheduleEvent(EVENT_BLIZZARD, urand(20000, 25000));
                    break;
                default:
                    break;
                }
            }
            DoMeleeAttackIfReady();
        }

    private:
        EventMap events;
    };
};

class npc_well_of_eternity_royal_handmaiden : public CreatureScript
{
public:
    npc_well_of_eternity_royal_handmaiden() : CreatureScript("npc_well_of_eternity_royal_handmaiden") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_royal_handmaidenAI(pCreature);
    }

    struct npc_well_of_eternity_royal_handmaidenAI : public ScriptedAI
    {
        npc_well_of_eternity_royal_handmaidenAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            pInstance = me->GetInstanceScript();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterCombat(Unit* who)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", who ? WoeStr(who->GetName()) : "?");
            events.ScheduleEvent(EVENT_SWEET_LULLABY, urand(7000, 12000));
        }

        void SpellHit(Unit* who, const SpellInfo* spellInfo)
        {
            WOE_LOG(me, "SPELLHIT by %s spell=%u", who ? WoeStr(who->GetName()) : "?", spellInfo->Id);
            if (spellInfo->Id == SPELL_ARCHIVED_HANDMAIDEN_1)
                WOE_DOCAST(who, SPELL_ARCHIVED_HANDMAIDEN_2, true);
        }

        void JustDied(Unit* /*killer*/)
        {
            WOE_LOG(me, "JUST DIED");
            if (!pInstance)
                return;

            Map::PlayerList const &PlayerList = pInstance->instance->GetPlayers();
            if (!PlayerList.isEmpty())
                for (Map::PlayerList::const_iterator i = PlayerList.begin(); i != PlayerList.end(); ++i)
                    if (Player* pPlayer = i->getSource())
                        if (me->GetDistance2d(pPlayer) <= 50.0f &&
                            pPlayer->GetQuestStatus(QUEST_DOCUMENTING_THE_TIMEWAYS) == QUEST_STATUS_INCOMPLETE)
                            pPlayer->CastSpell(me, SPELL_ARCHIVED_HANDMAIDEN_1, true);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_SWEET_LULLABY:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_SWEET_LULLABY);
                    events.ScheduleEvent(EVENT_SWEET_LULLABY, urand(15000, 20000));
                    break;
                default:
                    break;
                }
            }
            DoMeleeAttackIfReady();
        }

    private:
        EventMap events;
        InstanceScript* pInstance;
    };
};

class TrashRespawnWorker
{
public:
    void operator()(Creature* creature) const
    {
        switch (creature->GetEntry())
        {
        case NPC_ABYSSAL:
        case NPC_VAROTHEN:
        case NPC_DOOMGUARD:
            if (!creature->isAlive())
                creature->Respawn(true);
            break;
        }
    }
};

static void TrashEvaded(Creature* creature)
{
    TrashRespawnWorker check;
    Trinity::CreatureWorker<TrashRespawnWorker> worker(creature, check);
    creature->VisitNearbyGridObject(SIZE_OF_GRIDS, worker);
}

class npc_well_of_eternity_doomguard_annihilator : public CreatureScript
{
public:
    npc_well_of_eternity_doomguard_annihilator() : CreatureScript("npc_well_of_eternity_doomguard_annihilator") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_doomguard_annihilatorAI(pCreature);
    }

    struct npc_well_of_eternity_doomguard_annihilatorAI : public ScriptedAI
    {
        npc_well_of_eternity_doomguard_annihilatorAI(Creature* pCreature) : ScriptedAI(pCreature) { }

        void Reset()
        { }

        void EnterCombat(Unit* who)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", who ? WoeStr(who->GetName()) : "?");
            if (!who)
                return;

            std::list<Creature*> creatures;
            GetCreatureListWithEntryInGrid(creatures, me, me->GetEntry(), 60.0f);
            if (!creatures.empty())
                for (std::list<Creature*>::const_iterator itr = creatures.begin(); itr != creatures.end(); ++itr)
                    if ((*itr)->isAlive() && !(*itr)->isInCombat())
                        (*itr)->AI()->AttackStart(who);
        }

        void JustDied(Unit* /*killer*/)
        {
            WOE_LOG(me, "JUST DIED");
            if (InstanceScript* pInstance = me->GetInstanceScript())
                if (Creature* pIllidan = ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_EVENT_ILLIDAN_2)))
                    pIllidan->AI()->DoAction(ACTION_DOOMGUARD_DIED);
        }
    };
};

class npc_well_of_eternity_illidan_2 : public CreatureScript
{
public:
    npc_well_of_eternity_illidan_2() : CreatureScript("npc_well_of_eternity_illidan_2") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_illidan_2AI(pCreature);
    }

    struct npc_well_of_eternity_illidan_2AI : public ScriptedAI
    {
        npc_well_of_eternity_illidan_2AI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
            bTalk = false;
            bMove = false;
            bFighting = false;
            bWalkFight = false;
            bMoving = false;
            pendingPoint = 0;
            pendingIdx = 0;
            engageTimer = 1000;
            fightEntry = 0;
            curPoint = 0;
            doomguards = 0;
            pInstance = me->GetInstanceScript();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterEvadeMode()
        { WOE_LOG(me, "EVADE requested -> ignored, the script keeps the fight"); }

        void DamageTaken(Unit* /*who*/, uint32 &damage)
        {
            // scripted escort NPC: he never drops below 30% (the old check compared the attacker with itself)
            uint32 minHealth = me->CountPctFromMaxHealth(30);
            if (me->GetHealth() <= minHealth)
                damage = 0;
            else if (damage >= me->GetHealth() - minHealth)
                damage = me->GetHealth() - minHealth;
        }

        Creature* GetFightTarget()
        {
            if (!fightEntry)
                return NULL;
            if (fightEntry == NPC_MANNOROTH)
                return pInstance ? ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_MANNOROTH)) : NULL;
            return me->FindNearestCreature(fightEntry, 100.0f, true);
        }

        // the first point he walks to: points that are already behind him are skipped, so he never walks BACK before going forward
        uint8 FirstWalkIndex()
        {
            uint8 k = 0;
            for (uint8 i = 0; i < 5; ++i)
            {
                float dx = illidan2Pos[i + 1].GetPositionX() - illidan2Pos[i].GetPositionX();
                float dy = illidan2Pos[i + 1].GetPositionY() - illidan2Pos[i].GetPositionY();
                float mx = me->GetPositionX() - illidan2Pos[i].GetPositionX();
                float my = me->GetPositionY() - illidan2Pos[i].GetPositionY();
                if (dx * mx + dy * my > 0.0f)
                    k = i + 1; // he already stands beyond point i
                else
                    break;
            }
            return k;
        }

        // every step of the walk goes through here so a fight on the way can pause it and resume it afterwards
        void MoveTo(uint32 pointId)
        {
            pendingPoint = pointId;
            pendingIdx = curPoint;
            bMoving = true;
            me->SetWalk(true);
            me->SetSpeed(MOVE_WALK, 1.8f, true);
            me->GetMotionMaster()->MovePoint(pointId, illidan2Pos[pendingIdx]);
        }

        bool IsStoryEnemy(Unit* u)
        {
            // the Abyssal, Mannoroth and Varo'then are handled by the script itself
            uint32 e = u->GetEntry();
            return e == NPC_ABYSSAL || e == NPC_MANNOROTH || e == NPC_VAROTHEN;
        }

        // while he walks Illidan attacks every enemy that comes near the party's path
        void EngageNearby()
        {
            if (bFighting || bWalkFight)
                return;

            Unit* enemy = me->SelectNearestTarget(22.0f);
            if (!enemy || enemy->GetTypeId() != TYPEID_UNIT || IsStoryEnemy(enemy))
                return;

            WOE_LOG(me, "WALK FIGHT: attacking %s [%u]", WoeStr(enemy->GetName()), enemy->GetEntry());
            bWalkFight = true;
            me->SetReactState(REACT_AGGRESSIVE);
            AttackStart(enemy);
        }

        void WalkFightTick()
        {
            Unit* victim = me->GetVictim();
            if (victim && victim->isAlive())
                return;

            Unit* enemy = me->SelectNearestTarget(25.0f);
            if (enemy && enemy->GetTypeId() == TYPEID_UNIT && !IsStoryEnemy(enemy))
            {
                AttackStart(enemy);
                return;
            }

            bWalkFight = false;
            me->AttackStop();
            me->SetReactState(REACT_PASSIVE);
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            if (bMoving)
                me->GetMotionMaster()->MovePoint(pendingPoint, illidan2Pos[pendingIdx]); // go on walking
        }

        void StartFight(uint32 entry)
        {
            bWalkFight = false;
            bMoving = false;
            fightEntry = entry;
            bFighting = true;
            me->SetReactState(REACT_AGGRESSIVE);

            if (Creature* pTarget = GetFightTarget())
            {
                // charge into Mannoroth like on retail, then melee him
                if (entry == NPC_MANNOROTH && me->GetDistance(pTarget) > 8.0f && me->GetDistance(pTarget) < 40.0f)
                    WOE_DOCAST(pTarget, SPELL_DEMON_RUSH, true);
                AttackStart(pTarget);
            }

            events.RescheduleEvent(EVENT_ILLIDAN_2_CHECK_TARGET, 2000);
            if (entry == NPC_MANNOROTH)
            {
                events.RescheduleEvent(EVENT_ILLIDAN_2_TAUNT, 3000);
                events.RescheduleEvent(EVENT_ILLIDAN_2_DARKLANCE, 6000);
            }
        }

        void StopFight()
        {
            bFighting = false;
            fightEntry = 0;
            events.CancelEvent(EVENT_ILLIDAN_2_CHECK_TARGET);
            events.CancelEvent(EVENT_ILLIDAN_2_TAUNT);
            events.CancelEvent(EVENT_ILLIDAN_2_DARKLANCE);
            me->AttackStop();
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            me->SetReactState(REACT_PASSIVE);
        }

        void MoveInLineOfSight(Unit* who)
        {
            if (bTalk || !pInstance)
                return;

            if (who->GetTypeId() != TYPEID_PLAYER)
                return;

            if (me->GetDistance(who) > 10.0f)
                return;

            if (pInstance->GetBossState(DATA_MANNOROTH) == DONE)
                return;

            if (pInstance && !bMove)
                TrashEvaded(me);

            bTalk = true;

            WOE_TALK(SAY_ILLIDAN_2_INTRO_1);

            events.ScheduleEvent(EVENT_MALFURION_INTRO_1, 7000);
        }

        void MovementInform(uint32 type, uint32 data)
        {
            if (me->GetEntry() != 54927) // not the 14 marching demons (too chatty)
                WOE_LOG(me, "MOVEINFORM type=%u point=%u", type, data);
            if (type == POINT_MOTION_TYPE)
            {
                // only the arrival at the point he was sent to counts (a second/stale arrival would repeat the step)
                if (data < POINT_ILLIDAN_2_1 || data > POINT_ILLIDAN_2_10)
                    return;
                if (!bMoving || data != pendingPoint)
                    return;
                bMoving = false;
                switch (data)
                {
                case POINT_ILLIDAN_2_1:
                    curPoint = 1;
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_2, 100);
                    break;
                case POINT_ILLIDAN_2_2:
                    curPoint = 2;
                    WOE_TALK(40);
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_3, 100);
                    break;
                case POINT_ILLIDAN_2_3:
                    curPoint = 3;
                    WOE_TALK(41);
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_4, 100);
                    break;
                case POINT_ILLIDAN_2_4:
                    curPoint = 4;
                    WOE_TALK(42);
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_5, 100);
                    break;
                case POINT_ILLIDAN_2_5:
                    curPoint = 5;
                    WOE_TALK(43);
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_6, 100);
                    break;
                case POINT_ILLIDAN_2_6:
                    events.ScheduleEvent(EVENT_ILLIDAN_NEAR_ELEMENTAL_1, 3000);
                    break;
                case POINT_ILLIDAN_2_7:
                    StartFight(NPC_ABYSSAL);
                    break;
                case POINT_ILLIDAN_2_8:
                    curPoint = 8;
                    WOE_TALK(44);
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_9, 100);
                    break;
                case POINT_ILLIDAN_2_9:
                    curPoint = 9;
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_10, 100);
                    break;
                case POINT_ILLIDAN_2_10:
                    // Illidan reached Mannoroth: a short challenge, then he attacks him
                    if (pInstance)
                        if (Creature* pMannoroth = ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_MANNOROTH)))
                            pMannoroth->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                    WOE_TALK(46);
                    events.ScheduleEvent(EVENT_ILLIDAN_ATTACK_MANNOROTH, 2500);
                    break;
                default:
                    break;
                }
            }
        }

        void DoAction(const int32 action)
        {
            WOE_LOG(me, "DOACTION %d", (int)action);
            if (action == ACTION_DOOMGUARD_DIED)
            {
                doomguards++;

                // retail has 15 doomguards; a trimmed DB may have fewer -> also start when none is left alive
                std::list<Creature*> doomList;
                GetCreatureListWithEntryInGrid(doomList, me, NPC_DOOMGUARD, 250.0f);
                bool bAnyAlive = false;
                for (std::list<Creature*>::const_iterator itr = doomList.begin(); itr != doomList.end(); ++itr)
                    if ((*itr)->isAlive())
                    {
                        bAnyAlive = true;
                        break;
                    }

                // the walk is started ONLY by the end of the introduction talk (EVENT_TYRANDE_INTRO_2): never twice
                (void)bAnyAlive;
            } else if (action == ACTION_DOOMBRINGER_DIED)
            {
                StopFight();
                curPoint = 7;
                me->RemoveAura(SPELL_WATERS_OF_ETERNITY);
                events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_8, 5000);
            } else if (action == ACTION_MANNOROTH_AGGRO)
            {
                // Mannoroth is pulled: Illidan "occupies him in melee" so the party can kill Varo'then
                curPoint = 10;
                if (!bFighting || fightEntry != NPC_MANNOROTH)
                {
                    WOE_DOCAST(me, SPELL_AURA_OF_IMMOLATION, true);
                    WOE_DOCAST(me, SPELL_WATERS_OF_ETERNITY, true);
                    StartFight(NPC_MANNOROTH);
                }
                if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                    pTyrande->AI()->DoAction(ACTION_MANNOROTH_AGGRO);
            } else if (action == ACTION_MANNOROTH_RESET)
            {
                // wipe / reset: drop the fight and wait next to Mannoroth again
                StopFight();
                me->RemoveAllAuras();
                me->InterruptNonMeleeSpells(false);
                events.Reset();
                // he stays where he is: no walking back
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (!bTalk && !bMove)
                return;

            events.Update(diff);

            // walking: fight what is near, heal up afterwards
            if (bMove && !bFighting && curPoint < 10)
            {
                if (engageTimer <= diff)
                {
                    engageTimer = 1000;
                    if (bWalkFight)
                        WalkFightTick();
                    else
                    {
                        EngageNearby();
                        if (!bWalkFight && me->GetHealth() < me->GetMaxHealth())
                            me->SetHealth(me->GetMaxHealth());
                    }
                }
                else
                    engageTimer -= diff;
            }

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_MALFURION_INTRO_1:
                    if (Creature* pMalfurion = me->FindNearestCreature(NPC_MALFURION, 100.0f))
                        WOE_TALK_TO(pMalfurion, SAY_MALFURION_INTRO_1);
                    events.ScheduleEvent(EVENT_MALFURION_INTRO_2, 7000);
                    break;
                case EVENT_MALFURION_INTRO_2:
                    if (Creature* pMalfurion = me->FindNearestCreature(NPC_MALFURION, 100.0f))
                        WOE_TALK_TO(pMalfurion, SAY_MALFURION_INTRO_2);
                    events.ScheduleEvent(EVENT_ILLIDAN_INTRO_2_2, 7000);
                    break;
                case EVENT_ILLIDAN_INTRO_2_2:
                    WOE_TALK(SAY_ILLIDAN_2_INTRO_2);
                    events.ScheduleEvent(EVENT_TYRANDE_INTRO_1, 7000);
                    break;
                case EVENT_TYRANDE_INTRO_1:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                        WOE_TALK_TO(pTyrande, SAY_TYRANDE_INTRO_1);
                    events.ScheduleEvent(EVENT_ILLIDAN_INTRO_2_3, 9000);
                    break;
                case EVENT_ILLIDAN_INTRO_2_3:
                    WOE_TALK(SAY_ILLIDAN_2_INTRO_3);
                    events.ScheduleEvent(EVENT_TYRANDE_INTRO_2, 5000);
                    break;
                case EVENT_TYRANDE_INTRO_2:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                    {
                        WOE_TALK_TO(pTyrande, SAY_TYRANDE_INTRO_2);
                        pTyrande->CastSpell(pTyrande, SPELL_BLESSING_OF_ELUNE);
                    }
                    // the talk is over: Illidan walks towards the third boss on his own (killing the doomguards is no longer required)
                    if (!bMove)
                    {
                        bMove = true;
                        curPoint = 0;
                        events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_1, 7000);
                    }
                    break;
                case EVENT_ILLIDAN_ATTACK_MANNOROTH:
                    if (pInstance && pInstance->GetBossState(DATA_MANNOROTH) != DONE)
                        DoAction(ACTION_MANNOROTH_AGGRO);
                    break;
                case EVENT_ILLIDAN_MOVE_2_1:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                        pTyrande->RemoveAura(SPELL_BLESSING_OF_ELUNE);
                    WOE_TALK(SAY_ILLIDAN_2_DEMONS);
                    curPoint = FirstWalkIndex();
                    MoveTo(POINT_ILLIDAN_2_1 + curPoint);
                    break;
                case EVENT_ILLIDAN_MOVE_2_2:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                        pTyrande->AI()->DoAction(ACTION_TYRANDE_MOVE_1);
                    MoveTo(POINT_ILLIDAN_2_2);
                    break;
                case EVENT_ILLIDAN_MOVE_2_3:
                    MoveTo(POINT_ILLIDAN_2_3);
                    break;
                case EVENT_ILLIDAN_MOVE_2_4:
                    MoveTo(POINT_ILLIDAN_2_4);
                    break;
                case EVENT_ILLIDAN_MOVE_2_5:
                    MoveTo(POINT_ILLIDAN_2_5);
                    break;
                case EVENT_ILLIDAN_MOVE_2_6:
                    MoveTo(POINT_ILLIDAN_2_6);
                    break;
                case EVENT_ILLIDAN_NEAR_ELEMENTAL_1:
                    WOE_TALK(SAY_ILLIDAN_2_ELEMENTAL_1);
                    events.ScheduleEvent(EVENT_ILLIDAN_NEAR_ELEMENTAL_2, 5000);
                    break;
                case EVENT_ILLIDAN_NEAR_ELEMENTAL_2:
                    WOE_TALK(SAY_ILLIDAN_2_ELEMENTAL_2);
                    events.ScheduleEvent(EVENT_TYRANDE_NEAR_ELEMENTAL_1, 5000);
                    break;
                case EVENT_TYRANDE_NEAR_ELEMENTAL_1:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                        WOE_TALK_TO(pTyrande, SAY_TYRANDE_ELEMENTAL);
                    events.ScheduleEvent(EVENT_ILLIDAN_NEAR_ELEMENTAL_3, 7000);
                    break;
                case EVENT_ILLIDAN_NEAR_ELEMENTAL_3:
                    WOE_TALK(SAY_ILLIDAN_2_ELEMENTAL_3);
                    events.ScheduleEvent(EVENT_ILLIDAN_NEAR_ELEMENTAL_4, 5000);
                    break;
                case EVENT_ILLIDAN_NEAR_ELEMENTAL_4:
                    WOE_DOCAST(me, SPELL_WATERS_OF_ETERNITY);
                    events.ScheduleEvent(EVENT_ILLIDAN_NEAR_ELEMENTAL_5, 5000);
                    break;
                case EVENT_ILLIDAN_NEAR_ELEMENTAL_5:
                    WOE_TALK(SAY_ILLIDAN_2_ELEMENTAL_4);
                    curPoint = 6;
                    events.ScheduleEvent(EVENT_ILLIDAN_MOVE_2_7, 14000);
                    break;
                case EVENT_ILLIDAN_MOVE_2_7:
                    if (Creature* pAbyssal = me->FindNearestCreature(NPC_ABYSSAL, 100.0f))
                        pAbyssal->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                    MoveTo(POINT_ILLIDAN_2_7);
                    break;
                case EVENT_ILLIDAN_MOVE_2_8:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                        pTyrande->AI()->DoAction(ACTION_TYRANDE_MOVE_2);
                    MoveTo(POINT_ILLIDAN_2_8);
                    break;
                case EVENT_ILLIDAN_MOVE_2_9:
                    MoveTo(POINT_ILLIDAN_2_9);
                    break;
                case EVENT_ILLIDAN_MOVE_2_10:
                    MoveTo(POINT_ILLIDAN_2_10);
                    break;
                case EVENT_ILLIDAN_2_CHECK_TARGET:
                    if (bFighting)
                    {
                        Creature* pTarget = GetFightTarget();
                        // he pushes forward: demons and infernals around him die first, then Mannoroth again
                        Unit* pNear = (fightEntry == NPC_MANNOROTH) ? me->SelectNearestTarget(25.0f) : NULL;
                        if (pNear && pNear->GetTypeId() == TYPEID_UNIT && pNear->GetEntry() != NPC_MANNOROTH && pNear->isAlive())
                        {
                            if (me->GetVictim() != pNear)
                                AttackStart(pNear);
                        }
                        else if (pTarget && pTarget->isAlive() && me->GetVictim() != pTarget)
                            AttackStart(pTarget);
                        events.ScheduleEvent(EVENT_ILLIDAN_2_CHECK_TARGET, 1500);
                    }
                    break;
                case EVENT_ILLIDAN_2_TAUNT:
                    if (bFighting)
                    {
                        if (Creature* pMannoroth = GetFightTarget())
                            WOE_DOCAST(pMannoroth, SPELL_TAUNT, true);
                        events.ScheduleEvent(EVENT_ILLIDAN_2_TAUNT, 12000);
                    }
                    break;
                case EVENT_ILLIDAN_2_DARKLANCE:
                    if (bFighting)
                    {
                        if (Creature* pMannoroth = GetFightTarget())
                            WOE_DOCAST(pMannoroth, SPELL_DARKLANCE);
                        events.ScheduleEvent(EVENT_ILLIDAN_2_DARKLANCE, urand(7000, 10000));
                    }
                    break;
                default:
                    break;
                }
            }

            if ((bFighting || bWalkFight) && !me->HasUnitState(UNIT_STATE_CASTING) && UpdateVictim())
                DoMeleeAttackIfReady();
        }

    private:
        bool bTalk;
        bool bMove;
        bool bFighting;
        bool bWalkFight;
        bool bMoving;
        uint32 pendingPoint;
        uint8 pendingIdx;
        uint32 engageTimer;
        uint32 fightEntry;
        EventMap events;
        InstanceScript* pInstance;
        uint8 curPoint;
        uint8 doomguards;
    };
};

// Mannoroth is gone: the closing conversation (retail order). delay = pause BEFORE the line.
struct TyrandeOutroLine
{
    uint32 delay;
    uint32 npc;
    uint8 group;
};

enum NozdormuEnding
{
    NPC_WOE_NOZDORMU_END    = 9100020,  // cloned from Nozdormu by WoE_all_in_one.sql
    NPC_DRAGON_SOUL         = 55078,
    SPELL_DRAGON_SOUL_AURA  = 102845
};

const Position nozdormuStartPos = {3338.7f, -5699.8f, 40.0f, 3.9f};
const Position dragonSoulPos    = {3338.7f, -5699.8f, 16.0f, 3.9f};

const TyrandeOutroLine tyrandeOutro[] =
{
    {4000, NPC_ILLIDAN_2, 0}, // "The artifact!"
    {3000, 0,             0}, // Nozdormu takes the Dragon Soul and brings it to the party (npc_woe_nozdormu_ending)
    {38000, NPC_TYRANDE,  0}, // "Malfurion..." (after Nozdormu has finished)
    {3500, NPC_MALFURION, 0}, // "Hush, Tyrande. Where is Illidan?"
    {4000, NPC_TYRANDE,   1}, // "By the very edge..."
    {4000, NPC_ILLIDAN_2, 1}, // "Brother. A timely arrival..."
    {3500, NPC_MALFURION, 1}, // "Illidan! The well is out of control!"
    {6000, NPC_ILLIDAN_2, 2}, // "Aye. It's been twisted and turned by too many spells..."
    {5000, NPC_MALFURION, 2}, // "Not if we're caught up in it!..."
    {5000, NPC_ILLIDAN_2, 3}, // "If you've a way out of here, we should probably use it!..."
    {4000, NPC_MALFURION, 3}, // "This way!"
    {4000, NPC_TYRANDE,   2}  // "I do not know who you are, but I thank you..."
};
#define TYRANDE_OUTRO_LINES 12

class npc_well_of_eternity_tyrande : public CreatureScript
{
public:
    npc_well_of_eternity_tyrande() : CreatureScript("npc_well_of_eternity_tyrande") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_tyrandeAI(pCreature);
    }

    struct npc_well_of_eternity_tyrandeAI : public ScriptedAI
    {
        npc_well_of_eternity_tyrandeAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
            curPoint = 0;
            pInstance = me->GetInstanceScript();
            bDebilitating = false;
            uiDebilitatingCount = 0;
            outroStep = 0;
            shotCount = 0;
        }

        void EnterEvadeMode()
        { WOE_LOG(me, "EVADE requested -> ignored, the script keeps the fight"); }

        void SpellHit(Unit* /*who*/, const SpellInfo* spellInfo)
        {
            if (spellInfo->Id == SPELL_DEBILITATING_FLAY)
                if (!bDebilitating)
                {
                    bDebilitating = true;
                    events.CancelEvent(EVENT_TYRANDE_SHOT);
                    me->InterruptNonMeleeSpells(false);
                    WOE_TALK(SAY_TYRANDE_ELUNE);
                    WOE_DOCAST(me, SPELL_BLESSING_OF_ELUNE);
                }
        }

        void DoAction(const int32 action)
        {
            WOE_LOG(me, "DOACTION %d", (int)action);
            switch (action)
            {
            case ACTION_TYRANDE_MOVE_1:
                curPoint = 0;
                events.ScheduleEvent(EVENT_TYRANDE_MOVE_1, 100);
                break;
            case ACTION_TYRANDE_MOVE_2:
                curPoint = 5;
                events.ScheduleEvent(EVENT_TYRANDE_MOVE_2, 100);
                break;
            case ACTION_MANNOROTH_AGGRO:
                me->GetMotionMaster()->MovePoint(POINT_TYRANDE_3, tyrandePos);
                break;
            case ACTION_MANNOROTH_RESET:
                me->RemoveAllAuras();
                me->InterruptNonMeleeSpells(false);
                me->SetStandState(UNIT_STAND_STATE_STAND);
                events.Reset();
                bDebilitating = false;
                uiDebilitatingCount = 0;
                break;
            case ACTION_DEBILITATING_OFF:
                if (bDebilitating)
                {
                    uiDebilitatingCount++;
                    if (uiDebilitatingCount >= 2)
                    {
                        bDebilitating = false;
                        uiDebilitatingCount = 0;
                        me->RemoveAura(SPELL_BLESSING_OF_ELUNE);
                        WOE_TALK(SAY_TYRANDE_CONTINUE);
                        events.ScheduleEvent(EVENT_TYRANDE_SHOT, 1000);
                        if (pInstance)
                            if (Creature* pMannoroth = ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_MANNOROTH)))
                                pMannoroth->AI()->DoAction(2); // ACTION_DEBILITATING_OFF
                    }
                }
                break;
            case ACTION_MANNOROTH_SARGERAS:
                events.CancelEvent(EVENT_TYRANDE_SHOT);
                events.ScheduleEvent(EVENT_HAND_OF_ELUNE, 1000);
                break;
            case ACTION_MANNOROTH_INFERNO:
                events.CancelEvent(EVENT_TYRANDE_SHOT);
                events.CancelEvent(EVENT_HAND_OF_ELUNE);
                me->RemoveAura(SPELL_HAND_OF_ELUNE);
                WOE_DOCASTAOE(SPELL_WRATH_OF_ELUNE_2, true);
                // "Tyrande collapses! The Light of Elune winks out!"
                me->InterruptNonMeleeSpells(false);
                me->SetStandState(UNIT_STAND_STATE_DEAD);
                break;
            case ACTION_MANNOROTH_END:
                me->RemoveAllAuras();
                me->InterruptNonMeleeSpells(false);
                me->SetStandState(UNIT_STAND_STATE_STAND);
                events.Reset();
                bDebilitating = false;
                uiDebilitatingCount = 0;
                WOE_TALK(SAY_TYRANDE_MALFURION); // "Malfurion, he has done it! The portal is collapsing!"
                outroStep = 0;
                events.ScheduleEvent(EVENT_TYRANDE_OUTRO, tyrandeOutro[0].delay);
                break;
            default:
                break;
            }
        }

        void MovementInform(uint32 type, uint32 data)
        {
            if (me->GetEntry() != 54927) // not the 14 marching demons (too chatty)
                WOE_LOG(me, "MOVEINFORM type=%u point=%u", type, data);
            if (type == POINT_MOTION_TYPE)
            {
                if (data == POINT_TYRANDE_1)
                {
                    if (curPoint < 4)
                    {
                        curPoint++;
                        events.ScheduleEvent(EVENT_TYRANDE_MOVE_1, 100);
                    }
                } else if (data == POINT_TYRANDE_2)
                {
                    if (curPoint < 7)
                    {
                        curPoint++;
                        events.ScheduleEvent(EVENT_TYRANDE_MOVE_2, 100);
                    }
                } else if (data == POINT_TYRANDE_3)
                {
                    WOE_TALK(SAY_TYRANDE_DEMONS);
                    events.ScheduleEvent(EVENT_TYRANDE_SHOT, 3000);
                }
            }
        }

        void UpdateAI(const uint32 diff)
        {
            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_TYRANDE_MOVE_1:
                    me->GetMotionMaster()->MovePoint(POINT_TYRANDE_1, illidan2Pos[curPoint]);
                    break;
                case EVENT_TYRANDE_MOVE_2:
                    me->GetMotionMaster()->MovePoint(POINT_TYRANDE_2, illidan2Pos[curPoint]);
                    break;
                case EVENT_TYRANDE_SHOT:
                {
                    // Tyrande shoots the nearest enemy: Mannoroth with the weak shot, the demons from the portal with the strong one
                    Unit* pEnemy = me->SelectNearestTarget(70.0f);
                    if (pEnemy)
                    {
                        ++shotCount;
                        if (pEnemy->GetEntry() == NPC_MANNOROTH)
                            WOE_DOCAST(pEnemy, SPELL_LUNAR_SHOT_1);
                        else if (shotCount % 2 == 0)
                            WOE_DOCAST(pEnemy, SPELL_LUNAR_SHOT_2);
                        else
                            WOE_DOCAST(pEnemy, SPELL_LUNAR_SHOT_1);
                    }
                    events.ScheduleEvent(EVENT_TYRANDE_SHOT, 3000);
                }
                    break;
                case EVENT_TYRANDE_OUTRO:
                    if (outroStep < TYRANDE_OUTRO_LINES)
                    {
                        const TyrandeOutroLine& line = tyrandeOutro[outroStep];
                        if (line.npc == 0)
                        {
                            // Nozdormu flies in, takes the Dragon Soul from the well and brings it to the party (own script)
                            me->SummonCreature(NPC_WOE_NOZDORMU_END, nozdormuStartPos, TEMPSUMMON_TIMED_DESPAWN, 180000);
                        }
                        else
                        {
                            Creature* pSpeaker = (line.npc == NPC_TYRANDE) ? me : me->FindNearestCreature(line.npc, 400.0f, true);
                            if (pSpeaker)
                                WOE_TALK_TO(pSpeaker, line.group);
                        }
                        outroStep++;
                        if (outroStep < TYRANDE_OUTRO_LINES)
                            events.ScheduleEvent(EVENT_TYRANDE_OUTRO, tyrandeOutro[outroStep].delay);
                    }
                    break;
                case EVENT_HAND_OF_ELUNE:
                    if (!me->HasAura(SPELL_DEBILITATING_FLAY))
                        WOE_DOCAST(me, SPELL_HAND_OF_ELUNE);
                    else
                        events.ScheduleEvent(EVENT_HAND_OF_ELUNE, 1000);
                    break;
                default:
                    break;
                }
            }
        }

    private:
        EventMap events;
        uint8 curPoint;
        InstanceScript* pInstance;
        bool bDebilitating;
        uint8 uiDebilitatingCount;
        uint8 outroStep;
        uint32 shotCount;
    };
};

class npc_well_of_eternity_malfurion : public CreatureScript
{
public:
    npc_well_of_eternity_malfurion() : CreatureScript("npc_well_of_eternity_malfurion") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_malfurionAI(pCreature);
    }

    struct npc_well_of_eternity_malfurionAI : public ScriptedAI
    {
        npc_well_of_eternity_malfurionAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
            pInstance = me->GetInstanceScript();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterEvadeMode()
        { WOE_LOG(me, "EVADE requested -> ignored, the script keeps the fight"); }

    private:
        EventMap events;
        InstanceScript* pInstance;
    };
};

class npc_well_of_eternity_abyssal_doombringer : public CreatureScript
{
public:

    npc_well_of_eternity_abyssal_doombringer() : CreatureScript("npc_well_of_eternity_abyssal_doombringer") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_abyssal_doombringerAI(pCreature);
    }

    struct npc_well_of_eternity_abyssal_doombringerAI : public ScriptedAI
    {
        npc_well_of_eternity_abyssal_doombringerAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
            me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void EnterCombat(Unit* /*who*/)
        {
            WOE_LOG(me, "ENTER COMBAT");
            events.ScheduleEvent(EVENT_ABYSSAL_FLAMES, 5000);
        }

        void JustDied(Unit* /*killer*/)
        {
            WOE_LOG(me, "JUST DIED");
            if (InstanceScript* pInstance = me->GetInstanceScript())
                if (Creature* pIllidan = ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_EVENT_ILLIDAN_2)))
                    pIllidan->AI()->DoAction(ACTION_DOOMBRINGER_DIED);

            me->DespawnOrUnsummon(3000);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                if (eventId == EVENT_ABYSSAL_FLAMES)
                {
                    WOE_DOCASTAOE(SPELL_ABYSSAL_FLAMES);
                    events.ScheduleEvent(EVENT_ABYSSAL_FLAMES, 3000);
                }
            }
            DoMeleeAttackIfReady();
        }
    private:
        EventMap events;
    };
};

class npc_well_of_eternity_dragon_soul : public CreatureScript
{
public:
    npc_well_of_eternity_dragon_soul() : CreatureScript("npc_well_of_eternity_dragon_soul") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_dragon_soulAI(pCreature);
    }

    struct npc_well_of_eternity_dragon_soulAI : public ScriptedAI
    {
        npc_well_of_eternity_dragon_soulAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
        }
    };
};

class npc_well_of_eternity_portal_to_twisting_nether : public CreatureScript
{
public:
    npc_well_of_eternity_portal_to_twisting_nether() : CreatureScript("npc_well_of_eternity_portal_to_twisting_nether") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_well_of_eternity_portal_to_twisting_netherAI(pCreature);
    }

    struct npc_well_of_eternity_portal_to_twisting_netherAI : public ScriptedAI
    {
        npc_well_of_eternity_portal_to_twisting_netherAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
        }
    };
};

// ---------------------------------------------------------------------------------------------
//  Dreadlord Defender: guards one portal crystal. Same spells as the old SmartAI (Carrion Swarm,
//  Demonic Warding on Corrupted Arcanists) but it counts its death in the instance, so the crystals do
//  not depend on "is a defender standing near me".
// ---------------------------------------------------------------------------------------------
class npc_woe_dreadlord_defender : public CreatureScript
{
public:
    npc_woe_dreadlord_defender() : CreatureScript("npc_woe_dreadlord_defender") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_woe_dreadlord_defenderAI(pCreature);
    }

    struct npc_woe_dreadlord_defenderAI : public ScriptedAI
    {
        npc_woe_dreadlord_defenderAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            pInstance = me->GetInstanceScript();
        }

        void Reset()
        {
            events.Reset();
        }

        void EnterCombat(Unit* /*who*/)
        {
            events.ScheduleEvent(1, urand(5000, 7500));  // Carrion Swarm
            events.ScheduleEvent(2, 4000);               // Demonic Warding check
        }

        void JustDied(Unit* /*killer*/)
        {
            if (pInstance)
            {
                uint32 dead = pInstance->GetData(DATA_DEFENDERS) + 1;
                pInstance->SetData(DATA_DEFENDERS, dead);
                WOE_LOG(me, "DEFENDER DEAD: %u of 3", dead);
                if (dead >= 3)
                    WoeCourtyardFinished(me);
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                case 1:
                    DoCastVictim(107840);
                    events.ScheduleEvent(1, urand(15000, 22500));
                    break;
                case 2:
                    if (Creature* pArcanist = me->FindNearestCreature(55654, 40.0f, true))
                        if (pArcanist->GetMaxHealth() - pArcanist->GetHealth() >= 4000 && !pArcanist->HasAura(107900))
                            DoCast(pArcanist, 107900);
                    events.ScheduleEvent(2, 4000);
                    break;
                default:
                    break;
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        EventMap events;
        InstanceScript* pInstance;
    };
};

// ---------------------------------------------------------------------------------------------
//  Courtyard of Lights: the guardian demons (red demons)
//  They walk down the stairs, meet in the middle and split into the plus: north / east / south.
//  The lane is given by Illidan's parade controller (SetData DATA_LANE). When Illidan has smoked the
//  south lane in, nobody walks south any more. Players that come close are attacked (the column joins in).
// ---------------------------------------------------------------------------------------------
class npc_woe_marching_demon : public CreatureScript
{
public:
    npc_woe_marching_demon() : CreatureScript("npc_woe_marching_demon") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_woe_marching_demonAI(pCreature);
    }

    // Display only: the demons cannot be targeted, do not attack anybody and nobody attacks them.
    // Route: halfway down -> the middle of the courtyard -> 100 yards straight on / to the right / to the left -> gone.
    // The movement is checked every 400 ms (distance + stuck timer), so a column can never hang in the middle.
    struct npc_woe_marching_demonAI : public ScriptedAI
    {
        enum { LANE_LENGTH_YARDS = 100 };

        npc_woe_marching_demonAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            pInstance = me->GetInstanceScript();
            lane = LANE_EAST;
            wp = 0;
            bLeaving = false;
            bStarted = false;
            checkTimer = 400;
            stuckTimer = 0;
        }

        void SetData(uint32 id, uint32 value)
        {
            if (id == DATA_LANE && value <= LANE_SOUTH)
                lane = value;
            else if (id == DATA_WP && value <= 2)
            {
                wp = value;
                GoToWaypoint();
            }
        }

        void Reset()
        {
            if (bLeaving)
                return;

            if (pInstance && pInstance->GetData(DATA_EVENT_ILLIDAN_1) == DONE)
            {
                me->DespawnOrUnsummon();
                return;
            }

            // red demon look: the model of the (red) Doomguard
            if (CreatureTemplate const* ct = sObjectMgr->GetCreatureTemplate(NPC_DOOMGUARD))
                if (ct->Modelid1)
                {
                    me->SetDisplayId(ct->Modelid1);
                    me->SetNativeDisplayId(ct->Modelid1);
                }

            me->setFaction(35);
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            me->SetWalk(true);
            me->SetSpeed(MOVE_WALK, 1.8f, true);
            GoToWaypoint();
        }

        void MoveInLineOfSight(Unit* /*who*/) { }
        void AttackStart(Unit* /*who*/) { }
        void EnterEvadeMode() { }
        void DamageTaken(Unit* /*who*/, uint32 &damage) { damage = 0; }

        // the three points: 0 = halfway down, 1 = the middle, 2 = 100 yards away in the lane's direction
        Position GetWaypoint(uint32 w)
        {
            if (w == 0)
                return courtDemonMid;
            if (w == 1)
                return courtCenter;

            // heading of the parade (start -> middle); straight on = heading, right = turned clockwise, left = counter clockwise
            float hx = courtCenter.GetPositionX() - courtDemonStart.GetPositionX();
            float hy = courtCenter.GetPositionY() - courtDemonStart.GetPositionY();
            float len = sqrt(hx * hx + hy * hy);
            hx /= len;
            hy /= len;

            float dx = hx, dy = hy;                         // LANE_NORTH = straight on
            if (lane == LANE_EAST)  { dx = hy;  dy = -hx; } // right
            if (lane == LANE_SOUTH) { dx = -hy; dy = hx;  } // left

            float x = courtCenter.GetPositionX() + dx * LANE_LENGTH_YARDS;
            float y = courtCenter.GetPositionY() + dy * LANE_LENGTH_YARDS;
            float z = courtCenter.GetPositionZ();
            me->UpdateGroundPositionZ(x, y, z);

            Position p;
            p.Relocate(x, y, z, 0.0f);
            return p;
        }

        void GoToWaypoint()
        {
            if (bLeaving)
                return;
            destPos = GetWaypoint(wp);
            bStarted = true;
            stuckTimer = 0;
            me->GetMotionMaster()->MovePoint(POINT_MARCH_BASE + wp, destPos);
        }

        void Vanish()
        {
            bLeaving = true;
            me->DespawnOrUnsummon(800);
        }

        void NextWaypoint()
        {
            ++wp;
            if (wp > 2)
            {
                Vanish(); // 100 yards walked: gone
                return;
            }
            GoToWaypoint();
        }

        void UpdateAI(const uint32 diff)
        {
            if (bLeaving || !bStarted)
                return;

            if (checkTimer > diff)
            {
                checkTimer -= diff;
                return;
            }
            checkTimer = 400;
            stuckTimer += 400;

            // arrived (or close enough), or stuck for far too long -> the next point
            if (me->GetDistance2d(destPos.GetPositionX(), destPos.GetPositionY()) <= 2.5f || stuckTimer > 60000)
                NextWaypoint();
        }

        void DoAction(const int32 action)
        {
            if (action == ACTION_MARCHER_LEAVE && !bLeaving)
            {
                bLeaving = true;
                me->DespawnOrUnsummon(300);
            }
        }

    private:
        InstanceScript* pInstance;
        uint32 lane;
        uint32 wp;
        bool bLeaving;
        bool bStarted;
        uint32 checkTimer;
        uint32 stuckTimer;
        Position destPos;
    };
};

// ---------------------------------------------------------------------------------------------
//  Portal Energy Focus (green crystal next to every Dreadlord Defender)
//  The destroyed crystals are counted in the INSTANCE (not in Illidan), so the event also ends
//  when Illidan is gone, far away or was never started with the gossip.
// ---------------------------------------------------------------------------------------------
class go_woe_portal_energy_focus : public GameObjectScript
{
public:
    go_woe_portal_energy_focus() : GameObjectScript("go_woe_portal_energy_focus") { }

    bool OnGossipHello(Player* player, GameObject* go)
    {
        return WoeUseCrystal(go, player);
    }
};

// ---------------------------------------------------------------------------------------------
//  The end of the dungeon: Nozdormu flies to the Well of Eternity, takes the Dragon Soul and brings
//  it to the party. Summoned by Tyrande's closing conversation (entry cloned by WoE_all_in_one.sql).
// ---------------------------------------------------------------------------------------------
class npc_woe_nozdormu_ending : public CreatureScript
{
public:
    npc_woe_nozdormu_ending() : CreatureScript("npc_woe_nozdormu_ending") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_woe_nozdormu_endingAI(pCreature);
    }

    struct npc_woe_nozdormu_endingAI : public ScriptedAI
    {
        npc_woe_nozdormu_endingAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->setActive(true);
            me->SetReactState(REACT_PASSIVE);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            pInstance = me->GetInstanceScript();
            step = 0;
            soulGUID = 0;
        }

        void Reset()
        {
            events.Reset();
            events.ScheduleEvent(EVENT_NOZDORMU_END, 1500);
        }

        void Next(uint8 newStep, uint32 delay)
        {
            step = newStep;
            events.CancelEvent(EVENT_NOZDORMU_END);
            events.ScheduleEvent(EVENT_NOZDORMU_END, delay);
        }

        void MovementInform(uint32 type, uint32 data)
        {
            if (type != POINT_MOTION_TYPE)
                return;
            if (data == 1 && step == 1)
                Next(2, 200);   // he reached the Dragon Soul
            else if (data == 2 && step == 3)
                Next(4, 500);   // he reached the party
        }

        void UpdateAI(const uint32 diff)
        {
            events.Update(diff);

            if (events.ExecuteEvent() != EVENT_NOZDORMU_END)
                return;

            switch (step)
            {
                case 0: // flies to the Dragon Soul at the edge of the Well
                {
                    me->SetSpeed(MOVE_FLIGHT, 1.8f, true);
                    if (Creature* pSoul = me->SummonCreature(NPC_DRAGON_SOUL, dragonSoulPos, TEMPSUMMON_TIMED_DESPAWN, 120000))
                        soulGUID = pSoul->GetGUID();
                    WOE_TALK(0);
                    me->GetMotionMaster()->MovePoint(1, dragonSoulPos.GetPositionX(), dragonSoulPos.GetPositionY(), dragonSoulPos.GetPositionZ() + 3.0f);
                    Next(1, 10000); // failsafe if the flight is interrupted
                    break;
                }
                case 1: // failsafe: not arrived in time
                    Next(2, 100);
                    break;
                case 2: // takes the Dragon Soul
                {
                    if (Creature* pSoul = ObjectAccessor::GetCreature(*me, soulGUID))
                        pSoul->DespawnOrUnsummon(300);
                    me->CastSpell(me, SPELL_DRAGON_SOUL_AURA, true);
                    WOE_TALK(1);
                    // the party: next to Tyrande / Illidan
                    float x = tyrandePos.GetPositionX() + 3.0f, y = tyrandePos.GetPositionY(), z = tyrandePos.GetPositionZ() + 2.0f;
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 400.0f, true))
                    {
                        x = pTyrande->GetPositionX() + 3.0f;
                        y = pTyrande->GetPositionY();
                        z = pTyrande->GetPositionZ() + 2.0f;
                    }
                    me->GetMotionMaster()->MovePoint(2, x, y, z);
                    step = 3;
                    events.ScheduleEvent(EVENT_NOZDORMU_END, 14000); // failsafe for the flight to the party
                    break;
                }
                case 3: // failsafe: not arrived in time
                    Next(4, 100);
                    break;
                case 4: // he stands before the party and speaks
                    WOE_TALK(2);
                    Next(5, 8000);
                    break;
                case 5:
                    WOE_TALK(3);
                    Next(6, 9000);
                    break;
                case 6: // the dungeon is complete
                    if (pInstance)
                        pInstance->SetData(DATA_DUNGEON_END, DONE);
                    me->RemoveAurasDueToSpell(SPELL_DRAGON_SOUL_AURA);
                    me->DespawnOrUnsummon(2500);
                    step = 7;
                    break;
                default:
                    break;
            }
        }

    private:
        EventMap events;
        InstanceScript* pInstance;
        uint8 step;
        uint64 soulGUID;
    };
};

void AddSC_well_of_eternity()
{
    new npc_well_of_eternity_nozdormu();
    new npc_well_of_eternity_legion_demon();
    new npc_well_of_eternity_illidan_1();
    new npc_woe_marching_demon();
    new npc_woe_dreadlord_defender();
    new go_woe_portal_energy_focus();
    new npc_well_of_eternity_eternal_champion();
    new npc_well_of_eternity_eye_of_legion();
    new npc_well_of_eternity_enchanted_highmistress();
    new npc_well_of_eternity_royal_handmaiden();
    new npc_well_of_eternity_doomguard_annihilator();
    new npc_well_of_eternity_illidan_2();
    new npc_well_of_eternity_tyrande();
    new npc_well_of_eternity_malfurion();
    new npc_well_of_eternity_abyssal_doombringer();
    new npc_well_of_eternity_dragon_soul();
    new npc_well_of_eternity_portal_to_twisting_nether();
    new npc_woe_nozdormu_ending();
}