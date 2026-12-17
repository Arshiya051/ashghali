/*
 * boss_asaad.cpp - The Vortex Pinnacle
 *
 * Asaad, Caliph of Zephyrs.
 *
 * Mechanic (as on Wowhead / retail):
 *  1. Asaad yells "Al'Akir, your servant calls for aid!" and channels Unstable Grounding Field.
 *  2. Three lightning orbs appear on the platform and get connected by beams, drawing a triangle
 *     on the ground. When the triangle closes, a pyramid-like shield rises over it.
 *  3. Asaad teleports into the middle of the field and channels Supremacy of the Storm (6 sec).
 *     Everybody standing OUTSIDE of the triangle is hit, everybody INSIDE is protected.
 *
 * Design notes:
 *  - The whole encounter is driven by the boss itself (no fragile movement chain on the trigger NPC,
 *    no custom creature entries 46387x). Only stock entries are used:
 *      46492 (Unstable Grounding Field) - field anchor
 *      46387 (Storm Target)             - orbs / beam anchors / lightning targets
 *  - The triangle is stored inside the boss AI. The spell scripts below read it from there.
 */

#include "InstanceScript.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "Cell.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "the_vortex_pinnacle.h"
#include <vector>
#include <set>
#include <cmath>

enum AsaadTexts
{
    SAY_AGGRO                   = 0,
    SAY_LIGHTNING               = 1,
    SAY_DEATH                   = 2,
};

enum AsaadSpells
{
    SPELL_SUPREMACY_OF_THE_STORM            = 86930,
    SPELL_SUPREMACY_TICK                    = 87553,    // periodic damage part of Supremacy of the Storm
    SPELL_UNSTABLE_GROUNDING_FIELD          = 86911,    // channel (visual) while the triangle is drawn
    SPELL_CHAIN_LIGHTNING                   = 87622,
    SPELL_SUMMON_SKYFALL                    = 96260,
    SPELL_GROUNDING_FIELD_BUFF              = 87474,
    SPELL_ARCANE_BARRAGE                    = 87854,

    // Heroic Mode
    SPELL_STATIC_CLING                      = 87618,

    // Visuals
    SPELL_GROUNDING_BEAM                    = 86981,    // beam between two triggers (triangle edges / shield edges)
    SPELL_STORM_RUNE_BEM_A                  = 86921,    // lightning orb visual on vertex 1
    SPELL_STORM_RUNE_BEM_B                  = 86923,    // lightning orb visual on vertex 2
    SPELL_STORM_RUNE_BEM_C                  = 86925,    // lightning orb visual on vertex 3
    SPELL_FIELD_SHIELD_VISUAL               = 17,       // bubble look of the shield (visual only, cast on an invisible trigger)
};

enum AsaadEvents
{
    EVENT_CHAIN_LIGHTNING               = 1,
    EVENT_SUMMON_SKYFALL                = 2,
    EVENT_STATIC_CLING                  = 3,
    EVENT_SUMMON_UNSTABLE_GROUND_FIELD  = 4,    // start of the whole field sequence
    EVENT_SUPREMACY_OF_THE_STORM        = 5,
    EVENT_CLEAN_UP                      = 6,
    EVENT_ARCANE_BARRAGE                = 7,    // used by the Skyfall Star
    EVENT_FIELD_DRAW_SECOND             = 8,
    EVENT_FIELD_DRAW_THIRD              = 9,
    EVENT_FIELD_CLOSE                   = 10,
    EVENT_FIELD_REFRESH                 = 11,
    EVENT_FIELD_PROTECT                 = 12,
};

Position const centerPos = { -620.0f, 501.95f, 646.7f, 0.0f };

