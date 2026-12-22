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
SDName: Boss_Nefarian
SD%Complete: 95
SDComment: Nefarian fly-in, class-call selection, Tail Lash, and phase-three construct trigger implemented; verify in game
SDCategory: Blackwing Lair
EndScriptData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "blackwing_lair.h"
#include "Player.h"
#include <algorithm>
#include <vector>

enum Say
{
    SAY_RANDOM              = 0,
    SAY_RAISE_SKELETONS     = 1,
    SAY_SLAY                = 2,
    SAY_DEATH               = 3,

    SAY_MAGE                = 4,
    SAY_WARRIOR             = 5,
    SAY_DRUID               = 6,
    SAY_PRIEST              = 7,
    SAY_PALADIN             = 8,
    SAY_SHAMAN              = 9,
    SAY_WARLOCK             = 10,
    SAY_HUNTER              = 11,
    SAY_ROGUE               = 12,
};

enum Spells
{
    SPELL_SHADOWFLAME_INITIAL   = 22972,
    SPELL_SHADOWFLAME           = 22539,
    SPELL_BELLOWINGROAR         = 22686,
    SPELL_VEILOFSHADOW          = 7068,
    SPELL_CLEAVE                = 20691,
    SPELL_TAILLASH              = 23364,
    SPELL_BONECONTRUST          = 23363,     //23362, 23361

    SPELL_MAGE                  = 23410,     //wild magic
    SPELL_WARRIOR               = 23397,     //beserk
    SPELL_DRUID                 = 23398,     // cat form
    SPELL_PRIEST                = 23401,     // corrupted healing
    SPELL_PALADIN               = 23418,     //syphon blessing
    SPELL_SHAMAN                = 23425,     //totems
    SPELL_WARLOCK               = 23427,     //infernals
    SPELL_HUNTER                = 23436,     //bow broke
    SPELL_ROGUE                 = 23414     //Paralise
};

// Verified map-469 flight path used by Nefarian's phase-two landing.
static float const NefarianLandingPath[9][4] =
{
    { -7348.85f, -1495.13f, 552.515f, 2.19016f },
    { -7348.54f, -1494.18f, 552.515f, 2.19016f },
    { -7392.87f, -1475.70f, 544.619f, 2.19016f },
    { -7423.42f, -1437.66f, 535.314f, 2.19016f },
    { -7445.25f, -1402.11f, 523.842f, 2.19016f },
    { -7460.38f, -1372.60f, 513.092f, 2.19016f },
    { -7479.81f, -1331.76f, 498.759f, 2.19016f },
    { -7492.58f, -1295.35f, 488.091f, 2.19016f },
    { -7502.00f, -1256.50f, 476.758f, 2.17473f }
};

