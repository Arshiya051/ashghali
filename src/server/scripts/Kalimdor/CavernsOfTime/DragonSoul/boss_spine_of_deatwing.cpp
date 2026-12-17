/* ScriptData
SDName: boss_spine_of_deathwing
SD%Complete: 100%
SDComment: v12 (adds arrive one by one every 10 s, first one 10 s after the raid entered; at 80% of the phase's adds dead a swollen Corrupted Blood ("exploder") appears - when it bursts the armor plate is torn off with an animation + test aura; timed Barrel Roll every ~3 min; add HP raised). v11 (KILL-COUNT PHASES: every phase has a fixed number of Corruptions / Amalgamations / Corrupted Blood, nothing respawns, the phase ends when they are all dead; no automatic teleport - the Maelstrom portal 57443 is clicked). v10 (INVISIBLE ADDS FIXED: adds now inherit the phase mask of the raid, are forced visible/selectable and take their model from creature_template (run spine_of_deathwing_fix_v10.sql); THREE fixed phases 2+1+4 / 3+1+4 / 4+2+6; extra spawns removed from the DB). v9 (Grasping Tendrils fixed: 105510 is a PERIODIC TRIGGER aura that must sit on a hole trigger NPC 53888 and pulses 105563 around it - verified in SpellEffect.dbc; movie id 75 sent directly; spawn diagnostics). v8 (retail phases 4/+2/+2 Corruptions, Roll throws Corrupted Blood, real spell ids checked against Spell.dbc, Deathwing 3 movie). v7 (THREE fixed phases, Corruption = 56161, cinematic + teleport to Madness). v6 (display/level fixes, Wowhead plasma->grip cadence). Full rewrite v5: phase flow Start -> Plate 1 -> Plate 2 -> Plate 3 -> Victory with announcements,
           Residue flows to an Amalgamation, steady Corrupted Blood supply, pity timer (forced Superheated
           Nucleus), watchdog for Corruptions, GMs count as raid members, roll grace time. Mechanics follow Wowhead / Icy Veins (4.3.x):
           - 4 Corruptions at the start, +2 after every plate (10 holes = 4 start + 3 plates * 2)
           - Corruption dies -> hole opens -> 1 Hideous Amalgamation + 1 Corrupted Blood
           - last Corruption dies -> exactly one new Corruption in a random empty hole
           - Corrupted Blood leaves a Residue (fire puddle) that creeps back to the nearest hole
           - Amalgamation absorbs Residue (Absorbed Blood, max 9) -> Superheated Nucleus -> Nuclear Blast
           - Nuclear Blast near a plate exposes a Burning Tendon (23 s Seal Armor Breach, attackable
             after 5 s, health is NOT reset when it re-seals). Tendon dies -> plate flies off.
           - Barrel Roll: the whole raid on the SAME side of the spine -> Deathwing rolls. Amalgamations
             fall off, players who are not glued (Grasping Tendrils hole / Fiery Grip / Residue) are thrown off.
           - Heroic: Degradation, Blood Corruption: Death / Earth, Blood of Neltharion.
           Hole / tendon coordinates are the real retail spawn positions taken from the map 967 dump.
SDCategory: Dragon Soul
EndScriptData
*/

#include "ScriptPCH.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "dragon_soul.h"
#include <map>
#include <string>
#include <list>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <set>
#include <algorithm>

// =====================================================================================================
//  FIGHT LOG (v16)  -  everything that happens in this fight is written to  DragonSoul_Spine_FightLog.txt
//  (in the folder worldserver runs from). One block per fight: start, every NPC that appears (HP, damage, faction),
//  every spell an NPC starts casting (id + target), every hit >= 3% of a player's health (source NPC + the spell
//  it was casting), every health drop >= 10% (with ALL auras of that player and who cast them), deaths, and the
//  script's own damage (HurtPlayer / KillRaid / Burst ...). Send this file to find "where does the damage come from".
//  Set SP_FIGHT_LOG to 0 to switch it off.
// =====================================================================================================
#define SP_FIGHT_LOG 1

namespace SPLog
{
    static bool g_on = false;
    static uint32 g_t0 = 0;
    static uint32 g_pollTimer = 0;
    static uint32 g_stateTimer = 0;
    static std::map<uint64, uint32> g_hp;       // player guid -> health at the last poll
    static std::map<uint64, uint32> g_cast;     // creature guid -> spell it was casting at the last poll
    static std::map<uint64, uint32> g_seen;     // creature guid -> entry

    static char const* const FILENAME = "DragonSoul_Spine_FightLog.txt";

    static void Write(char const* fmt, ...)
    {
#if SP_FIGHT_LOG
        if (!g_on)
            return;
        char body[1000];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(body, sizeof(body), fmt, ap);
        va_end(ap);
        body[sizeof(body) - 1] = '\0';
        uint32 ms = getMSTimeDiff(g_t0, getMSTime());
        if (FILE* f = fopen(FILENAME, "a"))
        {
            fprintf(f, "[%02u:%02u.%03u] %s\n", ms / 60000, (ms / 1000) % 60, ms % 1000, body);
            fclose(f);
        }
#endif
    }

    static char const* ModeName(Map* map)
    {
        switch (map->GetSpawnMode())
        {
            case 0: return "10 normal";
            case 1: return "25 normal";
            case 2: return "10 heroic";
            case 3: return "25 heroic";
        }
        return "?";
    }

    static void Desc(Unit* u, char* out, size_t n)
    {
        if (!u)
        {
            snprintf(out, n, "-");
            return;
        }
        if (u->GetTypeId() == TYPEID_PLAYER)
            snprintf(out, n, "P:%s(%u/%u)", std::string(u->GetName()).c_str(), u->GetHealth(), u->GetMaxHealth());
        else
            snprintf(out, n, "C:%u:%s#%u(%u/%u)", u->GetEntry(), std::string(u->GetName()).c_str(), GUID_LOPART(u->GetGUID()), u->GetHealth(), u->GetMaxHealth());
        out[n - 1] = '\0';
    }

    static uint32 CastingId(Unit* u, Unit** targetOut = NULL)
    {
        for (uint32 type = CURRENT_GENERIC_SPELL; type <= CURRENT_CHANNELED_SPELL; ++type)
            if (Spell* s = u->GetCurrentSpell(type))
            {
                if (targetOut)
                    *targetOut = s->m_targets.GetUnitTarget();
                return s->GetSpellInfo()->Id;
            }
        return 0;
    }

    static void Begin(Map* map)
    {
#if SP_FIGHT_LOG
        g_on = true;
        g_t0 = getMSTime();
        g_pollTimer = g_stateTimer = 0;
        g_hp.clear();
        g_cast.clear();
        g_seen.clear();
        if (FILE* f = fopen(FILENAME, "a"))
        {
            time_t now = time(NULL);
            char tb[64] = "";
            if (struct tm* lt = localtime(&now))
                strftime(tb, sizeof(tb), "%Y-%m-%d %H:%M:%S", lt);
            fprintf(f, "\n====================== SPINE OF DEATHWING fight started %s | mode: %s | players in map: %u ======================\n",
                tb, ModeName(map), uint32(map->GetPlayers().getSize()));
            fclose(f);
        }
        Map::PlayerList const& pl = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                Write("PLAYER  %s  class %u  level %u  health %u  alive %u  gm %u", std::string(p->GetName()).c_str(), uint32(p->getClass()), uint32(p->getLevel()),
                    p->GetMaxHealth(), uint32(p->isAlive()), uint32(p->isGameMaster()));
#endif
    }

    static void End(char const* why)
    {
        if (!g_on)
            return;
        Write("====== FIGHT END: %s ======", why);
        g_on = false;
    }

    static void AuraList(Unit* u, char* out, size_t n)
    {
        out[0] = '\0';
        size_t len = 0;
        uint32 count = 0;
        Unit::AuraApplicationMap const& m = u->GetAppliedAuras();
        for (Unit::AuraApplicationMap::const_iterator a = m.begin(); a != m.end() && count < 14; ++a, ++count)
        {
            Aura* aura = a->second->GetBase();
            uint64 cg = aura->GetCasterGUID();
            uint32 centry = IS_CREATURE_GUID(cg) ? GUID_ENPART(cg) : 0;
            int w = snprintf(out + len, n - len, "%u(x%u,from %s%u) ", aura->GetId(), uint32(aura->GetStackAmount()),
                centry ? "npc " : (cg ? "player/other " : "none "), centry);
            if (w < 0 || size_t(w) >= n - len)
                break;
            len += w;
        }
    }

    // called every update of the boss: NPCs, casts, player health
    static void Poll(Creature* boss, uint32 diff)
    {
#if SP_FIGHT_LOG
        if (!g_on)
            return;
        g_pollTimer += diff;
        if (g_pollTimer < 250)
            return;
        g_pollTimer = 0;

        std::list<Creature*> cl;
        boss->GetCreatureListWithEntryInGrid(cl, 0, 250.0f);
        std::map<uint64, uint32> nowSeen;
        for (std::list<Creature*>::iterator it = cl.begin(); it != cl.end(); ++it)
        {
            Creature* c = *it;
            if (!c || !c->isAlive())
                continue;
            uint64 g = c->GetGUID();
            nowSeen[g] = c->GetEntry();
            if (g_seen.find(g) == g_seen.end())
            {
                g_seen[g] = c->GetEntry();
                char d[160];
                Desc(c, d, sizeof(d));
                Write("NPC-SEEN   %s  level %u  melee %.0f-%.0f  faction %u  pos %.1f %.1f %.1f  summoner %u", d, uint32(c->getLevel()),
                    c->GetFloatValue(UNIT_FIELD_MINDAMAGE), c->GetFloatValue(UNIT_FIELD_MAXDAMAGE), c->getFaction(),
                    c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), uint32(c->GetOwnerGUID() ? GUID_LOPART(c->GetOwnerGUID()) : 0));
            }
            Unit* tgt = NULL;
            uint32 sp = CastingId(c, &tgt);
            uint32& last = g_cast[g];
            if (sp && sp != last)
            {
                char d[160], t[160];
                Desc(c, d, sizeof(d));
                Desc(tgt, t, sizeof(t));
                Write("CAST-START %s  spell %u  target %s", d, sp, t);
            }
            last = sp;
        }
        for (std::map<uint64, uint32>::iterator it = g_seen.begin(); it != g_seen.end();)
        {
            if (nowSeen.find(it->first) == nowSeen.end())
            {
                Creature* c = Unit::GetCreature(*boss, it->first);
                Write("NPC-%s  entry %u  #%u", (c && !c->isAlive()) ? "DIED  " : "GONE  ", it->second, GUID_LOPART(it->first));
                g_cast.erase(it->first);
                g_seen.erase(it++);
            }
            else
                ++it;
        }

        // players
        Map::PlayerList const& pl = boss->GetMap()->GetPlayers();
        uint32 alive = 0, total = 0;
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p)
                continue;
            ++total;
            if (p->isAlive())
                ++alive;
            uint64 g = p->GetGUID();
            uint32 hp = p->GetHealth();
            std::map<uint64, uint32>::iterator h = g_hp.find(g);
            uint32 prev = (h != g_hp.end()) ? h->second : hp;
            g_hp[g] = hp;
            uint32 maxhp = p->GetMaxHealth();
            if (!maxhp)
                continue;
            if (prev > hp && (prev - hp) * 10 >= maxhp)
            {
                char au[420];
                AuraList(p, au, sizeof(au));
                Write("PLAYER-DROP  %s  hp %u -> %u  (-%u = %u%% of max)  auras: %s", std::string(p->GetName()).c_str(), prev, hp, prev - hp,
                    (prev - hp) * 100 / maxhp, au);
            }
            if (prev > 0 && hp == 0)
            {
                char au[420];
                AuraList(p, au, sizeof(au));
                Write("PLAYER-DIED  %s  (last hp %u)  auras: %s", std::string(p->GetName()).c_str(), prev, au);
            }
        }

        g_stateTimer += 250;
        if (g_stateTimer >= 5000)
        {
            g_stateTimer = 0;
            Write("STATE  players alive %u/%u  | controller hp %u%%", alive, total, uint32(boss->GetHealthPct()));
        }
#endif
    }
}

// hits on players: who hit, and which spell that NPC was casting right then
class SPDamageLog : public UnitScript
{
public:
    SPDamageLog() : UnitScript("sp_damage_log") { }

    static void Log(char const* kind, Unit* target, Unit* attacker, int32 dmg, uint32 minPct)
    {
#if SP_FIGHT_LOG
        if (!SPLog::g_on || !target || dmg <= 0 || target->GetTypeId() != TYPEID_PLAYER || target->GetMapId() != 967)
            return;
        uint32 maxhp = target->GetMaxHealth();
        if (!maxhp || uint32(dmg) * 100 < maxhp * minPct)
            return;
        char a[160], t[160];
        SPLog::Desc(attacker, a, sizeof(a));
        SPLog::Desc(target, t, sizeof(t));
        uint32 sp = attacker ? SPLog::CastingId(attacker) : 0;
        SPLog::Write("%s%-6s %s -> %s  damage %d (%u%% of max)  attacker is casting spell %u", (uint32(dmg) * 5 >= maxhp) ? "!!BIGHIT!! " : "",
            kind, a, t, dmg, uint32(uint32(dmg) * 100 / maxhp), sp);
#endif
    }

    void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, uint32& damage) { Log("DOT", target, attacker, int32(damage), 2); }
    void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) { Log("MELEE", target, attacker, int32(damage), 3); }
    void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage) { Log("SPELL", target, attacker, damage, 3); }
};

// ---------------------------------------------------------------------------------------------
// Spell ids (client DBC / Wowhead). Every id is validated at first start and missing ones are
// written to Server.log ("Spine of Deathwing: spell X not found") and shown ONCE in the raid
// as a notify, so a wrong id is never a silent failure.
// ---------------------------------------------------------------------------------------------
enum SpineSpells
{
    SPELL_SEARING_PLASMA            = 105479, // Corruption: healing absorb + DoT debuff
    SPELL_FIERY_GRIP                = 105490, // Corruption: 30 s channel, stun + fire DoT
    SPELL_ABSORBED_BLOOD            = 105248, // Amalgamation: stacking buff (max 9)
    SPELL_SUPERHEATED_NUCLEUS       = 105834, // Amalgamation at 9 stacks: pulsing raid AoE
    SPELL_NUCLEAR_BLAST             = 105845, // 5 s cast, 10 yd fire
    SPELL_BURST                     = 105219, // Corrupted Blood death: 200 yd raid damage
    SPELL_RESIDUE                   = 105223, // Residue visual / fire puddle aura
    SPELL_GRASPING_TENDRILS         = 105510, // aura on the hole trigger (53888): every 0.5 s it casts 105563 around itself
    SPELL_GRASPING_PULSE            = 105563, // the pulse: 2624+751 Fire damage and -35 % speed to enemies near the hole (SpellEffect.dbc)
    SPELL_SEAL_ARMOR_BREACH         = 105847, // Burning Tendon (left)
    SPELL_SEAL_ARMOR_BREACH_RIGHT   = 105848, // Burning Tendon (right)
    SPELL_DEGRADATION               = 106005, // heroic: -5 % max health per stack
    SPELL_BLOOD_CORRUPTION_DEATH    = 106199, // heroic: 15 s, dispel = jump, expire = raid wipe
    SPELL_BLOOD_CORRUPTION_EARTH    = 106200, // heroic: expire = Blood of Neltharion
    SPELL_BLOOD_OF_NELTHARION       = 106213  // heroic: -20 % damage taken per stack (max 2)
};

