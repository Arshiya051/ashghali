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

#include "baradin_hold.h"
#include "InstanceScript.h"
#include "ScriptMgr.h"
#include "Player.h"
#include "ObjectAccessor.h"
#include "ScriptedCreature.h"

enum Texts
{
    SAY_INTRO           = 1,
    SAY_AGGRO           = 2,
    SAY_HATE            = 3,
    SAY_SKEWER          = 4,
    SAY_SKEWER_ANNOUNCE = 5,
    SAY_BLADE_STORM     = 6,
    SAY_SLAY            = 10,
    SAY_DEATH           = 12,
};

enum Spells
{
    SPELL_BLADE_DANCE       = 105784,
    SPELL_BLADE_DANCE_DUMMY = 105828,
    SPELL_SEETHING_HATE     = 105067,
    SPELL_SKEWER            = 104936,
    SPELL_BERSERK           = 47008,
};

enum Actions
{
    ACTION_INTRO    = 1,
};

enum Points
{
    POINT_STORM     = 1,
};

enum Events
{
    EVENT_SKEWER        = 1,
    EVENT_SEETHING_HATE = 2,
    EVENT_BLADE_DANCE   = 3,
    EVENT_MOVE_STORM    = 4,
    EVENT_CAST_STORM    = 5,
    EVENT_STOP_STORM    = 6,
};

// Timeline (ms) of one 60 sec cycle, counted from the pull or from the end of the previous Blade Dance.
// Source: wowhead / icy-veins -> Skewer has an 8 sec CD, Seething Hate roughly every 20 sec and exactly
// twice between two Blade Dances, Blade Dance every 60 sec and lasts 15 sec.
enum Timers
{
    TIMER_SKEWER_1          = 8000,
    TIMER_SEETHING_HATE_1   = 14000,
    TIMER_SKEWER_2          = 28000,
    TIMER_SEETHING_HATE_2   = 34000,     // 20 sec after the first one, debuff (9 sec) expires at 43 sec
    TIMER_BLADE_DANCE       = 45000,     // 15 sec dance -> next cycle starts at 60 sec
    TIMER_BLADE_DANCE_LEN   = 15000,
    TIMER_BLADE_DANCE_MOVE  = 4050,
};

class at_alizabal_intro : public AreaTriggerScript
{
    public:
        at_alizabal_intro() : AreaTriggerScript("at_alizabal_intro") { }

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/)
        {
            if (InstanceScript* instance = player->GetInstanceScript())
                if (Creature* alizabal = ObjectAccessor::GetCreature(*player, instance->GetData64(DATA_ALIZABAL)))
                    alizabal->AI()->DoAction(ACTION_INTRO);
            return true;
        }
};

class boss_alizabal : public CreatureScript
{
    public:
        boss_alizabal() : CreatureScript("boss_alizabal") { }

        struct boss_alizabalAI : public BossAI
        {
            boss_alizabalAI(Creature* creature) : BossAI(creature, DATA_ALIZABAL)
            {
                Intro = false;
                Dancing = false;
            }

            bool Intro;
            bool Dancing;

            void ScheduleCycle()
            {
                events.ScheduleEvent(EVENT_SKEWER,        TIMER_SKEWER_1);
                events.ScheduleEvent(EVENT_SEETHING_HATE, TIMER_SEETHING_HATE_1);
                events.ScheduleEvent(EVENT_SKEWER,        TIMER_SKEWER_2);
                events.ScheduleEvent(EVENT_SEETHING_HATE, TIMER_SEETHING_HATE_2);
                events.ScheduleEvent(EVENT_BLADE_DANCE,   TIMER_BLADE_DANCE);
            }

            void ResetStorm()
            {
                Dancing = false;
                me->RemoveAura(SPELL_BLADE_DANCE);
                me->RemoveAura(SPELL_BLADE_DANCE_DUMMY);
                me->SetSpeed(MOVE_WALK, 1.0f);
                me->SetSpeed(MOVE_RUN, 1.14f);
            }

