#include "ScriptPCH.h"
#include "well_of_eternity.h"
#include "woe_debuglog.h"
#include "Group.h"

enum ScriptedTextMannoroth
{
    SAY_MANNOROTH_AGGRO     = 0,
    SAY_MANNOROTH_DEATH     = 1,
    SAY_MANNOROTH_SARGERAS  = 3,
    SAY_MANNOROTH_SWORD     = 4,
    SAY_MANNOROTH_VAROTHEN  = 5,
    SAY_MANNOROTH_EVENT     = 6,
    SAY_MANNOROTH_KILL      = 7,
    SAY_MANNOROTH_SPELL     = 8,

    SAY_VAROTHEN_AGGRO      = 0,
    SAY_VAROTHEN_DEATH      = 1,
    SAY_VAROTHEN_KILL       = 2,
};

enum Spells
{
    // Mannoroth
    SPELL_FEL_FIRESTORM             = 103888,
    SPELL_FEL_FIRESTORM_SUMMON      = 103889,
    SPELL_FEL_FLAMES_AURA           = 103892,
    SPELL_FEL_FLAMES_DMG            = 103891,
    SPELL_FELBLADE                  = 103966,
    SPELL_FELBURN                   = 103972,
    SPELL_EMBEDDED_BLADE_1          = 104820,
    SPELL_EMBEDDED_BLADE_2          = 109542,
    SPELL_EMBEDDED_BLADE_DUMMY      = 104823,
    SPELL_FEL_FIRE_NOVA             = 105093,
    SPELL_NETHER_PORTAL             = 104625,
    SPELL_NETHER_TEAR               = 105041,
    SPELL_FEL_DRAIN                 = 104961,
    SPELL_SUMMON_FELHOUND_AURA      = 105053,
    SPELL_SUMMON_FELHOUND           = 105054,
    SPELL_SUMMON_FELGUARD_AURA      = 105057,
    SPELL_SUMMON_FELGUARD           = 105058,
    SPELL_SUMMON_DEVASTATOR_AURA    = 105061,
    SPELL_SUMMON_DEVASTATOR         = 105059,
    SPELL_INFERNAL                  = 105141,
    SPELL_INFERNAL_MISSILE          = 105145,

    // Captain Varo'then
    SPELL_MAGNISTRIKE               = 103669,

    // Doomguard Debilitator
    SPELL_DEBILITATING_FLAY         = 104678,

    SPELL_COMPLETE_ENCOUNTER        = 105576,

    // Illidan 2
    SPELL_WATERS_OF_ETERNITY        = 103952,
    SPELL_TAUNT                     = 104461,
    SPELL_DEMON_RUSH                = 104205,
    SPELL_DARKLANCE                 = 104394,
    SPELL_AURA_OF_IMMOLATION        = 104379,
    SPELL_GIFT_OF_SARGERAS          = 104998,
    SPELL_GIFT_OF_SARGERAS_AOE      = 105009,

    // Tyrande
    SPELL_BLESSING_OF_ELUNE         = 103917,
    SPELL_HAND_OF_ELUNE             = 105072,
    SPELL_WRATH_OF_ELUNE_1          = 105073, // 30k damage
    SPELL_WRATH_OF_ELUNE_2          = 105075, // 300k damage
    SPELL_LUNAR_SHOT_1              = 104214, // 30k damage, single
    SPELL_LUNAR_SHOT_2              = 104313, // 300k damage, single
    SPELL_LUNAR_SHOT_3              = 104688, // 300k damage, aoe
};

