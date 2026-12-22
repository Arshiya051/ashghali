/*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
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

/* ScriptData
SDName: Boss_Razorgore
SD%Complete: 50
SDComment: Razorgore phase one orb, egg, defender waves, and reset flow implemented; verify in-game
SDCategory: Blackwing Lair
EndScriptData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "GameObject.h"
#include "InstanceScript.h"
#include "SpellScript.h"
#include "blackwing_lair.h"
#include "Player.h"
#include <vector>

// Razorgore defender wave spawn points (map 469).
static float const RazorgoreAddSpawnPositions[8][4] =
{
    { -7661.207520f, -1043.268188f, 407.199554f, 6.280452f },
    { -7644.145020f, -1065.628052f, 407.204956f, 0.501492f },
    { -7624.260742f, -1095.196899f, 407.205017f, 0.544694f },
    { -7608.501953f, -1116.077271f, 407.199921f, 0.816443f },
    { -7531.841797f, -1063.765381f, 407.199615f, 2.874187f },
    { -7547.319336f, -1040.971924f, 407.205078f, 3.789175f },
    { -7568.547852f, -1013.112488f, 407.204926f, 3.773467f },
    { -7584.175781f, -989.669128f, 407.199585f, 4.527447f }
};

//Razorgore Phase 2 Script

enum Say
{
    SAY_EGGS_BROKEN1        = 0,
    SAY_EGGS_BROKEN2        = 1,
    SAY_EGGS_BROKEN3        = 2,
    SAY_DEATH               = 3,
};

enum Spells
{
    SPELL_CLEAVE            = 22540,
    SPELL_WARSTOMP          = 24375,
    SPELL_FIREBALLVOLLEY    = 22425,
    SPELL_CONFLAGRATION     = 23023,
    SPELL_EXPLODE_ORB       = 20037
};

class boss_razorgore : public CreatureScript
{
public:
    boss_razorgore() : CreatureScript("boss_razorgore") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_razorgoreAI (creature);
    }

    struct boss_razorgoreAI : public ScriptedAI
    {
        boss_razorgoreAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 Cleave_Timer;
        uint32 WarStomp_Timer;
        uint32 FireballVolley_Timer;
        uint32 Conflagration_Timer;
        bool SecondPhase;
        bool PhaseOneActive;
        bool EggsExploded;
        bool ResetAfterExplosion;
        uint32 ExplosionResetTimer;
        uint32 AddWaveTimer;
        uint32 DynamicWaveTimer;
        uint32 NextAddIndex;
        std::vector<uint64> AddGuids;
        std::vector<uint64> SummonedAddGuids;

        void Reset()
        {
            me->RemoveAurasDueToSpell(19832);
            me->RemoveAurasDueToSpell(23014);
            me->SetHealth(me->GetMaxHealth());
            me->SetReactState(REACT_AGGRESSIVE);

            for (std::vector<uint64>::const_iterator itr = AddGuids.begin(); itr != AddGuids.end(); ++itr)
                if (Creature* add = Unit::GetCreature(*me, *itr))
                    if (add->isAlive() && add->isInCombat())
                        add->AI()->EnterEvadeMode();

            AddGuids.clear();
            for (std::vector<uint64>::const_iterator itr = SummonedAddGuids.begin(); itr != SummonedAddGuids.end(); ++itr)
                if (Creature* add = Unit::GetCreature(*me, *itr))
                    add->DespawnOrUnsummon();
            SummonedAddGuids.clear();
            NextAddIndex = 0;
            AddWaveTimer = 1000;
            DynamicWaveTimer = 45000;
            PhaseOneActive = false;
            EggsExploded = false;
            ResetAfterExplosion = false;
            ExplosionResetTimer = 0;
            Cleave_Timer = 15000;                               //These times are probably wrong
            WarStomp_Timer = 35000;
            FireballVolley_Timer = 7000;
            Conflagration_Timer = 12000;
            SecondPhase = false;
        }

        void EnterCombat(Unit* /*who*/)
        {
            
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetBossState(DATA_RAZORGORE, IN_PROGRESS);
DoZoneInCombat();
        }

        void JustDied(Unit* /*killer*/)
        {
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetBossState(DATA_RAZORGORE, SecondPhase ? DONE : FAIL);

            Talk(SAY_DEATH);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            if (SecondPhase || EggsExploded || damage < me->GetHealth())
                return;

            InstanceScript* instance = me->GetInstanceScript();
            if (!instance || instance->GetBossState(DATA_RAZORGORE) != IN_PROGRESS)
                return;

            // Killing Razorgore before all eggs are destroyed triggers the
            // original room-wide explosion and resets the encounter.
            damage = 0;
            EggsExploded = true;
            instance->SetBossState(DATA_RAZORGORE, FAIL);
            DoCast(me, SPELL_EXPLODE_ORB, true);
            ResetAfterExplosion = true;
            ExplosionResetTimer = 1000;
        }

        void JustReachedHome()
        {
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetBossState(DATA_RAZORGORE, FAIL);
        }

        void DoAction(int32 action)
        {
            if (action == ACTION_PHASE_ONE && !SecondPhase && !PhaseOneActive)
            {
                if (InstanceScript* instance = me->GetInstanceScript())
                    instance->SetBossState(DATA_RAZORGORE, IN_PROGRESS);

                PhaseOneActive = true;
                AddWaveTimer = 1000;
                DynamicWaveTimer = 45000;
                const uint32 addEntries[] = { 12416, 12420, 12422, 12458, 12459 };
                for (uint8 i = 0; i < sizeof(addEntries) / sizeof(uint32); ++i)
                {
                    std::list<Creature*> creatures;
                    GetCreatureListWithEntryInGrid(creatures, me, addEntries[i], 100.0f);
                    for (std::list<Creature*>::const_iterator itr = creatures.begin(); itr != creatures.end(); ++itr)
                        if (*itr && (*itr)->isAlive() && !(*itr)->isInCombat())
                            AddGuids.push_back((*itr)->GetGUID());
                }
            }
            else if (action == ACTION_PHASE_TWO && !SecondPhase)
            {
                PhaseOneActive = false;
                SecondPhase = true;
                me->RemoveAurasDueToSpell(19832);
                me->RemoveAurasDueToSpell(23014);
                me->SetHealth(me->GetMaxHealth());
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();

                for (std::vector<uint64>::const_iterator itr = AddGuids.begin(); itr != AddGuids.end(); ++itr)
                    if (Creature* add = Unit::GetCreature(*me, *itr))
                        if (add->isAlive())
                            add->DespawnOrUnsummon(1000);

                for (std::vector<uint64>::const_iterator itr = SummonedAddGuids.begin(); itr != SummonedAddGuids.end(); ++itr)
                    if (Creature* add = Unit::GetCreature(*me, *itr))
                        if (add->isAlive())
                            add->DespawnOrUnsummon(1000);

                SummonedAddGuids.clear();
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (ResetAfterExplosion)
            {
                if (ExplosionResetTimer <= diff)
                {
                    ResetAfterExplosion = false;
                    EnterEvadeMode();
                }
                else
                    ExplosionResetTimer -= diff;

                return;
            }

            if (PhaseOneActive && !SecondPhase)
            {
                // Activate the defenders already placed in the database.
                if (NextAddIndex < AddGuids.size())
                {
                    if (AddWaveTimer <= diff)
                    {
                        uint32 activated = 0;
                        while (NextAddIndex < AddGuids.size() && activated < 2)
                        {
                            Creature* add = Unit::GetCreature(*me, AddGuids[NextAddIndex++]);
                            if (add && add->isAlive() && !add->isInCombat())
                            {
                                add->SetInCombatWithZone();
                                add->AI()->AttackStart(me);
                                ++activated;
                            }
                        }
                        AddWaveTimer = 4000;
                    }
                    else
                        AddWaveTimer -= diff;
                }

                // Official reinforcement waves begin after 45 seconds and
                // continue every 12-17 seconds, respecting the 40-orc/12-dragon cap.
                if (DynamicWaveTimer <= diff)
                {
                    const uint32 orcEntries[] = { 12416, 12420, 12458, 12459 };
                    uint32 orcCount = 0;
                    uint32 dragonCount = 0;
                    const uint32 allAddEntries[] = { 12416, 12420, 12422, 12458, 12459 };

                    for (uint8 i = 0; i < sizeof(allAddEntries) / sizeof(uint32); ++i)
                    {
                        for (std::vector<uint64>::const_iterator itr = AddGuids.begin(); itr != AddGuids.end(); ++itr)
                            if (Creature* add = Unit::GetCreature(*me, *itr))
                                if (add->isAlive() && add->GetEntry() == allAddEntries[i])
                                {
                                    if (allAddEntries[i] == 12422)
                                        ++dragonCount;
                                    else
                                        ++orcCount;
                                }

                        for (std::vector<uint64>::const_iterator itr = SummonedAddGuids.begin(); itr != SummonedAddGuids.end(); ++itr)
                            if (Creature* add = Unit::GetCreature(*me, *itr))
                                if (add->isAlive() && add->GetEntry() == allAddEntries[i])
                                {
                                    if (allAddEntries[i] == 12422)
                                        ++dragonCount;
                                    else
                                        ++orcCount;
                                }
                    }

                    uint32 waveSize = urand(2, 5);
                    for (uint32 i = 0; i < waveSize; ++i)
                    {
                        uint32 entry = 0;
                        if (dragonCount < 12 && (orcCount >= 40 || urand(0, 3) == 0))
                            entry = 12422;
                        else if (orcCount < 40)
                            entry = orcEntries[urand(0, 3)];
                        else if (dragonCount < 12)
                            entry = 12422;
                        else
                            break;

                        uint8 spawnIndex = urand(0, 7);
                        Creature* add = me->SummonCreature(entry,
                            RazorgoreAddSpawnPositions[spawnIndex][0],
                            RazorgoreAddSpawnPositions[spawnIndex][1],
                            RazorgoreAddSpawnPositions[spawnIndex][2],
                            RazorgoreAddSpawnPositions[spawnIndex][3],
                            TEMPSUMMON_CORPSE_TIMED_DESPAWN, 60000);

                        if (add)
                        {
                            SummonedAddGuids.push_back(add->GetGUID());
                            add->setFaction(103);
                            add->SetInCombatWithZone();
                            add->AI()->AttackStart(me);

                            if (entry == 12422)
                                ++dragonCount;
                            else
                                ++orcCount;
                        }
                    }

                    DynamicWaveTimer = urand(12000, 17000);
                }
                else
                    DynamicWaveTimer -= diff;
            }

            if (!SecondPhase)
                return;

            if (!UpdateVictim())
                return;

            //Cleave_Timer
            if (Cleave_Timer <= diff)
            {
                DoCastVictim(SPELL_CLEAVE);
                Cleave_Timer = urand(7000, 10000);
            } else Cleave_Timer -= diff;

            //WarStomp_Timer
            if (WarStomp_Timer <= diff)
            {
                DoCastVictim(SPELL_WARSTOMP);
                WarStomp_Timer = urand(15000, 25000);
            } else WarStomp_Timer -= diff;

            //FireballVolley_Timer
            if (FireballVolley_Timer <= diff)
            {
                DoCastVictim(SPELL_FIREBALLVOLLEY);
                FireballVolley_Timer = urand(12000, 15000);
            } else FireballVolley_Timer -= diff;

            //Conflagration_Timer
            if (Conflagration_Timer <= diff)
            {
                DoCastVictim(SPELL_CONFLAGRATION);
                //We will remove this threat reduction and add an aura check.

                //if (DoGetThreat(me->GetVictim()))
                //DoModifyThreatPercent(me->GetVictim(), -50);

                Conflagration_Timer = 12000;
            } else Conflagration_Timer -= diff;

            // Aura Check. If the gamer is affected by confliguration we attack a random gamer.
            if (me->GetVictim() && me->GetVictim()->HasAura(SPELL_CONFLAGRATION))
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 1, 100, true))
                    me->TauntApply(target);

            DoMeleeAttackIfReady();
        }
    };
};