float const   FIELD_RADIUS          = 9.0f;     // distance center -> triangle corner (side is ~15.6 yd)
float const   FIELD_PLACE_RADIUS    = 18.0f;    // how far from the platform center the field may be placed
float const   FIELD_APEX_HEIGHT     = 5.0f;     // height of the shield "pyramid" tip
float const   FIELD_Z_TOLERANCE     = 25.0f;    // vertical tolerance for "inside the field"
float const   FIELD_SHIELD_SCALE    = 9.0f;     // size of the shield bubble - tune this if it looks too small/big
float const   FIELD_SHIELD_HEIGHT   = 2.5f;     // height of the bubble center above the ground
uint32 const  FIELD_DRAW_STEP       = 1500;     // time between the three corners
uint32 const  FIELD_REFRESH_TIMER   = 1500;     // beam refresh interval
uint32 const  FIELD_PROTECT_TIMER   = 200;      // how often players are checked against the triangle
uint32 const  SUPREMACY_DURATION    = 6000;     // channel time of Supremacy of the Storm
uint32 const  STORM_TARGET_COUNT    = 24;

uint32 const VertexOrbSpell[3] =
{
    SPELL_STORM_RUNE_BEM_A,
    SPELL_STORM_RUNE_BEM_B,
    SPELL_STORM_RUNE_BEM_C
};

class boss_asaad : public CreatureScript
{
    public:
        boss_asaad() : CreatureScript("boss_asaad")
        {
        }

        struct script_impl : public BossAI
        {
            script_impl(Creature* creature) : BossAI(creature, BOSS_ASAAD)
            {
                ResetFieldState();
            }

            std::list<uint64> failedAchievementGUIDs;

            // ------------------------------------------------------------------
            // Field state (public: the spell scripts read the triangle from here)
            // ------------------------------------------------------------------

            // true while Supremacy of the Storm is running and the triangle protects players
            bool IsFieldProtecting() const { return _triangleReady; }

            // 2D point-in-triangle test (the platform is flat, Z is only checked loosely)
            bool IsInsideField(WorldObject const* object) const
            {
                if (!object)
                    return false;

                if (fabs(object->GetPositionZ() - _fieldCenter.GetPositionZ()) > FIELD_Z_TOLERANCE)
                    return false;

                float const px = object->GetPositionX();
                float const py = object->GetPositionY();

                float const d1 = Side(px, py, _triangle[0], _triangle[1]);
                float const d2 = Side(px, py, _triangle[1], _triangle[2]);
                float const d3 = Side(px, py, _triangle[2], _triangle[0]);

                bool const hasNeg = (d1 < 0.0f) || (d2 < 0.0f) || (d3 < 0.0f);
                bool const hasPos = (d1 > 0.0f) || (d2 > 0.0f) || (d3 > 0.0f);

                return !(hasNeg && hasPos);
            }

            // ------------------------------------------------------------------
            // Creature hooks
            // ------------------------------------------------------------------

            void Reset()
            {
                _Reset();
                EndField();
                failedAchievementGUIDs.clear();
                me->SetCanFly(false);
            }

            void EnterCombat(Unit* /*who*/)
            {
                _EnterCombat();
                Talk(SAY_AGGRO);

                events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 5000);
                events.ScheduleEvent(EVENT_SUMMON_SKYFALL, urand(15000, 25000));
                if (IsHeroic())
                    events.ScheduleEvent(EVENT_STATIC_CLING, urand(10000, 15000));
                events.ScheduleEvent(EVENT_SUMMON_UNSTABLE_GROUND_FIELD, 20000);
            }

            void JustDied(Unit* /*who*/)
            {
                Talk(SAY_DEATH);
                EndField();
                _JustDied();
            }

            void JustReachedHome()
            {
                EndField();
            }

            void JustSummoned(Creature* summoned)
            {
                // Track everything so _Reset()/_JustDied() despawn it for us.
                summons.Summon(summoned);

                if (summoned->GetEntry() == NPC_SKYFALL)
                {
                    summoned->SetInCombatWithZone();
                    summoned->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                }
            }

