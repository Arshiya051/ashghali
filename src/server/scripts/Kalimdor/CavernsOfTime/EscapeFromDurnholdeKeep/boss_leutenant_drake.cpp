/*
 * Lieutenant Drake (17848) + go_barrel_old_hillsbrad
 *
 * Drake is summoned by the instance script when the 5th barrel burns. He patrols the Durnholde Keep
 * courtyard (loop of 18 points) until he is engaged, resumes the patrol after an evade.
 *
 * Abilities: Whirlwind, Mortal Strike, Frightening Shout, Hamstring
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "InstanceScript.h"
#include "old_hillsbrad.h"
#include "Player.h"

/*######
## go_barrel_old_hillsbrad  (GO 182589)
######*/

class go_barrel_old_hillsbrad : public GameObjectScript
{
public:
    go_barrel_old_hillsbrad() : GameObjectScript("go_barrel_old_hillsbrad") { }

    bool OnGossipHello(Player* player, GameObject* go)
    {
        InstanceScript* instance = go->GetInstanceScript();
        if (!instance)
            return false;

        // diversion finished: barrels are inert
        if (instance->GetData(TYPE_BARREL_DIVERSION) == DONE)
            return true;

        // the bombs are what lights the barrel
        if (!player->HasItemCount(ITEM_INCENDIARY_BOMBS, 1))
            return true;

        instance->SetData64(DATA_BARREL_BURN, go->GetGUID());
        return false;
    }
};

/*######
## boss_lieutenant_drake
######*/

enum LieutenantDrake
{
    SAY_ENTER               = 0,    // intro: fetch water, put out the flames
    SAY_AGGRO               = 1,    // "I know what you're up to ..."
    SAY_SLAY                = 2,    // 2 random lines
    SAY_WHIRLWIND           = 3,    // "Time to bleed!"
    SAY_SHOUT               = 4,    // "Run, you blasted cowards!"
    SAY_DEATH               = 5,    // "Thrall... must not... go free."

    SPELL_WHIRLWIND         = 31909,
    SPELL_HAMSTRING         = 9080,
    SPELL_MORTAL_STRIKE     = 31911,
    SPELL_FRIGHTENING_SHOUT = 33789,

    EVENT_WHIRLWIND         = 1,
    EVENT_HAMSTRING         = 2,
    EVENT_MORTAL_STRIKE     = 3,
    EVENT_SHOUT             = 4
};

struct DrakeWaypoint
{
    float x, y, z;
};

// patrol loop around the courtyard (index 0 is the point just below the spawn stairs)
static const DrakeWaypoint DrakePath[] =
{
    { 2125.84f,  88.2535f, 54.8830f },
    { 2111.01f,  93.8022f, 52.6356f },
    { 2106.70f, 114.753f,  53.1965f },
    { 2107.76f, 138.746f,  52.5109f },
    { 2114.83f, 160.142f,  52.4738f },
    { 2125.24f, 178.909f,  52.7283f },
    { 2151.02f, 208.901f,  53.1551f },
    { 2177.00f, 233.069f,  52.4409f },
    { 2190.71f, 227.831f,  53.2742f },
    { 2178.14f, 214.219f,  53.0779f },
    { 2154.99f, 202.795f,  52.6446f },
    { 2132.00f, 191.834f,  52.5709f },
    { 2117.59f, 166.708f,  52.7686f },
    { 2093.61f, 139.441f,  52.7616f },
    { 2086.29f, 104.950f,  52.9246f },
    { 2094.23f,  81.2788f, 52.6946f },
    { 2108.70f,  85.3075f, 53.3294f },
    { 2125.50f,  88.9481f, 54.7953f }
};
#define DRAKE_PATH_SIZE (sizeof(DrakePath) / sizeof(DrakePath[0]))

class boss_lieutenant_drake : public CreatureScript
{
public:
    boss_lieutenant_drake() : CreatureScript("boss_lieutenant_drake") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_lieutenant_drakeAI(creature);
    }

    struct boss_lieutenant_drakeAI : public ScriptedAI
    {
        boss_lieutenant_drakeAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
            nextPoint = 0;
            said = false;
            inCombat = false;
        }

        InstanceScript* instance;
        EventMap events;
        uint32 nextPoint;
        bool said;
        bool patrolling;
        bool inCombat;

        void Reset()
        {
            events.Reset();
            patrolling = false;
            inCombat = false;
            if (instance)
                instance->SetData(TYPE_DRAKE, NOT_STARTED);

            if (!said)
            {
                said = true;
                Talk(SAY_ENTER);
            }
            StartPatrol();
        }

        void StartPatrol()
        {
            if (inCombat || patrolling)
                return;
            patrolling = true;
            me->GetMotionMaster()->MovePoint(nextPoint, DrakePath[nextPoint].x, DrakePath[nextPoint].y, DrakePath[nextPoint].z);
        }

        void MovementInform(uint32 type, uint32 id)
        {
            if (type != POINT_MOTION_TYPE || !patrolling || inCombat)
                return;

            nextPoint = (id + 1) % DRAKE_PATH_SIZE;
            me->GetMotionMaster()->MovePoint(nextPoint, DrakePath[nextPoint].x, DrakePath[nextPoint].y, DrakePath[nextPoint].z);
        }

        void EnterCombat(Unit* /*who*/)
        {
            patrolling = false;
            inCombat = true;
            Talk(SAY_AGGRO);
            if (instance)
                instance->SetData(TYPE_DRAKE, IN_PROGRESS);

            events.ScheduleEvent(EVENT_WHIRLWIND, urand(8000, 12000));
            events.ScheduleEvent(EVENT_HAMSTRING, urand(5000, 9000));
            events.ScheduleEvent(EVENT_MORTAL_STRIKE, urand(12000, 18000));
            events.ScheduleEvent(EVENT_SHOUT, urand(15000, 22000));
        }

        void KilledUnit(Unit* victim)
        {
            if (victim->GetTypeId() == TYPEID_PLAYER)
                Talk(SAY_SLAY);
        }

        void JustDied(Unit* /*killer*/)
        {
            Talk(SAY_DEATH);
            if (instance)
                instance->SetData(TYPE_DRAKE, DONE);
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
                    case EVENT_WHIRLWIND:
                        Talk(SAY_WHIRLWIND);
                        DoCast(me, SPELL_WHIRLWIND);
                        events.ScheduleEvent(EVENT_WHIRLWIND, urand(20000, 25000));
                        break;
                    case EVENT_HAMSTRING:
                        DoCastVictim(SPELL_HAMSTRING);
                        events.ScheduleEvent(EVENT_HAMSTRING, urand(12000, 18000));
                        break;
                    case EVENT_MORTAL_STRIKE:
                        DoCastVictim(SPELL_MORTAL_STRIKE);
                        events.ScheduleEvent(EVENT_MORTAL_STRIKE, urand(15000, 22000));
                        break;
                    case EVENT_SHOUT:
                        Talk(SAY_SHOUT);
                        DoCast(me, SPELL_FRIGHTENING_SHOUT);
                        events.ScheduleEvent(EVENT_SHOUT, urand(25000, 35000));
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };
};

void AddSC_boss_lieutenant_drake()
{
    new go_barrel_old_hillsbrad();
    new boss_lieutenant_drake();
}