class spell_razorgore_destroy_egg : public SpellScriptLoader
{
public:
    spell_razorgore_destroy_egg() : SpellScriptLoader("spell_razorgore_destroy_egg") { }

    class spell_razorgore_destroy_egg_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_razorgore_destroy_egg_SpellScript);

        void HandleEgg(SpellEffIndex /*effIndex*/)
        {
            GameObject* egg = GetHitGObj();
            if (!egg || egg->GetEntry() != 177807)
                return;

            InstanceScript* instance = GetCaster()->GetInstanceScript();
            if (!instance)
                return;

            instance->SetData64(DATA_EGG_DESTROYED, egg->GetGUID());

            uint32 total = instance->GetData(DATA_EGGS_TOTAL);
            uint32 destroyed = instance->GetData(DATA_EGGS_DESTROYED);
            if (total && destroyed >= total)
                if (Creature* razorgore = GetCaster()->ToCreature())
                    razorgore->AI()->DoAction(ACTION_PHASE_TWO);
        }

        void Register()
        {
            OnEffectHit += SpellEffectFn(spell_razorgore_destroy_egg_SpellScript::HandleEgg, EFFECT_0, SPELL_EFFECT_ACTIVATE_OBJECT);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_razorgore_destroy_egg_SpellScript();
    }
};