            void SpellHitTarget(Unit* target, SpellInfo const* spell)
            {
                if (spell->Id == SPELL_STATIC_CLING && IsHeroic())
                    failedAchievementGUIDs.push_back(target->GetGUID());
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
                        case EVENT_CHAIN_LIGHTNING:
                            if (_fieldBusy || me->HasUnitState(UNIT_STATE_CASTING))
                            {
                                events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 500);
                                break;
                            }
                            if (Unit* const target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100, true))
                                me->CastSpell(target, SPELL_CHAIN_LIGHTNING, false);
                            events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, urand(50000, 65000));
                            break;
                        case EVENT_SUMMON_SKYFALL:
                            if (_fieldBusy)
                            {
                                events.ScheduleEvent(EVENT_SUMMON_SKYFALL, 1000);
                                break;
                            }
                            me->CastSpell(me, SPELL_SUMMON_SKYFALL, true);
                            events.ScheduleEvent(EVENT_SUMMON_SKYFALL, 20000);
                            break;
                        case EVENT_STATIC_CLING:
                            if (_fieldBusy || me->HasUnitState(UNIT_STATE_CASTING))
                            {
                                events.ScheduleEvent(EVENT_STATIC_CLING, 500);
                                break;
                            }
                            me->CastSpell(me, SPELL_STATIC_CLING, false);
                            events.ScheduleEvent(EVENT_STATIC_CLING, urand(12000, 15000));
                            break;

                        // ---------------- Unstable Grounding Field sequence ----------------
                        case EVENT_SUMMON_UNSTABLE_GROUND_FIELD:
                            if (me->HasUnitState(UNIT_STATE_CASTING))
                            {
                                events.ScheduleEvent(EVENT_SUMMON_UNSTABLE_GROUND_FIELD, 500);
                                break;
                            }
                            StartField();
                            break;
                        case EVENT_FIELD_DRAW_SECOND:
                            DrawCorner(1);
                            events.ScheduleEvent(EVENT_FIELD_DRAW_THIRD, FIELD_DRAW_STEP);
                            break;
                        case EVENT_FIELD_DRAW_THIRD:
                            DrawCorner(2);
                            events.ScheduleEvent(EVENT_FIELD_CLOSE, FIELD_DRAW_STEP);
                            break;
                        case EVENT_FIELD_CLOSE:
                            CloseField();
                            events.ScheduleEvent(EVENT_FIELD_PROTECT, 1);
                            events.ScheduleEvent(EVENT_SUPREMACY_OF_THE_STORM, FIELD_DRAW_STEP);
                            break;
                        case EVENT_SUPREMACY_OF_THE_STORM:
                            CastSupremacy();
                            events.ScheduleEvent(EVENT_CLEAN_UP, SUPREMACY_DURATION + 1000);
                            break;
                        case EVENT_FIELD_PROTECT:
                            if (_fieldBusy)
                            {
                                UpdateProtection();
                                events.ScheduleEvent(EVENT_FIELD_PROTECT, FIELD_PROTECT_TIMER);
                            }
                            break;
                        case EVENT_FIELD_REFRESH:
                            if (_fieldBusy)
                            {
                                RefreshBeams();
                                events.ScheduleEvent(EVENT_FIELD_REFRESH, FIELD_REFRESH_TIMER);
                            }
                            break;
                        case EVENT_CLEAN_UP:
                            me->InterruptNonMeleeSpells(false);
                            EndField();
                            events.ScheduleEvent(EVENT_SUMMON_UNSTABLE_GROUND_FIELD, urand(20000, 25000));
                            break;
                        default:
                            break;
                    }
                }

                if (!_fieldBusy)
                    DoMeleeAttackIfReady();
            }

        private:
            struct FieldBeam
            {
                uint64 caster;
                uint64 target;
            };

            Position _triangle[3];
            Position _fieldCenter;
            uint64   _anchorGUID;
            uint64   _shieldGUID;
            uint64   _vertexGUID[3];
            uint64   _apexGUID[3];
            std::vector<FieldBeam> _beams;
            bool     _fieldBusy;        // an Unstable Grounding Field sequence is running
            bool     _triangleReady;    // triangle closed and Supremacy of the Storm active
            std::set<uint64> _protectedGUIDs;   // players currently immune to the storm because they stand in the field

            static float Side(float px, float py, Position const& a, Position const& b)
            {
                return (px - b.GetPositionX()) * (a.GetPositionY() - b.GetPositionY())
                     - (a.GetPositionX() - b.GetPositionX()) * (py - b.GetPositionY());
            }

            void ResetFieldState()
            {
                _anchorGUID = 0;
                _shieldGUID = 0;
                for (uint8 i = 0; i < 3; ++i)
                {
                    _vertexGUID[i] = 0;
                    _apexGUID[i] = 0;
                }
                _beams.clear();
                _fieldBusy = false;
                _triangleReady = false;
                _fieldCenter.Relocate(centerPos.GetPositionX(), centerPos.GetPositionY(), centerPos.GetPositionZ(), 0.0f);
                for (uint8 i = 0; i < 3; ++i)
                    _triangle[i] = _fieldCenter;
            }

            Creature* SummonFieldNPC(uint32 entry, float x, float y, float z, bool airborne)
            {
                Creature* npc = me->SummonCreature(entry, x, y, z, 0.0f, TEMPSUMMON_MANUAL_DESPAWN);
                if (!npc)
                    return NULL;

                npc->SetReactState(REACT_PASSIVE);
                npc->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                if (airborne)
                    npc->SetCanFly(true);
                return npc;
            }

            void AddBeam(uint64 caster, uint64 target)
            {
                if (!caster || !target)
                    return;

                FieldBeam beam;
                beam.caster = caster;
                beam.target = target;
                _beams.push_back(beam);
            }

            void RefreshBeams()
            {
                // keep the shield bubble alive
                if (Creature* shield = Unit::GetCreature(*me, _shieldGUID))
                    if (!shield->HasAura(SPELL_FIELD_SHIELD_VISUAL))
                        shield->CastSpell(shield, SPELL_FIELD_SHIELD_VISUAL, true);

                // Unstable Grounding Field (86911) is channeled exactly on the triangle, as long as the field exists
                if (Creature* anchor = Unit::GetCreature(*me, _anchorGUID))
                    if (!anchor->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                        anchor->CastSpell(anchor, SPELL_UNSTABLE_GROUNDING_FIELD, true);

                for (size_t i = 0; i < _beams.size(); ++i)
                {
                    Creature* caster = Unit::GetCreature(*me, _beams[i].caster);
                    Creature* target = Unit::GetCreature(*me, _beams[i].target);
                    if (!caster || !target)
                        continue;

                    // beam still running -> leave it alone to avoid flickering
                    if (caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
                        continue;

                    caster->CastSpell(target, SPELL_GROUNDING_BEAM, true);
                }
            }

            // Step 1: pick a random triangle on the platform, announce it, draw the first corner.
            void StartField()
            {
                EndField();     // safety: never leave an old field behind
                _fieldBusy = true;
                _triangleReady = false;

                Talk(SAY_LIGHTNING);

                me->StopMoving();
                me->SetControlled(true, UNIT_STATE_ROOT);

                // random field center + random rotation of the triangle
                float const twoPi = 2.0f * static_cast<float>(M_PI);
                float const placeAngle = frand(0.0f, twoPi);
                float const placeDist  = frand(0.0f, FIELD_PLACE_RADIUS);
                float const cx = centerPos.GetPositionX() + placeDist * cos(placeAngle);
                float const cy = centerPos.GetPositionY() + placeDist * sin(placeAngle);
                float const cz = centerPos.GetPositionZ();
                _fieldCenter.Relocate(cx, cy, cz, 0.0f);

                float const rotation = frand(0.0f, twoPi);
                for (uint8 i = 0; i < 3; ++i)
                {
                    float const angle = rotation + i * (twoPi / 3.0f);
                    _triangle[i].Relocate(cx + FIELD_RADIUS * cos(angle), cy + FIELD_RADIUS * sin(angle), cz, 0.0f);
                }

                // anchor in the middle - Asaad channels Unstable Grounding Field on it
                if (Creature* anchor = SummonFieldNPC(NPC_UNSTABLE_GROUNDING_FIELD, cx, cy, cz, false))
                {
                    _anchorGUID = anchor->GetGUID();
                    me->SetFacingToObject(anchor);
                    me->CastSpell(anchor, SPELL_UNSTABLE_GROUNDING_FIELD, true);
                    anchor->CastSpell(anchor, SPELL_UNSTABLE_GROUNDING_FIELD, true);
                }

                DrawCorner(0);
                events.ScheduleEvent(EVENT_FIELD_DRAW_SECOND, FIELD_DRAW_STEP);
                events.ScheduleEvent(EVENT_FIELD_REFRESH, FIELD_REFRESH_TIMER);
            }

            // Steps 2-4: lightning orbs appear one after another, each one is linked to the previous one.
            void DrawCorner(uint8 index)
            {
                Creature* orb = SummonFieldNPC(NPC_STORM_TARGET, _triangle[index].GetPositionX(),
                    _triangle[index].GetPositionY(), _triangle[index].GetPositionZ(), false);
                if (!orb)
                    return;

                _vertexGUID[index] = orb->GetGUID();
                orb->CastSpell(orb, VertexOrbSpell[index], true);

                if (index > 0)
                    AddBeam(_vertexGUID[index - 1], _vertexGUID[index]);

                RefreshBeams();
            }

            // Step 5: close the triangle and raise the shield (pyramid tip above the middle, linked to every corner).
            void CloseField()
            {
                AddBeam(_vertexGUID[2], _vertexGUID[0]);

                // shield bubble over the whole triangle (purely visual, protection is done by the immunity logic)
                if (Creature* shield = SummonFieldNPC(NPC_STORM_TARGET, _fieldCenter.GetPositionX(),
                    _fieldCenter.GetPositionY(), _fieldCenter.GetPositionZ() + FIELD_SHIELD_HEIGHT, true))
                {
                    _shieldGUID = shield->GetGUID();
                    shield->SetObjectScale(FIELD_SHIELD_SCALE);
                    shield->CastSpell(shield, SPELL_FIELD_SHIELD_VISUAL, true);
                }

                for (uint8 i = 0; i < 3; ++i)
                {
                    Creature* apex = SummonFieldNPC(NPC_STORM_TARGET, _fieldCenter.GetPositionX(),
                        _fieldCenter.GetPositionY(), _fieldCenter.GetPositionZ() + FIELD_APEX_HEIGHT, true);
                    if (!apex)
                        continue;

                    _apexGUID[i] = apex->GetGUID();
                    AddBeam(_apexGUID[i], _vertexGUID[i]);
                }

                RefreshBeams();
            }

            // Step 6: Asaad moves into the middle of the field and calls down the storm.
            void CastSupremacy()
            {
                me->InterruptNonMeleeSpells(false);
                me->NearTeleportTo(_fieldCenter.GetPositionX(), _fieldCenter.GetPositionY(),
                    _fieldCenter.GetPositionZ(), me->GetOrientation());

                _triangleReady = true;
                me->CastSpell(me, SPELL_SUPREMACY_OF_THE_STORM, true);

                // lightning strike targets all over the platform (pure atmosphere)
                for (uint32 i = 0; i < STORM_TARGET_COUNT; ++i)
                {
                    Position pos;
                    me->GetRandomPoint(centerPos, 40.0f, pos);
                    me->SummonCreature(NPC_STORM_TARGET, pos.GetPositionX(), pos.GetPositionY(),
                        centerPos.GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, SUPREMACY_DURATION + 1500);
                }
            }

            // Players inside the triangle become immune to the storm, players outside lose it again.
            // This is done server side, so protection works even if no spell_script_names rows exist.
            static void SetFieldImmunity(Player* player, bool apply)
            {
                player->ApplySpellImmune(SPELL_UNSTABLE_GROUNDING_FIELD, IMMUNITY_ID, SPELL_SUPREMACY_OF_THE_STORM, apply);
                player->ApplySpellImmune(SPELL_UNSTABLE_GROUNDING_FIELD, IMMUNITY_ID, SPELL_SUPREMACY_TICK, apply);
                player->ApplySpellImmune(SPELL_UNSTABLE_GROUNDING_FIELD, IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_NATURE, apply);
            }

            void UpdateProtection()
            {
                Map* map = me->GetMap();
                if (!map)
                    return;

                Map::PlayerList const& players = map->GetPlayers();
                for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                {
                    Player* player = itr->getSource();
                    if (!player)
                        continue;

                    bool const inside = player->isAlive() && IsInsideField(player);
                    bool const tracked = _protectedGUIDs.find(player->GetGUID()) != _protectedGUIDs.end();

                    if (inside && !tracked)
                    {
                        SetFieldImmunity(player, true);
                        _protectedGUIDs.insert(player->GetGUID());
                    }
                    else if (!inside && tracked)
                    {
                        SetFieldImmunity(player, false);
                        _protectedGUIDs.erase(player->GetGUID());
                    }
                }
            }

            void ClearProtection()
            {
                if (_protectedGUIDs.empty())
                    return;

                if (Map* map = me->GetMap())
                {
                    Map::PlayerList const& players = map->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                        if (Player* player = itr->getSource())
                            if (_protectedGUIDs.find(player->GetGUID()) != _protectedGUIDs.end())
                                SetFieldImmunity(player, false);
                }
                _protectedGUIDs.clear();
            }

            // Final step / reset: remove the whole field and give Asaad his freedom back.
            void EndField()
            {
                bool const wasBusy = _fieldBusy;

                ClearProtection();

                for (uint8 i = 0; i < 3; ++i)
                {
                    if (Creature* c = Unit::GetCreature(*me, _vertexGUID[i]))
                        c->DespawnOrUnsummon();
                    if (Creature* c = Unit::GetCreature(*me, _apexGUID[i]))
                        c->DespawnOrUnsummon();
                }
                if (Creature* c = Unit::GetCreature(*me, _anchorGUID))
                    c->DespawnOrUnsummon();
                if (Creature* c = Unit::GetCreature(*me, _shieldGUID))
                    c->DespawnOrUnsummon();

                ResetFieldState();

                if (me->HasUnitState(UNIT_STATE_ROOT))
                    me->SetControlled(false, UNIT_STATE_ROOT);

                if (instance)
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GROUNDING_FIELD_BUFF);

                if (wasBusy && me->isAlive())
                    if (Unit* victim = me->GetVictim())
                        me->GetMotionMaster()->MoveChase(victim);
            }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return GetVortexPinnacleAI<script_impl>(creature);
        }
};

