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
SDName: Boss_Kaelthas
SD%Complete: 95
SDComment: Rewritten state machine (v2). Fixes: intro line loop, encounter never starting, advisors
           crash on revive, phoenix/egg crash, mind control, state/phase collision in instance data.
SDCategory: Tempest Keep, The Eye
EndScriptData */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "the_eye.h"
#include "WorldPacket.h"
#include "Opcodes.h"
#include "Player.h"
#include "Map.h"

enum eEnums
{
    //kael'thas Speech (creature_text groups of entry 19622)
    SAY_INTRO                           = 0,
    SAY_INTRO_CAPERNIAN                 = 1,
    SAY_INTRO_TELONICUS                 = 2,
    SAY_INTRO_THALADRED                 = 3,
    SAY_INTRO_SANGUINAR                 = 4,
    SAY_PHASE2_WEAPON                   = 5,
    SAY_PHASE3_ADVANCE                  = 6,
    SAY_PHASE4_INTRO2                   = 7,
    SAY_PHASE5_NUTS                     = 8,
    SAY_SLAY                            = 9,
    SAY_MINDCONTROL                     = 10,
    SAY_GRAVITYLAPSE                    = 11,
    SAY_SUMMON_PHOENIX                  = 12,
    SAY_DEATH                           = 13,

    //Thaladred the Darkener speech
    SAY_THALADRED_AGGRO                 = 0,
    SAY_THALADRED_DEATH                 = 1,
    EMOTE_THALADRED_GAZE                = 2,

    //Lord Sanguinar speech
    SAY_SANGUINAR_AGGRO                 = 0,
    SAY_SANGUINAR_DEATH                 = 1,

    //Grand Astromancer Capernian speech
    SAY_CAPERNIAN_AGGRO                 = 0,
    SAY_CAPERNIAN_DEATH                 = 1,

    //Master Engineer Telonicus speech
    SAY_TELONICUS_AGGRO                 = 0,
    SAY_TELONICUS_DEATH                 = 1,

    //Phase 2 spells
    SPELL_SUMMON_WEAPONS                = 36976,
    SPELL_SUMMON_WEAPONA                = 36958,
    SPELL_SUMMON_WEAPONB                = 36959,
    SPELL_SUMMON_WEAPONC                = 36960,
    SPELL_SUMMON_WEAPOND                = 36961,
    SPELL_SUMMON_WEAPONE                = 36962,
    SPELL_SUMMON_WEAPONF                = 36963,
    SPELL_SUMMON_WEAPONG                = 36964,
    SPELL_RES_VISUAL                    = 24171,

    //Phase 4 spells
    SPELL_FIREBALL                      = 22088,           //wrong but works with CastCustomSpell
    SPELL_PYROBLAST                     = 36819,
    SPELL_FLAME_STRIKE                  = 36735,
    SPELL_FLAME_STRIKE_VIS              = 36730,
    SPELL_FLAME_STRIKE_DMG              = 36731,
    SPELL_ARCANE_DISRUPTION             = 36834,
    SPELL_SHOCK_BARRIER                 = 36815,
    SPELL_PHOENIX_ANIMATION             = 36723,
    SPELL_MIND_CONTROL                  = 32830,

    //Phase 5 spells
    SPELL_EXPLODE                       = 36092,
    SPELL_FULLPOWER                     = 36187,
    SPELL_KNOCKBACK                     = 11027,
    SPELL_GRAVITY_LAPSE                 = 34480,
    SPELL_GRAVITY_LAPSE_AURA            = 39432,
    SPELL_NETHER_BEAM                   = 35873,

    //Thaladred the Darkener spells
    SPELL_PSYCHIC_BLOW                  = 10689,
    SPELL_SILENCE                       = 30225,
    //Lord Sanguinar spells
    SPELL_BELLOWING_ROAR                = 40636,
    //Grand Astromancer Capernian spells
    SPELL_CAPERNIAN_FIREBALL            = 36971,
    SPELL_CONFLAGRATION                 = 37018,
    SPELL_ARCANE_EXPLOSION              = 36970,
    //Master Engineer Telonicus spells
    SPELL_BOMB                          = 37036,
    SPELL_REMOTE_TOY                    = 37027,
    //Nether Vapor spell
    SPELL_NETHER_VAPOR                  = 35859,
    //Phoenix spell
    SPELL_BURN                          = 36720,
    SPELL_EMBER_BLAST                   = 34341,
    SPELL_REBIRTH                       = 41587,

    //Creature IDs
    NPC_PHOENIX                         = 21362,
    NPC_PHOENIX_EGG                     = 21364,
    NPC_FLAME_STRIKE                    = 21369,
    NPC_WEAPON_FIRST                    = 21268,           // Netherstrand Longbow .. Staff of Disintegration
    NPC_WEAPON_LAST                     = 21274,

    MAX_ADVISORS                        = 4
};

enum KaelEvents
{
    EVENT_KAEL_FIREBALL = 1,
    EVENT_KAEL_ARCANE_DISRUPTION,
    EVENT_KAEL_FLAME_STRIKE,
    EVENT_KAEL_MIND_CONTROL,
    EVENT_KAEL_PHOENIX,
    EVENT_KAEL_SHOCK_BARRIER,
    EVENT_KAEL_PYROBLAST,
    EVENT_KAEL_NETHER_BEAM,
    EVENT_KAEL_GRAVITY_1,           // teleport raid into Kael'thas
    EVENT_KAEL_GRAVITY_2,           // knockback + gravity lapse debuff + flight
    EVENT_KAEL_GRAVITY_3,           // nether vapor
    EVENT_KAEL_GRAVITY_4            // end of gravity lapse
};

static const uint32 SummonWeaponSpells[7] =
{
    SPELL_SUMMON_WEAPONA, SPELL_SUMMON_WEAPONB, SPELL_SUMMON_WEAPONC, SPELL_SUMMON_WEAPOND,
    SPELL_SUMMON_WEAPONE, SPELL_SUMMON_WEAPONF, SPELL_SUMMON_WEAPONG
};

// Order in which the advisors are released, the line Kael'thas says before each of them
// and the delay between the line and the moment the advisor becomes attackable.
static const uint32 AdvisorIntroText[MAX_ADVISORS]  = { SAY_INTRO_THALADRED, SAY_INTRO_SANGUINAR, SAY_INTRO_CAPERNIAN, SAY_INTRO_TELONICUS };
static const uint32 AdvisorIntroDelay[MAX_ADVISORS] = { 7000, 12500, 7000, 8400 };

