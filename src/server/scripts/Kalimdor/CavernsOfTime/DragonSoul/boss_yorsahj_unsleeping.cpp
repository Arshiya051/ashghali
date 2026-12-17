
/* ScriptData
SDName: boss_unsleeping
SD%Complete: ~95%
SDComment:
SDCategory: Boss Unsleeping
EndScriptData
*/

#include "ScriptPCH.h"
#include "dragon_soul.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include <algorithm>
#include <vector>
#include <map>

// ---------------------------------------------------------------------------------
//  Yor'sahj the Unsleeping - v2 (Wowhead / encounter-guide based, all 4 modes)
//   * the boss can now be MOVED by the tank (chase watchdog, see UpdateChase)
//   * only the 6 real globule combinations exist (3 globules normal, 4 heroic)
//   * every globule buff lasts 60 s, the next set is called after 75 s (first one after 20 s)
//   * as soon as ONE globule of a set dies, the other globules of the set become immune
//   * globules follow the boss even if he is moved
//   * Searing Blood: the 3 (10 man) / 8 (25 man) players FARTHEST from the boss
//   * Glowing Blood: Void Bolt splash on the whole raid + attack speed +50 % + abilities x2
//   * Deep Corruption: every 5th heal/absorb received by a player detonates on the raid
// ---------------------------------------------------------------------------------

// Void Bolt splash while the boss has Glowing Blood. Set to false if the DBC spell
// already does the splash by itself on your core (you would see it twice).
static bool const YORSAHJ_SCRIPT_GLOWING_SPLASH = true;
// Deep Corruption detonation counted by the script (every 5th heal/absorb of a player).
// Set to false if the DBC aura already detonates by itself.
static bool const YORSAHJ_SCRIPT_DEEP_CORRUPTION = true;

//                                        10N     25N     10H     25H
static uint32 const GlowingSplashDamage[4]   = { 36000, 41400, 50000, 59000 };
static uint32 const DeepCorruptionDamage[4]  = { 50000, 55000, 97000, 97000 };

enum YorsahjMisc
{
    GLOBULE_BUFF_DURATION   = 60000,   // every globule buff lasts 60 seconds
    GLOBULE_FIRST_SUMMON    = 20000,   // tank & spank for the first 20 seconds
    GLOBULE_SUMMON_INTERVAL = 75000,   // next set when 15 s of the buffs are left
    DEEP_CORRUPTION_STACKS  = 5,       // every fifth heal / absorb detonates
    DEEP_CORRUPTION_RESET   = 25000,   // stacks reset after 25 s
    POINT_FOLLOW_TANK       = 10
};

// globule colour indexes (same order as the arrays below)
//   0 black(dark) 1 blue(cobalt) 2 red(crimson) 3 yellow(glowing) 4 green(acidic) 5 purple(shadowed)
// The only combinations ever seen in the real encounter:
static uint8 const GlobuleCombosNormal[6][3] =
{
    { 0, 1, 3 },   // black  blue   yellow
    { 0, 4, 2 },   // black  green  red
    { 0, 5, 2 },   // black  purple red
    { 1, 4, 5 },   // blue   green  purple
    { 1, 5, 3 },   // blue   purple yellow
    { 4, 2, 3 }    // green  red    yellow
};

static uint8 const GlobuleCombosHeroic[6][4] =
{
    { 0, 1, 4, 5 },   // black blue   green  purple
    { 0, 1, 4, 2 },   // black blue   green  red
    { 0, 1, 5, 3 },   // black blue   purple yellow
    { 0, 4, 2, 3 },   // black green  red    yellow
    { 0, 5, 2, 3 },   // black purple red    yellow
    { 1, 4, 5, 3 }    // blue  green  purple yellow
};

enum Events
{
    EVENT_DEEP_CORRUPTION = 1,
    EVENT_BLOOD_SUMMON,
    EVENT_VOID_BOLT,
    EVENT_SEARING_BLOOD,
    EVENT_MANA_VOID,
    EVENT_PSYCHIC_SLICE,
    EVENT_FORGOTTEN_ONE,
    EVENT_DIGESTIVE_ACID,
    EVENT_BERSERK,
};