class boss_nefarian : public CreatureScript
{
public:
    boss_nefarian() : CreatureScript("boss_nefarian") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_nefarianAI (creature);
    }

    struct boss_nefarianAI : public ScriptedAI
    {
        boss_nefarianAI(Creature* creature) : ScriptedAI(creature) {}

        uint32 ShadowFlame_Timer;
        uint32 BellowingRoar_Timer;
        uint32 VeilOfShadow_Timer;
        uint32 Cleave_Timer;
        uint32 TailLash_Timer;
        uint32 ClassCall_Timer;
        bool Phase3;

        uint32 DespawnTimer;
        bool Landing;
        uint32 LandingTimer;

        void Reset()
        {
            Landing = false;
            LandingTimer = 0;
            ShadowFlame_Timer = 12000;                          // These times are probably wrong
            BellowingRoar_Timer = 30000;
            VeilOfShadow_Timer = 15000;
            Cleave_Timer = 7000;
            TailLash_Timer = 10000;
            ClassCall_Timer = 35000;                            // 35-40 seconds
            Phase3 = false;

            DespawnTimer = 5000;
        }

        void DoAction(int32 action)
        {
            if (action != ACTION_NEFARIAN_BEGIN_LANDING || Landing)
                return;

            Landing = true;
            LandingTimer = 45000;
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
            me->SetSpeed(MOVE_FLIGHT, 2.0f);
            me->GetMotionMaster()->MovePoint(2, NefarianLandingPath[1][0],
                NefarianLandingPath[1][1], NefarianLandingPath[1][2], false);
        }

        void FinishLanding(bool forcePosition = false)
        {
            if (!Landing)
                return;

            me->GetMotionMaster()->Clear();
            if (forcePosition)
                me->NearTeleportTo(-7502.00f, -1256.50f, 476.758f, 2.17473f);

            Landing = false;
            LandingTimer = 0;
            me->SetDisableGravity(false);
            me->SetCanFly(false);
            me->SetSpeed(MOVE_FLIGHT, 1.0f);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetReactState(REACT_AGGRESSIVE);

            DoZoneInCombat();
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100, true))
                AttackStart(target);
        }

        void MovementInform(uint32 type, uint32 pointId)
        {
            if (!Landing || type != POINT_MOTION_TYPE)
                return;

            if (pointId >= 9)
            {
                FinishLanding();
                return;
            }

            uint32 nextPoint = pointId + 1;
            me->GetMotionMaster()->MovePoint(nextPoint,
                NefarianLandingPath[nextPoint - 1][0],
                NefarianLandingPath[nextPoint - 1][1],
                NefarianLandingPath[nextPoint - 1][2], false);
        }

        void KilledUnit(Unit* Victim)
        {
            if (rand()%5)
                return;

            Talk(SAY_SLAY, Victim->GetGUID());
        }

        void JustDied(Unit* /*killer*/)
        {
            
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetBossState(DATA_NEFARIAN, DONE);
Talk(SAY_DEATH);
        }

        void EnterCombat(Unit* who)
        {
            
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetBossState(DATA_NEFARIAN, IN_PROGRESS);
Talk(SAY_RANDOM);

            DoCast(who, SPELL_SHADOWFLAME_INITIAL);
            DoZoneInCombat();
        }

        void JustReachedHome()
        {
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->SetBossState(DATA_NEFARIAN, FAIL);
        }

        void UpdateAI(const uint32 diff)
        {
            if (Landing)
            {
                if (LandingTimer <= diff)
                    FinishLanding(true);
                else
                    LandingTimer -= diff;

                if (Landing)
                    return;
            }

            if (DespawnTimer <= diff)
            {
                if (!UpdateVictim())
                    me->DespawnOrUnsummon();
                DespawnTimer = 5000;
            } else DespawnTimer -= diff;

            if (!UpdateVictim())
                return;

            //ShadowFlame_Timer
            if (ShadowFlame_Timer <= diff)
            {
                DoCastVictim(SPELL_SHADOWFLAME);
                ShadowFlame_Timer = 12000;
            } else ShadowFlame_Timer -= diff;

            //BellowingRoar_Timer
            if (BellowingRoar_Timer <= diff)
            {
                DoCastVictim(SPELL_BELLOWINGROAR);
                BellowingRoar_Timer = 30000;
            } else BellowingRoar_Timer -= diff;

            //VeilOfShadow_Timer
            if (VeilOfShadow_Timer <= diff)
            {
                DoCastVictim(SPELL_VEILOFSHADOW);
                VeilOfShadow_Timer = 15000;
            } else VeilOfShadow_Timer -= diff;

            //Cleave_Timer
            if (Cleave_Timer <= diff)
            {
                DoCastVictim(SPELL_CLEAVE);
                Cleave_Timer = 7000;
            } else Cleave_Timer -= diff;

            //TailLash_Timer
            if (TailLash_Timer <= diff)
            {
                // Tail Lash is an area spell centered on Nefarian; let the DBC
                // spell target definition select units behind the caster.
                DoCast(me, SPELL_TAILLASH);

                TailLash_Timer = 10000;
            } else TailLash_Timer -= diff;

            //ClassCall_Timer
            if (ClassCall_Timer <= diff)
            {
                // Retail/classic behavior selects only a class represented
                // in Nefarian's current hostile player list.
                std::vector<uint8> hostileClasses;
                ThreatContainer::StorageType threatlist = me->getThreatManager().getThreatList();
                for (ThreatContainer::StorageType::const_iterator itr = threatlist.begin(); itr != threatlist.end(); ++itr)
                {
                    if (!(*itr) || !(*itr)->getSource())
                        continue;

                    Unit* unit = Unit::GetUnit(*me, (*itr)->getUnitGuid());
                    if (!unit || unit->GetTypeId() != TYPEID_PLAYER)
                        continue;

                    uint8 playerClass = ((Player*)unit)->getClass();
                    if (std::find(hostileClasses.begin(), hostileClasses.end(), playerClass) == hostileClasses.end())
                        hostileClasses.push_back(playerClass);
                }

                if (!hostileClasses.empty())
                {
                    switch (hostileClasses[urand(0, uint32(hostileClasses.size() - 1))])
                    {
                        case CLASS_MAGE:
                            Talk(SAY_MAGE); DoCast(me, SPELL_MAGE); break;
                        case CLASS_WARRIOR:
                            Talk(SAY_WARRIOR); DoCast(me, SPELL_WARRIOR); break;
                        case CLASS_DRUID:
                            Talk(SAY_DRUID); DoCast(me, SPELL_DRUID); break;
                        case CLASS_PRIEST:
                            Talk(SAY_PRIEST); DoCast(me, SPELL_PRIEST); break;
                        case CLASS_PALADIN:
                            Talk(SAY_PALADIN); DoCast(me, SPELL_PALADIN); break;
                        case CLASS_SHAMAN:
                            Talk(SAY_SHAMAN); DoCast(me, SPELL_SHAMAN); break;
                        case CLASS_WARLOCK:
                            Talk(SAY_WARLOCK); DoCast(me, SPELL_WARLOCK); break;
                        case CLASS_HUNTER:
                            Talk(SAY_HUNTER); DoCast(me, SPELL_HUNTER); break;
                        case CLASS_ROGUE:
                            Talk(SAY_ROGUE); DoCast(me, SPELL_ROGUE); break;
                    }
                }

                ClassCall_Timer = 35000 + (rand() % 5000);
            } else ClassCall_Timer -= diff;

            //Phase3 begins when we are below X health
            if (!Phase3 && HealthBelowPct(20))
            {
                Phase3 = true;
                Talk(SAY_RAISE_SKELETONS);
                // Victor Nefarius retains the drakonids killed in phase one.
                // Reanimate those exact corpses as Bone Constructs.
                if (Creature* victor = me->FindNearestCreature(10162, 250.0f, true))
                    victor->AI()->DoAction(ACTION_BONE_CONSTRUCT_START_ATTACK);
            }

            DoMeleeAttackIfReady();
        }
    };
};

void AddSC_boss_nefarian()
{
    new boss_nefarian();
}