const float CAPERNIAN_DISTANCE          = 20.0f;            //she casts away from the target
const float KAEL_VISIBLE_RANGE          = 50.0f;

const float afGravityPos[3]             = {795.0f, 0.0f, 70.0f};

#define TIME_PHASE_1_INTRO  23000
#define TIME_PHASE_2_START  3500
#define TIME_PHASE_2_3      120000
#define TIME_PHASE_3_4      180000
#define TIME_PHASE_5        10000

// Helper: a random living, non-GM player that is on the same map as source.
static Player* GetRandomRaidPlayer(Creature* source)
{
    if (!source || !source->GetMap())
        return NULL;

    std::list<Player*> candidates;
    Map::PlayerList const& list = source->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
        if (Player* player = itr->getSource())
            if (player->isAlive() && !player->isGameMaster())
                candidates.push_back(player);

    if (candidates.empty())
        return NULL;

    std::list<Player*>::iterator it = candidates.begin();
    std::advance(it, urand(0, candidates.size() - 1));
    return *it;
}

//Base AI for Advisors
struct advisorbase_ai : public ScriptedAI
{
    advisorbase_ai(Creature* creature) : ScriptedAI(creature)
    {
        instance = creature->GetInstanceScript();
        m_bDoubled_Health = false;
        FakeDeath = false;
        Unlocked = false;
        DelayRes_Timer = 0;
        DelayRes_Target = 0;
    }

    InstanceScript* instance;
    bool FakeDeath;
    bool Unlocked;                  // released by Kael'thas, may fight
    bool m_bDoubled_Health;
    uint32 DelayRes_Timer;
    uint64 DelayRes_Target;

    // NOTE: this used to poke Kael'thas (EnterEvadeMode) which made Kael'thas reset the advisors,
    // which reset Kael'thas ... forever (the "only the first sentence is repeated" bug).
    // Kael'thas now detects wipes on its own, advisors only care about themselves.
    void Reset()
    {
        ResetAdvisorState();
    }

    void ResetAdvisorState()
    {
        if (m_bDoubled_Health)
        {
            me->SetMaxHealth(me->GetMaxHealth() / 2);
            m_bDoubled_Health = false;
        }

        FakeDeath = false;
        DelayRes_Timer = 0;
        DelayRes_Target = 0;

        me->SetStandState(UNIT_STAND_STATE_STAND);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);

        // An advisor that already was released must stay attackable if it only evades in the middle of the fight.
        bool fightActive = instance && instance->GetData(DATA_KAELTHASEVENT) == IN_PROGRESS;
        if (!(Unlocked && fightActive))
        {
            Unlocked = false;
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        }
    }

    // Called by Kael'thas when the whole encounter is reset.
    void FullReset()
    {
        Unlocked = false;
        EnterEvadeMode();           // clears threat/auras and calls Reset()
        ResetAdvisorState();
        me->SetFullHealth();
    }

    void MoveInLineOfSight(Unit* who)
    {
        if (!who || FakeDeath || me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
            return;

        ScriptedAI::MoveInLineOfSight(who);
    }

    void AttackStart(Unit* who)
    {
        if (!who || FakeDeath || me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
            return;

        ScriptedAI::AttackStart(who);
    }

    void Revive(Unit* target)
    {
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);

        // double health for phase 3
        if (!m_bDoubled_Health)
        {
            me->SetMaxHealth(me->GetMaxHealth() * 2);
            m_bDoubled_Health = true;
        }
        me->SetFullHealth();
        me->SetStandState(UNIT_STAND_STATE_STAND);

        DelayRes_Target = target ? target->GetGUID() : 0;

        DoCast(me, SPELL_RES_VISUAL, false);
        DelayRes_Timer = 2000;
    }

    void DamageTaken(Unit* killer, uint32 &damage)
    {
        if (damage < me->GetHealth())
            return;

        if (!instance)
            return;

        uint32 phase = instance->GetData(DATA_KAEL_PHASE);

        // Advisors only fake their death during phases 1-3, afterwards they can really die.
        if (instance->GetData(DATA_KAELTHASEVENT) != IN_PROGRESS || phase < 1 || phase > 3)
            return;

        //Prevent glitch if in fake death
        if (FakeDeath)
        {
            damage = 0;
            return;
        }

        //prevent death
        damage = 0;
        FakeDeath = true;

        me->InterruptNonMeleeSpells(false);
        me->SetHealth(0);
        me->StopMoving();
        me->ClearComboPointHolders();
        me->RemoveAllAurasOnDeath();
        me->ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, false);
        me->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, false);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->ClearAllReactives();
        me->SetTarget(0);
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveIdle();
        me->SetStandState(UNIT_STAND_STATE_DEAD);
        JustDied(killer);
    }

    void UpdateAI(const uint32 diff)
    {
        if (DelayRes_Timer)
        {
            if (DelayRes_Timer <= diff)
            {
                DelayRes_Timer = 0;
                FakeDeath = false;

                Unit* target = Unit::GetUnit(*me, DelayRes_Target);
                if (!target || !target->isAlive())
                    target = GetRandomRaidPlayer(me);

                if (target)
                {
                    DoResetThreat();
                    me->SetInCombatWith(target);
                    target->SetInCombatWith(me);
                    me->AddThreat(target, 1.0f);
                    AttackStart(target);
                }
            }
            else
                DelayRes_Timer -= diff;
        }
    }
};

class boss_kaelthas : public CreatureScript
{
    public:

        boss_kaelthas()
            : CreatureScript("boss_kaelthas")
        {
        }
        //Kael'thas AI
        struct boss_kaelthasAI : public ScriptedAI
        {
            boss_kaelthasAI(Creature* creature) : ScriptedAI(creature), summons(me)
            {
                instance = creature->GetInstanceScript();
                memset(&m_auiAdvisorGuid, 0, sizeof(m_auiAdvisorGuid));

                Phase = 0;
                PhaseSubphase = 0;
                Phase_Timer = 0;
                AdvisorIndex = 0;
                PyrosCasted = 0;
                CheckTimer = 1000;
                EventStarted = false;
                InGravityLapse = false;
                GravityFlightApplied = false;
                ChainPyros = false;
            }

            InstanceScript* instance;
            EventMap events;
            SummonList summons;

            uint32 Phase;
            uint32 PhaseSubphase;
            uint32 Phase_Timer;
            uint32 AdvisorIndex;
            uint32 PyrosCasted;
            uint32 CheckTimer;

            bool EventStarted;
            bool InGravityLapse;
            bool GravityFlightApplied;
            bool ChainPyros;

