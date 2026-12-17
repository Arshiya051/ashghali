/* ScriptData
SDName: boss_asira_dawnslayer (rewrite)
SDCategory: Hour of Twilight
Mechanics (retail 4.3.0):
 - Mark of Silence    : marks a random caster (20s). When a marked player casts, Asira throws a knife
                        (Throw Knife, physical hit on first player in line, 2s silence on marked target)
 - Choking Smoke Bomb : 8y smoke cloud for 20s, 5k nature dmg/sec, breaks line of target
 - Blade Barrier      : at 30% hp. Damage below 40k is reduced to 1. Broken by a single hit >= 40k,
                        then Lesser Blade Barrier (threshold 30k) is raised once.
 - Thrall helps (Lava Burst, Rising Fire Totem, Healing Wave) - see trash_mobs_hot.cpp
EndScriptData */

#include "ScriptPCH.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "hour_of_twilight.h"

enum AsiraTexts
{
    SAY_AGGRO      = 0,
    SAY_SMOKE_BOMB = 1,
    SAY_KILL       = 2,
    SAY_DEATH      = 3
};

enum AsiraSpells
{
    SPELL_MARK_OF_SILENCE    = 102726,
    SPELL_THROW_KNIFE        = 103597,
    SPELL_SILENCED           = 103587,
    SPELL_CHOKING_SMOKE_BOMB = 103558,
    SPELL_SMOKE_AOE_TRIGGER  = 103790,
    SPELL_BLADE_BARRIER      = 103419,
    SPELL_LESSER_BLADE_BARRIER = 103562
};

enum AsiraEvents
{
    EVENT_MARK_OF_SILENCE = 1,
    EVENT_CHOKING_SMOKE_BOMB
};

enum AsiraMisc
{
    BARRIER_THRESHOLD        = 40000,
    LESSER_BARRIER_THRESHOLD = 30000,
    KNIFE_COOLDOWN           = 2500
};