// ---------------------------------------------------------------------------
// Passive helper AI for the field anchor (46492). Everything is driven by the boss now.
// ---------------------------------------------------------------------------
class npc_asaad_grounding_field_trigger : public CreatureScript
{
    public:
        npc_asaad_grounding_field_trigger() : CreatureScript("npc_asaad_grounding_field_trigger")
        {
        }

        struct script_impl : public ScriptedAI
        {
            script_impl(Creature* creature) : ScriptedAI(creature) { }

            void Reset()
            {
                me->SetReactState(REACT_PASSIVE);
            }

            void AttackStart(Unit* /*who*/) { }
            void MoveInLineOfSight(Unit* /*who*/) { }
            void UpdateAI(uint32 const /*diff*/) { }
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new script_impl(creature);
        }
};

class npc_skyfall_star : public CreatureScript
{
public:
    npc_skyfall_star() : CreatureScript("npc_skyfall_star") { }

    struct npc_skyfall_starAI : public ScriptedAI
    {
        npc_skyfall_starAI(Creature* creature) : ScriptedAI(creature) { }

        void EnterCombat(Unit* /*who*/)
        {
            _events.ScheduleEvent(EVENT_ARCANE_BARRAGE, urand(3000, 10000));
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            _events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = _events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_ARCANE_BARRAGE:
                        if (Player* player = me->FindNearestPlayer(55.0f))
                        {
                            me->AddThreat(player, 55.0f);
                            me->AI()->AttackStart(player);
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100, true))
                                DoCast(target, SPELL_ARCANE_BARRAGE, true);
                        }
                        _events.ScheduleEvent(EVENT_ARCANE_BARRAGE, urand(3000, 5000));
                        break;
                    default:
                        break;
                }
            }
        }

    private:
        EventMap _events;
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_skyfall_starAI(creature);
    }
};