enum Events
{
    EVENT_MAGNISTRIKE           = 1,
    EVENT_MANNOROTH_AGGRO       = 2,
    EVENT_FEL_FIRESTORM         = 3,
    EVENT_SUMMON_DEBILITATOR    = 4,
    EVENT_SUMMON_DEBILITATOR_1  = 5,
    EVENT_FELBLADE              = 6,
    EVENT_SUMMON_DEVASTATOR     = 7,
    EVENT_EMBEDDED_BLADE        = 8,
    EVENT_EMBEDDED_BLADE_1      = 9,
    EVENT_DEBILITATING_FLAY     = 10,
    EVENT_CHECK_PLAYERS         = 12,
    EVENT_MANNOROTH_SARGERAS_1  = 13, // Illidan says
    EVENT_MANNOROTH_SARGERAS_2  = 14, // Tyrande says
    EVENT_INFERNAL              = 15, // Tyrande says
    EVENT_GIFT_OF_SARGERAS_1    = 16, // Illidan says
    EVENT_GIFT_OF_SARGERAS_2    = 17, // Tyrande says
    EVENT_GIFT_OF_SARGERAS_3    = 18, // Illidan says
    EVENT_GIFT_OF_SARGERAS_4    = 19, // Tyrande says
    EVENT_GIFT_OF_SARGERAS_5    = 20, // Illidan says
    EVENT_DESPAWN               = 21,
    EVENT_PORTAL_DEMON          = 24, // a random demon steps out of the portal
    EVENT_END_KILL              = 25, // Mannoroth dies in the Well of Eternity
};

#define MANNOROTH_HEALTH        6009000
#define NPC_WOE_PORTAL_STALKER  9100011 // invisible stalker (WoE_all_in_one.sql)

enum Adds
{
    NPC_FEL_FLAMES              = 55502,
    NPC_INFERNAL                = 56036,
    NPC_FELGUARD                = 56002,
    NPC_FELHOUND                = 56001,
    NPC_DOOMGUARD_DEVASTATOR    = 57410,
    NPC_DOOMGUARD_DEBILITATOR   = 55762,
    NPC_VAROTHEN_MAGICAL_BLADE  = 55837,
    NPC_EMBEDDED_BLADE          = 55838,
    NPC_PURPOSE_BUNNY_1         = 45979,
    NPC_PURPOSE_BUNNY_2         = 54020,
};

enum Actions
{
    ACTION_VAROTHEN_DIED    = 1,
    ACTION_DEBILITATING_OFF = 2,
};

enum SecondPass
{
    SAY_MANNOROTH_INTRO     = 2,   // "Varo'then, see that I am not disrupted by this rabble."
    SAY_VAROTHEN_INTRO      = 3,   // "Highguard, to arms! For your Queen! For Azshara!"
    ACTION_BLADE_THROWN     = 3,   // a player threw Varo'then's blade into Mannoroth
    EVENT_FEL_FIRE_NOVA     = 22,
    EVENT_FEL_DRAIN_FINISH  = 23,
};

const Position portalPos = {3338.699951f, -5699.775879f, 13.01f, 3.87f};

const Position varothenPos = {3319.669922f, -5716.470215f, 16.18f, 2.68f};

const Position debilitatorPos[2] =
{
    {3295.439941f, -5687.229980f, 14.19f, 5.74f}, // left dreadlord
    {3324.479980f, -5694.270020f, 13.97f, 3.17f}  // right dreadlord
};

const Position devastatorPos[3] =
{
    {3302.872803f, -5676.763672f, 12.53f, 4.74f},
    {3326.123047f, -5690.420410f, 13.14f, 3.81f},
    {3316.755127f, -5686.553711f, 14.03f, 4.26f}
};

const Position stalkerPos[3] =
{
    {3295.44f, -5687.23f, 14.19f, 5.74213f},
    {3324.48f, -5694.27f, 13.97f, 3.1765f},
    {3339.81f, -5698.5f, 15.5043f, 3.97935f},
};