enum SpineEvents
{
    // controller
    EV_CHECK_START = 1,
    EV_TICK,
    EV_ROLL_EXECUTE,
    EV_ROLL_REMIND,
    EV_ROLL_END,
    EV_RESPAWN_CORRUPTION,
    EV_EXPOSE_TENDON,
    EV_BLOOD_CORRUPTION,
    EV_DEBUFF_POLL,
    EV_EXTRA_BLOOD,
    EV_VICTORY,
    EV_NEXT_PHASE,
    EV_END_CUTSCENE,
    EV_PHASE_CHECK,
    EV_SPAWN_STEP,
    EV_PLATE_HIDE,
    EV_TIMED_ROLL,
    EV_TENDRIL_LIMIT,

    // corruption
    EV_C_PLASMA,
    EV_C_GRIP,
    EV_C_GRIP_END,

    // amalgamation
    EV_A_ABSORB,

    // tendon
    EV_T_ATTACKABLE,
    EV_T_RESEAL,

    // residue
    EV_R_MOVE,
    EV_R_CHECK
};

enum SpineActions
{
    ACTION_TENDON_EXPOSE = 1,
    ACTION_FORCE_NUCLEUS = 2
};

enum SpineMisc
{
    HOLE_COUNT              = 10,   // 4 start holes + 3 plates * 2 holes
    START_HOLES             = 4,
    PLATE_COUNT             = 3,
    START_RANGE             = 120,  // a player this close starts the encounter
    TENDON_ATTACKABLE_DELAY = 5000, // "by the time it is attackable it already channeled 5 s"
    TENDON_EXPOSE_TIME      = 23000, // total Seal Armor Breach time
    NUCLEAR_BLAST_DELAY     = 5000, // Nuclear Blast is a 5 s cast
    NUCLEAR_PLATE_RANGE     = 30,   // yd between the blast and a tendon
    ABSORB_RANGE            = 6,
    HOLE_GLUE_RANGE         = 4,    // yd from an empty hole = "glued" (Grasping Tendrils)
    RESIDUE_GLUE_RANGE      = 5,    // yd from a residue puddle = "glued" (fire)
    ROLL_SIDE_MARGIN        = 3,    // yd from the centre line to count as "on a side"
    ROLL_SIDE_TIME          = 3000, // ms the raid has to stay on one side
    ROLL_WARN_TIME          = 3000,
    ROLL_COOLDOWN           = 12000,
    EXTRA_BLOOD_CAP         = 8,
    FIND_ABSORB_RANGE       = 90,
    ROLL_START_GRACE        = 20000, // no Barrel Roll in the first 20 s
    PITY_TIME               = 100000, // no Nuclear Blast for 100 s -> one Amalgamation is superheated for the raid,
    MAX_ABSORB_STACKS       = 9,
    PHASE_TRANSITION_TIME   = 5000, // ms between 'plate removed' and the next phase's adds
    CUTSCENE_TIME_FALLBACK  = 9000, // ms between the last plate and the teleport when no movie is played
    ROLL_MIN_PLAYERS        = 5     // Barrel Roll is only evaluated with at least this many living players
                                    // (set to 1 to test the roll alone, 10/25 in retail)
};

// true = every important step of the encounter is written to Server.log ("Spine:" lines)
static bool const SPINE_DEBUG = true;
// true = Game Masters count as raid members (start / wipe / roll), so the encounter can be tested with a GM character
static bool const SPINE_COUNT_GMS = true;
#define SPINE_TRACE(...) do { if (SPINE_DEBUG) sLog->outError(LOG_FILTER_TSCR, __VA_ARGS__); SPLog::Write(__VA_ARGS__); } while (0)

// every entry the controller (Deathwing 53879) can have: base + 25N / 10H / 25H
static bool IsSpineControllerEntry(uint32 e)
{
    return e == NPC_SPINE_DEATHWING || e == 912002 || e == 912003 || e == 912004;
}

// true  = a player that is not glued to the spine when Deathwing rolls is thrown off and dies (retail)
// false = he is only thrown and teleported back to the landing spot (friendly test mode)
static bool const ROLL_THROWN_PLAYERS_DIE = true;
// players that fall below this z (map holes / vmap bugs) are put back on the spine
static float const FALL_RESCUE_Z = 215.0f;

// Real retail positions (map 967 spawn dump).  Spine axis: +Y, west (-X) = left, east (+X) = right.
static float const SPINE_CENTER_X = -13854.8f;
static float const SPINE_CENTER_Y = -13632.0f;
static float const SPINE_AXIS_O   = 1.64f;

struct SpinePos { float x, y, z; };

// slot 0-3: start holes, slot 4/5: holes opened by plate 1, 6/7: plate 2, 8/9: plate 3
static SpinePos const Holes[HOLE_COUNT] =
{
    { -13868.5f, -13667.3f, 261.92f }, { -13868.5f, -13654.1f, 262.86f },
    { -13841.6f, -13667.0f, 262.09f }, { -13842.8f, -13654.5f, 263.19f },
    { -13866.9f, -13638.3f, 264.80f }, { -13841.4f, -13635.0f, 265.30f },
    { -13870.5f, -13614.3f, 266.89f }, { -13839.6f, -13614.5f, 266.39f },
    { -13871.4f, -13596.8f, 269.24f }, { -13838.2f, -13596.6f, 268.51f }
};

// plate p, side 0 = west/left (56341), side 1 = east/right (56575)
static SpinePos const TendonPos[PLATE_COUNT][2] =
{
    { { -13862.8f, -13645.0f, 265.75f }, { -13846.8f, -13644.7f, 265.79f } },
    { { -13862.6f, -13626.3f, 266.59f }, { -13846.6f, -13626.0f, 266.64f } },
    { { -13862.6f, -13604.9f, 269.23f }, { -13846.6f, -13604.7f, 269.17f } }
};

// Health (Icy Veins / Wowhead): 10N, 25N, 10H, 25H. Applied from script, independent of Health_mod.
// v12: the Icy Veins figures (442k / 166k ...) let the Corruptions and the Corrupted Blood die in 2-3 seconds (the
// Fiery Grip break = 20% of the Corruption's health was only ~90k). Corruptions x10, Corrupted Blood x4.
static uint32 const HP_CORRUPTION[4]   = {  4420000, 15000000,  8000000, 25000000 };
static uint32 const HP_BLOOD[4]        = {   664000,  2324000,  1200000,  3600000 };
static uint32 const HP_AMALGAMATION[4] = {  7000000, 25000000,  9800000, 30000000 };
static uint32 const HP_TENDON[4]       = {  2900000,  9300000, 12600000, 39300000 };

// ---------------------------------------------------------------------------------------------
// THE THREE PHASES (one per armor plate).  A phase ends when its Burning Tendon dies (plate torn off).
//
// SPINE_RETAIL_PHASES = true  : Wowhead / retail
//     phase 1 : 4 Corruptions (nothing else - Amalgamations and Corrupted Blood come out of killed Corruptions)
//     phase 2 : +2 Corruptions in the two newly opened holes, everything alive stays (the Roll is the cleanup)
//     phase 3 : +2 Corruptions, everything alive stays
// SPINE_RETAIL_PHASES = false : fixed sets, everything is cleared between the phases
//     phase 1 : 2 Corruption + 1 Hideous Amalgamation + 4 Corrupted Blood
//     phase 2 : 3 + 1 + 4      phase 3 : 4 + 2 + 6
// After plate 3: movie -> teleport to the Maelstrom (Madness of Deathwing).
// ---------------------------------------------------------------------------------------------
static bool const SPINE_RETAIL_PHASES = false;

// ---------------------------------------------------------------------------------------------
// v12 settings
// ---------------------------------------------------------------------------------------------
// true = the adds of a phase do not appear all at once: one every SPINE_SPAWN_INTERVAL ms
// (order: Corruption, Amalgamation, Corrupted Blood, Corruption, ...). Phase 1 starts SPINE_FIRST_SPAWN_DELAY ms after
// the raid entered the Spine.
// v15: Blood Corruption (the red bloody dispellable debuff: Death / Earth, heroic) is removed completely.
// While it is off any copy of it that is still on a player is removed at once. true = old behaviour.
static bool const SPINE_BLOOD_CORRUPTION = false;

// v15: every Grasping Tendril (hole trigger) can hold at most this many players at the same time. It used to catch
// everybody standing near it. (Applied as MaxAffectedTargets of the pulse spell when the script is loaded.)
static uint32 const SPINE_TENDRIL_MAX_TARGETS = 2;

static bool const SPINE_STAGGERED_SPAWN     = true;
static uint32 const SPINE_FIRST_SPAWN_DELAY = 10000;
static uint32 const SPINE_SPAWN_INTERVAL    = 10000;

// true = a phase does not end when every add is dead: when SPINE_EXPLODER_PERCENT % of the phase's adds are dead a big
// Corrupted Blood (the "exploder") appears next to the plate. It bursts when it dies and the plate is torn off.
static bool const SPINE_EXPLODER_PHASE_END     = true;
static uint32 const SPINE_EXPLODER_PERCENT     = 80;
static float const SPINE_EXPLODER_SCALE        = 1.8f;
static uint32 const SPINE_EXPLODER_HP_MULT     = 2;     // x the normal Corrupted Blood health

// plate removal: the object plays its "open" animation (GO_STATE_ACTIVE), stays visible for SPINE_PLATE_TEAR_TIME ms and
// a friendly invisible trigger on it carries a visual aura. TEST: plate 1 / 2 / 3 each get a different aura - tell
// which one looks best (105834 Superheated Nucleus glow, 105847 Seal Armor Breach, 105223 Residue fire). Any spell id works.
// false = the old system: the plate simply disappears when the phase is over (what the raid had before).
// true  = animation + test auras (see above).
static bool const SPINE_PLATE_TEAR_ANIMATION = false;
static bool const SPINE_PLATE_FX_ENABLED   = true;
static uint32 const SPINE_PLATE_TEAR_TIME  = 4000;
static uint32 const SPINE_PLATE_FX_AURA[PLATE_COUNT] = { 105834, 105847, 105223 };

// timed Barrel Roll: every 150-210 s Deathwing leans to the left or to the right (6 s warning); everybody who is not
// held by a hole / Fiery Grip / Residue is thrown off in that direction.
static bool const SPINE_TIMED_ROLL            = true;
static uint32 const SPINE_ROLL_INTERVAL_MIN   = 150000;
static uint32 const SPINE_ROLL_INTERVAL_MAX   = 210000;
static uint32 const SPINE_TIMED_ROLL_WARN     = 6000;

// ---------------------------------------------------------------------------------------------
// ARMOR PLATE OBJECTS (the clickable plates of the Spine)
// The plates are removed by the script now: when phase 1 is cleared plate 0 goes, after phase 2 plate 1, after
// phase 3 plate 2. Nobody can click them any more. The objects / NPCs are found by their NAME (anything with
// "plate" or "plating" in its template name near the Spine), so no entry id has to be configured.
// If this part does not compile on your core, set SPINE_PLATE_NAME_SEARCH to 0 (plates then stay as they are).
// ---------------------------------------------------------------------------------------------
#define SPINE_PLATE_NAME_SEARCH 1
#define SPINE_PLATE_HIDDEN_PHASE 0x40000000

struct SpinePlateNameCheck
{
    static bool IsPlateName(std::string name)
    {
        for (size_t i = 0; i < name.size(); ++i)
            if (name[i] >= 'A' && name[i] <= 'Z')
                name[i] = char(name[i] - 'A' + 'a');
        return name.find("plate") != std::string::npos || name.find("plating") != std::string::npos;
    }
    bool operator()(GameObject* go) { return go && IsPlateName(std::string(go->GetName())); }
};

static uint8 const PHASE_CORRUPTIONS[2][PLATE_COUNT]   = { { 2, 3, 4 }, { 4, 2, 2 } };
static uint8 const PHASE_AMALGAMATIONS[2][PLATE_COUNT] = { { 1, 1, 2 }, { 0, 0, 0 } };
static uint8 const PHASE_BLOOD[2][PLATE_COUNT]         = { { 4, 4, 6 }, { 0, 0, 0 } };

// Movie after the 3rd plate: "Play Movie - Deathwing 3" = spell 104574. In SpellEffect.dbc that spell is a SCRIPT_EFFECT
// with the movie id 75 in its base points (Deathwing 1/2/3 = 73/74/75), and no core script plays it, so the movie
// is sent to the players directly. Set SPINE_MOVIE_TIME to 0 to skip the movie (text cutscene only).
static uint32 const SPINE_END_MOVIE_ID = 75;
static uint32 const SPINE_MOVIE_TIME = 20000;   // ms the movie lasts before the teleport

// =============================================================================================
//  >>>  MAELSTROM TELEPORT DESTINATION  (edit here)  <<<
//  After the Spine is dead the raid does NOT get teleported automatically any more. Everybody clicks the
//  "Travel to The Maelstrom" portal (creature 57443, script npc_ds_spine_maelstrom_portal at the end of
//  this file) and lands on the point below. The Greater Cache of the Aspects chest is placed there too.
//  How to change it: stand where you want to arrive, type  .gps  in the game chat and copy
//  X / Y / Z / orientation into the four numbers below (map is always 967), rebuild.
// =============================================================================================
// (the point itself is now defined ONCE in dragon_soul.h as DS_MAELSTROM_X/Y/Z/O - edit it there)
static float const MAELSTROM_PORT_X = DS_MAELSTROM_X, MAELSTROM_PORT_Y = DS_MAELSTROM_Y, MAELSTROM_PORT_Z = DS_MAELSTROM_Z, MAELSTROM_PORT_O = DS_MAELSTROM_O;
// Position of the DB-spawned portal "Travel to The Maelstrom" (creature 57443) on the Spine and the chest offset next to it
static float const SPINE_PORTAL_X = -13865.7f, SPINE_PORTAL_Y = -13590.9f, SPINE_PORTAL_Z = 273.045f;
static float const SPINE_CHEST_OFFSET_X = 3.0f, SPINE_CHEST_OFFSET_Y = -2.0f, SPINE_CHEST_O = 4.7f;
// true = one click teleports the clicker and every living group member within 150 yd; false = only the clicker
static bool const SPINE_PORTAL_TELEPORTS_GROUP = false;

// ---------------------------------------------------------------------------------------------
// ADD COUNTS PER PHASE  (edit the three tables PHASE_CORRUPTIONS / PHASE_AMALGAMATIONS / PHASE_BLOOD above,
// row [0] = the numbers used here, columns = phase 1 / 2 / 3).
// SPINE_ENDLESS_ADDS = false : exactly these numbers are spawned, nothing respawns, and the phase ends as soon as
//                              every Corruption, Hideous Amalgamation and Corrupted Blood of the phase is dead.
// SPINE_ENDLESS_ADDS = true  : old retail-like behaviour (respawns, plates by Nuclear Blast + Burning Tendons).
// ---------------------------------------------------------------------------------------------
static bool const SPINE_ENDLESS_ADDS = false;

// where the Amalgamations of a phase start (real retail spawn positions along the spine centre line)
static float const AMALG_START[3][3] =
{
    { -13855.1f, -13659.1f, 265.52f },
    { -13854.2f, -13638.5f, 267.69f },
    { -13855.8f, -13619.9f, 269.05f }
};

static uint32 SpineMode(Creature* c)
{
    uint32 m = uint32(c->GetMap()->GetSpawnMode());
    return m > 3 ? 3 : m;
}

static bool SpineHeroic(Creature* c)
{
    return SpineMode(c) >= 2;
}

static bool Spine25(Creature* c)
{
    uint32 m = SpineMode(c);
    return m == 1 || m == 3;
}

static void SpineApplyHealth(Creature* c, uint32 const* table)
{
    uint32 hp = table[SpineMode(c)];
    c->SetMaxHealth(hp);
    c->SetHealth(hp);
}