class achievement_not_static_at_all : public AchievementCriteriaScript
{
    bool OnCheck(Player* player, Unit* target)
    {
        if (!target || !target->ToCreature())
            return false;

        boss_asaad::script_impl* ai = CAST_AI(boss_asaad::script_impl, target->ToCreature()->AI());
        if (!ai)
            return false;

        std::list<uint64> const& failed = ai->failedAchievementGUIDs;
        for (std::list<uint64>::const_iterator itr = failed.begin(); itr != failed.end(); ++itr)
            if (player->GetGUID() == *itr)
                return false;

        return true;
    }

public:
    achievement_not_static_at_all() : AchievementCriteriaScript("achievement_not_static_at_all"){}
};

class spell_asaad_static_cling : public SpellScriptLoader
{
    class StaticClingCheck
    {
        public:
            StaticClingCheck()
            {
            }

            bool operator() (WorldObject* obj)
            {
                if (Unit *target = obj->ToUnit())
                    if (target->HasUnitMovementFlag(MOVEMENTFLAG_FALLING))
                        return true;
                return false;
            }
    };

public:
    spell_asaad_static_cling() : SpellScriptLoader("spell_asaad_static_cling")
    {
    }

    class script_impl : public SpellScript
    {
        PrepareSpellScript(script_impl);