class boss_asira_dawnslayer : public CreatureScript
{
public:
    boss_asira_dawnslayer() : CreatureScript("boss_asira_dawnslayer") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_asira_dawnslayerAI(creature);
    }

    struct boss_asira_dawnslayerAI : public ScriptedAI
    {
        boss_asira_dawnslayerAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        EventMap events;
        std::map<uint64, uint32> knifeCd;   // marked player guid -> knife cooldown
        bool barrierPhaseStarted;
        bool lesserBarrierUsed;

        void Reset()
        {
            events.Reset();
            knifeCd.clear();
            barrierPhaseStarted = false;
            lesserBarrierUsed = false;
            me->RemoveAurasDueToSpell(SPELL_BLADE_BARRIER);
            me->RemoveAurasDueToSpell(SPELL_LESSER_BLADE_BARRIER);

            if (instance)
                instance->SetData(DATA_ASIRA_EVENT, NOT_STARTED);
        }

        void EnterCombat(Unit* /*who*/)
        {
            Talk(SAY_AGGRO);
            DoZoneInCombat();

            events.ScheduleEvent(EVENT_MARK_OF_SILENCE, urand(8000, 10000));
            events.ScheduleEvent(EVENT_CHOKING_SMOKE_BOMB, urand(15000, 20000));

            if (instance)
                instance->SetData(DATA_ASIRA_EVENT, IN_PROGRESS);
        }

        void KilledUnit(Unit* victim)
        {
            if (victim->GetTypeId() == TYPEID_PLAYER)
                Talk(SAY_KILL);
        }

        void JustDied(Unit* /*killer*/)
        {
            Talk(SAY_DEATH);
            if (instance)
                instance->SetData(DATA_ASIRA_EVENT, DONE);
        }

        // Blade Barrier: any hit below the threshold is reduced to 1, a hit above it breaks the barrier.
        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            if (me->HasAura(SPELL_BLADE_BARRIER))
            {
                if (damage < BARRIER_THRESHOLD)
                    damage = 1;
                else
                {
                    me->RemoveAurasDueToSpell(SPELL_BLADE_BARRIER);
                    if (!lesserBarrierUsed)
                    {
                        lesserBarrierUsed = true;
                        DoCast(me, SPELL_LESSER_BLADE_BARRIER, true);
                    }
                }
            }
            else if (me->HasAura(SPELL_LESSER_BLADE_BARRIER))
            {
                if (damage < LESSER_BARRIER_THRESHOLD)
                    damage = 1;
                else
                    me->RemoveAurasDueToSpell(SPELL_LESSER_BLADE_BARRIER);
            }

            // never let the barrier phase be skipped by a single big hit
            if (!barrierPhaseStarted && me->HealthBelowPctDamaged(30, damage))
            {
                barrierPhaseStarted = true;
                damage = 0;
                me->SetHealth(me->CountPctFromMaxHealth(30));
                DoCast(me, SPELL_BLADE_BARRIER, true);
            }
        }

        void MarkRandomCaster()
        {
            std::list<Player*> casters, anyone;
            Map::PlayerList const& list = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (HoTIsValidPlayer(p) && !p->HasAura(SPELL_MARK_OF_SILENCE))
                    {
                        anyone.push_back(p);
                        if (p->GetMaxPower(POWER_MANA) > 0)
                            casters.push_back(p);
                    }

            std::list<Player*>& pool = casters.empty() ? anyone : casters;
            if (pool.empty())
                return;

            std::list<Player*>::iterator it = pool.begin();
            std::advance(it, urand(0, pool.size() - 1));
            Player* target = *it;

            DoCast(target, SPELL_MARK_OF_SILENCE, true);
            knifeCd[target->GetGUID()] = 0;
        }

        // Knife whenever a marked player casts (poll instead of relying on a proc entry in the DB)
        void HandleMarkedCasters(uint32 diff)
        {
            for (std::map<uint64, uint32>::iterator itr = knifeCd.begin(); itr != knifeCd.end();)
            {
                Unit* marked = ObjectAccessor::GetUnit(*me, itr->first);
                if (!marked || marked->GetHealth() == 0 || !marked->HasAura(SPELL_MARK_OF_SILENCE))
                {
                    knifeCd.erase(itr++);
                    continue;
                }

                if (itr->second > diff)
                    itr->second -= diff;
                else
                {
                    itr->second = 0;
                    if (marked->IsNonMeleeSpellCasted(false))
                    {
                        me->CastSpell(marked, SPELL_THROW_KNIFE, true);
                        itr->second = KNIFE_COOLDOWN;
                    }
                }
                ++itr;
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            HandleMarkedCasters(diff);

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_MARK_OF_SILENCE:
                        MarkRandomCaster();
                        events.ScheduleEvent(EVENT_MARK_OF_SILENCE, urand(11000, 14000));
                        break;

                    case EVENT_CHOKING_SMOKE_BOMB:
                        Talk(SAY_SMOKE_BOMB);
                        DoCast(me, SPELL_CHOKING_SMOKE_BOMB);
                        events.ScheduleEvent(EVENT_CHOKING_SMOKE_BOMB, urand(17000, 22000));
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };
};

// 103558 - Choking Smoke Bomb (periodic: apply the AoE "interfere targeting" aura from the cloud centre)
class spell_hot_choking_smoke_bomb : public SpellScriptLoader
{
public:
    spell_hot_choking_smoke_bomb() : SpellScriptLoader("spell_hot_choking_smoke_bomb") { }

    class spell_hot_choking_smoke_bomb_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_hot_choking_smoke_bomb_AuraScript);

        void OnTick(AuraEffect const* /*aurEff*/)
        {
            Unit* caster = GetCaster();
            if (!caster)
                return;

            if (DynamicObject* dynObj = caster->GetDynObject(SPELL_CHOKING_SMOKE_BOMB))
                caster->CastSpell(dynObj->GetPositionX(), dynObj->GetPositionY(), dynObj->GetPositionZ(),
                                  SPELL_SMOKE_AOE_TRIGGER, true);
        }

        void Register()
        {
            OnEffectPeriodic += AuraEffectPeriodicFn(spell_hot_choking_smoke_bomb_AuraScript::OnTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        }
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_hot_choking_smoke_bomb_AuraScript();
    }
};

void AddSC_boss_asira_dawnslayer()
{
    new boss_asira_dawnslayer();
    new spell_hot_choking_smoke_bomb();
}