enum Spells
{
    SPELL_VOID_BOLT                = 104849,
    SPELL_SEARING_BLOOD            = 105033,
    SPELL_MANA_VOID                = 108223,
    SPELL_MANA_DIFFUSION            = 105539,
    SPELL_PSYCHIC_SLICE             = 105671,
    SPELL_DIGESTIVE_ACID             = 105573,
    SPELL_DEEP_CORRUPTION           = 105171,
    SPELL_BERSERK                   = 26662,

    SPELL_FUSING_VAPORS             = 103968,
    SPELL_BLACK_BLOOD_OF_SHUMA      = 104894,
    SPELL_COBALT_BLOOD_OF_SHUMA     = 105027,
    SPELL_CRIMSON_BLOOD_OF_SHUMA    = 104897,
    SPELL_GLOWING_BLOOD_OF_SHUMA    = 104901,
    SPELL_ACIDIC_BLOOD_OF_SHUMA     = 104898,
    SPELL_SHADOWED_BLOOD_OF_SHUMA   = 104896
};

Position const SummonPositions[6] =
{
    {-1808.229f, -3136.739f, -173.479f, 0.0f},
    {-1722.599f, -3137.159f, -173.389f, 0.0f},
    {-1662.959f, -2992.280f, -173.514f, 0.0f},
    {-1863.989f, -2993.09f, -174.110f, 0.0f},
    {-1723.76f, -2935.33f, -174.029f, 0.0f},
    {-1663.89f, -3077.129f, -174.479f, 0.0f}
};

Position const SummonMvPositions[6] =
{
    {-1796.594f, -3024.409f, -182.306f, 0.0f},
    {-1783.245f, -3059.68f, -182.314f, 0.0f},
    {-1755.26f, -3064.184f, -182.333f, 0.0f},
    {-1734.958f, -3035.269f, -182.309f, 0.0f},
    {-1750.737f, -3007.436f, -182.33f, 0.0f},
    {-1776.138f, -3006.868f, -182.352f, 0.0f}
};

Position const forgotten[3] =
{
    {-1751.113f, -3053.262f, -182.419f, 0.0f},
    {-1749.293f, -3029.235f, -182.467f, 0.0f},
    {-1769.257f, -3015.926f, -182.465f, 0.0f}
};

Position const forgotten2[3] =
{
    {-1757.747f, -3022.175f, -182.456f, 0.0f},
    {-1751.185f, -3055.640f, -182.397f, 0.0f},
    {-1771.954f, -3045.487f, -182.456f, 0.0f}
};

Position const forgotten3[3] =
{
    {-1776.708f, -3061.167f, -182.352f, 0.0f},
    {-1782.33f, -3042.601f, -182.46f, 0.0f},
    {-1751.269f, -3029.05f, -182.46f, 0.0f}
};

enum npc
{
    NPC_BLACK_BLOOD    = 55867,
    NPC_COBLAT_BLOOD   = 55866,
    NPC_CRIMSON_BLOOD  = 55865,
    NPC_GLOWING_BLOOD  = 55864,
    NPC_ACIDIC_BLOOD   = 55862,
    NPC_SHADOWED_BLOOD = 55863,
    NPC_MANA_VOID      = 56231,
    NPC_FORGOTTEN_ONE  = 56265
};

static uint32 const GlobuleEntryByIndex[6] =
{
    NPC_BLACK_BLOOD, NPC_COBLAT_BLOOD, NPC_CRIMSON_BLOOD, NPC_GLOWING_BLOOD, NPC_ACIDIC_BLOOD, NPC_SHADOWED_BLOOD
};

static uint8 GetBloodSpawnIndex(uint32 entry)
{
    switch (entry)
    {
        case NPC_BLACK_BLOOD:    return 0;
        case NPC_COBLAT_BLOOD:   return 1;
        case NPC_CRIMSON_BLOOD:  return 2;
        case NPC_GLOWING_BLOOD:  return 3;
        case NPC_ACIDIC_BLOOD:   return 4;
        case NPC_SHADOWED_BLOOD: return 5;
        default:                 return 0;
    }
}

enum Says
{
    YELL             = 0,
    WHISPER_DEATH    = 1,
    WHISPER_KILL_ALL = 2,
    WHISPER_KILL     = 3,
    WHISPER_AGGRO    = 4
};

