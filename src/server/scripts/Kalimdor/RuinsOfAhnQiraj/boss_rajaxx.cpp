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

#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Player.h"
#include "ruins_of_ahnqiraj.h"

enum Yells
{
    // The time of our retribution is at hand! Let darkness reign in the hearts of our enemies! Sound: 8645 Emote: 35
    SAY_ANDOROV_INTRO         = 0,   // Before for the first wave
    SAY_ANDOROV_ATTACK        = 1,   // Beginning the event

    SAY_WAVE3                 = 0,
    SAY_WAVE4                 = 1,
    SAY_WAVE5                 = 2,
    SAY_WAVE6                 = 3,
    SAY_WAVE7                 = 4,
    SAY_INTRO                 = 5,
    SAY_UNK1                  = 6,
    SAY_UNK2                  = 7,
    SAY_UNK3                  = 8,
    SAY_DEATH                 = 9,
    SAY_CHANGEAGGRO           = 10,
    SAY_KILLS_ANDOROV         = 11,
    SAY_COMPLETE_QUEST        = 12    // Yell when realm complete quest 8743 for world event
    // Warriors, Captains, continue the fight! Sound: 8640
};

enum Spells
{
    SPELL_DISARM            = 6713,
    SPELL_FRENZY            = 8269,
    SPELL_THUNDERCRASH      = 25599
};

enum Events
{
    EVENT_DISARM            = 1,
    EVENT_THUNDERCRASH      = 2,
    EVENT_SUMMON            = 3
};

enum Actions
{
    ACTION_RAJAXX_START       = 1,
    ACTION_RAJAXX_EVENT_FAIL  = 2
};

enum RajaxxArmy
{
    SPELL_AURA_OF_COMMAND   = 25516,
    NPC_GENERAL_ANDOROV     = 15471,
    NPC_COLONEL_ZERRAN      = 15385,
    NPC_MAJOR_PAKKON        = 15388,
    NPC_MAJOR_YEGGETH       = 15386,
    NPC_CAPTAIN_XURREM      = 15390,
    NPC_CAPTAIN_DRENN       = 15389,
    NPC_CAPTAIN_TUUBID      = 15392,
    NPC_CAPTAIN_QEEZ        = 15391,
    NPC_QIRAJI_WARRIOR      = 15387,
    NPC_SWARMGUARD_NEEDLER  = 15344
};

struct RajaxxWaveData
{
    uint32 Captain;
    uint8 Needlers;
    uint8 Warriors;
};

static RajaxxWaveData const RajaxxWaves[7] =
{
    { NPC_CAPTAIN_QEEZ,   3, 3 },
    { NPC_CAPTAIN_TUUBID, 3, 3 },
    { NPC_CAPTAIN_DRENN,  5, 1 },
    { NPC_CAPTAIN_XURREM, 3, 3 },
    { NPC_MAJOR_YEGGETH,  4, 2 },
    { NPC_MAJOR_PAKKON,   2, 4 },
    { NPC_COLONEL_ZERRAN, 3, 3 }
};

class boss_rajaxx : public CreatureScript
{
    public:
        boss_rajaxx() : CreatureScript("boss_rajaxx") { }

        struct boss_rajaxxAI : public BossAI
        {
            boss_rajaxxAI(Creature* creature) : BossAI(creature, DATA_RAJAXX)
            {
            }

            void Reset()
            {
                bool encounterDone = instance && instance->GetBossState(DATA_RAJAXX) == DONE;
                if (!encounterDone)
                    _Reset();

                enraged = false;

                if (!encounterDone)
                {
                    me->SetReactState(REACT_PASSIVE);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                }
                else
                    me->DespawnOrUnsummon();

                events.ScheduleEvent(EVENT_DISARM, 10000);
                events.ScheduleEvent(EVENT_THUNDERCRASH, 12000);
                events.ScheduleEvent(EVENT_SUMMON, 20000);
            }