// ---------------------------------------------------------------------------------------------
// Corrupted Blood "Burst" (105219, 200 yd). Normal: the spell as it is. Heroic: the difficulty variant of the
// spell in the DBC one-shots the whole raid (reported on the first add that died), so in heroic the spell is cast
// only for its visual (1 damage) and the damage is a % of every player's max health.
// ---------------------------------------------------------------------------------------------
static uint32 const SPINE_BURST_HEROIC_PCT_10 = 7;
static uint32 const SPINE_BURST_HEROIC_PCT_25 = 8;

static void SpineCastBurst(Creature* c)
{
    if (!SpineHeroic(c))
    {
        c->CastSpell(c, SPELL_BURST, true);
        return;
    }

    int32 visualOnly = 1;
    c->CastCustomSpell(c, SPELL_BURST, &visualOnly, NULL, NULL, true);

    uint32 pct = Spine25(c) ? SPINE_BURST_HEROIC_PCT_25 : SPINE_BURST_HEROIC_PCT_10;
    SPLog::Write("SCRIPT-DAMAGE  heroic Burst of Corrupted Blood #%u: %u%% of max health to every player", GUID_LOPART(c->GetGUID()), pct);
    Map::PlayerList const& pl = c->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        if (Player* p = itr->getSource())
            if (p->isAlive() && !p->isGameMaster())
                c->DealDamage(p, p->CountPctFromMaxHealth(pct), NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, NULL, false);
}

static void SpineApplyMelee(Creature* c, float minDmg, float maxDmg, uint32 attackTime)
{
    float mult = SpineHeroic(c) ? 1.5f : 1.0f;
    c->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, minDmg * mult);
    c->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, maxDmg * mult);
	c->SetAttackTime(BASE_ATTACK, attackTime);
    c->SetModifierValue(UNIT_MOD_ATTACK_POWER, BASE_VALUE, 0.0f);
    c->UpdateDamagePhysical(BASE_ATTACK);
}

// Fallback display ids. Since v10 the model comes from creature_template (modelid1, filled by
// spine_of_deathwing_fix_v10.sql from creatures of the same raid that are known to render).
// The script only uses these numbers when a template has NO model at all.
// SPINE_FORCE_DISPLAYS = true brings back the old behaviour (always overwrite the model with the ids below).
enum SpineDisplays
{
    DISPLAY_CORRUPTION      = 38550,
    DISPLAY_AMALGAMATION    = 38549,
    DISPLAY_BLOOD           = 38548,
    DISPLAY_TENDON          = 38550
};
static bool const SPINE_FORCE_DISPLAYS = false;

// An add must never be invisible, untargetable or hidden in another phase.
static void SpineEnsureVisible(Creature* c)
{
    c->SetVisible(true);
    c->RemoveAurasByType(SPELL_AURA_MOD_INVISIBILITY);
    c->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
}

// retail: Corruption, Hideous Amalgamation and Burning Tendons are level 88 (hotfix 2011-12-06)
static void SpineApplyLook(Creature* c, uint32 fallbackDisplay, uint8 level)
{
    if (c->getLevel() != level)
        c->SetLevel(level);
    if (SPINE_FORCE_DISPLAYS || !c->GetDisplayId())
    {
        c->SetDisplayId(fallbackDisplay);
        c->SetNativeDisplayId(fallbackDisplay);
    }
    SpineEnsureVisible(c);
}

// invisible trigger that sits in every hole of Deathwing's back (retail: 53888, spawned on every hole in the sniff)
static uint32 const NPC_SPINE_HOLE_TRIGGER = 53888;

// true  = Residue creeps to the nearest Amalgamation by itself (easier, old behaviour)
// false = Wowhead / retail: Residue crawls back to its hole, the tank has to drag the Amalgamation over it
static bool const RESIDUE_SEEKS_AMALGAMATION = false;

// Searing Plasma is chain cast, every 5th cast the Corruption switches to Fiery Grip (Wowhead comments)
static uint32 const PLASMA_CASTS_BEFORE_GRIP = 5;
static uint32 const PLASMA_INTERVAL          = 5500;

static uint32 const SpineSpellList[] =
{
    SPELL_SEARING_PLASMA, SPELL_FIERY_GRIP, SPELL_ABSORBED_BLOOD, SPELL_SUPERHEATED_NUCLEUS,
    SPELL_NUCLEAR_BLAST, SPELL_BURST, SPELL_RESIDUE, SPELL_GRASPING_TENDRILS, SPELL_GRASPING_PULSE, SPELL_SEAL_ARMOR_BREACH,
    SPELL_DEGRADATION, SPELL_BLOOD_CORRUPTION_DEATH, SPELL_BLOOD_CORRUPTION_EARTH, SPELL_BLOOD_OF_NELTHARION
};

static uint32 const SpineNpcList[] =
{
    NPC_SPINE_DEATHWING, NPC_SPINE_HOLE_TRIGGER, NPC_CORRUPTION, NPC_HIDEOUS_AMALGAMATION, NPC_CORRUPTED_BLOOD,
    NPC_BURNING_TENDONS_LEFT, NPC_BURNING_TENDONS_RIGHT, NPC_CORRUPTED_BLOOD_RESIDUE, NPC_NUCLEAR_BLAST_TRIGGER
};

// ---------------------------------------------------------------------------------------------
// Controller: the invisible Deathwing (53879) that sits on the landing spot
// ---------------------------------------------------------------------------------------------
struct boss_spine_deathwingAI : public BossAI
{
    boss_spine_deathwingAI(Creature* creature) : BossAI(creature, BOSS_SPINE_OF_DEATHWING)
    {
        originX = me->GetPositionX();
        originY = me->GetPositionY();
        originZ = me->GetPositionZ();
        originO = me->GetOrientation();
        validated = false;
        notified = false;
        ResetState();
    }

    float originX, originY, originZ, originO;
    bool validated;
    bool notified;
    bool started;
    bool rollPending;
    bool victory;
    bool respawnQueued;
    bool transition;      // true between two phases: no respawns, no roll, no watchdog
    uint8 phase;          // 0 = not started, 1..3
    uint64 holeTrigger[HOLE_COUNT]; // invisible hole triggers (53888) that carry Grasping Tendrils
    uint8 missedBlasts;   // Nuclear Blasts that were too far from the current plate
    uint32 pityTimer;
    uint32 sinceStart;
    uint8 platesRemoved;
    uint8 rollsDone;
    uint8 corruptionsAlive;
    uint8 killsCorr, killsAmal, killsBlood;   // kills in the current phase
    uint8 needCorr, needAmal, needBlood;      // what the current phase spawned = what has to die
    std::list<uint8> spawnQueue;              // v12: 0 = Corruption, 1 = Amalgamation, 2 = Corrupted Blood
    uint8 phaseOrder[HOLE_COUNT];
    uint8 phaseHoles;
    uint8 spawnedAmal, spawnedBlood;
    bool exploderSpawned;
    uint64 exploderGuid;
    uint8 hideMask;                           // plates that are being torn off right now
    bool rollLeft;
    bool rollTimed;
    std::set<uint64> tendrilHeld[HOLE_COUNT];   // players each Grasping Tendril is holding
    uint32 sideTime;
    uint32 rollCooldown;
    bool plateGone[PLATE_COUNT];
    std::vector<uint64> plateGo[PLATE_COUNT];   // clickable plate objects, sorted by the plate they belong to
    bool occupied[HOLE_COUNT];
    bool exposed[PLATE_COUNT * 2];
    uint64 tendonGuid[PLATE_COUNT * 2];
    std::map<uint64, uint8> corruptionSlot;
    std::map<uint64, uint8> tendonIndex;
    std::map<uint64, uint8> amalgStacks;    // guid -> Absorbed Blood stacks of every living Amalgamation
    std::list<uint64> thrown;
    std::list<uint8> pendingExpose;
    std::map<uint64, int32> deathTrack;     // guid -> last known remaining ms of Blood Corruption: Death
    std::map<uint64, int32> earthTrack;     // guid -> last known remaining ms of Blood Corruption: Earth
    std::map<uint64, uint8> earthStacks;    // guid -> Blood of Neltharion stacks granted on expiry

    // ---------------------------------------------------------------------------------------
    void ResetState()
    {
        started = false;
        rollPending = false;
        victory = false;
        respawnQueued = false;
        transition = false;
        phase = 0;
        missedBlasts = 0;
        for (uint8 i = 0; i < HOLE_COUNT; ++i)
            holeTrigger[i] = 0;
        pityTimer = 0;
        sinceStart = 0;
        platesRemoved = 0;
        rollsDone = 0;
        corruptionsAlive = 0;
        killsCorr = killsAmal = killsBlood = 0;
        needCorr = needAmal = needBlood = 0;
        spawnQueue.clear();
        phaseHoles = 0;
        spawnedAmal = spawnedBlood = 0;
        exploderSpawned = false;
        exploderGuid = 0;
        hideMask = 0;
        rollLeft = false;
        rollTimed = false;
        for (uint8 i = 0; i < HOLE_COUNT; ++i)
            tendrilHeld[i].clear();
        sideTime = 0;
        rollCooldown = 0;
        for (uint8 i = 0; i < PLATE_COUNT; ++i)
            plateGone[i] = false;
        for (uint8 i = 0; i < HOLE_COUNT; ++i)
            occupied[i] = false;
        for (uint8 i = 0; i < PLATE_COUNT * 2; ++i)
        {
            exposed[i] = false;
            tendonGuid[i] = 0;
        }
        corruptionSlot.clear();
        tendonIndex.clear();
        amalgStacks.clear();
        thrown.clear();
        pendingExpose.clear();
        deathTrack.clear();
        earthTrack.clear();
        earthStacks.clear();
    }

    void Reset()
    {
        _Reset();
        ResetState();
        me->SetDisplayId(11686); // invisible stalker model: the controller is never seen
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        me->SetReactState(REACT_PASSIVE);
        events.ScheduleEvent(EV_CHECK_START, 1000);
    }

    // The controller never fights by itself, the encounter is script driven.
    void EnterCombat(Unit* /*who*/) { }
    void AttackStart(Unit* /*who*/) { }
    void MoveInLineOfSight(Unit* /*who*/) { }
    void EnterEvadeMode() { }

    // ---------------------------------------------------------------------------------------
    // validation / diagnostics
    // ---------------------------------------------------------------------------------------
    void Notify(char const* text)
    {
        sLog->outError(LOG_FILTER_TSCR, "Spine of Deathwing: %s", text);
        if (!notified)
        {
            notified = true;
            instance->DoSendNotifyToInstance("Spine of Deathwing: %s (see Server.log)", text);
        }
    }

    void Validate()
    {
        if (validated)
            return;
        validated = true;

        for (uint32 i = 0; i < sizeof(SpineSpellList) / sizeof(SpineSpellList[0]); ++i)
            if (!sSpellMgr->GetSpellInfo(SpineSpellList[i]))
                sLog->outError(LOG_FILTER_TSCR, "Spine of Deathwing: spell %u not found in Spell.dbc - check it with .lookup spell", SpineSpellList[i]);

        for (uint32 i = 0; i < sizeof(SpineNpcList) / sizeof(SpineNpcList[0]); ++i)
            if (!sObjectMgr->GetCreatureTemplate(SpineNpcList[i]))
            {
                sLog->outError(LOG_FILTER_TSCR, "Spine of Deathwing: creature_template %u is missing - run spine_of_deathwing_fix_v10.sql", SpineNpcList[i]);
                Notify("creature_template missing, run spine_of_deathwing_fix_v10.sql");
            }
    }

    // ---------------------------------------------------------------------------------------
    // geometry
    // ---------------------------------------------------------------------------------------
    bool IsHoleOpen(uint8 slot) const
    {
        if (slot < START_HOLES)
            return true;
        return plateGone[(slot - START_HOLES) / 2];
    }

    bool IsHoleEmpty(uint8 slot) const
    {
        return IsHoleOpen(slot) && !occupied[slot];
    }

    // lateral position relative to the spine centre line: > 0 west (left), < 0 east (right)
    float Lateral(float x, float y) const
    {
        float lx = -sin(SPINE_AXIS_O), ly = cos(SPINE_AXIS_O);
        return (x - SPINE_CENTER_X) * lx + (y - SPINE_CENTER_Y) * ly;
    }

    bool GetNearestHole(float px, float py, bool emptyOnly, float& hx, float& hy, float& hz) const
    {
        float best = 1000000.0f;
        bool found = false;
        for (uint8 i = 0; i < HOLE_COUNT; ++i)
        {
            if (!IsHoleOpen(i) || (emptyOnly && occupied[i]))
                continue;
            float d = (Holes[i].x - px) * (Holes[i].x - px) + (Holes[i].y - py) * (Holes[i].y - py);
            if (d < best)
            {
                best = d;
                hx = Holes[i].x; hy = Holes[i].y; hz = Holes[i].z;
                found = true;
            }
        }
        return found;
    }

    bool IsInEmptyHole(Player* p) const
    {
        for (uint8 i = 0; i < HOLE_COUNT; ++i)
            if (IsHoleEmpty(i) && p->GetExactDist2d(Holes[i].x, Holes[i].y) <= float(HOLE_GLUE_RANGE) &&
                fabs(p->GetPositionZ() - Holes[i].z) < 8.0f)
                return true;
        return false;
    }

    bool IsSafeFromRoll(Player* p) const
    {
        if (p->HasAura(SPELL_FIERY_GRIP))
            return true;
        if (IsInEmptyHole(p))
            return true;
        return p->FindNearestCreature(NPC_CORRUPTED_BLOOD_RESIDUE, float(RESIDUE_GLUE_RANGE), true) != NULL;
    }

    // ---------------------------------------------------------------------------------------
    // players
    // ---------------------------------------------------------------------------------------
    static bool IsRaider(Player* p)
    {
        return p && p->isAlive() && (SPINE_COUNT_GMS || !p->isGameMaster());
    }

    void Announce(char const* text)
    {
        me->MonsterTextEmote(text, 0, true);
    }

    bool AnyPlayerAlive()
    {
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                if (IsRaider(p))
                    return true;
        return false;
    }

    bool AnyPlayerNear()
    {
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                if (IsRaider(p) && me->GetExactDist2d(p->GetPositionX(), p->GetPositionY()) < float(START_RANGE))
                    return true;
        return false;
    }

    Player* GetRandomPlayer(uint32 excludeAura1, uint32 excludeAura2)
    {
        std::vector<Player*> list;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                if (p->isAlive() && !p->isGameMaster() &&
                    (!excludeAura1 || !p->HasAura(excludeAura1)) && (!excludeAura2 || !p->HasAura(excludeAura2)))
                    list.push_back(p);
        if (list.empty())
            return NULL;
        return list[urand(0, list.size() - 1)];
    }