class boss_mannoroth : public CreatureScript
{
public:
    boss_mannoroth() : CreatureScript("boss_mannoroth") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new boss_mannorothAI(pCreature);
    }

    struct boss_mannorothAI : public BossAI
    {
        boss_mannorothAI(Creature* pCreature) : BossAI(pCreature, DATA_MANNOROTH)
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
            me->setActive(true);
            me->SetReactState(REACT_PASSIVE);
            phase = 0;
            bEnding = false;
            bFinalKill = false;
            portalGUID = 0;
        }

        void InitializeAI()
        {
            if (!instance || static_cast<InstanceMap*>(me->GetMap())->GetScriptId() != sObjectMgr->GetScriptId(WoEScriptName))
                me->IsAIEnabled = false;
            else if (!me->isDead())
                Reset();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            _Reset();

            // the third boss has exactly 6 009 000 health
            me->SetMaxHealth(MANNOROTH_HEALTH);
            me->SetHealth(MANNOROTH_HEALTH);

            phase = 0;
            bEnding = false;
            bFinalKill = false;
            portalGUID = 0;
            portalAdds.clear();
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetReactState(REACT_PASSIVE);
        }

        void EnterEvadeMode()
        {
            // the fight only resets when the whole party is dead
            if (!bEnding)
            {
                Map::PlayerList const& players = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    if (Player* player = itr->getSource())
                        if (player->isAlive() && !player->isGameMaster())
                            return;
            }
            BossAI::EnterEvadeMode();
        }

        void JustReachedHome()
        {
            if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 150.0f))
                pTyrande->AI()->DoAction(7); // ACTION_MANNOROTH_RESET
            if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_2, 150.0f))
                pIllidan->AI()->DoAction(7); // ACTION_MANNOROTH_RESET
        }

        void AttackStart(Unit* who)
        {
            if (!who)
                return;

            me->Attack(who, false);
        }

        void EnterCombat(Unit* attacker)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", attacker ? WoeStr(attacker->GetName()) : "?");
            if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_2, 150.0f))
                pIllidan->AI()->DoAction(6); // ACTION_MANNOROTH_AGGRO

            phase = 0;
            events.ScheduleEvent(EVENT_MANNOROTH_AGGRO, 5000);
            events.ScheduleEvent(EVENT_FEL_FIRESTORM, 20000);
            events.ScheduleEvent(EVENT_FELBLADE, urand(12000, 18000));
            events.ScheduleEvent(EVENT_CHECK_PLAYERS, 3000);

            DoZoneInCombat();
            instance->SetBossState(DATA_MANNOROTH, IN_PROGRESS);
        }

        void KilledUnit(Unit* who)
        {
            if (who && who->GetTypeId() == TYPEID_PLAYER)
                WOE_TALK(SAY_MANNOROTH_KILL);
        }

        // the old blade / Varo'then mechanics are gone from the fight; kept so older scripts can still call in
        void DoAction(const int32 /*action*/)
        { }

        bool AllowAchieve() const
        { return false; }

        void DamageTaken(Unit* /*who*/, uint32 &damage)
        {
            if (bFinalKill)
                return; // the scripted death

            if (bEnding)
            {
                damage = 0;
                return;
            }

            // the killing blow does not kill him: he is dragged into the Well of Eternity and dies there
            if (damage >= me->GetHealth())
            {
                damage = me->GetHealth() - 1;
                bEnding = true;
                events.Reset();
                events.ScheduleEvent(EVENT_DESPAWN, 100); // EVENT_DESPAWN = start of the death sequence
            }
        }

        void MovementInform(uint32 type, uint32 data)
        {
            if (type == POINT_MOTION_TYPE && data == 1 && bEnding && !bFinalKill)
            {
                events.CancelEvent(EVENT_END_KILL);
                events.ScheduleEvent(EVENT_END_KILL, 200);
            }
        }

        // the portal opens at 80%: from now on a random demon steps out of it every 5 seconds
        void OpenPortal()
        {
            WOE_TALK(SAY_MANNOROTH_SARGERAS);
            if (Creature* pStalker = me->SummonCreature(NPC_WOE_PORTAL_STALKER, portalPos, TEMPSUMMON_MANUAL_DESPAWN))
            {
                portalGUID = pStalker->GetGUID();
                pStalker->CastSpell(pStalker, SPELL_NETHER_PORTAL, true);
            }
            else
                WOE_DOCAST(me, SPELL_NETHER_PORTAL, true);

            events.ScheduleEvent(EVENT_MANNOROTH_SARGERAS_1, 3000); // Illidan speaks
            events.ScheduleEvent(EVENT_MANNOROTH_SARGERAS_2, 8000); // Tyrande speaks
            events.ScheduleEvent(EVENT_PORTAL_DEMON, 4000);
        }

        void SpawnPortalDemon()
        {
            // never more than 12 portal demons alive at once
            for (std::list<uint64>::iterator itr = portalAdds.begin(); itr != portalAdds.end();)
            {
                Creature* pOld = ObjectAccessor::GetCreature(*me, *itr);
                if (!pOld || !pOld->isAlive())
                    itr = portalAdds.erase(itr);
                else
                    ++itr;
            }
            if (portalAdds.size() >= 12)
                return;

            static const uint32 demons[3] = { NPC_FELHOUND, NPC_FELGUARD, NPC_DOOMGUARD_DEVASTATOR };
            uint32 entry = demons[urand(0, 2)];

            float x = portalPos.GetPositionX() + frand(-3.0f, 3.0f);
            float y = portalPos.GetPositionY() + frand(-3.0f, 3.0f);
            if (Creature* pAdd = me->SummonCreature(entry, x, y, portalPos.GetPositionZ() + 1.0f, portalPos.GetOrientation(), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000))
            {
                portalAdds.push_back(pAdd->GetGUID());
                if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 150.0f, true))
                {
                    pAdd->AddThreat(pTarget, 1000.0f);
                    pAdd->AI()->AttackStart(pTarget);
                }
                else
                    DoZoneInCombat(pAdd);
            }
        }

        void UpdateAI(const uint32 diff)
        {
            if (bEnding)
            {
                // the death sequence only runs on its own events
                events.Update(diff);
                while (uint32 eventId = events.ExecuteEvent())
                {
                    if (eventId == EVENT_DESPAWN)
                    {
                        // 1) the demons of the portal vanish, Mannoroth speaks his last words
                        WOE_TALK(SAY_MANNOROTH_DEATH);
                        summons.DespawnAll();
                        portalAdds.clear();
                        me->InterruptNonMeleeSpells(true);
                        me->AttackStop();
                        me->SetReactState(REACT_PASSIVE);
                        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                        if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_2, 150.0f))
                            pIllidan->AI()->DoAction(7); // ACTION_MANNOROTH_RESET: stop fighting
                        // 2) the Well of Eternity pulls him in
                        me->SetWalk(false);
                        me->SetSpeed(MOVE_RUN, 3.0f, true);
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MovePoint(1, portalPos);
                        events.ScheduleEvent(EVENT_END_KILL, 6000); // failsafe if he never arrives
                    }
                    else if (eventId == EVENT_END_KILL && !bFinalKill)
                    {
                        // 3) he dies in the Well
                        bFinalKill = true;
                        CompleteEncounter();
                        me->Kill(me);
                        me->DespawnOrUnsummon(20000);
                    }
                }
                return;
            }

            if (!UpdateVictim())
                return;

            events.Update(diff);

            // phases by health
            if (phase == 0 && HealthBelowPct(80))
            {
                phase = 1;
                WOE_LOG(me, "PHASE -> 1 (80%%: the portal opens)");
                OpenPortal();
            }
            else if (phase == 1 && HealthBelowPct(50))
            {
                phase = 2;
                WOE_LOG(me, "PHASE -> 2 (50%%: infernals)");
                events.ScheduleEvent(EVENT_INFERNAL, 100);
            }
            else if (phase == 2 && HealthBelowPct(30))
            {
                phase = 3;
                WOE_LOG(me, "PHASE -> 3 (30%%: fel fire nova)");
                events.ScheduleEvent(EVENT_FEL_FIRE_NOVA, 4000);
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_MANNOROTH_AGGRO:
                    WOE_TALK(SAY_MANNOROTH_AGGRO);
                    break;
                case EVENT_FEL_FIRESTORM:
                    WOE_DOCAST(me, SPELL_FEL_FIRESTORM);
                    events.ScheduleEvent(EVENT_FEL_FIRESTORM, urand(25000, 35000));
                    break;
                case EVENT_FELBLADE:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                        WOE_DOCAST(pTarget, SPELL_FELBLADE);
                    events.ScheduleEvent(EVENT_FELBLADE, urand(15000, 25000));
                    break;
                case EVENT_PORTAL_DEMON:
                    SpawnPortalDemon();
                    events.ScheduleEvent(EVENT_PORTAL_DEMON, 5000); // every 5 seconds
                    break;
                case EVENT_FEL_FIRE_NOVA:
                    WOE_DOCAST(me, SPELL_FEL_FIRE_NOVA);
                    events.ScheduleEvent(EVENT_FEL_FIRE_NOVA, 9000);
                    break;
                case EVENT_INFERNAL:
                    WOE_TALK(SAY_MANNOROTH_EVENT);
                    WOE_DOCAST(me, SPELL_INFERNAL);
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 150.0f))
                        WOE_TALK_TO(pTyrande, 14); // SAY_TYRANDE_MANY_DEMONS
                    break;
                case EVENT_MANNOROTH_SARGERAS_1:
                    if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_2, 150.0f))
                        WOE_TALK_TO(pIllidan, 19); // SAY_ILLIDAN_2_SPELL
                    break;
                case EVENT_MANNOROTH_SARGERAS_2:
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 150.0f))
                        WOE_TALK_TO(pTyrande, 10); // SAY_TYRANDE_ARROWS
                    break;
                case EVENT_CHECK_PLAYERS:
                {
                    bool bAlive = false;
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                        if (Player* player = itr->getSource())
                            if (player->isAlive() && !player->isGameMaster())
                            {
                                bAlive = true;
                                break;
                            }
                    if (!bAlive)
                    {
                        EnterEvadeMode();
                        return;
                    }
                    events.ScheduleEvent(EVENT_CHECK_PLAYERS, 3000);
                    break;
                }
                default:
                    break;
                }
            }

            // Mannoroth duels Illidan in melee (his Taunt keeps him on Illidan); AttackStart() never moves him
            DoMeleeAttackIfReady();
        }

    private:
        uint8 phase;
        bool bEnding;
        bool bFinalKill;
        uint64 portalGUID;
        std::list<uint64> portalAdds;

        void CompleteEncounter()
        {
            if (instance)
            {
                // Guild Achievement
                Map::PlayerList const &PlayerList = instance->instance->GetPlayers();
                if (!PlayerList.isEmpty())
                {
                    for (Map::PlayerList::const_iterator i = PlayerList.begin(); i != PlayerList.end(); ++i)
                    {
                        if (Player* pPlayer = i->getSource())
                            if (Group* pGroup = pPlayer->GetGroup())
                                if (pPlayer->GetGuildId() && pGroup->IsGuildGroup(pPlayer->GetGuildId(), true, true))
                                {
                                    pGroup->UpdateGuildAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, SPELL_COMPLETE_ENCOUNTER, 0, 0, NULL, me);
                                    break;
                                }
                    }
                }

                if (me->GetMap()->IsHeroic())
                {
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator i = players.begin(); i != players.end(); ++i)
                    {
                        if (!i->getSource())
                            continue;

                        i->getSource()->KilledMonsterCredit(NPC_MANNOROTH);
                        i->getSource()->ModifyCurrency(CURRENCY_TYPE_JUSTICE_POINTS, 7000);
                    }
                }

                instance->DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, 105576, 0, me);
                me->SummonGameObject(209541, 3356.39f, -5748.73f, 15.2165f, 2.60053f, 0.0f, 0.0f, sin(2.60053f / 2.0f), cos(2.60053f / 2.0f), 200000);
                instance->UpdateEncounterState(ENCOUNTER_CREDIT_CAST_SPELL, SPELL_COMPLETE_ENCOUNTER, me);
                instance->SetBossState(DATA_MANNOROTH, DONE);
            }

            // Tyrande starts the closing conversation; Nozdormu brings the Dragon Soul (npc_woe_nozdormu_ending)
            if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 150.0f))
                pTyrande->AI()->DoAction(11); // ACTION_MANNOROTH_END
        }
    };
};