            void Reset()
            {
                _Reset();       // clears the EventMap, so nothing may be scheduled here (EnterCombat does it)
                ResetStorm();
                me->SetFullHealth();
                instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
                instance->HandleGameObject(instance->GetData64(GO_ALIZABAL_DOOR), true);
            }

            void EnterCombat(Unit* /*who*/)
            {
                _EnterCombat();
                Talk(SAY_AGGRO);
                instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
                instance->HandleGameObject(instance->GetData64(GO_ALIZABAL_DOOR), false);
                ScheduleCycle();
            }

            void JustDied(Unit* /*killer*/)
            {
                _JustDied();
                Talk(SAY_DEATH);
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                instance->HandleGameObject(instance->GetData64(GO_ALIZABAL_DOOR), true);
            }

            void KilledUnit(Unit* who)
            {
                if (who->GetTypeId() == TYPEID_PLAYER)
                    Talk(SAY_SLAY);
            }

            void EnterEvadeMode()
            {
                events.Reset();
                ResetStorm();
                instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
                me->GetMotionMaster()->MoveTargetedHome();
                //_DespawnAtEvade();
                _Reset();
                _EnterEvadeMode();
            }

            void DoAction(int32 const action)
            {
                switch (action)
                {
                    case ACTION_INTRO:
                        if (!Intro)
                        {
                            Talk(SAY_INTRO);
                            Intro = true;
                        }
                        break;
                }
            }

            void MovementInform(uint32 /*type*/, uint32 pointId)
            {
                switch (pointId)
                {
                    case POINT_STORM:
                        if (Dancing)
                            events.ScheduleEvent(EVENT_CAST_STORM, 1);
                        break;
                }
            }

            void UpdateAI(uint32 const diff)
            {
                if (!UpdateVictim())
                    return;

                events.Update(diff);

                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_SKEWER:
                            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO, 0))
                            {
                                DoCast(target, SPELL_SKEWER, true);
                                Talk(SAY_SKEWER);
                                Talk(SAY_SKEWER_ANNOUNCE, target->GetGUID());
                            }
                            break;
                        case EVENT_SEETHING_HATE:
                        {
                            Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, NonTankTargetSelector(me));
                            if (!target)
                                target = SelectTarget(SELECT_TARGET_TOPAGGRO, 0);   // tank only (testing / 1 player)
                            if (target)
                            {
                                DoCast(target, SPELL_SEETHING_HATE, true);
                                Talk(SAY_HATE);
                            }
                            break;
                        }
                        case EVENT_BLADE_DANCE:
                            Dancing = true;
                            Talk(SAY_BLADE_STORM);
                            DoCastAOE(SPELL_BLADE_DANCE_DUMMY);
                            DoCastAOE(SPELL_BLADE_DANCE);
                            events.ScheduleEvent(EVENT_MOVE_STORM, TIMER_BLADE_DANCE_MOVE);
                            events.ScheduleEvent(EVENT_STOP_STORM, TIMER_BLADE_DANCE_LEN);
                            break;
                        case EVENT_MOVE_STORM:
                            if (!Dancing)
                                break;
                            me->SetSpeed(MOVE_RUN, 4.0f);
                            me->SetSpeed(MOVE_WALK, 4.0f);
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, NonTankTargetSelector(me)))
                                me->GetMotionMaster()->MovePoint(POINT_STORM, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
                            events.ScheduleEvent(EVENT_MOVE_STORM, TIMER_BLADE_DANCE_MOVE);
                            break;
                        case EVENT_CAST_STORM:
                            if (Dancing)
                                DoCastAOE(SPELL_BLADE_DANCE);
                            break;
                        case EVENT_STOP_STORM:
                            events.CancelEvent(EVENT_MOVE_STORM);   // previously this loop was never stopped -> boss kept running forever
                            events.CancelEvent(EVENT_CAST_STORM);
                            ResetStorm();
                            if (me->GetVictim())
                                me->GetMotionMaster()->MoveChase(me->GetVictim());
                            ScheduleCycle();                         // next 60 sec cycle starts when the dance ends
                            break;
                    }
                }

                DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_alizabalAI(creature);
        }
};

void AddSC_boss_alizabal()
{
    new boss_alizabal();
    new at_alizabal_intro();
}