        bool Load()
        {
            return true;
        }

        void FilterTargets(std::list<WorldObject*>& unitList)
        {
            unitList.remove_if(StaticClingCheck());
        }

        void Register()
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(script_impl::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(script_impl::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENEMY);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new script_impl();
    }
};

// ---------------------------------------------------------------------------
// Supremacy of the Storm: everybody INSIDE the triangle is removed from the target list.
// ---------------------------------------------------------------------------
namespace AsaadField
{
    // Finds Asaad's AI from whatever unit cast the spell (Asaad himself or one of his triggers).
    boss_asaad::script_impl* GetAsaadAI(WorldObject* source)
    {
        if (!source)
            return NULL;

        Creature* asaad = source->ToCreature();
        if (!asaad || asaad->GetEntry() != NPC_ASAAD)
            asaad = source->FindNearestCreature(NPC_ASAAD, 250.0f, true);

        if (!asaad || !asaad->AI())
            return NULL;

        return CAST_AI(boss_asaad::script_impl, asaad->AI());
    }

    class ProtectedByFieldCheck
    {
        public:
            explicit ProtectedByFieldCheck(boss_asaad::script_impl const* ai) : _ai(ai) { }

            bool operator() (WorldObject* object) const
            {
                return _ai->IsFieldProtecting() && _ai->IsInsideField(object);
            }