class npc_mannoroth_varothen : public CreatureScript
{
public:
    npc_mannoroth_varothen() : CreatureScript("npc_mannoroth_varothen") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_mannoroth_varothenAI(pCreature);
    }

    struct npc_mannoroth_varothenAI : public ScriptedAI
    {
        npc_mannoroth_varothenAI(Creature* pCreature) : ScriptedAI(pCreature)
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
            me->setActive(true);
            pInstance = me->GetInstanceScript();

        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
            if (!me->FindNearestCreature(NPC_ILLIDAN_2, 100.0f))
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        }

        void EnterCombat(Unit* attacker)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", attacker ? WoeStr(attacker->GetName()) : "?");
            WOE_TALK(SAY_VAROTHEN_AGGRO);
            events.ScheduleEvent(EVENT_MAGNISTRIKE, urand(3000, 7000));

            if (pInstance)
                if (Creature* pMannoroth = ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_MANNOROTH)))
                    if (!pMannoroth->isInCombat())
                        DoZoneInCombat(pMannoroth);
        }

        void KilledUnit(Unit* who)
        {
            WOE_LOG(me, "KILLED UNIT %s", who ? WoeStr(who->GetName()) : "?");
            if (who && who->GetTypeId() == TYPEID_PLAYER)
                WOE_TALK(SAY_VAROTHEN_KILL);
        }

        void SpellHit(Unit* who, const SpellInfo* spellInfo)
        {
            WOE_LOG(me, "SPELLHIT by %s spell=%u", who ? WoeStr(who->GetName()) : "?", spellInfo->Id);
            if (spellInfo->Id == SPELL_ARCHIVED_VAROTHEN_1)
                WOE_DOCAST(who, SPELL_ARCHIVED_VAROTHEN_2, true);
        }

        void JustDied(Unit* /*killer*/)
        {
            WOE_LOG(me, "JUST DIED");
            WOE_TALK(SAY_VAROTHEN_DEATH);

            // "Varo'then's magical sword falls to the ground!": a player has to pick it up and throw it
            me->SummonCreature(NPC_VAROTHEN_MAGICAL_BLADE, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 180000);

            if (pInstance)
            {
                if (Creature* pMannoroth = ObjectAccessor::GetCreature(*me, pInstance->GetData64(DATA_MANNOROTH)))
                    pMannoroth->AI()->DoAction(ACTION_VAROTHEN_DIED);

                Map::PlayerList const &PlayerList = pInstance->instance->GetPlayers();
                if (!PlayerList.isEmpty())
                    for (Map::PlayerList::const_iterator i = PlayerList.begin(); i != PlayerList.end(); ++i)
                        if (Player* pPlayer = i->getSource())
                            if (me->GetDistance(pPlayer) <= 50.0f && pPlayer->GetQuestStatus(QUEST_DOCUMENTING_THE_TIMEWAYS) == QUEST_STATUS_INCOMPLETE)
                                pPlayer->CastSpell(me, SPELL_ARCHIVED_VAROTHEN_1, true);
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
                if (eventId == EVENT_MAGNISTRIKE)
                {
                    WOE_DOCASTVICTIM(SPELL_MAGNISTRIKE);
                    events.ScheduleEvent(EVENT_MAGNISTRIKE, urand(10000, 15000));
                }
            }
            DoMeleeAttackIfReady();
        }

    private:
        EventMap events;
        InstanceScript* pInstance;
    };
};

