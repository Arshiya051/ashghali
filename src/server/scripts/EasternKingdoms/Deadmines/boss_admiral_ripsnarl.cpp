/*
*
* Copyright (C) 2012-2014 Cerber Project <https://bitbucket.org/mojitoice/>
*
*/

#include "ScriptPCH.h"
#include "deadmines.h"

enum eSpells
{
    SPELL_GO_FOR_THE_THROAT         = 88836,
    SPELL_GO_FOR_THE_THROAT_H       = 91863,
    SPELL_SWIPE                     = 88839,
    SPELL_SWIPE_H                   = 91859,
    SPELL_THIRST_FOR_BLOOD          = 88736,
    SPELL_STEAM_AURA                = 95503,
    SPELL_FOG_AURA                  = 89247,
    SPELL_BUNNY_AURA                = 88755,
    SPELL_FOG                       = 88768,
    SPELL_SUMMON_VAPOR              = 88831,
    SPELL_CONDENSE                  = 92016,
    SPELL_CONDENSE_2                = 92020,
    SPELL_CONDENSE_3                = 92029,
    SPELL_CONDENSATION              = 92013,
    SPELL_FREEZING_VAPOR            = 92011,
    SPELL_COALESCE                  = 92042,
    SPELL_SWIRLING_VAPOR            = 92007,
    SPELL_CONDENSING_VAPOR          = 92008,
};

enum eAchievementMisc
{
    ACHIEVEMENT_ITS_FROST_DAMAGE    = 5369,
    VAPOR_CASTED_COALESCE           = 1,
};

enum AdmiralPhases
{
    PHASE_NORMAL = 1,
    PHASE_FOG    = 2
};

enum Events
{
    EVENT_NULL,
    EVENT_SWIPE,
    EVENT_FLEE_TO_FROG,
    EVENT_SUMMON_VAPOR,
    EVENT_PHASE_TWO,
    EVENT_UPDATE_FOG,
    EVENT_GO_FOR_THROAT,
    EVENT_THIRST_FOR_BLOOD,
    EVENT_SHOW_UP,
};

enum Says
{
    SAY_DEATH       = 0,
    SAY_KILL        = 1,
    SAY_FOG_1       = 2,
    SAY_FOG_2       = 3,
    SAY_SPELL_1     = 4,
    SAY_SPELL_2     = 5,
    SAY_AUUUU       = 6,
    SAY_AGGRO       = 7,
};

enum RipsnarlMisc
{
    RIPSNARL_VAPORS_TO_KILL         = 4,      // vapors that must die to bring him back early
    RIPSNARL_FOG_HIDE_TIME          = 25000,  // max time he stays hidden (ms)
    RIPSNARL_VAPOR_INTERVAL_HIDDEN  = 3500,   // vapor spawn interval while he is hidden (ms)
    RIPSNARL_VAPOR_INTERVAL_VISIBLE = 12000,  // vapor spawn interval while he is visible (ms)
    RIPSNARL_BURST_VAPORS           = 2,      // extra vapors every time he vanishes
};

Position const VaporFinalSpawn[] =
{
    {-70.59f, -820.57f, 40.56f, 6.28f},
    {-55.73f, -815.84f, 41.97f, 3.85f},
    {-55.73f, -825.54f, 41.99f, 2.60f},
};