    void CleanPlayers()
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SEARING_PLASMA);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FIERY_GRIP);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GRASPING_TENDRILS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GRASPING_PULSE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEGRADATION);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOOD_CORRUPTION_DEATH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOOD_CORRUPTION_EARTH);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOOD_OF_NELTHARION);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SUPERHEATED_NUCLEUS);
    }

    // ---- Amalgamation bookkeeping (used by the Residue AI and the pity timer) ----
    void SetAmalgStacks(uint64 guid, uint8 stacks) { amalgStacks[guid] = stacks; }
    void ClearAmalg(uint64 guid) { amalgStacks.erase(guid); }

    // nearest living Amalgamation that can still absorb Residue
    bool FindAbsorber(float px, float py, float& ax, float& ay, float& az)
    {
        float best = float(FIND_ABSORB_RANGE) * float(FIND_ABSORB_RANGE);
        bool found = false;
        for (SummonList::iterator itr = summons.begin(); itr != summons.end(); ++itr)
        {
            Creature* c = Unit::GetCreature(*me, *itr);
            if (!c || !c->isAlive() || c->GetEntry() != NPC_HIDEOUS_AMALGAMATION)
                continue;
            std::map<uint64, uint8>::iterator st = amalgStacks.find(c->GetGUID());
            if (st != amalgStacks.end() && st->second >= MAX_ABSORB_STACKS)
                continue;
            float dx = c->GetPositionX() - px, dy = c->GetPositionY() - py;
            float d = dx * dx + dy * dy;
            if (d < best)
            {
                best = d;
                ax = c->GetPositionX(); ay = c->GetPositionY(); az = c->GetPositionZ();
                found = true;
            }
        }
        return found;
    }

    // pity timer: nobody managed a Nuclear Blast for a long time -> the fullest Amalgamation is superheated
    void ForceNucleus()
    {
        if (victory || platesRemoved >= PLATE_COUNT)
            return;
        for (uint8 side = 0; side < 2; ++side)
            if (exposed[platesRemoved * 2 + side])
                return;

        Creature* best = NULL;
        uint8 bestStacks = 0;
        for (SummonList::iterator itr = summons.begin(); itr != summons.end(); ++itr)
        {
            Creature* c = Unit::GetCreature(*me, *itr);
            if (!c || !c->isAlive() || c->GetEntry() != NPC_HIDEOUS_AMALGAMATION)
                continue;
            uint8 st = 0;
            std::map<uint64, uint8>::iterator it = amalgStacks.find(c->GetGUID());
            if (it != amalgStacks.end())
                st = it->second;
            if (st >= MAX_ABSORB_STACKS)
                return;                 // one is already superheated: the raid only has to use it
            if (!best || st > bestStacks)
            {
                best = c;
                bestStacks = st;
            }
        }
        if (best && best->AI())
        {
            SPINE_TRACE("Spine: pity timer, forcing Superheated Nucleus (stacks %u)", uint32(bestStacks));
            best->AI()->DoAction(ACTION_FORCE_NUCLEUS);
        }
    }

    void QueueRespawn(uint32 delay)
    {
        if (!SPINE_ENDLESS_ADDS || respawnQueued || transition || victory)
            return;
        respawnQueued = true;
        events.ScheduleEvent(EV_RESPAWN_CORRUPTION, delay);
    }

    // ---------------------------------------------------------------------------------------
    // spawning
    // ---------------------------------------------------------------------------------------
    uint32 CountSummons(uint32 entry)
    {
        uint32 count = 0;
        for (SummonList::iterator itr = summons.begin(); itr != summons.end(); ++itr)
            if (Creature* c = Unit::GetCreature(*me, *itr))
                if (c->GetEntry() == entry && c->isAlive())
                    ++count;
        return count;
    }

    // Phase mask every add has to carry so that EVERY raid member sees it. Players that were moved into a
    // different phase by the Dragon Soul progression scripts could hear / feel the adds (spells hit them) but
    // never saw a single NPC - that was the "invisible adds" bug.
    uint32 RaidPhaseMask()
    {
        uint32 mask = me->GetPhaseMask();
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
            {
                uint32 pm = p->GetPhaseMask();
                if (pm && pm != 0xFFFFFFFF)
                    mask |= pm;
            }
        return mask;
    }

    Creature* SummonAt(uint32 entry, float x, float y, float z, float o, bool corpseTimed)
    {
        Creature* c = me->SummonCreature(entry, x, y, z, o,
            corpseTimed ? TEMPSUMMON_CORPSE_TIMED_DESPAWN : TEMPSUMMON_MANUAL_DESPAWN, corpseTimed ? 10000 : 0);
        if (!c)
        {
            char buf[96];
            sprintf(buf, "SummonCreature(%u) failed (template / map data)", entry);
            Notify(buf);
            return NULL;
        }

        uint32 mask = RaidPhaseMask();
        if (c->GetPhaseMask() != mask)
            c->SetPhaseMask(mask, true);
        if (entry != NPC_BURNING_TENDONS_LEFT && entry != NPC_BURNING_TENDONS_RIGHT &&
            entry != NPC_SPINE_HOLE_TRIGGER && entry != NPC_NUCLEAR_BLAST_TRIGGER)
            SpineEnsureVisible(c);
        SPINE_TRACE("Spine: summoned entry %u display %u phase 0x%X (raid phase 0x%X)",
            entry, c->GetDisplayId(), c->GetPhaseMask(), mask);
        return c;
    }

    void SpawnCorruption(uint8 slot)
    {
        if (slot >= HOLE_COUNT || occupied[slot] || !IsHoleOpen(slot))
            return;

        if (Creature* c = SummonAt(NPC_CORRUPTION, Holes[slot].x, Holes[slot].y, Holes[slot].z, originO, true))
        {
            SPINE_TRACE("Spine: Corruption %u entry %u display %u scale %.2f level %u at %.1f %.1f %.1f (map ground z %.1f) visible=%u",
                uint32(slot), c->GetEntry(), c->GetDisplayId(), c->GetFloatValue(OBJECT_FIELD_SCALE_X), uint32(c->getLevel()),
                c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(),
                c->GetMap()->GetHeight(c->GetPositionX(), c->GetPositionY(), c->GetPositionZ() + 2.0f), uint32(c->IsVisible() ? 1 : 0));
            occupied[slot] = true;
            ++corruptionsAlive;
            corruptionSlot[c->GetGUID()] = slot;
            c->SetInCombatWithZone();
            SPINE_TRACE("Spine: Corruption spawned in hole %u (alive %u)", uint32(slot), uint32(corruptionsAlive));
        }
    }

    // ---------------------------------------------------------------------------------------
    // GRASPING TENDRILS: every open hole without a Corruption has an invisible trigger (53888) carrying
    // aura 105510 -> pulse 105563 (damage + 35 % slow) on every enemy standing near the hole.
    // ---------------------------------------------------------------------------------------
    void SyncHoleTriggers()
    {
        for (uint8 slot = 0; slot < HOLE_COUNT; ++slot)
        {
            bool want = started && !victory && IsHoleOpen(slot) && !occupied[slot];
            Creature* t = holeTrigger[slot] ? Unit::GetCreature(*me, holeTrigger[slot]) : NULL;
            if (t && !t->isAlive())
                t = NULL;

            if (want)
            {
                if (!t)
                {
                    t = SummonAt(NPC_SPINE_HOLE_TRIGGER, Holes[slot].x, Holes[slot].y, Holes[slot].z, originO, false);
                    if (!t)
                        continue;
                    holeTrigger[slot] = t->GetGUID();
                    t->SetReactState(REACT_PASSIVE);
                    t->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    SPINE_TRACE("Spine: Grasping Tendrils trigger in hole %u", uint32(slot));
                }
                if (!t->HasAura(SPELL_GRASPING_TENDRILS))
                    t->CastSpell(t, SPELL_GRASPING_TENDRILS, true);
            }
            else if (t)
            {
                t->RemoveAurasDueToSpell(SPELL_GRASPING_TENDRILS);
                t->DespawnOrUnsummon();
                holeTrigger[slot] = 0;
            }
            else
                holeTrigger[slot] = 0;
        }
    }

    // ---------------------------------------------------------------------------------------
    // PHASES
    // ---------------------------------------------------------------------------------------
    // remove everything that belongs to the phase that just ended (tendons stay: they are the plates)
    void ClearAdds()
    {
        summons.DespawnEntry(NPC_CORRUPTION);
        summons.DespawnEntry(NPC_HIDEOUS_AMALGAMATION);
        summons.DespawnEntry(NPC_CORRUPTED_BLOOD);
        summons.DespawnEntry(NPC_CORRUPTED_BLOOD_RESIDUE);
        summons.DespawnEntry(NPC_NUCLEAR_BLAST_TRIGGER);
        corruptionSlot.clear();
        amalgStacks.clear();
        pendingExpose.clear();
        for (uint8 i = 0; i < HOLE_COUNT; ++i)
            occupied[i] = false;
        for (uint8 i = 0; i < PLATE_COUNT * 2; ++i)
            exposed[i] = false;
        corruptionsAlive = 0;
        respawnQueued = false;
        events.CancelEvent(EV_RESPAWN_CORRUPTION);
        events.CancelEvent(EV_EXPOSE_TENDON);
        events.CancelEvent(EV_SPAWN_STEP);
        spawnQueue.clear();
        exploderSpawned = false;
        exploderGuid = 0;
        CleanPlayers();
    }

    // order in which holes receive Corruptions in this phase: the freshly opened holes first
    uint8 BuildHoleOrder(uint8 ph, uint8* order)
    {
        static uint8 const startOrder[START_HOLES] = { 0, 3, 1, 2 };
        uint8 n = 0;
        if (ph >= 2)
            for (uint8 k = 0; k < 2; ++k)
                order[n++] = START_HOLES + 2 * (ph - 2) + k;
        for (uint8 k = 0; k < START_HOLES; ++k)
            order[n++] = startOrder[k];
        for (uint8 k = START_HOLES; k < HOLE_COUNT; ++k)
        {
            bool listed = false;
            for (uint8 j = 0; j < n; ++j)
                if (order[j] == k)
                    listed = true;
            if (!listed && IsHoleOpen(k))
                order[n++] = k;
        }
        return n;
    }

    // phase 1: 2 Corruption + 1 Amalgamation + 4 Corrupted Blood, phase 2 / 3 see PHASE_* tables
    void SpawnPhase(uint8 ph)
    {
        if (ph < 1 || ph > PLATE_COUNT)
            return;
        phase = ph;
        transition = false;
        respawnQueued = false;
        pityTimer = 0;
        sideTime = 0;
        rollCooldown = ROLL_COOLDOWN / 2;

        uint8 idx = ph - 1;
        uint8 const mode = SPINE_RETAIL_PHASES ? 1 : 0;
        uint8 const nCorr = PHASE_CORRUPTIONS[mode][idx];
        uint8 const nAmal = PHASE_AMALGAMATIONS[mode][idx];
        uint8 const nBlood = PHASE_BLOOD[mode][idx];
        uint8 order[HOLE_COUNT];
        uint8 holes = BuildHoleOrder(ph, order);

        char buf[200];
        if (nAmal || nBlood)
            sprintf(buf, "Phase %u of %u: %u Corruptions, %u Hideous Amalgamation%s and %u Corrupted Blood crawl onto the spine!",
                uint32(ph), uint32(PLATE_COUNT), uint32(nCorr), uint32(nAmal), nAmal == 1 ? "" : "s", uint32(nBlood));
        else
            sprintf(buf, "Phase %u of %u: %u Corruptions burst out of Deathwing's back!", uint32(ph), uint32(PLATE_COUNT), uint32(nCorr));
        Announce(buf);
        SPINE_TRACE("Spine: %s", buf);

        if (SPINE_STAGGERED_SPAWN && !SPINE_ENDLESS_ADDS)
        {
            StartStaggeredPhase(ph, nCorr, nAmal, nBlood, order, holes);
            return;
        }

        // 1. Corruptions
        uint8 placed = 0;
        for (uint8 i = 0; i < holes && placed < nCorr; ++i)
            if (IsHoleEmpty(order[i]))
            {
                SpawnCorruption(order[i]);
                ++placed;
            }

        killsCorr = killsAmal = killsBlood = 0;
        needCorr = corruptionsAlive;
        needAmal = 0;
        needBlood = 0;

        // 2. Hideous Amalgamations (on the spine centre line)
        for (uint8 i = 0; i < nAmal; ++i)
        {
            float const* a = AMALG_START[i % 3];
            if (Creature* c = SummonAt(NPC_HIDEOUS_AMALGAMATION, a[0], a[1], a[2], originO, true))
            {
                c->SetInCombatWithZone();
                ++needAmal;
            }
        }

        SyncHoleTriggers();

        // 3. Corrupted Blood climbing out of the open holes
        for (uint8 i = 0; holes && i < nBlood; ++i)
        {
            uint8 slot = order[i % holes];
            if (SpawnBloodAt(Holes[slot].x + frand(-1.5f, 1.5f), Holes[slot].y + frand(-1.5f, 1.5f), Holes[slot].z))
                ++needBlood;
        }
        SPINE_TRACE("Spine: phase %u needs %u Corruption / %u Amalgamation / %u Corrupted Blood kills", uint32(ph),
            uint32(needCorr), uint32(needAmal), uint32(needBlood));
    }

    // ---------------------------------------------------------------------------------------
    // v12: adds arrive one by one, the exploder ends the phase, the plate is torn off
    // ---------------------------------------------------------------------------------------
    void StartStaggeredPhase(uint8 ph, uint8 nCorr, uint8 nAmal, uint8 nBlood, uint8 const* order, uint8 holes)
    {
        phaseHoles = holes;
        for (uint8 i = 0; i < holes && i < HOLE_COUNT; ++i)
            phaseOrder[i] = order[i];

        killsCorr = killsAmal = killsBlood = 0;
        spawnedAmal = spawnedBlood = 0;
        exploderSpawned = false;
        exploderGuid = 0;

        uint8 freeHoles = 0;
        for (uint8 i = 0; i < holes; ++i)
            if (IsHoleEmpty(order[i]))
                ++freeHoles;
        needCorr = nCorr < freeHoles ? nCorr : freeHoles;
        needAmal = nAmal;
        needBlood = holes ? nBlood : 0;

        spawnQueue.clear();
        uint8 c = needCorr, a = needAmal, b = needBlood;
        while (c || a || b)
        {
            if (c) { spawnQueue.push_back(0); --c; }
            if (a) { spawnQueue.push_back(1); --a; }
            if (b) { spawnQueue.push_back(2); --b; }
        }

        SyncHoleTriggers();
        uint32 delay = (ph == 1) ? SPINE_FIRST_SPAWN_DELAY : 1500;
        events.CancelEvent(EV_SPAWN_STEP);
        events.ScheduleEvent(EV_SPAWN_STEP, delay);
        SPINE_TRACE("Spine: phase %u staggered: %u Corruption / %u Amalgamation / %u Corrupted Blood, first add in %u ms", uint32(ph),
            uint32(needCorr), uint32(needAmal), uint32(needBlood), delay);
    }

    bool SpawnOneCorruption()
    {
        for (uint8 i = 0; i < phaseHoles; ++i)
            if (IsHoleEmpty(phaseOrder[i]))
            {
                SpawnCorruption(phaseOrder[i]);
                return occupied[phaseOrder[i]];
            }
        return false;
    }

    void SpawnNextAdd()
    {
        if (!started || victory || transition || spawnQueue.empty())
            return;

        uint8 type = spawnQueue.front();
        spawnQueue.pop_front();
        bool ok = false;

        if (type == 0)
        {
            ok = SpawnOneCorruption();
            if (!ok && needCorr)
                --needCorr;
        }
        else if (type == 1)
        {
            float const* a = AMALG_START[spawnedAmal % 3];
            ++spawnedAmal;
            if (Creature* c = SummonAt(NPC_HIDEOUS_AMALGAMATION, a[0], a[1], a[2], originO, true))
            {
                c->SetInCombatWithZone();
                ok = true;
            }
            if (!ok && needAmal)
                --needAmal;
        }
        else
        {
            uint8 slot = phaseHoles ? phaseOrder[spawnedBlood % phaseHoles] : 0;
            ++spawnedBlood;
            ok = SpawnBloodAt(Holes[slot].x + frand(-1.5f, 1.5f), Holes[slot].y + frand(-1.5f, 1.5f), Holes[slot].z);
            if (!ok && needBlood)
                --needBlood;
        }

        SyncHoleTriggers();
        if (!spawnQueue.empty())
            events.ScheduleEvent(EV_SPAWN_STEP, SPINE_SPAWN_INTERVAL);
        else
            events.ScheduleEvent(EV_PHASE_CHECK, 500);
    }

    // 80% of the phase's adds are dead -> the exploder appears
    void TryExploder()
    {
        if (!SPINE_EXPLODER_PHASE_END || exploderSpawned || !started || transition || victory || platesRemoved >= PLATE_COUNT)
            return;
        uint32 total = uint32(needCorr) + needAmal + needBlood;
        uint32 killed = uint32(killsCorr) + killsAmal + killsBlood;
        if (!total || killed * 100 < total * SPINE_EXPLODER_PERCENT)
            return;
        SpawnExploder();
    }

    void SpawnExploder()
    {
        exploderSpawned = true;
        uint8 p = platesRemoved < PLATE_COUNT ? platesRemoved : uint8(PLATE_COUNT - 1);
        float x = (TendonPos[p][0].x + TendonPos[p][1].x) * 0.5f;
        float y = (TendonPos[p][0].y + TendonPos[p][1].y) * 0.5f;
        float z = (TendonPos[p][0].z + TendonPos[p][1].z) * 0.5f;

        if (Creature* c = SummonAt(NPC_CORRUPTED_BLOOD, x, y, z + 0.5f, originO, true))
        {
            exploderGuid = c->GetGUID();
            c->SetObjectScale(SPINE_EXPLODER_SCALE);
            uint32 hp = HP_BLOOD[SpineMode(c)] * SPINE_EXPLODER_HP_MULT;
            c->SetMaxHealth(hp);
            c->SetHealth(hp);
            c->SetInCombatWithZone();
            SPINE_TRACE("Spine: exploder spawned (kills %u of %u)", uint32(killsCorr + killsAmal + killsBlood),
                uint32(needCorr + needAmal + needBlood));
            Announce("A swollen Corrupted Blood crawls towards the armor plate! Kill it - when it bursts the plate is torn from Deathwing's back!");
        }
        else
        {
            // no template / summon failed: do not leave the raid stuck
            PlateRemoved(platesRemoved);
        }
    }

    bool IsExploder(uint64 guid) const
    {
        return exploderGuid && exploderGuid == guid;
    }

    void OnExploderDied()
    {
        exploderGuid = 0;
        if (!started || transition || victory || platesRemoved >= PLATE_COUNT)
            return;
        PlateRemoved(platesRemoved);
    }

    // plate p comes off: the object plays its animation first, a friendly trigger carries the test aura, then it is hidden
    void TearPlate(uint8 plate)
    {
        if (!SPINE_PLATE_TEAR_ANIMATION)
        {
            RemovePlateObjects(plate);   // old system: plate removed at once
            return;
        }
#if SPINE_PLATE_NAME_SEARCH
        if (plate >= PLATE_COUNT)
            return;

        float fx = (TendonPos[plate][0].x + TendonPos[plate][1].x) * 0.5f;
        float fy = (TendonPos[plate][0].y + TendonPos[plate][1].y) * 0.5f;
        float fz = (TendonPos[plate][0].z + TendonPos[plate][1].z) * 0.5f;

        for (std::vector<uint64>::iterator itr = plateGo[plate].begin(); itr != plateGo[plate].end(); ++itr)
            if (GameObject* go = me->GetMap()->GetGameObject(*itr))
            {
                go->SetGoState(GO_STATE_ACTIVE);
                go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE | GO_FLAG_IN_USE);
                fx = go->GetPositionX();
                fy = go->GetPositionY();
                fz = go->GetPositionZ();
            }

        if (SPINE_PLATE_FX_ENABLED)
        {
            if (Creature* t = me->SummonCreature(NPC_SPINE_HOLE_TRIGGER, fx, fy, fz, originO, TEMPSUMMON_TIMED_DESPAWN, SPINE_PLATE_TEAR_TIME + 3000))
            {
                t->setFaction(35);   // friendly: the aura is only a visual, it never hurts the raid
                t->SetReactState(REACT_PASSIVE);
                t->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                t->AddAura(SPINE_PLATE_FX_AURA[plate], t);
                SPINE_TRACE("Spine: plate %u tear aura %u", uint32(plate), SPINE_PLATE_FX_AURA[plate]);
            }
        }

        hideMask |= uint8(1 << plate);
        events.ScheduleEvent(EV_PLATE_HIDE, SPINE_PLATE_TEAR_TIME);