// sorts "farthest first" for Searing Blood
struct YorsahjFarthestFirst
{
    bool operator()(std::pair<float, Player*> const& a, std::pair<float, Player*> const& b) const
    {
        return a.first > b.first;
    }
};

class boss_unsleeping : public CreatureScript
{
public:
    boss_unsleeping() : CreatureScript("boss_unsleeping") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetDragonSoulAI<boss_unsleepingAI>(creature);
    }

    struct boss_unsleepingAI : public BossAI
    {
        boss_unsleepingAI(Creature* creature)
            : BossAI(creature, BOSS_UNSLEEPING)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        EventMap events;
        uint8 mana_void_count;

        // chase watchdog (lets the tank move the boss)
        uint32 chaseTimer;
        float  lastX, lastY;
        uint8  stuckTicks;
        bool   chaseBroken;

        // Glowing Blood attack speed
        bool   hasteApplied;

        // Deep Corruption bookkeeping
        bool   deepActive;
        uint32 deepPollTimer;
        uint32 deepResetTimer;
        std::map<uint64, uint32> deepLastHealth;
        std::map<uint64, uint8>  deepStacks;

        uint8 GetModeIndex() const
        {
            switch (me->GetMap()->GetDifficulty())
            {
                case RAID_DIFFICULTY_25MAN_NORMAL: return 1;
                case RAID_DIFFICULTY_10MAN_HEROIC: return 2;
                case RAID_DIFFICULTY_25MAN_HEROIC: return 3;
                default:                           return 0;
            }
        }

        bool Is25Man() const
        {
            uint8 m = GetModeIndex();
            return m == 1 || m == 3;
        }

        bool HasGlowing() const
        {
            return me->HasAura(SPELL_GLOWING_BLOOD_OF_SHUMA);
        }

        void ResetMovementState()
        {
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            me->SetControlled(false, UNIT_STATE_ROOT);
            me->SetReactState(REACT_AGGRESSIVE);
            chaseTimer  = 0;
            lastX       = me->GetPositionX();
            lastY       = me->GetPositionY();
            stuckTicks  = 0;
            chaseBroken = false;
        }

        void Reset()
        {
            events.Reset();
            mana_void_count = 0;
            hasteApplied    = false;
            deepActive      = false;
            deepPollTimer   = 0;
            deepResetTimer  = 0;
            deepLastHealth.clear();
            deepStacks.clear();

            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEEP_CORRUPTION);

            me->RemoveAurasDueToSpell(SPELL_BLACK_BLOOD_OF_SHUMA);
            me->RemoveAurasDueToSpell(SPELL_COBALT_BLOOD_OF_SHUMA);
            me->RemoveAurasDueToSpell(SPELL_CRIMSON_BLOOD_OF_SHUMA);
            me->RemoveAurasDueToSpell(SPELL_GLOWING_BLOOD_OF_SHUMA);
            me->RemoveAurasDueToSpell(SPELL_ACIDIC_BLOOD_OF_SHUMA);
            me->RemoveAurasDueToSpell(SPELL_SHADOWED_BLOOD_OF_SHUMA);

            ResetMovementState();

            instance->SetData(DATA_PORTALS_ON_OFF, DONE);
            _Reset();
        }

        void EnterCombat(Unit* /*who*/)
        {
            events.ScheduleEvent(EVENT_BLOOD_SUMMON, GLOBULE_FIRST_SUMMON);
            events.ScheduleEvent(EVENT_VOID_BOLT, urand(5000, 7000));
            events.ScheduleEvent(EVENT_DEEP_CORRUPTION, 1000);
            events.ScheduleEvent(EVENT_BERSERK, 600000);          // 10 minute enrage, all modes

            events.ScheduleEvent(EVENT_SEARING_BLOOD, 1);
            events.ScheduleEvent(EVENT_MANA_VOID, 1);
            events.ScheduleEvent(EVENT_FORGOTTEN_ONE, 1);
            events.ScheduleEvent(EVENT_DIGESTIVE_ACID, 1);

            instance->SetBossState(BOSS_UNSLEEPING, IN_PROGRESS);
            instance->SetData(DATA_PORTALS_ON_OFF, SPECIAL);

            Talk(WHISPER_AGGRO);
            mana_void_count = 0;

            ResetMovementState();

            _EnterCombat();
        }

        // ---------------------------------------------------------------------
        //  The tank must be able to move the boss. Normal chase is used; if the boss
        //  does not move although the victim is out of melee range (root flag left over,
        //  no navmesh path on this map, ...) the watchdog un-roots him, re-issues the
        //  chase and finally walks to the victim with plain point movement.
        // ---------------------------------------------------------------------
        void UpdateChase(uint32 const diff)
        {
            chaseTimer += diff;
            if (chaseTimer < 1000)
                return;
            chaseTimer = 0;

            Unit* victim = me->GetVictim();
            if (!victim || me->HasUnitState(UNIT_STATE_CASTING))
            {
                lastX = me->GetPositionX();
                lastY = me->GetPositionY();
                stuckTicks = 0;
                return;
            }

            if (me->IsWithinMeleeRange(victim))
            {
                lastX = me->GetPositionX();
                lastY = me->GetPositionY();
                stuckTicks = 0;
                return;
            }

            float dx = me->GetPositionX() - lastX;
            float dy = me->GetPositionY() - lastY;
            lastX = me->GetPositionX();
            lastY = me->GetPositionY();

            if (dx * dx + dy * dy > 0.25f)       // still walking
            {
                stuckTicks = 0;
                return;
            }

            ++stuckTicks;

            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            me->SetControlled(false, UNIT_STATE_ROOT);
            me->SetReactState(REACT_AGGRESSIVE);

            if (!chaseBroken && stuckTicks == 1)
            {
                me->GetMotionMaster()->MoveChase(victim);
                return;
            }

            // chase did not move the boss -> walk to the victim ourselves
            chaseBroken = true;

            float angle = victim->GetAngle(me);
            float x = victim->GetPositionX() + cos(angle) * 3.0f;
            float y = victim->GetPositionY() + sin(angle) * 3.0f;
            float z = victim->GetPositionZ();
            me->GetMotionMaster()->MovePoint(POINT_FOLLOW_TANK, x, y, z);
        }

        // ---------------------------------------------------------------------
        //  Glowing Blood: attack speed +50 %
        // ---------------------------------------------------------------------
        void UpdateGlowingHaste()
        {
            bool glowing = HasGlowing();

            if (glowing && !hasteApplied)
            {
                // do not stack on top of a haste effect that the DBC aura may already give
                if (me->GetAttackTime(BASE_ATTACK) >= 1900)
                {
                    me->ApplyAttackTimePercentMod(BASE_ATTACK, 50.0f, true);
                    hasteApplied = true;
                }
            }
            else if (!glowing && hasteApplied)
            {
                me->ApplyAttackTimePercentMod(BASE_ATTACK, 50.0f, false);
                hasteApplied = false;
            }
        }

        // ---------------------------------------------------------------------
        //  Deep Corruption: every 5th heal / absorb received by a player makes the
        //  corruption detonate for shadow damage on the whole raid.
        // ---------------------------------------------------------------------
        void PollDeepCorruption(uint32 const diff)
        {
            if (!YORSAHJ_SCRIPT_DEEP_CORRUPTION || !deepActive)
                return;

            deepPollTimer += diff;
            if (deepPollTimer < 250)
                return;
            deepPollTimer = 0;

            std::vector<Player*> alive;
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (p && p->isAlive() && !p->isGameMaster())
                    alive.push_back(p);
            }

            bool detonate = false;

            for (std::vector<Player*>::iterator itr = alive.begin(); itr != alive.end(); ++itr)
            {
                Player* p = *itr;
                uint64 guid = p->GetGUID();
                uint32 hp = p->GetHealth();

                std::map<uint64, uint32>::iterator last = deepLastHealth.find(guid);
                if (last != deepLastHealth.end() && hp > last->second)
                {
                    uint8& stacks = deepStacks[guid];
                    ++stacks;

                    if (Aura* aura = p->GetAura(SPELL_DEEP_CORRUPTION))
                        aura->SetStackAmount(stacks > 0 ? stacks : 1);

                    if (stacks >= DEEP_CORRUPTION_STACKS)
                    {
                        stacks = 0;
                        detonate = true;
                    }
                }

                deepLastHealth[guid] = hp;
            }

            if (!detonate)
                return;

            uint32 damage = DeepCorruptionDamage[GetModeIndex()];

            for (std::vector<Player*>::iterator itr = alive.begin(); itr != alive.end(); ++itr)
            {
                Player* p = *itr;
                if (!p->isAlive())
                    continue;

                me->DealDamage(p, damage, NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, NULL, false);
                deepLastHealth[p->GetGUID()] = p->GetHealth();
            }
        }

        void StartDeepCorruptionCycle()
        {
            deepStacks.clear();
            deepLastHealth.clear();
            deepActive = true;
            deepPollTimer = 0;

            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (!player || !player->isAlive())
                    continue;

                me->CastSpell(player, SPELL_DEEP_CORRUPTION, true);
                deepLastHealth[player->GetGUID()] = player->GetHealth();
            }
        }

        void SummonGlobules()
        {
            uint8 count = IsHeroic() ? 4 : 3;
            uint8 const* combo;

            if (IsHeroic())
                combo = GlobuleCombosHeroic[urand(0, 5)];
            else
                combo = GlobuleCombosNormal[urand(0, 5)];

            for (uint8 i = 0; i < count; ++i)
            {
                uint8 color = combo[i];
                me->SummonCreature(
                    GlobuleEntryByIndex[color],
                    SummonPositions[color],
                    TEMPSUMMON_MANUAL_DESPAWN);
            }
        }

        void UpdateAI(uint32 const diff)
        {
            if (!UpdateVictim())
                return;

            UpdateChase(diff);
            UpdateGlowingHaste();
            PollDeepCorruption(diff);

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_BLOOD_SUMMON:
                    {
                        // Normal modes: 3 globules, heroic modes: 4 globules - always one of
                        // the 6 combinations that exist in the real encounter.
                        SummonGlobules();

                        Talk(YELL);
                        events.ScheduleEvent(EVENT_BLOOD_SUMMON, GLOBULE_SUMMON_INTERVAL);
                        break;
                    }

                    case EVENT_BERSERK:
                        DoCast(me, SPELL_BERSERK, true);
                        break;

                    case EVENT_DEEP_CORRUPTION:
                        if (me->HasAura(SPELL_SHADOWED_BLOOD_OF_SHUMA))
                        {
                            // (re)start the 25 s corruption cycle on every player
                            StartDeepCorruptionCycle();
                            events.ScheduleEvent(EVENT_DEEP_CORRUPTION, DEEP_CORRUPTION_RESET);
                        }
                        else
                        {
                            if (deepActive)
                            {
                                // the Shadowed buff ran out: corruption is removed from the raid
                                deepActive = false;
                                deepStacks.clear();
                                deepLastHealth.clear();
                                instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEEP_CORRUPTION);
                            }
                            events.ScheduleEvent(EVENT_DEEP_CORRUPTION, 1000);
                        }
                        break;

                    case EVENT_VOID_BOLT:
                    {
                        if (Unit* victim = me->GetVictim())
                            DoCast(victim, SPELL_VOID_BOLT);

                        // Glowing Blood: Void Bolt also hits everybody nearby
                        if (YORSAHJ_SCRIPT_GLOWING_SPLASH && HasGlowing())
                        {
                            uint32 splash = GlowingSplashDamage[GetModeIndex()];
                            Unit* victim = me->GetVictim();

                            Map::PlayerList const& players = me->GetMap()->GetPlayers();
                            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                            {
                                Player* p = itr->getSource();
                                if (!p || !p->isAlive() || p == victim)
                                    continue;

                                me->DealDamage(p, splash, NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, NULL, false);
                            }
                        }

                        // Glowing Blood: abilities are used twice as often
                        events.ScheduleEvent(
                            EVENT_VOID_BOLT,
                            HasGlowing() ? urand(2500, 3500) : urand(5000, 7000));
                        break;
                    }

                    case EVENT_SEARING_BLOOD:
                        if (me->HasAura(SPELL_CRIMSON_BLOOD_OF_SHUMA))
                        {
                            // 3 players (10 man) / 8 players (25 man), always the ones that stand
                            // FARTHEST away from the boss; damage grows with the distance.
                            std::vector<std::pair<float, Player*> > candidates;
                            Map::PlayerList const& players = me->GetMap()->GetPlayers();
                            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                            {
                                Player* p = itr->getSource();
                                if (p && p->isAlive() && !p->isGameMaster())
                                    candidates.push_back(std::make_pair(me->GetDistance(p), p));
                            }

                            std::sort(candidates.begin(), candidates.end(), YorsahjFarthestFirst());

                            size_t wanted = Is25Man() ? 8 : 3;
                            for (size_t i = 0; i < candidates.size() && i < wanted; ++i)
                                me->CastSpell(candidates[i].second, SPELL_SEARING_BLOOD, true);

                            events.ScheduleEvent(
                                EVENT_SEARING_BLOOD,
                                HasGlowing() ? 5000 : 10000);
                        }
                        else
                            events.ScheduleEvent(EVENT_SEARING_BLOOD, 1000);
                        break;

                    case EVENT_MANA_VOID:
                    {
                        uint32 nextCheck = 1000;

                        if (me->HasAura(SPELL_COBALT_BLOOD_OF_SHUMA))
                        {
                            uint8 maximumVoids = HasGlowing() ? 2 : 1;

                            if (mana_void_count < maximumVoids)
                            {
                                me->SummonCreature(
                                    NPC_MANA_VOID,
                                    SummonMvPositions[urand(0, 5)],
                                    TEMPSUMMON_MANUAL_DESPAWN);

                                ++mana_void_count;

                                if (mana_void_count < maximumVoids)
                                    nextCheck = 30000;
                            }
                        }
                        else
                            mana_void_count = 0;

                        events.ScheduleEvent(EVENT_MANA_VOID, nextCheck);
                        break;
                    }

                    case EVENT_FORGOTTEN_ONE:
                        if (me->HasAura(SPELL_BLACK_BLOOD_OF_SHUMA))
                        {
                            switch (urand(1, 3))
                            {
                                case 1:
                                    for (int8 i = 0; i < 3; ++i)
                                        me->SummonCreature(NPC_FORGOTTEN_ONE, forgotten[i], TEMPSUMMON_TIMED_DESPAWN, 60000);
                                    break;

                                case 2:
                                    for (int8 i = 0; i < 3; ++i)
                                        me->SummonCreature(NPC_FORGOTTEN_ONE, forgotten2[i], TEMPSUMMON_TIMED_DESPAWN, 60000);
                                    break;

                                case 3:
                                    for (int8 i = 0; i < 3; ++i)
                                        me->SummonCreature(NPC_FORGOTTEN_ONE, forgotten3[i], TEMPSUMMON_TIMED_DESPAWN, 60000);
                                    break;
                            }

                            events.ScheduleEvent(
                                EVENT_FORGOTTEN_ONE,
                                HasGlowing() ? 12500 : 25000);
                        }
                        else
                            events.ScheduleEvent(EVENT_FORGOTTEN_ONE, 1000);
                        break;

                    case EVENT_DIGESTIVE_ACID:
                        // random raid member; the spell hurts everybody within 4 yards of him too
                        if (me->HasAura(SPELL_ACIDIC_BLOOD_OF_SHUMA))
                        {
                            if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                                DoCast(target, SPELL_DIGESTIVE_ACID);

                            events.ScheduleEvent(
                                EVENT_DIGESTIVE_ACID,
                                HasGlowing() ? 5000 : 10000);
                        }
                        else
                            events.ScheduleEvent(EVENT_DIGESTIVE_ACID, 1000);
                        break;

                    default:
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }

        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);
        }

        void JustReachedHome()
        {
            _JustReachedHome();

            if (hasteApplied)
            {
                me->ApplyAttackTimePercentMod(BASE_ATTACK, 50.0f, false);
                hasteApplied = false;
            }

            instance->SetBossState(BOSS_UNSLEEPING, FAIL);
            instance->SetData(DATA_PORTALS_ON_OFF, FAIL);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEEP_CORRUPTION);

            Talk(WHISPER_KILL_ALL);
        }

        void KilledUnit(Unit* /*victim*/)
        {
            Talk(WHISPER_KILL);
        }

        void JustDied(Unit* /*killer*/)
        {
            instance->SetBossState(BOSS_UNSLEEPING, DONE);
            instance->SetData(DATA_PORTALS_ON_OFF, DONE);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEEP_CORRUPTION);

            Talk(WHISPER_DEATH);
            _JustDied();

            Unit* portal = me->FindNearestCreature(
                NPC_PORTAL_WYRMREST_BASE, 20.0f);

            if (!portal)
                me->SummonCreature(
                    NPC_PORTAL_WYRMREST_BASE,
                    me->GetPositionX(),
                    me->GetPositionY(),
                    me->GetPositionZ() + 3,
                    1.5f,
                    DS_PORTAL_SUMMON_TYPE);
        }
    };
};