class boss_admiral_ripsnarl : public CreatureScript
{
public:
    boss_admiral_ripsnarl() : CreatureScript("boss_admiral_ripsnarl") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_admiral_ripsnarlAI(creature);
    }

    struct boss_admiral_ripsnarlAI : public BossAI
    {
        boss_admiral_ripsnarlAI(Creature* creature) : BossAI(creature, DATA_RIPSNARL) { }

        uint8 vaporCount;
        uint32 numberCastCoalesce;

        bool fogActive;     // fog rolled in (vapors keep spawning until the fight ends)
        bool hidden;        // Ripsnarl is currently vanished in the fog
        bool vanishPending; // threshold reached, waiting for EVENT_PHASE_TWO

        bool below_10;
        bool below_25;
        bool below_50;
        bool below_75;

        uint32 GetThroatSpell()
        {
            return IsHeroic() ? SPELL_GO_FOR_THE_THROAT_H : SPELL_GO_FOR_THE_THROAT;
        }

        void Reset()
        {
            _Reset();

            vaporCount = 0;
            numberCastCoalesce = 0;
            fogActive = false;
            hidden = false;
            vanishPending = false;

            below_10 = false;
            below_25 = false;
            below_50 = false;
            below_75 = false;

            // FIX: after a wipe in the fog he used to stay invisible / unattackable / passive
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_PACIFIED);
            me->SetVisible(true);
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveAurasDueToSpell(SPELL_THIRST_FOR_BLOOD);
            me->SetFullHealth();

            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            RemoveAuraFromMap();
            // FIX: fog aura used to stay on players after a wipe
            RemoveFog();
        }

        void EnterCombat(Unit* /*who*/)
        {
            _EnterCombat();
            Talk(SAY_AGGRO);
            instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);

            events.ScheduleEvent(EVENT_THIRST_FOR_BLOOD, 0);
            events.ScheduleEvent(EVENT_SWIPE, 10000);

            // Wowhead: on Heroic he uses Go for the Throat during the entire encounter
            if (IsHeroic())
                events.ScheduleEvent(EVENT_GO_FOR_THROAT, 10000);
        }

        void KilledUnit(Unit* victim)
        {
            if (victim && victim->GetTypeId() == TYPEID_PLAYER)
                Talk(SAY_KILL);
        }

        void JustSummoned(Creature* summoned)
        {
            summons.Summon(summoned);

            // FIX: only vapors may attack; the fog bunny / Cookie must not be sent after players
            if (summoned->GetEntry() == NPC_VAPOR)
            {
                summoned->SetInCombatWithZone();
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100, true))
                    summoned->AI()->AttackStart(target);
            }
        }

        void JustReachedHome()
        {
            _JustReachedHome();
            RemoveAuraFromMap();
        }

        void SummonedCreatureDespawn(Creature* summon)
        {
            summons.Despawn(summon);
        }

        void JustDied(Unit* /*Killer*/)
        {
            _JustDied();
            summons.DespawnAll();
            Talk(SAY_DEATH);
            instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
            hidden = false;
            RemoveAuraFromMap();
            RemoveFog();
            // FIX: don't create a second Cookie if one is already spawned (DB spawn / earlier summon)
            if (!me->FindNearestCreature(NPC_CAPTAIN_COOKIE, 300.0f, true))
                me->SummonCreature(NPC_CAPTAIN_COOKIE, CookieSpawn);
        }

        void SetData(uint32 /*uiI*/, uint32 uiValue)
        {
            if (uiValue == VAPOR_CASTED_COALESCE && numberCastCoalesce < 3)
            {
                numberCastCoalesce++;

                if (numberCastCoalesce >= 3)
                {
                    Map* map = me->GetMap();
                    AchievementEntry const* its_frost_damage = sAchievementStore.LookupEntry(ACHIEVEMENT_ITS_FROST_DAMAGE);

                    if (its_frost_damage && map && map->IsDungeon() && map->GetDifficulty() == DUNGEON_DIFFICULTY_HEROIC)
                    {
                        Map::PlayerList const& players = map->GetPlayers();
                        if (!players.isEmpty())
                        {
                            for (Map::PlayerList::const_iterator i = players.begin(); i != players.end(); ++i)
                            {
                                if (Player* player = i->getSource())
                                {
                                    if (player->GetDistance(me) < 300.0f)
                                        player->CompletedAchievement(its_frost_damage);
                                }
                            }
                        }
                    }
                }
            }
        }

        // Called by every Vapor that dies
        void VaporsKilled()
        {
            if (!hidden)
                return;

            vaporCount++;

            // FIX: exactly once (it used to be re-triggered later by periodic vapors dying)
            if (vaporCount == RIPSNARL_VAPORS_TO_KILL)
                events.RescheduleEvent(EVENT_SHOW_UP, 1000);
        }

        void SetFog(bool apply)
        {
            std::list<Creature*> creature_list;
            me->GetCreatureListWithEntryInGrid(creature_list, NPC_GENERAL_PURPOSE_BUNNY_JMF2, 100.0f);

            for (std::list<Creature*>::iterator itr = creature_list.begin(); itr != creature_list.end(); ++itr)
            {
                Creature* bunny = *itr;
                if (!bunny || !bunny->isAlive())
                    continue;

                if (apply)
                    bunny->AddAura(SPELL_FOG, bunny);
                else
                    bunny->RemoveAura(SPELL_FOG);
            }
        }

        void RemoveFog()
        {
            std::list<Player*> players;

            Trinity::AnyPlayerInObjectRangeCheck checker(me, 150.0f);
            Trinity::PlayerListSearcher<Trinity::AnyPlayerInObjectRangeCheck> searcher(me, players, checker);
            me->VisitNearbyWorldObject(150.0f, searcher);

            for (std::list<Player*>::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                (*itr)->RemoveAurasDueToSpell(SPELL_FOG_AURA);
        }

        void RemoveAuraFromMap()
        {
            SetFog(false);

            if (Creature* bunny = me->FindNearestCreature(NPC_GENERAL_PURPOSE_BUNNY_JMF, 150.0f))
                bunny->DespawnOrUnsummon();
        }

        void StartFog()
        {
            fogActive = true;
            Talk(SAY_FOG_2);

            if (Creature* bunny = me->SummonCreature(NPC_GENERAL_PURPOSE_BUNNY_JMF, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ()))
            {
                bunny->AddAura(SPELL_BUNNY_AURA, bunny);
                bunny->AddAura(SPELL_FOG_AURA, bunny);
            }

            SetFog(true);
            events.ScheduleEvent(EVENT_UPDATE_FOG, 100);
        }

        void SummonVapor()
        {
            // triggered: ignores line of sight (Wowhead / hotfix 2010-12-14) and works while he is hidden
            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100, true))
                me->CastSpell(target, SPELL_SUMMON_VAPOR, true);
        }

        void SummonFinalVapors()
        {
            for (uint8 i = 0; i < 3; ++i)
                me->SummonCreature(NPC_VAPOR, VaporFinalSpawn[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000);
        }

        void CheckPhases()
        {
            if (vanishPending)
                return;

            float pct = me->GetHealthPct();
            bool vanish = false;

            // Wowhead: at 75%, 50% and 25% he retreats into the fog
            if (!below_75 && pct < 75.0f) { below_75 = true; vanish = true; }
            if (!below_50 && pct < 50.0f) { below_50 = true; vanish = true; }
            if (!below_25 && pct < 25.0f) { below_25 = true; vanish = true; }

            if (vanish)
            {
                vanishPending = true;
                Talk(SAY_FOG_1);

                if (!fogActive)
                    StartFog();

                events.ScheduleEvent(EVENT_PHASE_TWO, 500);
            }

            // Wowhead (Heroic): below 10% three additional vapors form
            if (IsHeroic() && !below_10 && pct < 10.0f)
            {
                below_10 = true;
                SummonFinalVapors();
            }
        }

        void UpdateAI(uint32 const uiDiff)
        {
            if (!UpdateVictim())
                return;

            events.Update(uiDiff);

            if (!hidden)
            {
                CheckPhases();
                DoMeleeAttackIfReady();
            }

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SWIPE:
                        if (!hidden)
                            if (Unit* victim = me->GetVictim())
                                me->CastSpell(victim, IsHeroic() ? SPELL_SWIPE_H : SPELL_SWIPE);
                        events.ScheduleEvent(EVENT_SWIPE, 3000);
                        break;

                    case EVENT_UPDATE_FOG:
                        instance->DoCastSpellOnPlayers(SPELL_FOG_AURA);
                        break;

                    case EVENT_GO_FOR_THROAT:
                        if (!hidden)
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 1, 100, true))
                                DoCast(target, GetThroatSpell());
                        events.ScheduleEvent(EVENT_GO_FOR_THROAT, 10000);
                        break;

                    case EVENT_THIRST_FOR_BLOOD:
                        DoCast(me, SPELL_THIRST_FOR_BLOOD);
                        break;

                    case EVENT_PHASE_TWO:
                        // FIX: no more DoFleeToGetAssistance() - with no creature nearby it put him in
                        //      permanent fear and he never came back. He is now simply hidden.
                        vanishPending = false;
                        hidden = true;
                        vaporCount = 0;

                        events.CancelEvent(EVENT_GO_FOR_THROAT);
                        events.CancelEvent(EVENT_SWIPE);
                        events.CancelEvent(EVENT_THIRST_FOR_BLOOD);
                        me->RemoveAurasDueToSpell(SPELL_THIRST_FOR_BLOOD);

                        me->AttackStop();
                        me->GetMotionMaster()->MoveIdle();
                        me->SetReactState(REACT_PASSIVE);
                        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_PACIFIED);
                        me->SetVisible(false);
                        Talk(SAY_AUUUU);

                        // Wowhead: whenever he vanishes into the fog, additional vapors are created
                        for (uint8 i = 0; i < RIPSNARL_BURST_VAPORS; ++i)
                            SummonVapor();

                        events.RescheduleEvent(EVENT_SUMMON_VAPOR, RIPSNARL_VAPOR_INTERVAL_HIDDEN);
                        events.RescheduleEvent(EVENT_SHOW_UP, RIPSNARL_FOG_HIDE_TIME);
                        break;

                    case EVENT_SUMMON_VAPOR:
                        // Wowhead: after the fog rolls in, vapors periodically form and attack a nearby player
                        if (fogActive)
                            SummonVapor();
                        events.RescheduleEvent(EVENT_SUMMON_VAPOR, hidden ? RIPSNARL_VAPOR_INTERVAL_HIDDEN : RIPSNARL_VAPOR_INTERVAL_VISIBLE);
                        break;

                    case EVENT_SHOW_UP:
                        // FIX: guarded, so he can't "show up" twice (that doubled Swipe / Go for the Throat)
                        if (!hidden)
                            break;

                        hidden = false;
                        vaporCount = 0;
                        events.CancelEvent(EVENT_SHOW_UP);

                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_PACIFIED);
                        me->SetVisible(true);
                        me->SetReactState(REACT_AGGRESSIVE);

                        // Wowhead: he leaps at a random enemy (Go for the Throat, 2 sec stun) when he reappears
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100, true))
                        {
                            Talk(SAY_SPELL_1);
                            DoCast(target, GetThroatSpell(), true);
                            AttackStart(target);
                        }

                        events.ScheduleEvent(EVENT_THIRST_FOR_BLOOD, 0);
                        events.ScheduleEvent(EVENT_SWIPE, 3000);
                        if (IsHeroic())
                            events.ScheduleEvent(EVENT_GO_FOR_THROAT, 10000);
                        break;
                }
            }
        }
    };
};