            uint64 m_auiAdvisorGuid[MAX_ADVISORS];

            // ---------------------------------------------------------------- helpers

            void SetPhase(uint32 phase)
            {
                Phase = phase;
                if (instance)
                    instance->SetData(DATA_KAEL_PHASE, phase);
            }

            void LoadAdvisorGuids()
            {
                if (!instance)
                    return;

                m_auiAdvisorGuid[0] = instance->GetData64(DATA_THALADREDTHEDARKENER);
                m_auiAdvisorGuid[1] = instance->GetData64(DATA_LORDSANGUINAR);
                m_auiAdvisorGuid[2] = instance->GetData64(DATA_GRANDASTROMANCERCAPERNIAN);
                m_auiAdvisorGuid[3] = instance->GetData64(DATA_MASTERENGINEERTELONICUS);
            }

            advisorbase_ai* GetAdvisorAI(uint32 index)
            {
                if (index >= MAX_ADVISORS)
                    return NULL;

                Creature* advisor = Unit::GetCreature(*me, m_auiAdvisorGuid[index]);
                if (!advisor || !advisor->AI())
                    return NULL;

                return CAST_AI(advisorbase_ai, advisor->AI());
            }

            bool IsAdvisorDown(uint32 index)
            {
                Creature* advisor = Unit::GetCreature(*me, m_auiAdvisorGuid[index]);
                if (!advisor)
                    return true;            // vanished, do not block the encounter

                if (!advisor->isAlive())
                    return true;

                return advisor->getStandState() == UNIT_STAND_STATE_DEAD;
            }

            Unit* PickRaidTarget()
            {
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0))
                    return target;

