/*
 * Epoch Hunter (18096)
 *
 * Summoned by Taretha (gossip) in front of the inn. He announces himself, waits for Thrall to come
 * outside and then engages him. Killing him completes part 4 of the escort.
 *
 * Abilities: Sand Breath, Impending Death, Wing Buffet, Magic Disruption Aura
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "InstanceScript.h"
#include "old_hillsbrad.h"

enum EpochHunter
{
    SAY_ENTER1                  = 0,    // "Thrall! Come outside and face your fate!"
    SAY_ENTER2                  = 1,    // "Taretha's life hangs in the balance. ..."
    SAY_ENTER3                  = 2,    // "Ah, there you are. I had hoped to accomplish this with a bit of subtlety, ..."
    SAY_AGGRO                   = 3,    // "Enough! I will erase your very existence!"
    SAY_BREATH                  = 4,    // 3 random lines
    SAY_SLAY                    = 5,    // 2 random lines
    SAY_DEATH                   = 6,    // "No! The master will... not be... pleased."

    SPELL_SAND_BREATH           = 31914,
    SPELL_IMPENDING_DEATH       = 31916,
    SPELL_MAGIC_DISRUPTION_AURA = 33834,
    SPELL_WING_BUFFET           = 31475,

    EVENT_SAND_BREATH           = 1,
    EVENT_IMPENDING_DEATH       = 2,
    EVENT_WING_BUFFET           = 3,
    EVENT_MDA                   = 4
};

class boss_epoch_hunter : public CreatureScript
{
public:
    boss_epoch_hunter() : CreatureScript("boss_epoch_hunter") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_epoch_hunterAI(creature);
    }

    struct boss_epoch_hunterAI : public ScriptedAI
    {
        boss_epoch_hunterAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
            announced = false;
            inCombat = false;
            said2 = false;
            said3 = false;
            elapsed = 0;
            engageTimer = 17000;
        }

        InstanceScript* instance;
        EventMap events;
        bool announced;
        bool inCombat;
        bool said2;
        bool said3;
        uint32 elapsed;
        uint32 engageTimer;

        void Reset()
        {
            events.Reset();
            inCombat = false;
        }

        void EnterCombat(Unit* /*who*/)
        {
            inCombat = true;
            Talk(SAY_AGGRO);
            events.ScheduleEvent(EVENT_MDA, 1000);
            events.ScheduleEvent(EVENT_SAND_BREATH, urand(8000, 16000));
            events.ScheduleEvent(EVENT_IMPENDING_DEATH, urand(25000, 30000));
            events.ScheduleEvent(EVENT_WING_BUFFET, urand(20000, 30000));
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
                instance->SetData(TYPE_THRALL_PART4, DONE);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!inCombat)
            {
                // pre-fight: announce, then go for Thrall
                if (!announced)
                {
                    announced = true;
                    Talk(SAY_ENTER1);
                }

                elapsed += diff;
                if (!said2 && elapsed >= 4500)
                {
                    said2 = true;
                    Talk(SAY_ENTER2);
                }

                if (engageTimer > diff)
                    engageTimer -= diff;
                else
                {
                    engageTimer = 2000;
                    if (!said3)
                    {
                        said3 = true;
                        Talk(SAY_ENTER3);
                    }
                    if (instance)
                        if (uint64 guid = instance->GetData64(DATA_THRALL))
                            if (Creature* thrall = instance->instance->GetCreature(guid))
                                if (OH_IsAlive(thrall))
                                    AttackStart(thrall);
                }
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
                    case EVENT_MDA:
                        if (!me->HasAura(SPELL_MAGIC_DISRUPTION_AURA))
                            DoCast(me, SPELL_MAGIC_DISRUPTION_AURA);
                        events.ScheduleEvent(EVENT_MDA, 5000);
                        break;
                    case EVENT_SAND_BREATH:
                        Talk(SAY_BREATH);
                        DoCastVictim(SPELL_SAND_BREATH);
                        events.ScheduleEvent(EVENT_SAND_BREATH, urand(10000, 20000));
                        break;
                    case EVENT_IMPENDING_DEATH:
                        DoCastVictim(SPELL_IMPENDING_DEATH);
                        events.ScheduleEvent(EVENT_IMPENDING_DEATH, urand(25000, 30000));
                        break;
                    case EVENT_WING_BUFFET:
                        DoCast(me, SPELL_WING_BUFFET);
                        events.ScheduleEvent(EVENT_WING_BUFFET, urand(25000, 35000));
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };
};

void AddSC_boss_epoch_hunter()
{
    new boss_epoch_hunter();
}