            void DoAction(int32 const action)
            {
                if (action != ACTION_RAJAXX_START || !instance || instance->GetBossState(DATA_RAJAXX) == DONE)
                    return;

                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                me->SetReactState(REACT_AGGRESSIVE);
                Talk(SAY_INTRO);
                DoZoneInCombat(me, 300.0f);
            }

            void JustDied(Unit* /*killer*/)
            {
                //SAY_DEATH
                _JustDied();
            }

            void JustReachedHome()
            {
                _JustReachedHome();
                if (instance)
                    instance->SetBossState(DATA_RAJAXX, FAIL);

                if (Creature* andorov = me->FindNearestCreature(NPC_GENERAL_ANDOROV, 500.0f, true))
                    andorov->AI()->DoAction(ACTION_RAJAXX_EVENT_FAIL);
            }

            void EnterCombat(Unit* /*victim*/)
            {
                _EnterCombat();
            }

            void DamageTaken(Unit* /*attacker*/, uint32& /*damage*/)
            {
                if (!enraged && HealthBelowPct(30))
                {
                    DoCast(me, SPELL_FRENZY);
                    enraged = true;
                }
            }

            void UpdateAI(const uint32 diff)
            {
                if (!UpdateVictim())
                    return;

                events.Update(diff);

                if (me->HasUnitState(UNIT_STATE_CASTING))
                    return;

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_DISARM:
                            DoCastVictim(SPELL_DISARM);
                            events.ScheduleEvent(EVENT_DISARM, 22000);
                            break;
                        case EVENT_THUNDERCRASH:
                            DoCast(me, SPELL_THUNDERCRASH);
                            events.ScheduleEvent(EVENT_THUNDERCRASH, 21000);
                            break;
                        case EVENT_SUMMON:
                            if (me->GetDistance(me->GetVictim()) > 60.0f && me->GetDistance(me->GetVictim()) < 120.0f)
                                DoCastVictim(20477);
                            events.ScheduleEvent(EVENT_SUMMON, 20000);
                            break;
                        default:
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }
            private:
                bool enraged;
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_rajaxxAI (creature);
        }
};

class npc_general_andorov : public CreatureScript
{
    public:
        npc_general_andorov() : CreatureScript("npc_general_andorov") { }

        struct npc_general_andorovAI : public ScriptedAI
        {
            npc_general_andorovAI(Creature* creature) : ScriptedAI(creature), summons(creature)
            {
                instance = me->GetInstanceScript();
                _started = false;
                _cleaning = false;
                _wave = 0;
                _waveRemaining = 0;
                _strikeTimer = 6000;
                _bashTimer = 12000;
            }

            void Reset()
            {
                _strikeTimer = 6000;
                _bashTimer = 12000;
                DoCast(me, SPELL_AURA_OF_COMMAND, true);
                if (!_started)
                    _waveRemaining = 0;
            }

            void DoAction(int32 const action)
            {
                if (action == ACTION_RAJAXX_EVENT_FAIL)
                    FailEvent();
            }

            void StartEvent()
            {
                if (!instance || _started || instance->GetBossState(DATA_RAJAXX) == DONE)
                    return;

                if (instance->GetBossState(DATA_RAJAXX) == IN_PROGRESS)
                    return;

                instance->SetBossState(DATA_RAJAXX, IN_PROGRESS);
                _started = true;
                _wave = 0;
                Talk(0);
                DoZoneInCombat();
                StartWave();
            }

            void StartWave()
            {
                if (!instance || !_started || _wave >= 7)
                    return;

                RajaxxWaveData const& wave = RajaxxWaves[_wave];
                _waveRemaining = 0;

                if (!me->GetMap()->GetCreature(instance->GetData64(DATA_RAJAXX)))
                {
                    FailEvent();
                    return;
                }

                Position center;
                me->GetPosition(&center);

                // Use the existing Andorov summon position from boss_kurinnaxx.cpp as the anchor.
                // Random points are resolved by the map terrain/navmesh.
                for (uint8 i = 0; i < wave.Needlers; ++i)
                    SummonWaveCreature(NPC_SWARMGUARD_NEEDLER, center);

                for (uint8 i = 0; i < wave.Warriors; ++i)
                    SummonWaveCreature(NPC_QIRAJI_WARRIOR, center);

                SummonWaveCreature(wave.Captain, center);

                if (!_waveRemaining)
                    FailEvent();
            }