                return GetRandomRaidPlayer(me);
            }

            void GetRaidPlayers(std::list<Player*>& players, bool onlyAlive)
            {
                if (!me->GetMap())
                    return;

                Map::PlayerList const& list = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
                    if (Player* player = itr->getSource())
                    {
                        if (onlyAlive && (!player->isAlive() || player->isGameMaster()))
                            continue;

                        players.push_back(player);
                    }
            }

            // ---------------------------------------------------------------- reset

            void Reset()
            {
                bool wasStarted = EventStarted;

                events.Reset();
                summons.DespawnAll();
                EndGravityLapse();

                Phase = 0;
                PhaseSubphase = 0;
                Phase_Timer = 0;
                AdvisorIndex = 0;
                PyrosCasted = 0;
                CheckTimer = 1000;
                EventStarted = false;
                InGravityLapse = false;
                ChainPyros = false;

                me->RemoveAurasDueToSpell(SPELL_SHOCK_BARRIER);
                me->RemoveAurasDueToSpell(SPELL_FULLPOWER);
                me->RemoveAurasDueToSpell(SPELL_NETHER_VAPOR);

                // IMPORTANT: must stay REACT_AGGRESSIVE. The core only calls MoveInLineOfSight() for aggressive
                // creatures, and that hook is what starts the encounter when the raid walks up to Kael'thas.
                // He cannot be attacked in phases 1-3 anyway (UNIT_FLAG_NON_ATTACKABLE) and MoveInLineOfSight
                // is overridden so he never auto-aggroes on his own.
                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);

                if (instance)
                {
                    instance->SetData(DATA_KAEL_PHASE, 0);
                    if (instance->GetData(DATA_KAELTHASEVENT) != DONE)
                        instance->SetData(DATA_KAELTHASEVENT, NOT_STARTED);

                    if (wasStarted)
                        PrepareAdvisors();
                }
            }

            void PrepareAdvisors()
            {
                LoadAdvisorGuids();

                for (uint8 i = 0; i < MAX_ADVISORS; ++i)
                {
                    Creature* advisor = Unit::GetCreature(*me, m_auiAdvisorGuid[i]);
                    if (!advisor)
                        continue;

                    advisorbase_ai* ai = advisor->AI() ? CAST_AI(advisorbase_ai, advisor->AI()) : NULL;
                    if (ai)
                        ai->Unlocked = false;

                    advisor->setFaction(me->getFaction());

                    if (!advisor->isAlive())
                    {
                        advisor->Respawn(true);         // Reset() of the advisor puts it back in its locked state
                        continue;
                    }

                    if (ai)
                        ai->FullReset();
                    else
                        advisor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                }
            }

            // Full reset of the encounter (wipe / everybody left).
            void ResetEncounter()
            {
                EnterEvadeMode();
                if (EventStarted || Phase)
                    Reset();
            }

            // ---------------------------------------------------------------- start

            void StartEvent()
            {
                if (EventStarted || !instance)
                    return;

                EventStarted = true;
                LoadAdvisorGuids();

                if (!m_auiAdvisorGuid[0] || !m_auiAdvisorGuid[1] || !m_auiAdvisorGuid[2] || !m_auiAdvisorGuid[3])
                {
                    sLog->outError(LOG_FILTER_TSCR, "Kael'Thas One or more advisors missing, Skipping Phases 1-3");

                    instance->SetData(DATA_KAELTHASEVENT, IN_PROGRESS);
                    BeginPhase4();
                    return;
                }

                instance->SetData(DATA_KAELTHASEVENT, IN_PROGRESS);
                SetPhase(1);

                PrepareAdvisors();

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                DoZoneInCombat(me, 150.0f);

                Talk(SAY_INTRO);

                PhaseSubphase = 0;
                AdvisorIndex = 0;
                Phase_Timer = TIME_PHASE_1_INTRO;
            }

            void MoveInLineOfSight(Unit* who)
            {
                if (!who || who->GetTypeId() != TYPEID_PLAYER)
                    return;

                Player* player = who->ToPlayer();
                if (!player || !player->isAlive() || player->isGameMaster())
                    return;

                if (!me->IsWithinDistInMap(who, KAEL_VISIBLE_RANGE) || !me->IsWithinLOSInMap(who))
                    return;

                if (!EventStarted)
                {
                    if (instance && instance->GetData(DATA_KAELTHASEVENT) != DONE)
                        StartEvent();
                    return;
                }

                if (Phase >= 1 && Phase < 4)
                {
                    who->SetInCombatWith(me);
                    me->AddThreat(who, 0.0f);
                }
                else if (Phase >= 4 && !me->GetVictim())
                {
                    who->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);
                    AttackStart(who);
                }
            }

            void EnterCombat(Unit* /*who*/)
            {
                if (!EventStarted && instance && instance->GetData(DATA_KAELTHASEVENT) != DONE)
                    StartEvent();
            }

            void KilledUnit(Unit* victim)
            {
                if (victim && victim->GetTypeId() == TYPEID_PLAYER)
                    Talk(SAY_SLAY);
            }

            void JustSummoned(Creature* summoned)
            {
                switch (summoned->GetEntry())
                {
                    case NPC_PHOENIX:
                    {
                        summons.Summon(summoned);
                        if (Unit* target = PickRaidTarget())
                            summoned->AI()->AttackStart(target);
                        break;
                    }
                    case NPC_FLAME_STRIKE:
                        summons.Summon(summoned);
                        break;
                    default:
                    {
                        // one of the 7 legendary weapons
                        summons.Summon(summoned);
                        if (summoned->GetEntry() >= NPC_WEAPON_FIRST && summoned->GetEntry() <= NPC_WEAPON_LAST)
                        {
                            if (Unit* target = PickRaidTarget())
                                summoned->AI()->AttackStart(target);
                        }
                        break;
                    }
                }
            }

            void SummonedCreatureDespawn(Creature* summon)
            {
                summons.Despawn(summon);
            }

            void JustDied(Unit* /*killer*/)
            {
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);

                Talk(SAY_DEATH);

                events.Reset();
                summons.DespawnAll();
                EndGravityLapse();
                InGravityLapse = false;

                if (instance)
                {
                    SetPhase(7);        // advisors may die for real from now on
                    instance->SetData(DATA_KAELTHASEVENT, DONE);
                }

                for (uint8 i = 0; i < MAX_ADVISORS; ++i)
                {
                    if (Unit* advisor = Unit::GetUnit(*me, m_auiAdvisorGuid[i]))
                        if (advisor->isAlive())
                            advisor->Kill(advisor);
                }
            }

            // ---------------------------------------------------------------- phase 1 - 3

            bool CheckWipe()
            {
                std::list<Player*> players;
                GetRaidPlayers(players, true);
                if (players.empty())
                {
                    ResetEncounter();
                    return true;
                }
                return false;
            }

            void UnleashAdvisor(uint32 index)
            {
                Creature* advisor = Unit::GetCreature(*me, m_auiAdvisorGuid[index]);
                if (!advisor)
                    return;

                if (advisorbase_ai* ai = GetAdvisorAI(index))
                    ai->Unlocked = true;

                advisor->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                advisor->setFaction(me->getFaction());

                if (Unit* target = PickRaidTarget())
                    advisor->AI()->AttackStart(target);
            }

            void UpdatePhase1(const uint32 diff)
            {
                switch (PhaseSubphase)
                {
                    // wait until the opening monologue is over
                    case 0:
                        if (Phase_Timer <= diff)
                            PhaseSubphase = 1;
                        else
                            Phase_Timer -= diff;
                        break;

                    // announce the next advisor
                    case 1:
                        Talk(AdvisorIntroText[AdvisorIndex]);
                        Phase_Timer = AdvisorIntroDelay[AdvisorIndex];
                        PhaseSubphase = 2;
                        break;

                    // release the advisor
                    case 2:
                        if (Phase_Timer <= diff)
                        {
                            UnleashAdvisor(AdvisorIndex);
                            PhaseSubphase = 3;
                        }
                        else
                            Phase_Timer -= diff;
                        break;

                    // wait until it is (fake) dead
                    case 3:
                        if (IsAdvisorDown(AdvisorIndex))
                        {
                            ++AdvisorIndex;
                            if (AdvisorIndex >= MAX_ADVISORS)
                                BeginPhase2();
                            else
                                PhaseSubphase = 1;
                        }
                        break;
                }
            }

            void BeginPhase2()
            {
                SetPhase(2);
                Talk(SAY_PHASE2_WEAPON);

                PhaseSubphase = 0;
                Phase_Timer = TIME_PHASE_2_START;
                DoCast(me, SPELL_SUMMON_WEAPONS);
            }

            void UpdatePhase2(const uint32 diff)
            {
                if (PhaseSubphase == 0)
                {
                    if (Phase_Timer <= diff)
                    {
                        me->InterruptNonMeleeSpells(false);

                        for (uint8 i = 0; i < 7; ++i)
                            DoCast(me, SummonWeaponSpells[i], true);

                        PhaseSubphase = 1;
                        Phase_Timer = TIME_PHASE_2_3;
                    }
                    else
                        Phase_Timer -= diff;
                }
                else
                {
                    if (Phase_Timer <= diff)
                        BeginPhase3();
                    else
                        Phase_Timer -= diff;
                }
            }

            void BeginPhase3()
            {
                SetPhase(3);
                Talk(SAY_PHASE3_ADVANCE);

                Unit* target = PickRaidTarget();
                for (uint8 i = 0; i < MAX_ADVISORS; ++i)
                {
                    if (advisorbase_ai* ai = GetAdvisorAI(i))
                        ai->Revive(target);
                    else
                        sLog->outError(LOG_FILTER_TSCR, "SD2: Kael'Thas Advisor %u does not exist. Possibly despawned? Incorrectly Killed?", uint32(i));
                }

                PhaseSubphase = 0;
                Phase_Timer = TIME_PHASE_3_4;
            }

            void UpdatePhase3(const uint32 diff)
            {
                if (Phase_Timer <= diff)
                    BeginPhase4();
                else
                    Phase_Timer -= diff;
            }

            // ---------------------------------------------------------------- phase 4 (Kael'thas joins)

            void BeginPhase4()
            {
                SetPhase(4);
                Talk(SAY_PHASE4_INTRO2);

                events.Reset();
                ChainPyros = false;

                // Sometimes people can collect Aggro in Phase 1-3. Reset threat before releasing Kael.
                if (!me->getThreatManager().isThreatListEmpty())
                    DoResetThreat();

                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                me->SetReactState(REACT_AGGRESSIVE);

                DoZoneInCombat(me, 150.0f);

                if (Unit* target = PickRaidTarget())
                    AttackStart(target);

                ScheduleBattleEvents(0);
                events.ScheduleEvent(EVENT_KAEL_PHOENIX, 50000);
                events.ScheduleEvent(EVENT_KAEL_SHOCK_BARRIER, 60000);
            }

            void ScheduleBattleEvents(uint32 extraDelay)
            {
                events.ScheduleEvent(EVENT_KAEL_FIREBALL, extraDelay + urand(5000, 15000));
                events.ScheduleEvent(EVENT_KAEL_ARCANE_DISRUPTION, extraDelay + 45000);
                events.ScheduleEvent(EVENT_KAEL_FLAME_STRIKE, extraDelay + 30000);
                events.ScheduleEvent(EVENT_KAEL_MIND_CONTROL, extraDelay + 40000);
            }

            void CancelBattleEvents()
            {
                events.CancelEvent(EVENT_KAEL_FIREBALL);
                events.CancelEvent(EVENT_KAEL_ARCANE_DISRUPTION);
                events.CancelEvent(EVENT_KAEL_FLAME_STRIKE);
                events.CancelEvent(EVENT_KAEL_MIND_CONTROL);
                events.CancelEvent(EVENT_KAEL_PYROBLAST);
            }

            // ---------------------------------------------------------------- phase 5 / 6

            void StartPhase5()
            {
                SetPhase(5);
                events.Reset();
                ChainPyros = false;

                Talk(SAY_PHASE5_NUTS);

                me->InterruptNonMeleeSpells(false);
                me->StopMoving();
                me->GetMotionMaster()->Clear();
                me->GetMotionMaster()->MoveIdle();
                me->SetPosition(afGravityPos[0], afGravityPos[1], afGravityPos[2], 0);
                me->MonsterMoveWithSpeed(afGravityPos[0], afGravityPos[1], afGravityPos[2], 1);

                DoCast(me, SPELL_FULLPOWER);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);

                Phase_Timer = TIME_PHASE_5;
            }

            void BeginPhase6()
            {
                me->InterruptNonMeleeSpells(false);
                me->RemoveAurasDueToSpell(SPELL_FULLPOWER);

                DoCast(me, SPELL_EXPLODE);

                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                SetPhase(6);

                if (Unit* victim = me->GetVictim())
                    AttackStart(victim);

                events.Reset();
                ScheduleBattleEvents(2000);
                events.ScheduleEvent(EVENT_KAEL_PHOENIX, 30000);
                events.ScheduleEvent(EVENT_KAEL_GRAVITY_1, 20000);
            }

            // Removes flight/debuffs from everybody. Safe to call any time.
            void EndGravityLapse()
            {
                if (!GravityFlightApplied)
                    return;

                GravityFlightApplied = false;

                std::list<Player*> players;
                GetRaidPlayers(players, false);
                for (std::list<Player*>::iterator itr = players.begin(); itr != players.end(); ++itr)
                {
                    Player* unit = *itr;
                    unit->RemoveAurasDueToSpell(SPELL_GRAVITY_LAPSE);
                    unit->RemoveAurasDueToSpell(SPELL_GRAVITY_LAPSE_AURA);

                    //Using packet workaround
                    WorldPacket data(SMSG_MOVE_UNSET_CAN_FLY, 12);
                    data.append(unit->GetPackGUID());
                    data << uint32(0);
                    unit->SendMessageToSet(&data, true);
                }
            }

            void CastPhoenix()
            {
                Talk(SAY_SUMMON_PHOENIX);
                DoCast(me, SPELL_PHOENIX_ANIMATION);
            }

            void DoMindControl()
            {
                bool cast = false;

                for (uint32 i = 0; i < 3; ++i)
                {
                    // position 1: never the main tank; negative aura id: only targets which are not yet controlled
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 1, 100.0f, true, -int32(SPELL_MIND_CONTROL)))
                    {
                        DoCast(target, SPELL_MIND_CONTROL, true);
                        cast = true;
                    }
                }

                if (cast)
                    Talk(SAY_MINDCONTROL);
            }

            void HandleEvent(uint32 eventId)
            {
                switch (eventId)
                {
                    case EVENT_KAEL_FIREBALL:
                    {
                        if (Unit* victim = me->GetVictim())
                        {
                            int32 dmg = 20000 + urand(0, 5000);
                            me->CastCustomSpell(victim, SPELL_FIREBALL, &dmg, 0, 0, false);
                        }
                        events.ScheduleEvent(EVENT_KAEL_FIREBALL, urand(5000, 15000));
                        break;
                    }
                    case EVENT_KAEL_ARCANE_DISRUPTION:
                        DoCastVictim(SPELL_ARCANE_DISRUPTION, true);
                        events.ScheduleEvent(EVENT_KAEL_ARCANE_DISRUPTION, 60000);
                        break;
                    case EVENT_KAEL_FLAME_STRIKE:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0))
                            DoCast(target, SPELL_FLAME_STRIKE);
                        events.ScheduleEvent(EVENT_KAEL_FLAME_STRIKE, 30000);
                        break;
                    case EVENT_KAEL_MIND_CONTROL:
                        DoMindControl();
                        events.ScheduleEvent(EVENT_KAEL_MIND_CONTROL, 60000);
                        break;
                    case EVENT_KAEL_PHOENIX:
                        CastPhoenix();
                        events.ScheduleEvent(EVENT_KAEL_PHOENIX, 60000);
                        break;
                    case EVENT_KAEL_SHOCK_BARRIER:
                        DoCast(me, SPELL_SHOCK_BARRIER);
                        if (InGravityLapse)
                            events.ScheduleEvent(EVENT_KAEL_SHOCK_BARRIER, 20000);
                        else
                        {
                            // Shock Barrier is followed by three Pyroblasts and then Arcane Disruption
                            ChainPyros = true;
                            PyrosCasted = 0;
                            CancelBattleEvents();
                            events.ScheduleEvent(EVENT_KAEL_PYROBLAST, 500);
                            events.ScheduleEvent(EVENT_KAEL_SHOCK_BARRIER, 60000);
                        }
                        break;
                    case EVENT_KAEL_PYROBLAST:
                        if (PyrosCasted < 3)
                        {
                            DoCastVictim(SPELL_PYROBLAST);
                            ++PyrosCasted;
                            events.ScheduleEvent(EVENT_KAEL_PYROBLAST, 200);
                        }
                        else
                        {
                            ChainPyros = false;
                            DoCastVictim(SPELL_ARCANE_DISRUPTION, true);
                            events.ScheduleEvent(EVENT_KAEL_FIREBALL, 2500);
                            events.ScheduleEvent(EVENT_KAEL_ARCANE_DISRUPTION, 60000);
                            events.ScheduleEvent(EVENT_KAEL_FLAME_STRIKE, 15000);
                            events.ScheduleEvent(EVENT_KAEL_MIND_CONTROL, 30000);
                        }
                        break;
                    case EVENT_KAEL_NETHER_BEAM:
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0))
                            DoCast(target, SPELL_NETHER_BEAM);
                        events.ScheduleEvent(EVENT_KAEL_NETHER_BEAM, 4000);
                        break;

                    // ---- Gravity Lapse
                    case EVENT_KAEL_GRAVITY_1:
                    {
                        // 1) Kael'thas will portal the whole raid right into his body
                        me->StopMoving();
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveIdle();
                        me->SetPosition(afGravityPos[0], afGravityPos[1], afGravityPos[2], 0);
                        me->MonsterMoveWithSpeed(afGravityPos[0], afGravityPos[1], afGravityPos[2], 0);

                        std::list<Player*> players;
                        GetRaidPlayers(players, true);
                        for (std::list<Player*>::iterator itr = players.begin(); itr != players.end(); ++itr)
                            DoTeleportPlayer(*itr, afGravityPos[0], afGravityPos[1], afGravityPos[2], (*itr)->GetOrientation());

                        InGravityLapse = true;
                        ChainPyros = false;
                        CancelBattleEvents();
                        events.CancelEvent(EVENT_KAEL_SHOCK_BARRIER);

                        events.ScheduleEvent(EVENT_KAEL_GRAVITY_2, 500);
                        events.ScheduleEvent(EVENT_KAEL_SHOCK_BARRIER, 1000);
                        events.ScheduleEvent(EVENT_KAEL_NETHER_BEAM, 5000);
                        break;
                    }
                    case EVENT_KAEL_GRAVITY_2:
                    {
                        Talk(SAY_GRAVITYLAPSE);

                        // 2) At that point he will put a Gravity Lapse debuff on everyone
                        std::list<Player*> players;
                        GetRaidPlayers(players, true);
                        for (std::list<Player*>::iterator itr = players.begin(); itr != players.end(); ++itr)
                        {
                            Player* unit = *itr;

                            DoCast(unit, SPELL_KNOCKBACK, true);
                            //Gravity lapse - needs an exception in Spell system to work
                            unit->CastSpell(unit, SPELL_GRAVITY_LAPSE, true, 0, 0, me->GetGUID());
                            unit->CastSpell(unit, SPELL_GRAVITY_LAPSE_AURA, true, 0, 0, me->GetGUID());

                            //Using packet workaround
                            WorldPacket data(SMSG_MOVE_SET_CAN_FLY, 12);
                            data.append(unit->GetPackGUID());
                            data << uint32(0);
                            unit->SendMessageToSet(&data, true);
                        }
                        GravityFlightApplied = true;

                        events.ScheduleEvent(EVENT_KAEL_GRAVITY_3, 10000);
                        break;
                    }
                    case EVENT_KAEL_GRAVITY_3:
                        //Cast nether vapor aura on self
                        me->InterruptNonMeleeSpells(false);
                        DoCast(me, SPELL_NETHER_VAPOR);
                        events.ScheduleEvent(EVENT_KAEL_GRAVITY_4, 20000);
                        break;
                    case EVENT_KAEL_GRAVITY_4:
                        //Remove flight
                        EndGravityLapse();

                        me->RemoveAurasDueToSpell(SPELL_NETHER_VAPOR);
                        InGravityLapse = false;

                        events.CancelEvent(EVENT_KAEL_NETHER_BEAM);
                        events.CancelEvent(EVENT_KAEL_SHOCK_BARRIER);
                        ScheduleBattleEvents(3000);
                        events.ScheduleEvent(EVENT_KAEL_GRAVITY_1, 60000);

                        if (Unit* victim = me->GetVictim())
                            AttackStart(victim);
                        break;
                    default:
                        break;
                }
            }

            // ---------------------------------------------------------------- main loop

            void UpdateAI(const uint32 diff)
            {
                if (!Phase)
                    return;

                // phases 1-3: scripted sequence, Kael'thas is untargetable and has no real victim
                if (Phase < 4)
                {
                    if (CheckTimer <= diff)
                    {
                        CheckTimer = 1000;
                        if (CheckWipe())
                            return;
                    }
                    else
                        CheckTimer -= diff;

                    switch (Phase)
                    {
                        case 1: UpdatePhase1(diff); break;
                        case 2: UpdatePhase2(diff); break;
                        case 3: UpdatePhase3(diff); break;
                    }
                    return;
                }

                // phase 5: the "power up" before the explosion
                if (Phase == 5)
                {
                    if (Phase_Timer <= diff)
                        BeginPhase6();
                    else
                        Phase_Timer -= diff;
                    return;
                }

                //Return since we have no target
                if (!UpdateVictim())
                    return;

                if (Phase == 4 && HealthBelowPct(50))
                {
                    StartPhase5();
                    return;
                }

                events.Update(diff);

                if (me->IsNonMeleeSpellCasted(false))
                    return;

                if (uint32 eventId = events.ExecuteEvent())
                    HandleEvent(eventId);

                if (!InGravityLapse)
                    DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_kaelthasAI(creature);
        }
};