#endif
    }

    void HidePlates()
    {
        for (uint8 p = 0; p < PLATE_COUNT; ++p)
            if (hideMask & (1 << p))
                RemovePlateObjects(p);
        hideMask = 0;
    }

    void SpawnTendons()
    {
        if (!SPINE_ENDLESS_ADDS)
            return;   // kill-count phases: no plates / tendons
        for (uint8 p = 0; p < PLATE_COUNT; ++p)
            for (uint8 side = 0; side < 2; ++side)
            {
                SpinePos const& t = TendonPos[p][side];
                if (Creature* c = SummonAt(side ? NPC_BURNING_TENDONS_RIGHT : NPC_BURNING_TENDONS_LEFT, t.x, t.y, t.z, originO, false))
                {
                    tendonGuid[p * 2 + side] = c->GetGUID();
                    tendonIndex[c->GetGUID()] = p * 2 + side;
                }
            }
    }

    bool SpawnBloodAt(float x, float y, float z)
    {
        if (Creature* b = SummonAt(NPC_CORRUPTED_BLOOD, x, y, z, 0.0f, true))
        {
            b->SetInCombatWithZone();
            return true;
        }
        return false;
    }

    void SpawnResidue(float x, float y, float z)
    {
        SummonAt(NPC_CORRUPTED_BLOOD_RESIDUE, x, y, z, 0.0f, false);
    }

    void SpawnNuclearBlast(float x, float y, float z)
    {
        me->SummonCreature(NPC_NUCLEAR_BLAST_TRIGGER, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 9000);
    }

    // ---------------------------------------------------------------------------------------
    // callbacks from the adds
    // ---------------------------------------------------------------------------------------
    void OnCorruptionDied(uint64 guid)
    {
        std::map<uint64, uint8>::iterator itr = corruptionSlot.find(guid);
        if (itr == corruptionSlot.end())
            return;
        uint8 slot = itr->second;
        corruptionSlot.erase(itr);
        occupied[slot] = false;
        SPINE_TRACE("Spine: Corruption died in hole %u", uint32(slot));
        SyncHoleTriggers();   // the empty hole sprouts Grasping Tendrils
        if (corruptionsAlive)
            --corruptionsAlive;

        ++killsCorr;
        if (!SPINE_ENDLESS_ADDS)
        {
            // fixed counts: nothing comes out of the hole, nothing respawns
            events.ScheduleEvent(EV_PHASE_CHECK, 500);
            return;
        }

        // the hole stays open: 1 Hideous Amalgamation + 1 Corrupted Blood come out of it
        float jx = frand(-1.5f, 1.5f), jy = frand(-1.5f, 1.5f);
        if (Creature* a = SummonAt(NPC_HIDEOUS_AMALGAMATION, Holes[slot].x + jx, Holes[slot].y + jy, Holes[slot].z, originO, true))
            a->SetInCombatWithZone();
        SpawnBloodAt(Holes[slot].x - jy, Holes[slot].y + jx, Holes[slot].z);

        // there is always at least one Corruption
        if (corruptionsAlive == 0 && !victory)
            QueueRespawn(1500);
    }

    void OnNuclearBlast(float x, float y)
    {
        SPINE_TRACE("Spine: Nuclear Blast at %.1f %.1f (plates removed %u)", x, y, uint32(platesRemoved));
        pityTimer = 0;
        if (!SPINE_ENDLESS_ADDS)
            return;
        // plates have to be removed in order: only the current plate can be weakened
        if (platesRemoved >= PLATE_COUNT || transition || victory)
            return;
        // retail: the blast only pries up a plate that is within range (the tank drags the Amalgamation to it).
        // Anti-stuck: after 2 blasts that missed the current plate, the nearest tendon is exposed from anywhere.
        float best = (missedBlasts >= 2) ? 1000000000.0f : float(NUCLEAR_PLATE_RANGE * NUCLEAR_PLATE_RANGE);
        int8 chosen = -1;
        for (uint8 side = 0; side < 2; ++side)
        {
            SpinePos const& t = TendonPos[platesRemoved][side];
            float d = (t.x - x) * (t.x - x) + (t.y - y) * (t.y - y);
            if (d < best)
            {
                best = d;
                chosen = side;
            }
        }
        if (chosen >= 0)
        {
            missedBlasts = 0;
            pendingExpose.push_back(uint8(platesRemoved * 2 + chosen));
            events.ScheduleEvent(EV_EXPOSE_TENDON, NUCLEAR_BLAST_DELAY);
        }
        else
        {
            ++missedBlasts;
            Announce("The Nuclear Blast was too far from the armor plate! Drag the next superheated Amalgamation closer to a plate.");
        }
    }

    void OnTendonResealed(uint64 guid)
    {
        std::map<uint64, uint8>::iterator itr = tendonIndex.find(guid);
        if (itr != tendonIndex.end())
            exposed[itr->second] = false;
    }

    // kill callback of the Amalgamation / Corrupted Blood AI
    void OnAddKilled(uint32 entry)
    {
        if (entry == NPC_HIDEOUS_AMALGAMATION)
            ++killsAmal;
        else if (entry == NPC_CORRUPTED_BLOOD)
            ++killsBlood;
        if (!SPINE_ENDLESS_ADDS)
            events.ScheduleEvent(EV_PHASE_CHECK, 500);
    }

    // kill-count mode: everything the phase spawned is dead -> the plate comes off
    void CheckPhaseCleared()
    {
        if (SPINE_ENDLESS_ADDS || !started || transition || victory || platesRemoved >= PLATE_COUNT)
            return;
        if (SPINE_EXPLODER_PHASE_END)
        {
            TryExploder();   // the phase ends when the exploder bursts
            return;
        }
        if (killsCorr < needCorr || killsAmal < needAmal || killsBlood < needBlood)
            return;
        SPINE_TRACE("Spine: phase %u cleared (%u/%u Corruption, %u/%u Amalgamation, %u/%u Corrupted Blood)", uint32(phase),
            uint32(killsCorr), uint32(needCorr), uint32(killsAmal), uint32(needAmal), uint32(killsBlood), uint32(needBlood));
        PlateRemoved(platesRemoved);
    }

    void OnTendonKilled(uint64 guid)
    {
        std::map<uint64, uint8>::iterator itr = tendonIndex.find(guid);
        if (itr == tendonIndex.end())
            return;
        PlateRemoved(itr->second / 2);
    }

    // ---------------------------------------------------------------------------------------
    // plate objects: lock them while the encounter runs, remove them automatically
    // ---------------------------------------------------------------------------------------
    uint8 NearestPlate(float x, float y)
    {
        uint8 best = 0;
        float bestDist = 1000000000.0f;
        for (uint8 p = 0; p < PLATE_COUNT; ++p)
            for (uint8 side = 0; side < 2; ++side)
            {
                float dx = TendonPos[p][side].x - x, dy = TendonPos[p][side].y - y;
                float d = dx * dx + dy * dy;
                if (d < bestDist)
                {
                    bestDist = d;
                    best = p;
                }
            }
        return best;
    }

    void CollectPlates()
    {
        for (uint8 p = 0; p < PLATE_COUNT; ++p)
            plateGo[p].clear();
#if SPINE_PLATE_NAME_SEARCH
        std::list<GameObject*> found;
        SpinePlateNameCheck check;
        Trinity::GameObjectListSearcher<SpinePlateNameCheck> searcher(me, found, check);
        me->VisitNearbyGridObject(500.0f, searcher);

        for (std::list<GameObject*>::iterator itr = found.begin(); itr != found.end(); ++itr)
        {
            GameObject* go = *itr;
            uint8 p = NearestPlate(go->GetPositionX(), go->GetPositionY());
            plateGo[p].push_back(go->GetGUID());
            // not clickable any more: the script removes it
            go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE | GO_FLAG_IN_USE);
        }
        SPINE_TRACE("Spine: %u plate objects found", uint32(found.size()));
#endif
    }

    void RemovePlateObjects(uint8 plate)
    {
#if SPINE_PLATE_NAME_SEARCH
        if (plate >= PLATE_COUNT)
            return;
        for (std::vector<uint64>::iterator itr = plateGo[plate].begin(); itr != plateGo[plate].end(); ++itr)
            if (GameObject* go = me->GetMap()->GetGameObject(*itr))
            {
                go->SetGoState(GO_STATE_ACTIVE);
                go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE | GO_FLAG_IN_USE);
                go->SetPhaseMask(SPINE_PLATE_HIDDEN_PHASE, true);
            }
#endif
    }

    // wipe / reset: the plates are back and (still) locked until the next start
    void RestorePlates()
    {
#if SPINE_PLATE_NAME_SEARCH
        if (!me->GetMap())
            return;
        for (uint8 p = 0; p < PLATE_COUNT; ++p)
        {
            for (std::vector<uint64>::iterator itr = plateGo[p].begin(); itr != plateGo[p].end(); ++itr)
                if (GameObject* go = me->GetMap()->GetGameObject(*itr))
                {
                    go->SetGoState(GO_STATE_READY);
                    go->SetPhaseMask(1, true);
                    go->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE | GO_FLAG_IN_USE);
                }
            plateGo[p].clear();
        }