enum VaporEvents
{
    EVENT_CONDENSING_VAPOR = 1,
    EVENT_SWIRLING_VAPOR,
    EVENT_FREEZING_VAPOR,
    EVENT_COALESCE,
};

class npc_vapor : public CreatureScript
{
public:
    npc_vapor() : CreatureScript("npc_vapor") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_vaporAI(creature);
    }

    struct npc_vaporAI : public ScriptedAI
    {
        npc_vaporAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        EventMap events;
        InstanceScript* instance;

        bool form_1;
        bool form_2;
        bool form_3;

        void Reset()
        {
            events.Reset();
            form_1 = false;
            form_2 = false;
            form_3 = false;
        }

        void EnterCombat(Unit* /*who*/)
        {
            if (!me)
                return;

            if (IsHeroic())
                me->AddAura(SPELL_CONDENSATION, me);
        }

        void JustDied(Unit* /*who*/)
        {
            if (Creature* Ripsnarl = me->FindNearestCreature(NPC_ADMIRAL_RIPSNARL, 250, true))
                if (boss_admiral_ripsnarl::boss_admiral_ripsnarlAI* pAI = CAST_AI(boss_admiral_ripsnarl::boss_admiral_ripsnarlAI, Ripsnarl->AI()))
                    pAI->VaporsKilled();
        }

        void UpdateAI(uint32 const diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasAura(SPELL_CONDENSE) && !form_1)
            {
                events.ScheduleEvent(EVENT_CONDENSING_VAPOR, 2000);
                form_1 = true;
            } else if (me->HasAura(SPELL_CONDENSE_2) && !form_2)
            {
                me->SetDisplayId(25654);
                events.CancelEvent(EVENT_CONDENSING_VAPOR);
                events.ScheduleEvent(EVENT_SWIRLING_VAPOR, 2000);
                form_2 = true;
            } else if (me->HasAura(SPELL_CONDENSE_3) && !form_3)
            {
                me->SetDisplayId(36455);
                events.CancelEvent(EVENT_SWIRLING_VAPOR);
                events.ScheduleEvent(EVENT_FREEZING_VAPOR, 2000);
                form_3 = true;
            }

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_CONDENSING_VAPOR:
                        DoCastVictim(SPELL_CONDENSING_VAPOR);
                        events.ScheduleEvent(EVENT_SWIRLING_VAPOR, 3500);
                        break;
                    case EVENT_SWIRLING_VAPOR:
                        DoCastVictim(SPELL_SWIRLING_VAPOR);
                        events.ScheduleEvent(EVENT_SWIRLING_VAPOR, 3500);
                        break;
                    case EVENT_FREEZING_VAPOR:
                        DoCastVictim(SPELL_FREEZING_VAPOR);
                        events.ScheduleEvent(EVENT_COALESCE, 5000);
                        break;
                    case EVENT_COALESCE:
                        DoCastVictim(SPELL_COALESCE);
                        break;
                }
            }
            DoMeleeAttackIfReady();
        }
    };
};

class spell_coalesce_achievement : public SpellScriptLoader
{
public:
    spell_coalesce_achievement() : SpellScriptLoader("spell_coalesce_achievement") { }

    SpellScript* GetSpellScript() const
    {
        return new spell_coalesce_achievement_SpellScript();
    }

    class spell_coalesce_achievement_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_coalesce_achievement_SpellScript);

        void HandleExtraEffect()
        {
            Unit* caster = GetCaster();
            if (caster)
            {
                if (Creature* boss = caster->FindNearestCreature(NPC_ADMIRAL_RIPSNARL, 300.0f))
                {
                    boss->AI()->SetData(0, VAPOR_CASTED_COALESCE);
                }
            }
        }

        void Register()
        {
            AfterCast += SpellCastFn(spell_coalesce_achievement_SpellScript::HandleExtraEffect);
        }
    };
};

void AddSC_boss_admiral_ripsnarl()
{
    new boss_admiral_ripsnarl();
    new npc_vapor();
    new spell_coalesce_achievement();
}