        private:
            boss_asaad::script_impl const* _ai;
    };
}

class spell_asaad_supremacy_entry : public SpellScriptLoader
{
public:
    spell_asaad_supremacy_entry() : SpellScriptLoader("spell_asaad_supremacy_entry") {}

    class spell_asaad_supremacy_entry_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_asaad_supremacy_entry_SpellScript);

        bool Load()
        {
            return true;
        }

        void FilterTargets(std::list<WorldObject*>& unitList)
        {
            if (boss_asaad::script_impl* ai = AsaadField::GetAsaadAI(GetCaster()))
                unitList.remove_if(AsaadField::ProtectedByFieldCheck(ai));
        }

        void Register()
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_supremacy_entry_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_asaad_supremacy_entry_SpellScript();
    }
};

class spell_asaad_supremacy_dummy : public SpellScriptLoader
{
public:
    spell_asaad_supremacy_dummy() : SpellScriptLoader("spell_asaad_supremacy_dummy") {}

    class spell_asaad_supremacy_dummy_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_asaad_supremacy_dummy_SpellScript);

        bool Load()
        {
            return true;
        }

        void FilterTargets(std::list<WorldObject*>& unitList)
        {
            if (boss_asaad::script_impl* ai = AsaadField::GetAsaadAI(GetCaster()))
                unitList.remove_if(AsaadField::ProtectedByFieldCheck(ai));
        }

        void Register()
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_asaad_supremacy_dummy_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_asaad_supremacy_dummy_SpellScript();
    }
};

void AddSC_boss_asaad()
{
    new boss_asaad();
    new npc_asaad_grounding_field_trigger();
    new npc_skyfall_star();
    new achievement_not_static_at_all();
    new spell_asaad_static_cling();
    new spell_asaad_supremacy_entry();
    new spell_asaad_supremacy_dummy();
}
