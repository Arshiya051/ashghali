/*
 * Captain Skarloc (17862)
 *
 * Summoned by Thrall's escort at waypoint 29. He rides in on his mount, dismounts next to Thrall,
 * trades taunts with him and then fights. Killing him completes part 1 of the escort.
 *
 * Abilities: Holy Light (self), Cleanse (self), Hammer of Justice, Holy Shield, Devotion Aura
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "InstanceScript.h"
#include "old_hillsbrad.h"

enum CaptainSkarloc
{
    SAY_ENTER                   = 0,    // "Thrall! You didn't really think you would escape did you? ..."
    SAY_TAUNT1                  = 1,    // "You're a slave. That's all you'll ever be."
    SAY_TAUNT2                  = 2,    // "I don't know what Blackmoore sees in you. ..."
    SAY_SLAY                    = 3,    // 2 random lines
    SAY_DEATH                   = 4,    // "Guards... Guards!"

    SAY_THRALL_TAUNT            = 3,        // Thrall creature_text group "I'll never be chained again!"

    SPELL_HOLY_LIGHT            = 29427,
    SPELL_CLEANSE               = 29380,
    SPELL_HAMMER_OF_JUSTICE     = 13005,
    SPELL_HOLY_SHIELD           = 31904,
    SPELL_DEVOTION_AURA         = 8258,
    SPELL_CONSECRATION          = 38385,

    NPC_WARDEN                  = 17833,
    NPC_VETERAN                 = 17860,

    SKARLOC_MOUNT_MODEL         = 18223,

    EVENT_HOLY_LIGHT            = 1,
    EVENT_CLEANSE               = 2,
    EVENT_HAMMER                = 3,
    EVENT_HOLY_SHIELD           = 4,
    EVENT_DEVOTION              = 5,
    EVENT_CONSECRATION          = 6,

    INTRO_NONE                  = 0,
    INTRO_APPROACH              = 1,
    INTRO_TAUNT1                = 2,
    INTRO_TAUNT2                = 3,
    INTRO_DONE                  = 4
};

class boss_captain_skarloc : public CreatureScript
{
public:
    boss_captain_skarloc() : CreatureScript("boss_captain_skarloc") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_captain_skarlocAI(creature);
    }

    struct boss_captain_skarlocAI : public ScriptedAI
    {
        boss_captain_skarlocAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
            intro = INTRO_NONE;
            inCombat = false;
            introTimer = 1000;
            guardGuids[0] = guardGuids[1] = 0;
        }

        InstanceScript* instance;
        EventMap events;
        uint32 intro;
        uint32 introTimer;
        bool inCombat;

        uint64 guardGuids[2];

        void SummonGuards()
        {
            float x, y, z;
            me->GetPosition(x, y, z);
            if (Creature* warden = me->SummonCreature(NPC_WARDEN, x + 2.0f, y + 2.0f, z, me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 20000))
            {
                guardGuids[0] = warden->GetGUID();
                warden->GetMotionMaster()->MoveFollow(me, 2.0f, M_PI / 2);
            }
            if (Creature* veteran = me->SummonCreature(NPC_VETERAN, x - 2.0f, y + 2.0f, z, me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, 20000))
            {
                guardGuids[1] = veteran->GetGUID();
                veteran->GetMotionMaster()->MoveFollow(me, 2.0f, M_PI);
            }
        }

        void SendGuards(Unit* target)
        {
            if (!instance || !target)
                return;
            for (int i = 0; i < 2; ++i)
                if (guardGuids[i])
                    if (Creature* guard = instance->instance->GetCreature(guardGuids[i]))
                        if (OH_IsAlive(guard))
                            guard->AI()->AttackStart(target);
        }

        Creature* GetThrall()
        {
            if (!instance)
                return NULL;
            if (uint64 guid = instance->GetData64(DATA_THRALL))
                return instance->instance->GetCreature(guid);
            return NULL;
        }

        void Reset()
        {
            events.Reset();
            inCombat = false;
        }

        void EnterCombat(Unit* who)
        {
            inCombat = true;
            // fought without the intro (pulled by players): make sure the mount is gone
            if (intro != INTRO_DONE)
            {
                intro = INTRO_DONE;
                me->Dismount();
            }

            events.ScheduleEvent(EVENT_DEVOTION, 1000);
            events.ScheduleEvent(EVENT_HOLY_SHIELD, 6000);
            events.ScheduleEvent(EVENT_HAMMER, urand(12000, 20000));
            events.ScheduleEvent(EVENT_CLEANSE, 10000);
            events.ScheduleEvent(EVENT_HOLY_LIGHT, urand(15000, 25000));
            events.ScheduleEvent(EVENT_CONSECRATION, urand(8000, 14000));
            SendGuards(who);
        }

        void KilledUnit(Unit* victim)
        {
            if (victim->GetTypeId() == TYPEID_PLAYER)
                Talk(SAY_SLAY);
        }

        void JustDied(Unit* /*killer*/)
        {
            Talk(SAY_DEATH);

            if (instance && instance->GetData(TYPE_THRALL_EVENT) == IN_PROGRESS)
                instance->SetData(TYPE_THRALL_PART1, DONE);
        }

        void UpdateIntro(const uint32 diff)
        {
            if (introTimer > diff)
            {
                introTimer -= diff;
                return;
            }

            Creature* thrall = GetThrall();
            if (!OH_IsAlive(thrall))
            {
                // nobody to talk to: just fight
                intro = INTRO_DONE;
                me->Dismount();
                return;
            }

            switch (intro)
            {
                case INTRO_NONE:
                    me->Mount(SKARLOC_MOUNT_MODEL);
                    me->SetSpeed(MOVE_RUN, 1.6f);
                    Talk(SAY_ENTER);
                    SummonGuards();
                    intro = INTRO_APPROACH;
                    introTimer = 500;
                    break;
                case INTRO_APPROACH:
                    if (me->GetDistance(thrall) > 14.0f)
                    {
                        me->GetMotionMaster()->MovePoint(1, thrall->GetPositionX(), thrall->GetPositionY(), thrall->GetPositionZ());
                        introTimer = 1000;
                    }
                    else
                    {
                        me->GetMotionMaster()->Clear();
                        me->StopMoving();
                        me->Dismount();
                        me->SetSpeed(MOVE_RUN, 1.14286f);
                        me->SetFacingToObject(thrall);
                        Talk(SAY_TAUNT1);
                        intro = INTRO_TAUNT1;
                        introTimer = 4000;
                    }
                    break;
                case INTRO_TAUNT1:
                    thrall->AI()->Talk(SAY_THRALL_TAUNT);
                    intro = INTRO_TAUNT2;
                    introTimer = 3000;
                    break;
                case INTRO_TAUNT2:
                    Talk(SAY_TAUNT2);
                    intro = INTRO_DONE;
                    introTimer = 1500;
                    break;
            }

            if (intro == INTRO_DONE)
            {
                AttackStart(thrall);
                SendGuards(thrall);
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (intro != INTRO_DONE && !inCombat)
            {
                UpdateIntro(diff);
                return;
            }

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_DEVOTION:
                        DoCast(me, SPELL_DEVOTION_AURA);
                        events.ScheduleEvent(EVENT_DEVOTION, urand(45000, 55000));
                        break;
                    case EVENT_HOLY_SHIELD:
                        DoCast(me, SPELL_HOLY_SHIELD);
                        events.ScheduleEvent(EVENT_HOLY_SHIELD, 40000);
                        break;
                    case EVENT_HAMMER:
                        DoCastVictim(SPELL_HAMMER_OF_JUSTICE);
                        events.ScheduleEvent(EVENT_HAMMER, urand(25000, 35000));
                        break;
                    case EVENT_CONSECRATION:
                        DoCast(me, SPELL_CONSECRATION);
                        events.ScheduleEvent(EVENT_CONSECRATION, urand(20000, 30000));
                        break;
                    case EVENT_CLEANSE:
                        DoCast(me, SPELL_CLEANSE);
                        events.ScheduleEvent(EVENT_CLEANSE, 10000);
                        break;
                    case EVENT_HOLY_LIGHT:
                        if (HealthBelowPct(60))
                        {
                            DoCast(me, SPELL_HOLY_LIGHT);
                            events.ScheduleEvent(EVENT_HOLY_LIGHT, urand(20000, 30000));
                        }
                        else
                            events.ScheduleEvent(EVENT_HOLY_LIGHT, 3000);
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };
};

void AddSC_boss_captain_skarloc()
{
    new boss_captain_skarloc();
}