//Thaladred the Darkener AI
class boss_thaladred_the_darkener : public CreatureScript
{
    public:

        boss_thaladred_the_darkener()
            : CreatureScript("boss_thaladred_the_darkener")
        {
        }
        struct boss_thaladred_the_darkenerAI : public advisorbase_ai
        {
            boss_thaladred_the_darkenerAI(Creature* creature) : advisorbase_ai(creature) {}

            uint32 Gaze_Timer;
            uint32 Silence_Timer;
            uint32 PsychicBlow_Timer;

            void Reset()
            {
                Gaze_Timer = 100;
                Silence_Timer = 20000;
                PsychicBlow_Timer = 10000;

                advisorbase_ai::Reset();
            }

            void EnterCombat(Unit* who)
            {
                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                    return;

                if (!who || FakeDeath)
                    return;

                Talk(SAY_THALADRED_AGGRO);
                me->AddThreat(who, 5000000.0f);
            }

            void JustDied(Unit* /*killer*/)
            {
                if (instance && instance->GetData(DATA_KAEL_PHASE) == 3)
                    Talk(SAY_THALADRED_DEATH);
            }

            void UpdateAI(const uint32 diff)
            {
                advisorbase_ai::UpdateAI(diff);

                //Faking death, don't do anything
                if (FakeDeath)
                    return;

                //Return since we have no target
                if (!UpdateVictim())
                    return;

                //Gaze_Timer
                if (Gaze_Timer <= diff)
                {
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0))
                    {
                        DoResetThreat();
                        me->AddThreat(target, 5000000.0f);
                        Talk(EMOTE_THALADRED_GAZE, target->GetGUID());
                    }
                    Gaze_Timer = 8500;
                }
                else
                    Gaze_Timer -= diff;