class npc_mannoroth_doomguard_debilitator : public CreatureScript
{
public:
    npc_mannoroth_doomguard_debilitator() : CreatureScript("npc_mannoroth_doomguard_debilitator") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_mannoroth_doomguard_debilitatorAI(pCreature);
    }

    struct npc_mannoroth_doomguard_debilitatorAI : public ScriptedAI
    {
        npc_mannoroth_doomguard_debilitatorAI(Creature* pCreature) : ScriptedAI(pCreature)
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
            me->setActive(true);
            me->SetReactState(REACT_PASSIVE);
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
        }

        void IsSummonedBy(Unit* /*owner*/)
        {
            events.ScheduleEvent(EVENT_DEBILITATING_FLAY, 1000);
        }

        void JustDied(Unit* /*killer*/)
        {
            WOE_LOG(me, "JUST DIED");
            if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 100.0f))
                pTyrande->AI()->DoAction(8); // ACTION_DEBILITATING_OFF
        }

        void UpdateAI(const uint32 diff)
        {
            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                if (eventId == EVENT_DEBILITATING_FLAY)
                {
                    // channelled on Tyrande (it used to be cast on itself, so Tyrande was never disabled)
                    if (Creature* pTyrande = me->FindNearestCreature(NPC_TYRANDE, 150.0f))
                        WOE_DOCAST(pTyrande, SPELL_DEBILITATING_FLAY);
                    else
                        WOE_DOCAST(me, SPELL_DEBILITATING_FLAY);
                }
            }
        }
    private:
        EventMap events;
    };
};