class spell_razorgore_possess : public SpellScriptLoader
{
public:
    spell_razorgore_possess() : SpellScriptLoader("spell_razorgore_possess") { }

    class spell_razorgore_possess_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_razorgore_possess_AuraScript);

        void HandlePossessApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            if (Unit* target = GetTarget())
                target->CastSpell(target, 23014, true);
        }

        void HandlePossessRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            if (Unit* target = GetTarget())
                target->RemoveAurasDueToSpell(23014);

            Unit* caster = GetCaster();
            if (caster && caster->GetTypeId() == TYPEID_PLAYER)
                caster->CastSpell(caster, 23958, true);
        }

        void Register()
        {
            AfterEffectApply += AuraEffectApplyFn(
                spell_razorgore_possess_AuraScript::HandlePossessApply,
                EFFECT_1, SPELL_AURA_MOD_POSSESS, AURA_EFFECT_HANDLE_REAL);

            AfterEffectRemove += AuraEffectRemoveFn(
                spell_razorgore_possess_AuraScript::HandlePossessRemove,
                EFFECT_1, SPELL_AURA_MOD_POSSESS, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_razorgore_possess_AuraScript();
    }
};


class go_orb_of_domination : public GameObjectScript
{
public:
    go_orb_of_domination() : GameObjectScript("go_orb_of_domination") { }