                //Silence_Timer
                if (Silence_Timer <= diff)
                {
                    DoCastVictim(SPELL_SILENCE);
                    Silence_Timer = 20000;
                }
                else
                    Silence_Timer -= diff;

                //PsychicBlow_Timer
                if (PsychicBlow_Timer <= diff)
                {
                    DoCastVictim(SPELL_PSYCHIC_BLOW);
                    PsychicBlow_Timer = 20000+rand()%5000;
                }
                else
                    PsychicBlow_Timer -= diff;

                DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_thaladred_the_darkenerAI(creature);
        }
};

//Lord Sanguinar AI
class boss_lord_sanguinar : public CreatureScript
{
    public:

        boss_lord_sanguinar()
            : CreatureScript("boss_lord_sanguinar")
        {
        }
        struct boss_lord_sanguinarAI : public advisorbase_ai
        {
            boss_lord_sanguinarAI(Creature* creature) : advisorbase_ai(creature) {}

            uint32 Fear_Timer;

            void Reset()
            {
                Fear_Timer = 20000;
                advisorbase_ai::Reset();
            }

            void EnterCombat(Unit* who)
            {
                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                    return;

                if (!who || FakeDeath)
                    return;

                Talk(SAY_SANGUINAR_AGGRO);
            }

            void JustDied(Unit* /*killer*/)
            {
                if (instance && instance->GetData(DATA_KAEL_PHASE) == 3)
                    Talk(SAY_SANGUINAR_DEATH);
            }