            void SummonWaveCreature(uint32 entry, Position const& center)
            {
                Position spawnPos;
                me->GetRandomPoint(center, 12.0f, spawnPos);

                if (Creature* summon = me->SummonCreature(entry, spawnPos, TEMPSUMMON_DEAD_DESPAWN, 0))
                {
                    ++_waveRemaining;
                    summons.Summon(summon);
                    summon->AI()->DoZoneInCombat();
                }
            }

            void SummonedCreatureDies(Creature* summon, Unit* /*killer*/)
            {
                summons.Despawn(summon);
                if (!_started || _cleaning || !_waveRemaining)
                    return;

                --_waveRemaining;
                if (_waveRemaining)
                    return;

                ++_wave;
                if (_wave < 7)
                {
                    if (_wave >= 2)
                        if (Creature* rajaxx = me->GetMap()->GetCreature(instance->GetData64(DATA_RAJAXX)))
                            rajaxx->AI()->Talk(_wave - 2);

                    StartWave();
                    return;
                }

                if (Creature* rajaxx = me->GetMap()->GetCreature(instance->GetData64(DATA_RAJAXX)))
                {
                    Talk(1);
                    rajaxx->AI()->DoAction(ACTION_RAJAXX_START);
                }
                else
                    FailEvent();
            }

            void SummonedCreatureDespawn(Creature* summon)
            {
                summons.Despawn(summon);
                if (_started && !_cleaning && summon->isAlive())
                    FailEvent();
            }

            void JustReachedHome()
            {
                if (_started && instance && instance->GetBossState(DATA_RAJAXX) == IN_PROGRESS)
                    FailEvent();
            }

            void JustDied(Unit* /*killer*/)
            {
                if (_started)
                    FailEvent();
            }

            void FailEvent()
            {
                if (!_started || _cleaning)
                    return;

                _cleaning = true;
                summons.DespawnAll();
                _waveRemaining = 0;
                _started = false;
                if (instance)
                    instance->SetBossState(DATA_RAJAXX, FAIL);
                _cleaning = false;
            }

            void UpdateAI(uint32 const diff)
            {
                if (!UpdateVictim())
                    return;

                if (_strikeTimer <= diff)
                {
                    DoCastVictim(22591);
                    _strikeTimer = 6000;
                }
                else
                    _strikeTimer -= diff;

                if (_bashTimer <= diff)
                {
                    DoCastVictim(25515);
                    _bashTimer = 12000;
                }
                else
                    _bashTimer -= diff;

                DoMeleeAttackIfReady();
            }

            InstanceScript* instance;
            SummonList summons;
            bool _started;
            bool _cleaning;
            uint8 _wave;
            uint8 _waveRemaining;
            uint32 _strikeTimer;
            uint32 _bashTimer;
        };

        bool OnGossipHello(Player* player, Creature* creature)
        {
            InstanceScript* instance = creature->GetInstanceScript();
            if (!instance || instance->GetBossState(DATA_RAJAXX) == DONE)
                return false;

            if (instance->GetBossState(DATA_RAJAXX) == IN_PROGRESS)
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "The assault is already underway.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
            else
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "We are ready. Begin the assault!", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);

            player->SEND_GOSSIP_MENU(1, creature->GetGUID());
            return true;
        }

        bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
        {
            player->CLOSE_GOSSIP_MENU();
            if (action == GOSSIP_ACTION_INFO_DEF + 1)
                if (npc_general_andorovAI* ai = CAST_AI(npc_general_andorovAI, creature->AI()))
                    ai->StartEvent();

            return true;
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_general_andorovAI(creature);
        }
};

void AddSC_boss_rajaxx()
{
    new boss_rajaxx();
    new npc_general_andorov();
}