class npc_blood : public CreatureScript
{
public:
    npc_blood() : CreatureScript("npc_blood") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetDragonSoulAI<npc_bloodAI>(creature);
    }

    struct npc_bloodAI : public ScriptedAI
    {
        npc_bloodAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        EventMap events;
        bool blood;
        bool vaporsUsed;
        uint32 followTimer;

        void Reset()
        {
            me->SetInCombatWithZone();
            vaporsUsed = false;
            followTimer = 1000;
            // NOTE: SPELL_FUSING_VAPORS is no longer applied as an aura on the globule.
            // The DBC spell heals every ally in range (including Yor'sahj himself),
            // which made the boss heal massively with every globule. The real
            // mechanic is scripted below in DamageTaken().
            me->SetSpeed(MOVE_RUN, 0.7f);
            blood = true;

            // Globules cannot be stunned or slowed.
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SNARE, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);

            WalkToBoss();

            if (me->GetEntry() == NPC_BLACK_BLOOD)
                me->AddAura(SPELL_BLACK_BLOOD_OF_SHUMA, me);

            if (me->GetEntry() == NPC_COBLAT_BLOOD)
                me->AddAura(SPELL_COBALT_BLOOD_OF_SHUMA, me);

            if (me->GetEntry() == NPC_CRIMSON_BLOOD)
                me->AddAura(SPELL_CRIMSON_BLOOD_OF_SHUMA, me);

            if (me->GetEntry() == NPC_GLOWING_BLOOD)
                me->AddAura(SPELL_GLOWING_BLOOD_OF_SHUMA, me);

            if (me->GetEntry() == NPC_ACIDIC_BLOOD)
                me->AddAura(SPELL_ACIDIC_BLOOD_OF_SHUMA, me);

            if (me->GetEntry() == NPC_SHADOWED_BLOOD)
                me->AddAura(SPELL_SHADOWED_BLOOD_OF_SHUMA, me);

            events.Reset();
        }

        // the boss can be moved by the tank, so the globules always walk to where he is NOW
        void WalkToBoss()
        {
            if (Creature* boss = me->FindNearestCreature(NPC_UNSLEEPING, 150.0f, true))
            {
                me->GetMotionMaster()->MovePoint(
                    0,
                    boss->GetPositionX(),
                    boss->GetPositionY(),
                    boss->GetPositionZ());
            }
        }

        // Fusing Vapors (Wowhead): when a globule drops below 50% health it emits
        // vapors that heal all OTHER active globules for 5% of their max health.
        // Once per globule, and never heals Yor'sahj.
        void DamageTaken(Unit* /*doneBy*/, uint32& damage)
        {
            if (vaporsUsed)
                return;

            uint32 health = me->GetHealth();
            uint32 remaining = (health > damage) ? (health - damage) : 0;

            if (remaining * 100 >= me->GetMaxHealth() * 50)
                return;

            vaporsUsed = true;

            for (uint8 i = 0; i < 6; ++i)
            {
                std::list<Creature*> others;
                GetCreatureListWithEntryInGrid(others, me, GlobuleEntryByIndex[i], 200.0f);

                for (std::list<Creature*>::iterator itr = others.begin(); itr != others.end(); ++itr)
                {
                    Creature* other = *itr;
                    if (!other || other == me || !other->isAlive())
                        continue;

                    uint32 heal = other->CountPctFromMaxHealth(5);
                    uint32 cur = other->GetHealth();
                    uint32 max = other->GetMaxHealth();
                    other->SetHealth(cur + heal > max ? max : cur + heal);
                }
            }
        }

        void UpdateAI(uint32 const diff)
        {
            if (!blood)
                return;

            Creature* boss = me->FindNearestCreature(
                NPC_UNSLEEPING, 150.0f, true);

            if (!boss || !boss->isInCombat())
            {
                me->DespawnOrUnsummon();
                return;
            }

            if (me->GetDistance(boss) > 2.0f + boss->GetObjectSize())
            {
                // keep following the boss, even if the tank pulled him somewhere else
                if (followTimer <= diff)
                {
                    followTimer = 1000;
                    WalkToBoss();
                }
                else
                    followTimer -= diff;

                return;
            }

            blood = false;

            uint32 spell = 0;

            switch (me->GetEntry())
            {
                case NPC_BLACK_BLOOD:    spell = SPELL_BLACK_BLOOD_OF_SHUMA;    break;
                case NPC_COBLAT_BLOOD:   spell = SPELL_COBALT_BLOOD_OF_SHUMA;   break;
                case NPC_CRIMSON_BLOOD:  spell = SPELL_CRIMSON_BLOOD_OF_SHUMA;  break;
                case NPC_GLOWING_BLOOD:  spell = SPELL_GLOWING_BLOOD_OF_SHUMA;  break;
                case NPC_ACIDIC_BLOOD:   spell = SPELL_ACIDIC_BLOOD_OF_SHUMA;   break;
                case NPC_SHADOWED_BLOOD: spell = SPELL_SHADOWED_BLOOD_OF_SHUMA; break;
                default:                 break;
            }

            if (spell)
            {
                boss->CastSpell(boss, spell, true);

                // every globule buff lasts exactly 60 seconds
                if (Aura* aura = boss->GetAura(spell))
                {
                    aura->SetMaxDuration(GLOBULE_BUFF_DURATION);
                    aura->SetDuration(GLOBULE_BUFF_DURATION);
                }
            }

            me->DespawnOrUnsummon();
        }

        // As soon as ONE globule of the set is killed, the others become immune.
        void JustDied(Unit* /*pKiller*/)
        {
            for (uint8 i = 0; i < 6; ++i)
            {
                std::list<Creature*> others;
                GetCreatureListWithEntryInGrid(others, me, GlobuleEntryByIndex[i], 200.0f);

                for (std::list<Creature*>::iterator itr = others.begin(); itr != others.end(); ++itr)
                {
                    Creature* other = *itr;
                    if (!other || other == me || !other->isAlive())
                        continue;

                    other->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                }
            }

            me->DespawnOrUnsummon(5000);
        }
    };
};