#endif
    }

    void PlateRemoved(uint8 plate)
    {
        if (plate >= PLATE_COUNT || plateGone[plate])
            return;

        TearPlate(plate);   // phase over -> this plate is torn off (animation + aura), plate 0, then 1, then 2

        plateGone[plate] = true;
        ++platesRemoved;
        SPINE_TRACE("Spine: plate %u removed (%u of %u)", uint32(plate), uint32(platesRemoved), uint32(PLATE_COUNT));

        // both tendons of the plate go away with it
        for (uint8 side = 0; side < 2; ++side)
        {
            if (Creature* t = Unit::GetCreature(*me, tendonGuid[plate * 2 + side]))
                if (t->isAlive())
                    t->DespawnOrUnsummon();
            exposed[plate * 2 + side] = false;
        }

        pityTimer = 0;
        {
            char buf[160];
            if (platesRemoved < PLATE_COUNT)
                sprintf(buf, "Armor plate %u of %u tears free! Phase %u: two more holes open in Deathwing's back!",
                    uint32(platesRemoved), uint32(PLATE_COUNT), uint32(platesRemoved + 1));
            else
                sprintf(buf, "The last armor plate tears free from Deathwing's back!");
            Announce(buf);
        }

        transition = true;
        if (SPINE_RETAIL_PHASES)
        {
            // retail: Amalgamations / Blood / Corruptions stay alive, only the plate bookkeeping is reset
            pendingExpose.clear();
            events.CancelEvent(EV_EXPOSE_TENDON);
            for (uint8 i = 0; i < PLATE_COUNT * 2; ++i)
                exposed[i] = false;
            missedBlasts = 0;
        }
        else
            ClearAdds();

        if (platesRemoved >= PLATE_COUNT)
        {
            victory = true;
            events.ScheduleEvent(EV_VICTORY, 3000);
            return;
        }

        // next phase: the platform gets bigger, two more holes are open, a fresh set of adds arrives
        events.ScheduleEvent(EV_NEXT_PHASE, PHASE_TRANSITION_TIME);
    }

    // Blood Corruption bookkeeping (called from the dispel hook)
    void RegisterEarth(uint64 guid, uint8 stacks)
    {
        earthStacks[guid] = stacks;
    }

    // ---------------------------------------------------------------------------------------
    // barrel roll
    // ---------------------------------------------------------------------------------------
    void StartRoll(bool leftSide, uint32 warn = ROLL_WARN_TIME, bool timed = false)
    {
        rollLeft = leftSide;
        rollTimed = timed;
        SPINE_TRACE("Spine: Barrel Roll to the %s (%s)", leftSide ? "left" : "right", timed ? "timed" : "raid stacked");
        rollPending = true;

        if (timed)
        {
            // tell the raid WHERE to go: the high side (opposite to the lean) is safe, the lean side and the middle are not
            me->MonsterTextEmote(leftSide ? "Deathwing leans to the LEFT! Everybody run to the RIGHT side of the spine - or hold on in a hole, in the fire or in a Fiery Grip!"
                                          : "Deathwing leans to the RIGHT! Everybody run to the LEFT side of the spine - or hold on in a hole, in the fire or in a Fiery Grip!", 0, true);
            me->MonsterYell(leftSide ? "Fall, insects! The world tilts to the left!" : "Fall, insects! The world tilts to the right!", 0, 0);
            if (warn > 3000)
                events.ScheduleEvent(EV_ROLL_REMIND, warn - 3000);
        }
        else
            me->MonsterTextEmote(leftSide ? "Deathwing rolls to the left! Hold on - stand in a hole, in the fire or in a Fiery Grip!"
                                          : "Deathwing rolls to the right! Hold on - stand in a hole, in the fire or in a Fiery Grip!", 0, true);
        events.ScheduleEvent(EV_ROLL_EXECUTE, warn);
    }

    void DoRoll()
    {
        // everything that is not attached falls off (no Degradation for those): the Roll is the only way
        // to get rid of Corrupted Blood (Wowhead)
        // (fixed-count phases keep their adds: they have to be killed for the phase to end)
        if (SPINE_ENDLESS_ADDS)
        {
            summons.DespawnEntry(NPC_CORRUPTED_BLOOD);
            summons.DespawnEntry(NPC_HIDEOUS_AMALGAMATION);
            summons.DespawnEntry(NPC_NUCLEAR_BLAST_TRIGGER);
        }

        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p || !p->isAlive() || p->isGameMaster())
                continue;
            if (IsSafeFromRoll(p))
                continue;

            if (rollTimed)
            {
                // timed lean: only the players on the lean side (or in the middle band) go over the edge;
                // those who ran to the opposite side stay on the spine
                float lat = Lateral(p->GetPositionX(), p->GetPositionY());   // > 0 west (left), < 0 east (right)
                bool onHighSide = rollLeft ? (lat <= -float(ROLL_SIDE_MARGIN)) : (lat >= float(ROLL_SIDE_MARGIN));
                if (onHighSide)
                    continue;
            }

            p->KnockbackFrom(p->GetPositionX() + (rollLeft ? 10.0f : -10.0f), p->GetPositionY(), 28.0f, 12.0f);   // thrown to the side Deathwing leans to
            thrown.push_back(p->GetGUID());
        }
    }

    void FinishRoll()
    {
        for (std::list<uint64>::iterator itr = thrown.begin(); itr != thrown.end(); ++itr)
        {
            Player* p = Unit::GetPlayer(*me, *itr);
            if (!p || !p->isAlive())
                continue;
            if (ROLL_THROWN_PLAYERS_DIE)
                me->Kill(p);
            else
                p->NearTeleportTo(originX, originY, originZ + 1.0f, originO);
        }
        thrown.clear();

        rollPending = false;
        rollCooldown = ROLL_COOLDOWN;
        sideTime = 0;
        ++rollsDone;
        if (corruptionsAlive == 0 && !victory)
            QueueRespawn(2000);
    }

    // ---------------------------------------------------------------------------------------
    // watchdog: the encounter must never run out of Corruptions, whatever happened to a callback
    // ---------------------------------------------------------------------------------------
    void Watchdog()
    {
        if (victory || transition)
            return;

        uint32 real = CountSummons(NPC_CORRUPTION);
        if (real != uint32(corruptionsAlive))
        {
            SPINE_TRACE("Spine: watchdog resync (counter %u, real %u)", uint32(corruptionsAlive), real);
            for (std::map<uint64, uint8>::iterator itr = corruptionSlot.begin(); itr != corruptionSlot.end();)
            {
                Creature* c = Unit::GetCreature(*me, itr->first);
                if (!c || !c->isAlive())
                {
                    occupied[itr->second] = false;
                    corruptionSlot.erase(itr++);
                }
                else
                    ++itr;
            }
            corruptionsAlive = uint8(corruptionSlot.size());
        }

        if (corruptionsAlive == 0)
            QueueRespawn(2000);
    }

    // ---------------------------------------------------------------------------------------
    // once per second: wipe, fall rescue, hole glue, side detection, extra blood
    // ---------------------------------------------------------------------------------------
    void Tick()
    {
        if (!AnyPlayerAlive())
        {
            SPINE_TRACE("Spine: wipe (nobody alive)");
            Wipe();
            return;
        }

        Watchdog();
        SyncHoleTriggers();

        sinceStart += 1000;
        pityTimer += 1000;
        if (SPINE_ENDLESS_ADDS && pityTimer >= uint32(PITY_TIME))
        {
            pityTimer = uint32(PITY_TIME) / 2;
            ForceNucleus();
        }

        uint32 alive = 0, west = 0, east = 0;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!IsRaider(p))
                continue;
            ++alive;

            // map holes / lag: nobody may drop off the world by accident
            if (p->GetPositionZ() < FALL_RESCUE_Z && thrown.empty())
            {
                p->NearTeleportTo(originX, originY, originZ + 1.0f, originO);
                continue;
            }

            float lat = Lateral(p->GetPositionX(), p->GetPositionY());
            if (lat > float(ROLL_SIDE_MARGIN))
                ++west;
            else if (lat < -float(ROLL_SIDE_MARGIN))
                ++east;
        }

        if (rollCooldown > 1000)
            rollCooldown -= 1000;
        else
            rollCooldown = 0;

        // the whole raid on the same side of the spine -> Deathwing rolls
        if (SPINE_ENDLESS_ADDS && !rollPending && !victory && !transition && rollCooldown == 0 && sinceStart >= uint32(ROLL_START_GRACE) && alive >= uint32(ROLL_MIN_PLAYERS) && (west == alive || east == alive))
        {
            sideTime += 1000;
            if (sideTime >= uint32(ROLL_SIDE_TIME))
                StartRoll(west == alive);
        }
        else if (alive < uint32(ROLL_MIN_PLAYERS) || !(west == alive || east == alive))
            sideTime = 0;
    }

    // ---------------------------------------------------------------------------------------
    // v16: a Grasping Tendril may hold at most SPINE_TENDRIL_MAX_TARGETS players (heroic included).
    // Whatever the hole trigger applied to a player (root / slow / grab, any difficulty variant of the spell) is
    // looked up by its CASTER: when more than the limit are affected, the ones that were not held before and are
    // farthest from the trigger are freed. Checked every 200 ms.
    // ---------------------------------------------------------------------------------------
    void EnforceTendrilLimit()
    {
        for (uint8 slot = 0; slot < HOLE_COUNT; ++slot)
        {
            Creature* t = holeTrigger[slot] ? Unit::GetCreature(*me, holeTrigger[slot]) : NULL;
            if (!t || !t->isAlive())
            {
                tendrilHeld[slot].clear();
                continue;
            }
            uint64 tg = t->GetGUID();

            std::vector<std::pair<float, Player*> > hit;
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (!p || !p->isAlive())
                    continue;
                bool has = false;
                Unit::AuraApplicationMap const& m = p->GetAppliedAuras();
                for (Unit::AuraApplicationMap::const_iterator a = m.begin(); a != m.end(); ++a)
                    if (a->second->GetBase()->GetCasterGUID() == tg)
                    {
                        has = true;
                        break;
                    }
                if (!has)
                {
                    tendrilHeld[slot].erase(p->GetGUID());
                    continue;
                }
                float key = tendrilHeld[slot].count(p->GetGUID()) ? -1.0f : float(p->GetExactDist2d(t));
                hit.push_back(std::make_pair(key, p));
            }

            if (hit.size() <= SPINE_TENDRIL_MAX_TARGETS)
            {
                for (size_t i = 0; i < hit.size(); ++i)
                    tendrilHeld[slot].insert(hit[i].second->GetGUID());
                continue;
            }

            std::sort(hit.begin(), hit.end());
            tendrilHeld[slot].clear();
            for (size_t i = 0; i < hit.size(); ++i)
            {
                Player* p = hit[i].second;
                if (i < SPINE_TENDRIL_MAX_TARGETS)
                {
                    tendrilHeld[slot].insert(p->GetGUID());
                    continue;
                }
                std::vector<uint32> ids;
                Unit::AuraApplicationMap const& m = p->GetAppliedAuras();
                for (Unit::AuraApplicationMap::const_iterator a = m.begin(); a != m.end(); ++a)
                    if (a->second->GetBase()->GetCasterGUID() == tg)
                        ids.push_back(a->second->GetBase()->GetId());
                for (size_t k = 0; k < ids.size(); ++k)
                {
                    SPLog::Write("TENDRIL  hole %u holds %u players, limit %u: freed %s from aura %u", uint32(slot), uint32(hit.size()),
                        uint32(SPINE_TENDRIL_MAX_TARGETS), std::string(p->GetName()).c_str(), ids[k]);
                    p->RemoveAurasDueToSpell(ids[k], tg);
                }
            }
        }
    }

    // Blood Corruption: Death / Earth bookkeeping (heroic)
    void PollDebuffs()
    {
        if (!SPINE_BLOOD_CORRUPTION)
        {
            // feature is off: strip any Blood Corruption / Blood of Neltharion that is still on somebody
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOOD_CORRUPTION_DEATH);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOOD_CORRUPTION_EARTH);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLOOD_OF_NELTHARION);
            deathTrack.clear();
            earthTrack.clear();
            return;
        }
        std::map<uint64, int32> nowDeath, nowEarth;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p || !p->isAlive())
                continue;
            if (Aura* a = p->GetAura(SPELL_BLOOD_CORRUPTION_DEATH))
                nowDeath[p->GetGUID()] = a->GetDuration();
            if (Aura* a = p->GetAura(SPELL_BLOOD_CORRUPTION_EARTH))
                nowEarth[p->GetGUID()] = a->GetDuration();
        }

        // Death ran out on somebody (not dispelled: it was about to expire) -> the raid is wiped
        for (std::map<uint64, int32>::iterator itr = deathTrack.begin(); itr != deathTrack.end(); ++itr)
        {
            if (nowDeath.find(itr->first) == nowDeath.end() && itr->second <= 1500 && started)
            {
                me->MonsterTextEmote("Blood Corruption: Death consumes the raid!", 0, true);
                Map::PlayerList const& all = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator it = all.begin(); it != all.end(); ++it)
                    if (Player* p = it->getSource())
                        if (p->isAlive() && !p->isGameMaster())
                            me->Kill(p);
                break;
            }
        }

        // Earth ran out -> Blood of Neltharion (1 or 2 stacks, max 2)
        for (std::map<uint64, int32>::iterator itr = earthTrack.begin(); itr != earthTrack.end(); ++itr)
        {
            if (nowEarth.find(itr->first) != nowEarth.end() || itr->second > 1500)
                continue;
            Player* p = Unit::GetPlayer(*me, itr->first);
            if (!p || !p->isAlive())
                continue;
            uint8 stacks = 1;
            std::map<uint64, uint8>::iterator es = earthStacks.find(itr->first);
            if (es != earthStacks.end())
                stacks = es->second;
            for (uint8 i = 0; i < stacks; ++i)
            {
                Aura* cur = p->GetAura(SPELL_BLOOD_OF_NELTHARION);
                if (cur && cur->GetStackAmount() >= 2)
                    break;
                me->CastSpell(p, SPELL_BLOOD_OF_NELTHARION, true);
            }
            earthStacks.erase(itr->first);
        }

        deathTrack = nowDeath;
        earthTrack = nowEarth;
    }

    // ---------------------------------------------------------------------------------------
    // encounter flow
    // ---------------------------------------------------------------------------------------
    void StartEncounter()
    {
        started = true;
        SPLog::Begin(me->GetMap());
        pityTimer = 0;
        sinceStart = 0;
        SPINE_TRACE("Spine: encounter start (mode %u)", SpineMode(me));
        {
            uint32 mask = RaidPhaseMask();
            if (me->GetPhaseMask() != mask)
                me->SetPhaseMask(mask, true);
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    SPINE_TRACE("Spine: player %s phase 0x%X at %.1f %.1f %.1f", p->GetName(), p->GetPhaseMask(),
                        p->GetPositionX(), p->GetPositionY(), p->GetPositionZ());
        }
        CollectPlates();
        instance->SetBossState(BOSS_SPINE_OF_DEATHWING, IN_PROGRESS);
        Announce("Deathwing's back is exposed! Kill the Corruptions, feed the Amalgamations with Residue and tear off the three armor plates!");

        SpawnTendons();
        SpawnPhase(1);

        events.ScheduleEvent(EV_TICK, 1000);
        if (SPINE_TIMED_ROLL)
            events.ScheduleEvent(EV_TIMED_ROLL, urand(SPINE_ROLL_INTERVAL_MIN, SPINE_ROLL_INTERVAL_MAX));
        events.ScheduleEvent(EV_TENDRIL_LIMIT, 200);
        events.ScheduleEvent(EV_EXTRA_BLOOD, 15000);
        if (SpineHeroic(me))
        {
            if (SPINE_BLOOD_CORRUPTION)
                events.ScheduleEvent(EV_BLOOD_CORRUPTION, 25000);
            events.ScheduleEvent(EV_DEBUFF_POLL, 500);
        }
    }

    void Wipe()
    {
        SPLog::End("wipe");
        events.Reset();
        summons.DespawnAll();
        CleanPlayers();
        RestorePlates();
        instance->SetBossState(BOSS_SPINE_OF_DEATHWING, FAIL);
        Reset();
    }

    // plate 3 is gone: cutscene first, the teleport to the Maelstrom follows in EndCutscene()
    void Victory()
    {
        SPLog::End("victory (3rd plate)");
        events.CancelEvent(EV_EXPOSE_TENDON);
        events.CancelEvent(EV_BLOOD_CORRUPTION);
        events.CancelEvent(EV_DEBUFF_POLL);
        events.CancelEvent(EV_EXTRA_BLOOD);
        summons.DespawnAll();
        CleanPlayers();

        Announce("Thrall unleashes the Dragon Soul! Deathwing's last armor plate is blasted away - the Spine is ours!");

        uint32 delay = uint32(CUTSCENE_TIME_FALLBACK);
        if (SPINE_MOVIE_TIME)
        {
            delay = uint32(SPINE_MOVIE_TIME);
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    p->SendMovieStart(SPINE_END_MOVIE_ID);
        }
        else
            me->MonsterTextEmote("Deathwing roars and plunges toward the Maelstrom - hold on!", 0, true);

        SPINE_TRACE("Spine: all plates removed, movie/cutscene %u ms, then the Maelstrom portal opens (no automatic teleport)", delay);
        events.ScheduleEvent(EV_END_CUTSCENE, delay);
    }

    void EndCutscene()
    {
        started = false;
        events.Reset();
        summons.DespawnAll();
        CleanPlayers();

        // Greater Cache of the Aspects (10N / 25N / 10H / 25H): placed right NEXT TO the "Travel to The Maelstrom"
        // portal on Deathwing's back, so everybody can loot it there before (or without) travelling
        // v12: the chest is owned by the PORTAL creature (57443, DB spawn, never dies / despawns) and not by the Spine controller (it dies and despawns right
        // here: everything a creature summons is bound to it). The chest is placed relative to the portal that really stands in the world; every step is logged.
        {
            uint32 chestEntry = RAID_MODE(GO_SPINE_LOOT_10N, GO_SPINE_LOOT_25N, GO_SPINE_LOOT_10H, GO_SPINE_LOOT_25H);
            float cx = SPINE_PORTAL_X + SPINE_CHEST_OFFSET_X;
            float cy = SPINE_PORTAL_Y + SPINE_CHEST_OFFSET_Y;
            float cz = SPINE_PORTAL_Z;
            Creature* portalCreature = me->FindNearestCreature(57443, 5000.0f, true);
            if (portalCreature)
            {
                cx = portalCreature->GetPositionX() + SPINE_CHEST_OFFSET_X;
                cy = portalCreature->GetPositionY() + SPINE_CHEST_OFFSET_Y;
                cz = portalCreature->GetPositionZ();
            }
            WorldObject* chestOwner = portalCreature ? (WorldObject*)portalCreature : (WorldObject*)me;
            GameObject* chest = chestOwner->SummonGameObject(chestEntry, cx, cy, cz, SPINE_CHEST_O,
                0.0f, 0.0f, sin(SPINE_CHEST_O * 0.5f), cos(SPINE_CHEST_O * 0.5f), 7 * DAY);
            if (chest)
            {
                sLog->outError(LOG_FILTER_TSCR, "Spine: Greater Cache of the Aspects summoned: gameobject entry %u at %.1f %.1f %.1f (owner %s)",
                    chestEntry, cx, cy, cz, portalCreature ? "portal 57443" : "controller (portal not found)");
                Announce("The Greater Cache of the Aspects has appeared next to the portal!");
            }
            else
                sLog->outError(LOG_FILTER_TSCR, "Spine: the chest gameobject entry %u could NOT be summoned (is it in gameobject_template?) at %.1f %.1f %.1f", chestEntry, cx, cy, cz);
        }

        // encounter credit / achievements / DONE (opens the Maelstrom portal for latecomers)
        Player* killer = NULL;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end() && !killer; ++itr)
            if (Player* p = itr->getSource())
                if (p->isAlive() && !p->isGameMaster())
                    killer = p;

        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        if (killer)
        {
            me->SetLootRecipient(killer);
            killer->Kill(me);
        }
        else
            me->DespawnOrUnsummon();

        if (instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
            instance->SetBossState(BOSS_SPINE_OF_DEATHWING, DONE);
        instance->SaveToDB();

        // NO automatic teleport (it made the client crash): the raid clicks the Maelstrom portal 57443
        Announce("Deathwing's back is cleared! Click the portal to the Maelstrom to continue.");
        SPINE_TRACE("Spine: victory, boss state DONE, waiting for the players to click the Maelstrom portal");
    }

    void JustDied(Unit* /*killer*/)
    {
        _JustDied();
        summons.DespawnAll();
        CleanPlayers();
    }

    void UpdateAI(uint32 const diff)
    {
        if (!me->isAlive())
            return;

        if (started)
            SPLog::Poll(me, diff);

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_CHECK_START:
                    if (!started && instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
                    {
                        if (AnyPlayerNear())
                        {
                            Validate();
                            StartEncounter();
                        }
                        else
                            events.ScheduleEvent(EV_CHECK_START, 1000);
                    }
                    break;

                case EV_TICK:
                    if (!started)
                        break;
                    Tick();
                    if (started)
                        events.ScheduleEvent(EV_TICK, 1000);
                    break;

                case EV_ROLL_EXECUTE:
                    DoRoll();
                    events.ScheduleEvent(EV_ROLL_END, 3000);
                    break;

                case EV_ROLL_REMIND:
                    if (rollPending && rollTimed)
                        me->MonsterTextEmote(rollLeft ? "3 seconds! Get to the RIGHT side of the spine NOW!"
                                                      : "3 seconds! Get to the LEFT side of the spine NOW!", 0, true);
                    break;

                case EV_ROLL_END:
                    FinishRoll();
                    break;

                case EV_RESPAWN_CORRUPTION:
                {
                    respawnQueued = false;
                    if (corruptionsAlive || victory || transition || !started)
                        break;
                    // exactly one new Corruption in a random empty (open) hole
                    uint8 candidates[HOLE_COUNT];
                    uint8 count = 0;
                    for (uint8 i = 0; i < HOLE_COUNT; ++i)
                        if (IsHoleEmpty(i))
                            candidates[count++] = i;
                    if (count)
                    {
                        uint8 slot = candidates[urand(0, count - 1)];
                        SPINE_TRACE("Spine: new Corruption in hole %u", uint32(slot));
                        SpawnCorruption(slot);
                    }
                    else
                        SPINE_TRACE("Spine: no empty hole for a new Corruption");
                    break;
                }

                case EV_EXPOSE_TENDON:
                {
                    if (pendingExpose.empty() || !started)
                        break;
                    uint8 idx = pendingExpose.front();
                    pendingExpose.pop_front();
                    if (!plateGone[idx / 2] && !exposed[idx])
                        if (Creature* t = Unit::GetCreature(*me, tendonGuid[idx]))
                            if (t->isAlive() && t->AI())
                            {
                                exposed[idx] = true;
                                SPINE_TRACE("Spine: Burning Tendon %u exposed", uint32(idx));
                                Announce("A Burning Tendon is exposed! Destroy it before the armor plate seals again!");
                                t->AI()->DoAction(ACTION_TENDON_EXPOSE);
                            }
                    break;
                }

                case EV_BLOOD_CORRUPTION:
                {
                    if (!started || !SPINE_BLOOD_CORRUPTION)
                        break;
                    uint8 count = Spine25(me) ? 2 : 1;
                    for (uint8 i = 0; i < count; ++i)
                        if (Player* p = GetRandomPlayer(SPELL_BLOOD_CORRUPTION_DEATH, SPELL_BLOOD_CORRUPTION_EARTH))
                            me->CastSpell(p, SPELL_BLOOD_CORRUPTION_DEATH, true);
                    events.ScheduleEvent(EV_BLOOD_CORRUPTION, 30000);
                    break;
                }

                case EV_DEBUFF_POLL:
                    if (!started)
                        break;
                    PollDebuffs();
                    events.ScheduleEvent(EV_DEBUFF_POLL, 500);
                    break;

                case EV_EXTRA_BLOOD:
                {
                    if (!started || victory || transition)
                        break;
                    // Corrupted Blood keeps coming out of the open holes while Amalgamations are alive, so the raid
                    // can always feed them (9 Residues = Superheated Nucleus)
                    if (SPINE_ENDLESS_ADDS && CountSummons(NPC_HIDEOUS_AMALGAMATION) > 0 &&
                        CountSummons(NPC_CORRUPTED_BLOOD) + CountSummons(NPC_CORRUPTED_BLOOD_RESIDUE) < uint32(EXTRA_BLOOD_CAP))
                    {
                        uint8 candidates[HOLE_COUNT];
                        uint8 count = 0;
                        for (uint8 i = 0; i < HOLE_COUNT; ++i)
                            if (IsHoleOpen(i))
                                candidates[count++] = i;
                        if (count)
                        {
                            uint8 slot = candidates[urand(0, count - 1)];
                            SpawnBloodAt(Holes[slot].x, Holes[slot].y, Holes[slot].z);
                        }
                    }
                    events.ScheduleEvent(EV_EXTRA_BLOOD, urand(9000, 13000));
                    break;
                }

                case EV_VICTORY:
                    Victory();
                    break;

                case EV_NEXT_PHASE:
                    if (started && !victory && platesRemoved < PLATE_COUNT)
                        SpawnPhase(platesRemoved + 1);
                    break;

                case EV_PHASE_CHECK:
                    CheckPhaseCleared();
                    break;

                case EV_SPAWN_STEP:
                    SpawnNextAdd();
                    break;

                case EV_TENDRIL_LIMIT:
                    EnforceTendrilLimit();
                    if (started && !victory)
                        events.ScheduleEvent(EV_TENDRIL_LIMIT, 200);
                    break;

                case EV_PLATE_HIDE:
                    HidePlates();
                    break;

                case EV_TIMED_ROLL:
                    if (!started || victory)
                        break;
                    if (rollPending || transition || !AnyPlayerAlive())
                    {
                        events.ScheduleEvent(EV_TIMED_ROLL, 8000);
                        break;
                    }
                    StartRoll(urand(0, 1) == 0, SPINE_TIMED_ROLL_WARN, true);
                    events.ScheduleEvent(EV_TIMED_ROLL, urand(SPINE_ROLL_INTERVAL_MIN, SPINE_ROLL_INTERVAL_MAX));
                    break;

                case EV_END_CUTSCENE:
                    EndCutscene();
                    return;

                default:
                    break;
            }
        }
    }
};