            void UpdateAI(const uint32 diff)
            {
                advisorbase_ai::UpdateAI(diff);

                //Faking death, don't do anything
                if (FakeDeath)
                    return;

                //Return since we have no target
                if (!UpdateVictim())
                    return;

                //Fear_Timer
                if (Fear_Timer <= diff)
                {
                    DoCastVictim(SPELL_BELLOWING_ROAR);
                    Fear_Timer = 25000+rand()%10000;                //approximately every 30 seconds
                }
                else
                    Fear_Timer -= diff;

                DoMeleeAttackIfReady();
            }
        };
        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_lord_sanguinarAI(creature);
        }
};
//Grand Astromancer Capernian AI
class boss_grand_astromancer_capernian : public CreatureScript
{
    public:

        boss_grand_astromancer_capernian()
            : CreatureScript("boss_grand_astromancer_capernian")
        {
        }
        struct boss_grand_astromancer_capernianAI : public advisorbase_ai
        {
            boss_grand_astromancer_capernianAI(Creature* creature) : advisorbase_ai(creature) {}

            uint32 Fireball_Timer;
            uint32 Conflagration_Timer;
            uint32 ArcaneExplosion_Timer;
            uint32 Yell_Timer;
            bool Yell;

            void Reset()
            {
                Fireball_Timer = 2000;
                Conflagration_Timer = 20000;
                ArcaneExplosion_Timer = 5000;
                Yell_Timer = 2000;
                Yell = false;

                advisorbase_ai::Reset();
            }

            void JustDied(Unit* /*killer*/)
            {
                if (instance && instance->GetData(DATA_KAEL_PHASE) == 3)
                    Talk(SAY_CAPERNIAN_DEATH);
            }

            void AttackStart(Unit* who)
            {
                if (!who || FakeDeath || me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                    return;

                if (me->Attack(who, true))
                {
                    me->AddThreat(who, 0.0f);
                    me->SetInCombatWith(who);
                    who->SetInCombatWith(me);

                    me->GetMotionMaster()->MoveChase(who, CAPERNIAN_DISTANCE);
                }
            }

            void EnterCombat(Unit* who)
            {
                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                    return;

                if (!who || FakeDeath)
                    return;
            }

            void UpdateAI(const uint32 diff)
            {
                advisorbase_ai::UpdateAI(diff);

                //Faking Death, don't do anything
                if (FakeDeath)
                    return;

                //Return since we have no target
                if (!UpdateVictim())
                    return;

                //Yell_Timer
                if (!Yell)
                {
                    if (Yell_Timer <= diff)
                    {
                        Talk(SAY_CAPERNIAN_AGGRO);
                        Yell = true;
                    }
                    else
                        Yell_Timer -= diff;
                }

                //Fireball_Timer
                if (Fireball_Timer <= diff)
                {
                    DoCastVictim(SPELL_CAPERNIAN_FIREBALL);
                    Fireball_Timer = 4000;
                }
                else
                    Fireball_Timer -= diff;

                //Conflagration_Timer
                if (Conflagration_Timer <= diff)
                {
                    Unit* target = NULL;
                    target = SelectTarget(SELECT_TARGET_RANDOM, 0);

                    if (target && me->IsWithinDistInMap(target, 30))
                        DoCast(target, SPELL_CONFLAGRATION);
                    else
                        DoCastVictim(SPELL_CONFLAGRATION);

                    Conflagration_Timer = 10000+rand()%5000;
                }
                else
                    Conflagration_Timer -= diff;

                //ArcaneExplosion_Timer
                if (ArcaneExplosion_Timer <= diff)
                {
                    bool InMeleeRange = false;
                    Unit* target = NULL;
                    ThreatContainer::StorageType const &threatlist = me->getThreatManager().getThreatList();
                    for (ThreatContainer::StorageType::const_iterator i = threatlist.begin(); i!= threatlist.end(); ++i)
                    {
                        Unit* unit = Unit::GetUnit(*me, (*i)->getUnitGuid());
                                                                    //if in melee range
                        if (unit && unit->IsWithinDistInMap(me, 5))
                        {
                            InMeleeRange = true;
                            target = unit;
                            break;
                        }
                    }

                    if (InMeleeRange)
                        DoCast(target, SPELL_ARCANE_EXPLOSION);

                    ArcaneExplosion_Timer = 4000+rand()%2000;
                }
                else
                    ArcaneExplosion_Timer -= diff;

                //Do NOT deal any melee damage.
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_grand_astromancer_capernianAI(creature);
        }
};

//Master Engineer Telonicus AI
class boss_master_engineer_telonicus : public CreatureScript
{
    public:

        boss_master_engineer_telonicus()
            : CreatureScript("boss_master_engineer_telonicus")
        {
        }
        struct boss_master_engineer_telonicusAI : public advisorbase_ai
        {
            boss_master_engineer_telonicusAI(Creature* creature) : advisorbase_ai(creature) {}

            uint32 Bomb_Timer;
            uint32 RemoteToy_Timer;

            void Reset()
            {
                Bomb_Timer = 10000;
                RemoteToy_Timer = 5000;

                advisorbase_ai::Reset();
            }