class npc_mannoroth_magical_blade : public CreatureScript
{
public:
    npc_mannoroth_magical_blade() : CreatureScript("npc_mannoroth_magical_blade") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_mannoroth_magical_bladeAI(pCreature);
    }

    // a party member picks the sword up: it is thrown into Mannoroth
    bool OnGossipHello(Player* pPlayer, Creature* pCreature)
    {
        pPlayer->PlayerTalkClass->ClearMenus();
        pPlayer->CLOSE_GOSSIP_MENU();
        pCreature->AI()->DoAction(1);
        return true;
    }

    struct npc_mannoroth_magical_bladeAI : public ScriptedAI
    {
        npc_mannoroth_magical_bladeAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->SetReactState(REACT_PASSIVE);
            bThrown = false;
            throwTimer = 60000;
        }

        void DoAction(const int32 action)
        {
            WOE_LOG(me, "DOACTION %d", (int)action);
            if (action != 1 || bThrown)
                return;

            bThrown = true;
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            if (Creature* pMannoroth = me->FindNearestCreature(NPC_MANNOROTH, 250.0f, true))
            {
                pMannoroth->AI()->DoAction(ACTION_BLADE_THROWN);
                me->GetMotionMaster()->MovePoint(1, pMannoroth->GetPositionX(), pMannoroth->GetPositionY(), pMannoroth->GetPositionZ() + 3.0f);
            }
            me->DespawnOrUnsummon(1500);
        }

        // nobody clicked it: the party must never be stuck, the blade is thrown by itself after a minute
        void UpdateAI(const uint32 diff)
        {
            if (bThrown)
                return;

            if (throwTimer <= diff)
                DoAction(1);
            else
                throwTimer -= diff;
        }

    private:
        bool bThrown;
        uint32 throwTimer;
    };
};