class boss_spine_deathwing : public CreatureScript
{
public:
    boss_spine_deathwing() : CreatureScript("boss_spine_deathwing") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_spine_deathwingAI(creature);
    }
};

// Controller lookup that does NOT depend on instance_dragon_soul storing the guid:
// 1. the summoner guid the add remembered, 2. the instance guid, 3. the nearest controller.
static boss_spine_deathwingAI* GetSpineAIEx(WorldObject* obj, uint64 ownerGuid)
{
    Creature* boss = NULL;
    if (ownerGuid)
        boss = Unit::GetCreature(*obj, ownerGuid);
    if (!boss)
        if (InstanceScript* instance = obj->GetInstanceScript())
            if (uint64 g = instance->GetData64(NPC_SPINE_DEATHWING))
                boss = Unit::GetCreature(*obj, g);
    if (!boss)
        boss = obj->FindNearestCreature(NPC_SPINE_DEATHWING, 500.0f, true);
    if (!boss || !IsSpineControllerEntry(boss->GetEntry()))
    {
        SPINE_TRACE("Spine: controller NOT found for %u", obj->GetEntry());
        return NULL;
    }
    return dynamic_cast<boss_spine_deathwingAI*>(boss->AI());
}

static boss_spine_deathwingAI* GetSpineAI(WorldObject* obj)
{
    return GetSpineAIEx(obj, 0);
}

// base of every add: remembers who summoned it
struct SpineAddAI : public ScriptedAI
{
    SpineAddAI(Creature* creature) : ScriptedAI(creature), ownerGuid(0) { }

    uint64 ownerGuid;

    void IsSummonedBy(Unit* summoner)
    {
        if (summoner)
            ownerGuid = summoner->GetGUID();
    }

    boss_spine_deathwingAI* Owner()
    {
        return GetSpineAIEx(me, ownerGuid);
    }
};

// all adds stay in the fight until the controller removes them (no leash / evade reset)
#define SPINE_NO_EVADE void EnterEvadeMode() { }

// ---------------------------------------------------------------------------------------------
// Corruption: stationary tentacle, never melees, cannot be tanked
// ---------------------------------------------------------------------------------------------
struct npc_ds_corruptionAI : public SpineAddAI
{
    npc_ds_corruptionAI(Creature* creature) : SpineAddAI(creature)
    {
        gripping = false;
        gripDamage = 0;
        gripTarget = 0;
        plasmaCasts = 0;
    }

    EventMap events;
    bool gripping;
    uint32 gripDamage;
    uint64 gripTarget;
    uint32 plasmaCasts;

    SPINE_NO_EVADE

    void Reset()
    {
        events.Reset();
        gripping = false;
        gripDamage = 0;
        gripTarget = 0;
        plasmaCasts = 0;
        SpineApplyLook(me, DISPLAY_CORRUPTION, 88);
        SpineApplyHealth(me, HP_CORRUPTION);
        SetCombatMovement(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetReactState(REACT_AGGRESSIVE);
        events.ScheduleEvent(EV_C_PLASMA, urand(3000, 5000));
    }

    void EnterCombat(Unit* /*who*/) { }

    void BreakGrip()
    {
        gripping = false;
        gripDamage = 0;
        me->InterruptNonMeleeSpells(false);
        if (Player* p = Unit::GetPlayer(*me, gripTarget))
            p->RemoveAurasDueToSpell(SPELL_FIERY_GRIP);
        gripTarget = 0;
        events.CancelEvent(EV_C_GRIP_END);
        events.CancelEvent(EV_C_PLASMA);
        events.ScheduleEvent(EV_C_PLASMA, 3000);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage)
    {
        if (!gripping)
            return;
        gripDamage += damage;
        // ~100k damage (22.6 % of the 10N health, same ratio in every mode) breaks Fiery Grip - Wowhead
        if (gripDamage >= (me->GetMaxHealth() / 1000) * 226 && me->GetHealth() > damage)
            BreakGrip();
    }

    void JustDied(Unit* /*killer*/)
    {
        if (gripping)
            BreakGrip();
        if (boss_spine_deathwingAI* ai = Owner())
            ai->OnCorruptionDied(me->GetGUID());
    }

    void UpdateAI(uint32 const diff)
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
                case EV_C_PLASMA:
                {
                    uint8 count = RAID_MODE(1, 3, 1, 3);
                    for (uint8 i = 0; i < count; ++i)
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true, -SPELL_SEARING_PLASMA))
                            me->CastSpell(target, SPELL_SEARING_PLASMA, true);
                    ++plasmaCasts;
                    if (plasmaCasts >= PLASMA_CASTS_BEFORE_GRIP)
                    {
                        plasmaCasts = 0;
                        events.ScheduleEvent(EV_C_GRIP, 1500);
                    }
                    else
                        events.ScheduleEvent(EV_C_PLASMA, PLASMA_INTERVAL);
                    break;
                }
                case EV_C_GRIP:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true, -SPELL_FIERY_GRIP))
                    {
                        gripping = true;
                        gripDamage = 0;
                        gripTarget = target->GetGUID();
                        DoCast(target, SPELL_FIERY_GRIP);
                        events.ScheduleEvent(EV_C_GRIP_END, 30500);
                    }
                    else
                        events.ScheduleEvent(EV_C_PLASMA, PLASMA_INTERVAL);
                    break;
                case EV_C_GRIP_END:
                    // the 30 s channel ran out (nobody broke it): plasma chain starts again
                    gripping = false;
                    gripDamage = 0;
                    gripTarget = 0;
                    events.CancelEvent(EV_C_PLASMA);
                    events.ScheduleEvent(EV_C_PLASMA, 3000);
                    break;
                default:
                    break;
            }
        }
        // no melee: Corruptions do not hit anybody
    }
};

class npc_ds_corruption : public CreatureScript
{
public:
    npc_ds_corruption() : CreatureScript("npc_ds_corruption") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_corruptionAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Hideous Amalgamation
// ---------------------------------------------------------------------------------------------
struct npc_ds_hideous_amalgamationAI : public SpineAddAI
{
    npc_ds_hideous_amalgamationAI(Creature* creature) : SpineAddAI(creature)
    {
        stacks = 0;
        superheated = false;
    }

    EventMap events;
    uint8 stacks;
    bool superheated;

    SPINE_NO_EVADE

    void Reset()
    {
        events.Reset();
        stacks = 0;
        superheated = false;
        SpineApplyLook(me, DISPLAY_AMALGAMATION, 88);
        SpineApplyHealth(me, HP_AMALGAMATION);
        SpineApplyMelee(me, 15000.0f, 20000.0f, 2000);
        events.ScheduleEvent(EV_A_ABSORB, 500);
    }

    void EnterCombat(Unit* /*who*/) { }

    void MakeSuperheated()
    {
        superheated = true;
        DoCast(me, SPELL_SUPERHEATED_NUCLEUS, true);
        if (boss_spine_deathwingAI* ai = Owner())
        {
            ai->SetAmalgStacks(me->GetGUID(), uint8(MAX_ABSORB_STACKS));
            ai->Announce("A Hideous Amalgamation is superheated! Kill it next to an armor plate!");
        }
    }