class npc_mana_void : public CreatureScript
{
public:
    npc_mana_void() : CreatureScript("npc_mana_void") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetDragonSoulAI<npc_mana_voidAI>(creature);
    }

    struct npc_mana_voidAI : public ScriptedAI
    {
        npc_mana_voidAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        EventMap events;

        void Reset()
        {
            me->SetInCombatWithZone();
            me->AddAura(SPELL_MANA_VOID, me);
            events.Reset();
        }

        // killing the Mana Void gives the drained mana back (Mana Diffusion, 30 yards)
        void JustDied(Unit* /*pKiller*/)
        {
            DoCast(me, SPELL_MANA_DIFFUSION, true);
            me->DespawnOrUnsummon(5000);
        }
    };
};

class npc_forgotten_one : public CreatureScript
{
public:
    npc_forgotten_one() : CreatureScript("npc_forgotten_one") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetDragonSoulAI<npc_forgotten_oneAI>(creature);
    }

    struct npc_forgotten_oneAI : public ScriptedAI
    {
        npc_forgotten_oneAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        EventMap events;

        void Reset()
        {
            events.Reset();
            me->SetInCombatWithZone();
        }

        void EnterCombat(Unit* /*who*/)
        {
            // fixates a random raid member
            if (Unit* target = SelectTarget(
                SELECT_TARGET_RANDOM, 0, 100.0f, true))
                AttackStart(target);

            events.ScheduleEvent(
                EVENT_PSYCHIC_SLICE, urand(5000, 15000));
        }

        void UpdateAI(uint32 const diff)
        {
            if (!UpdateVictim() ||
                me->HasUnitState(UNIT_STATE_CASTING))
                return;

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_PSYCHIC_SLICE:
                        DoCastVictim(SPELL_PSYCHIC_SLICE);
                        events.ScheduleEvent(
                            EVENT_PSYCHIC_SLICE, urand(5000, 30000));
                        break;
                }
            }
        }

        void JustDied(Unit* /*killer*/)
        {
            me->DespawnOrUnsummon(5000);
        }
    };
};

void AddSC_boss_unsleeping()
{
    new boss_unsleeping();
    new npc_blood();
    new npc_mana_void();
    new npc_forgotten_one();
}