    bool OnGossipHello(Player* player, GameObject* go)
    {
        if (!player || !go)
            return false;

        // The orb is usable only while Razorgore's encounter has not been
        // completed. Grethok's presence blocks early possession.
        if (Creature* grethok = go->FindNearestCreature(12557, 100.0f, true))
            return true;

        if (Creature* razorgore = go->FindNearestCreature(12435, 100.0f, true))
        {
            if (razorgore->GetInstanceScript() &&
                razorgore->GetInstanceScript()->GetBossState(DATA_RAZORGORE) == DONE)
                return true;

            // Possession is not safe with an active pet in this core.
            if (player->GetPet())
                return true;

            // Use the DBC-targeted Possess spell directly. The GOOBER's
            // Dragon Orb (19869) chain is not implemented in this core's
            // SpellEffects, while 19832 has an explicit target row for 12435.
            if (player->HasAura(23958) || razorgore->HasAura(19832))
                return true;

            razorgore->AI()->DoAction(ACTION_PHASE_ONE);
            player->CastSpell(razorgore, 19832, false);
        }

        return true;
    }
};


void AddSC_boss_razorgore()
{
    new boss_razorgore();
    new go_orb_of_domination();
    new spell_razorgore_possess();
    new spell_razorgore_destroy_egg();
}