    // pity timer of the controller
    void DoAction(int32 const action)
    {
        if (action != ACTION_FORCE_NUCLEUS || superheated || !me->isAlive())
            return;
        stacks = MAX_ABSORB_STACKS;
        me->SetAuraStack(SPELL_ABSORBED_BLOOD, me, stacks);
        MakeSuperheated();
    }

    void JustDied(Unit* /*killer*/)
    {
        if (boss_spine_deathwingAI* own = Owner())
        {
            own->ClearAmalg(me->GetGUID());
            own->OnAddKilled(NPC_HIDEOUS_AMALGAMATION);
        }

        // heroic: every destroyed Amalgamation lowers the raid's max health (not when it falls off in a roll)
        if (SpineHeroic(me))
            if (InstanceScript* instance = me->GetInstanceScript())
                instance->DoCastSpellOnPlayers(SPELL_DEGRADATION);

        if (!superheated)
            return;

        // Nuclear Blast: an invisible trigger casts the 5 s spell where the Amalgamation died
        if (boss_spine_deathwingAI* ai = Owner())
        {
            ai->OnNuclearBlast(me->GetPositionX(), me->GetPositionY());
            ai->SpawnNuclearBlast(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        }
    }

    void UpdateAI(uint32 const diff)
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EV_A_ABSORB)
            {
                if (stacks < MAX_ABSORB_STACKS)
                {
                    if (Creature* residue = me->FindNearestCreature(NPC_CORRUPTED_BLOOD_RESIDUE, float(ABSORB_RANGE), true))
                    {
                        residue->DespawnOrUnsummon();
                        ++stacks;
                        me->SetAuraStack(SPELL_ABSORBED_BLOOD, me, stacks);
                        if (boss_spine_deathwingAI* ai = Owner())
                            ai->SetAmalgStacks(me->GetGUID(), stacks);
                        if (stacks >= MAX_ABSORB_STACKS && !superheated)
                            MakeSuperheated();
                    }
                }
                events.ScheduleEvent(EV_A_ABSORB, 500);
            }
        }

        DoMeleeAttackIfReady();
    }
};

class npc_ds_hideous_amalgamation : public CreatureScript
{
public:
    npc_ds_hideous_amalgamation() : CreatureScript("npc_ds_hideous_amalgamation") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_hideous_amalgamationAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Corrupted Blood: weak melee ooze, bursts for raid damage when it dies and leaves a Residue
// ---------------------------------------------------------------------------------------------
struct npc_ds_corrupted_bloodAI : public SpineAddAI
{
    npc_ds_corrupted_bloodAI(Creature* creature) : SpineAddAI(creature) { }

    SPINE_NO_EVADE

    void Reset()
    {
        SpineApplyLook(me, DISPLAY_BLOOD, 88);
        SpineApplyHealth(me, HP_BLOOD);
        SpineApplyMelee(me, 4500.0f, 5500.0f, 2000);
    }

    void EnterCombat(Unit* /*who*/) { }

    void JustDied(Unit* /*killer*/)
    {
        SpineCastBurst(me);
        if (boss_spine_deathwingAI* ai = Owner())
        {
            if (ai->IsExploder(me->GetGUID()))
            {
                ai->OnExploderDied();   // the burst above + the plate is torn off
                return;
            }
            ai->SpawnResidue(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            ai->OnAddKilled(NPC_CORRUPTED_BLOOD);
        }
    }

    void UpdateAI(uint32 const /*diff*/)
    {
        if (!UpdateVictim())
            return;
        DoMeleeAttackIfReady();
    }
};

class npc_ds_corrupted_blood : public CreatureScript
{
public:
    npc_ds_corrupted_blood() : CreatureScript("npc_ds_corrupted_blood") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_corrupted_bloodAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Residue: indestructible fire puddle, creeps back to the nearest hole and reforms as Corrupted Blood
// ---------------------------------------------------------------------------------------------
struct npc_ds_blood_residueAI : public SpineAddAI
{
    npc_ds_blood_residueAI(Creature* creature) : SpineAddAI(creature) { }

    EventMap events;

    void Reset()
    {
        events.Reset();
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        me->SetWalk(true);
        me->SetSpeed(MOVE_WALK, 0.6f, true);
        me->AddAura(SPELL_RESIDUE, me);
        events.ScheduleEvent(EV_R_MOVE, 1500);
    }

    void UpdateAI(uint32 const diff)
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId != EV_R_MOVE)
                continue;

            boss_spine_deathwingAI* ai = Owner();
            if (!ai)
            {
                events.ScheduleEvent(EV_R_MOVE, 2000);
                continue;
            }

            float tx = 0.0f, ty = 0.0f, tz = 0.0f;

            // 1. flow toward the nearest Hideous Amalgamation that can still absorb (it eats it within a few yards)
            if (RESIDUE_SEEKS_AMALGAMATION && ai->FindAbsorber(me->GetPositionX(), me->GetPositionY(), tx, ty, tz))
            {
                me->GetMotionMaster()->MovePoint(1, tx, ty, tz);
                events.ScheduleEvent(EV_R_MOVE, 1000);
                continue;
            }

            // 2. nobody can absorb it: crawl back to the nearest hole and re-form as Corrupted Blood
            if (ai->GetNearestHole(me->GetPositionX(), me->GetPositionY(), true, tx, ty, tz) ||
                ai->GetNearestHole(me->GetPositionX(), me->GetPositionY(), false, tx, ty, tz))
            {
                float dx = me->GetPositionX() - tx, dy = me->GetPositionY() - ty;
                if (dx * dx + dy * dy < 4.0f)
                {
                    if (SPINE_ENDLESS_ADDS)
                        ai->SpawnBloodAt(tx, ty, tz);   // kill-count mode: the Residue just vanishes
                    me->DespawnOrUnsummon();
                    return;
                }
                me->GetMotionMaster()->MovePoint(2, tx, ty, tz);
            }
            events.ScheduleEvent(EV_R_MOVE, 1000);
        }
    }
};

class npc_ds_blood_residue : public CreatureScript
{
public:
    npc_ds_blood_residue() : CreatureScript("npc_ds_blood_residue") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_blood_residueAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Burning Tendons: hidden until a Nuclear Blast weakens their plate. Health is NOT reset on re-seal.
// ---------------------------------------------------------------------------------------------
struct npc_ds_burning_tendonsAI : public SpineAddAI
{
    npc_ds_burning_tendonsAI(Creature* creature) : SpineAddAI(creature)
    {
        initialised = false;
    }

    EventMap events;
    bool initialised;

    SPINE_NO_EVADE

    void Reset()
    {
        events.Reset();
        if (!initialised)
        {
            initialised = true;
            SpineApplyHealth(me, HP_TENDON);   // only once: damage done to a tendon is kept
        }
        SpineApplyLook(me, DISPLAY_TENDON, 88);
        me->setRegeneratingHealth(false);
        Seal(false);
    }

    void Seal(bool notifyController)
    {
        me->InterruptNonMeleeSpells(false);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        me->SetReactState(REACT_PASSIVE);
        me->CombatStop(true);       // keeps the current health
        me->SetVisible(false);
        if (notifyController)
            if (boss_spine_deathwingAI* ai = Owner())
                ai->OnTendonResealed(me->GetGUID());
    }

    // exposed by a Nuclear Blast
    void DoAction(int32 const action)
    {
        if (action != ACTION_TENDON_EXPOSE || !me->isAlive())
            return;

        me->SetVisible(true);
        me->SetReactState(REACT_PASSIVE);

        uint32 seal = SPELL_SEAL_ARMOR_BREACH;
        if (me->GetEntry() == NPC_BURNING_TENDONS_RIGHT && sSpellMgr->GetSpellInfo(SPELL_SEAL_ARMOR_BREACH_RIGHT))
            seal = SPELL_SEAL_ARMOR_BREACH_RIGHT;
        DoCast(me, seal);

        events.CancelEvent(EV_T_ATTACKABLE);
        events.CancelEvent(EV_T_RESEAL);
        events.ScheduleEvent(EV_T_ATTACKABLE, TENDON_ATTACKABLE_DELAY);
        events.ScheduleEvent(EV_T_RESEAL, TENDON_EXPOSE_TIME);
    }

    void JustDied(Unit* /*killer*/)
    {
        events.Reset();
        if (boss_spine_deathwingAI* ai = Owner())
            ai->OnTendonKilled(me->GetGUID());
    }

    void UpdateAI(uint32 const diff)
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_T_ATTACKABLE:
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
                    break;
                case EV_T_RESEAL:
                    // the cast finished before the raid killed the tendon: the plate sticks to Deathwing again
                    Seal(true);
                    break;
                default:
                    break;
            }
        }
    }
};

class npc_ds_burning_tendons : public CreatureScript
{
public:
    npc_ds_burning_tendons() : CreatureScript("npc_ds_burning_tendons") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_burning_tendonsAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Nuclear Blast trigger
// ---------------------------------------------------------------------------------------------
struct npc_ds_nuclear_blastAI : public ScriptedAI
{
    npc_ds_nuclear_blastAI(Creature* creature) : ScriptedAI(creature) { }

    void Reset()
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        DoCast(me, SPELL_NUCLEAR_BLAST);
    }

    void UpdateAI(uint32 const /*diff*/) { }
};

class npc_ds_nuclear_blast : public CreatureScript
{
public:
    npc_ds_nuclear_blast() : CreatureScript("npc_ds_nuclear_blast") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_nuclear_blastAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Blood Corruption: Death / Earth (heroic). A dispel makes the debuff jump to another raid member with the
// SAME remaining duration and a chance to mutate into the other kind. Expiry is handled by the controller.
// ---------------------------------------------------------------------------------------------
class spell_ds_blood_corruption : public SpellScriptLoader
{
public:
    spell_ds_blood_corruption(char const* name, uint32 sameSpell, uint32 otherSpell)
        : SpellScriptLoader(name), _sameSpell(sameSpell), _otherSpell(otherSpell) { }

    class spell_ds_blood_corruption_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_ds_blood_corruption_AuraScript);

    public:
        spell_ds_blood_corruption_AuraScript(uint32 sameSpell, uint32 otherSpell)
            : AuraScript(), _same(sameSpell), _other(otherSpell) { }

        void HandleDispel(DispelInfo* /*dispelInfo*/)
        {
            Unit* owner = GetUnitOwner();
            if (!owner)
                return;

            int32 remaining = GetDuration();
            if (remaining < 1000)
                remaining = 1000;

            std::vector<Player*> candidates;
            Map::PlayerList const& pl = owner->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (p && p->isAlive() && !p->isGameMaster() && p != owner && owner->GetExactDist2d(p->GetPositionX(), p->GetPositionY()) <= 60.0f &&
                    !p->HasAura(SPELL_BLOOD_CORRUPTION_DEATH) && !p->HasAura(SPELL_BLOOD_CORRUPTION_EARTH))
                    candidates.push_back(p);
            }
            if (candidates.empty())
                return;

            // Wowhead: the debuff prefers to jump to the other side of Deathwing's back
            if (boss_spine_deathwingAI* side = GetSpineAI(owner))
            {
                float ol = side->Lateral(owner->GetPositionX(), owner->GetPositionY());
                std::vector<Player*> opposite;
                for (std::vector<Player*>::iterator it = candidates.begin(); it != candidates.end(); ++it)
                    if (side->Lateral((*it)->GetPositionX(), (*it)->GetPositionY()) * ol < 0.0f)
                        opposite.push_back(*it);
                if (!opposite.empty())
                    candidates = opposite;
            }

            Player* target = candidates[urand(0, candidates.size() - 1)];

            // "after 3-4 dispels it mutates": ~28 % per jump
            bool mutate = roll_chance_i(28);
            uint32 spell = mutate ? _other : _same;

            owner->CastSpell(target, spell, true);
            if (Aura* a = target->GetAura(spell))
            {
                a->SetMaxDuration(remaining);
                a->SetDuration(remaining);
            }

            // Death -> Earth with lots of time left grants 2 stacks of Blood of Neltharion, else 1
            if (mutate && spell == SPELL_BLOOD_CORRUPTION_EARTH)
                if (boss_spine_deathwingAI* ai = GetSpineAI(owner))
                    ai->RegisterEarth(target->GetGUID(), remaining > 7500 ? 2 : 1);
        }

        void Register()
        {
            AfterDispel += AuraDispelFn(spell_ds_blood_corruption_AuraScript::HandleDispel);
        }

    private:
        uint32 _same;
        uint32 _other;
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_ds_blood_corruption_AuraScript(_sameSpell, _otherSpell);
    }

private:
    uint32 _sameSpell;
    uint32 _otherSpell;
};

// ---------------------------------------------------------------------------------------------
// Portal "Travel to The Maelstrom" (57443): click it after the Spine is done. Destination = MAELSTROM_PORT_* at the top.
// Uses the long-range-safe helper of the Dragon Soul scripts (loads the destination grid first), the plain
// TeleportTo inside the same map is what made the client crash.
// ---------------------------------------------------------------------------------------------
class npc_ds_spine_maelstrom_portal : public CreatureScript
{
public:
    npc_ds_spine_maelstrom_portal() : CreatureScript("npc_ds_spine_maelstrom_portal") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        player->PlayerTalkClass->SendCloseGossip();

        InstanceScript* instance = creature->GetInstanceScript();
        if (instance && instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE && !player->isGameMaster())
        {
            ChatHandler(player->GetSession()).SendSysMessage("The portal is still closed. Tear all three armor plates off Deathwing's back first.");
            return true;
        }

        // make sure Thrall (and with him the encounter) is alive and visible when the raid arrives
        if (Map* map = creature->GetMap())
        {
            map->LoadGrid(-12074.3f, 12159.5f);
            if (instance)
                if (Creature* thrall = Unit::GetCreature(*creature, instance->GetData64(NPC_MAELSTROM_TRALL)))
                {
                    if (!thrall->isAlive())
                        thrall->Respawn();
                    thrall->SetVisible(true);
                    thrall->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                }
        }

        if (SPINE_PORTAL_TELEPORTS_GROUP)
            DragonSoul_TeleportGroup(player, MAELSTROM_PORT_X, MAELSTROM_PORT_Y, MAELSTROM_PORT_Z, MAELSTROM_PORT_O);
        else
            DragonSoul_TeleportPlayer(player, MAELSTROM_PORT_X, MAELSTROM_PORT_Y, MAELSTROM_PORT_Z, MAELSTROM_PORT_O);
        return true;
    }
};

void AddSC_boss_spine_of_deathwing()
{
    new npc_ds_spine_maelstrom_portal();
    new boss_spine_deathwing();
    new npc_ds_corruption();
    new npc_ds_hideous_amalgamation();
    new npc_ds_corrupted_blood();
    new npc_ds_blood_residue();
    new npc_ds_burning_tendons();
    new npc_ds_nuclear_blast();
    new SPDamageLog();
    new spell_ds_blood_corruption("spell_ds_blood_corruption_death", SPELL_BLOOD_CORRUPTION_DEATH, SPELL_BLOOD_CORRUPTION_EARTH);
    new spell_ds_blood_corruption("spell_ds_blood_corruption_earth", SPELL_BLOOD_CORRUPTION_EARTH, SPELL_BLOOD_CORRUPTION_DEATH);

    // each Grasping Tendril pulse may only hit SPINE_TENDRIL_MAX_TARGETS players (one pulse = one tendril)
    if (SpellInfo const* tendril = sSpellMgr->GetSpellInfo(SPELL_GRASPING_PULSE))
        const_cast<SpellInfo*>(tendril)->MaxAffectedTargets = SPINE_TENDRIL_MAX_TARGETS;
}