            void JustDied(Unit* /*killer*/)
            {
                if (instance && instance->GetData(DATA_KAEL_PHASE) == 3)
                    Talk(SAY_TELONICUS_DEATH);
            }

            void EnterCombat(Unit* who)
            {
                if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE))
                    return;

                if (!who || FakeDeath)
                    return;

                Talk(SAY_TELONICUS_AGGRO);
            }

            void UpdateAI(const uint32 diff)
            {
                advisorbase_ai::UpdateAI(diff);

                //Faking Death, do nothing
                if (FakeDeath)
                    return;

                //Return since we have no target
                if (!UpdateVictim())
                    return;

                //Bomb_Timer
                if (Bomb_Timer <= diff)
                {
                    DoCastVictim(SPELL_BOMB);
                    Bomb_Timer = 25000;
                }
                else
                    Bomb_Timer -= diff;

                //RemoteToy_Timer
                if (RemoteToy_Timer <= diff)
                {
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0))
                        DoCast(target, SPELL_REMOTE_TOY);

                    RemoteToy_Timer = 10000+rand()%5000;
                }
                else
                    RemoteToy_Timer -= diff;

                DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_master_engineer_telonicusAI(creature);
        }
};

//Flame Strike AI
class mob_kael_flamestrike : public CreatureScript
{
    public:

        mob_kael_flamestrike()
            : CreatureScript("mob_kael_flamestrike")
        {
        }
        struct mob_kael_flamestrikeAI : public Scripted_NoMovementAI
        {
            mob_kael_flamestrikeAI(Creature* creature) : Scripted_NoMovementAI(creature) {}

            uint32 Timer;
            bool Casting;
            bool KillSelf;

            void Reset()
            {
                Timer = 5000;
                Casting = false;
                KillSelf = false;

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                me->setFaction(14);
            }

            void MoveInLineOfSight(Unit* /*who*/) {}

            void EnterCombat(Unit* /*who*/) {}

            void UpdateAI(const uint32 diff)
            {
                if (!Casting)
                {
                    DoCast(me, SPELL_FLAME_STRIKE_VIS);
                    Casting = true;
                }

                //Timer
                if (Timer <= diff)
                {
                    if (!KillSelf)
                    {
                        me->InterruptNonMeleeSpells(false);
                        DoCast(me, SPELL_FLAME_STRIKE_DMG);
                        KillSelf = true;
                        Timer = 1000;
                    }
                    else
                    {
                        me->DespawnOrUnsummon();
                        Timer = 60000;
                    }
                }
                else
                    Timer -= diff;
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_kael_flamestrikeAI(creature);
        }
};

//Phoenix AI
class mob_phoenix_tk : public CreatureScript
{
    public:

        mob_phoenix_tk()
            : CreatureScript("mob_phoenix_tk")
        {
        }
        struct mob_phoenix_tkAI : public ScriptedAI
        {
            mob_phoenix_tkAI(Creature* creature) : ScriptedAI(creature)
            {
                instance = creature->GetInstanceScript();
            }

            InstanceScript* instance;
            uint32 Cycle_Timer;

            void Reset()
            {
                Cycle_Timer = 2000;
                DoCast(me, SPELL_BURN, true);
            }

            void JustDied(Unit* /*killer*/)
            {
                // explodes when it dies, then leaves an egg that hatches again unless it is killed
                DoCast(me, SPELL_EMBER_BLAST, true);
                me->SummonCreature(NPC_PHOENIX_EGG, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 16000);
            }

            void UpdateAI(const uint32 diff)
            {
                // encounter over / reset: nobody will clean us up (we are summoned by the egg after a rebirth)
                if (instance && instance->GetData(DATA_KAELTHASEVENT) != IN_PROGRESS)
                {
                    me->DespawnOrUnsummon();
                    return;
                }

                if (!UpdateVictim())
                    return;

                if (Cycle_Timer <= diff)
                {
                    //spell Burn should possible do this, but it doesn't, so do this for now.
                    uint32 dmg = urand(4500, 5500);
                    if (me->GetHealth() > dmg)
                        me->ModifyHealth(-int32(dmg));
                    Cycle_Timer = 2000;
                }
                else
                    Cycle_Timer -= diff;

                DoMeleeAttackIfReady();
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_phoenix_tkAI(creature);
        }
};

//Phoenix Egg AI
class mob_phoenix_egg_tk : public CreatureScript
{
    public:

        mob_phoenix_egg_tk()
            : CreatureScript("mob_phoenix_egg_tk")
        {
        }
        struct mob_phoenix_egg_tkAI : public ScriptedAI
        {
            mob_phoenix_egg_tkAI(Creature* creature) : ScriptedAI(creature)
            {
                instance = creature->GetInstanceScript();
            }

            InstanceScript* instance;
            uint32 Rebirth_Timer;

            void Reset()
            {
                Rebirth_Timer = 15000;
            }

            //ignore any
            void MoveInLineOfSight(Unit* /*who*/) {}

            void AttackStart(Unit* who)
            {
                if (me->Attack(who, false))
                {
                    me->SetInCombatWith(who);
                    who->SetInCombatWith(me);

                    DoStartNoMovement(who);
                }
            }

            void JustSummoned(Creature* summoned)
            {
                // NOTE: the old code did AddThreat(me->GetVictim()) - the egg never has a victim -> NULL crash.
                summoned->CastSpell(summoned, SPELL_REBIRTH, false);

                if (Player* target = GetRandomRaidPlayer(me))
                    summoned->AI()->AttackStart(target);
            }

            void UpdateAI(const uint32 diff)
            {
                if (instance && instance->GetData(DATA_KAELTHASEVENT) != IN_PROGRESS)
                {
                    me->DespawnOrUnsummon();
                    return;
                }

                if (!Rebirth_Timer)
                    return;

                if (Rebirth_Timer <= diff)
                {
                    me->SummonCreature(NPC_PHOENIX, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_CORPSE_DESPAWN, 5000);
                    Rebirth_Timer = 0;
                    me->DespawnOrUnsummon(1000);
                }
                else
                    Rebirth_Timer -= diff;
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_phoenix_egg_tkAI(creature);
        }
};

void AddSC_boss_kaelthas()
{
    new boss_kaelthas();
    new boss_thaladred_the_darkener();
    new boss_lord_sanguinar();
    new boss_grand_astromancer_capernian();
    new boss_master_engineer_telonicus();
    new mob_kael_flamestrike();
    new mob_phoenix_tk();
    new mob_phoenix_egg_tk();
}