class spell_mannoroth_gift_of_sargeras : public SpellScriptLoader
{
public:
    spell_mannoroth_gift_of_sargeras() : SpellScriptLoader("spell_mannoroth_gift_of_sargeras") { }

    class spell_mannoroth_gift_of_sargeras_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_mannoroth_gift_of_sargeras_SpellScript);

        void HandleAfterHit()
        {
            if (!GetCaster())
                return;

            GetCaster()->CastSpell(GetCaster(), SPELL_GIFT_OF_SARGERAS_AOE, true);
        }

        void Register()
        {
            AfterHit += SpellHitFn(spell_mannoroth_gift_of_sargeras_SpellScript::HandleAfterHit);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_mannoroth_gift_of_sargeras_SpellScript();
    }
};

typedef boss_mannoroth::boss_mannorothAI MannorothAI;

class achievement_thats_not_cannon : public AchievementCriteriaScript
{
public:
    achievement_thats_not_cannon() : AchievementCriteriaScript("achievement_thats_not_cannon") { }

    bool OnCheck(Player* source, Unit* target)
    {
        if (!target)
            return false;

        if (MannorothAI* mannorothAI = CAST_AI(MannorothAI, target->GetAI()))
            return mannorothAI->AllowAchieve();

        return false;
    }
};

void AddSC_boss_mannoroth()
{
    new boss_mannoroth();
    new npc_mannoroth_varothen();
    new npc_mannoroth_doomguard_debilitator();
    new npc_mannoroth_magical_blade();
    new spell_mannoroth_gift_of_sargeras();
    new achievement_thats_not_cannon();
}
