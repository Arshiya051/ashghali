/*
 * Hagara the Stormbinder - Dragon Soul (4.3.4)   [rewrite v3, HP fix v4]
 *
 * Flow (Wowhead / Icy Veins):
 *   MAIN PHASE        first one 30s (2x Focused Assault, no Ice Tomb), every later one 50s
 *                     (3x Focused Assault, Ice Tomb on 2 players 10-man / 5 players 25-man),
 *                     Shattered Ice after every Focused Assault, Ice Lance every ~12s
 *   -> Hagara WALKS TO THE CENTER of the platform, then one of:
 *   ICE PHASE         Frozen Tempest. Boss immune. 4 Frozen Binding Crystals circle the
 *                     edge (kill them), 4 rotating Ice Wave spokes, falling Icicles,
 *                     Frostflake (heroic). Ends when every crystal is dead.
 *   LIGHTNING PHASE   Water Shield + Lightning Storm. Boss immune. 4 Crystal Conductors
 *                     (tethered to Hagara). Bound Lightning Elementals: when one dies
 *                     near a conductor the conductor overloads and starts a Lightning
 *                     Conduit chain on the nearest player. Ends when all are overloaded.
 *   FEEDBACK (15s)    Hagara stunned, takes extra damage, then main phase again.
 *   The special phases alternate; the first one is random.
 *
 * All NPC behaviour that used to depend on creature_template flags (faction, attackable,
 * passive, auras) is now forced from script so it works even with a bad DB row.
 */

#include "ScriptPCH.h"
#include "dragon_soul.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <map>
#include <set>
#include <sstream>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <utility>
#include "Group.h"
#include "SpellAuraEffects.h"

enum HagaraEvents
{
    EVENT_MAIN_PHASE = 1,
    EVENT_ICE_PHASE,
    EVENT_LIGHTNING_PHASE,
    EVENT_CHECK_CENTER,
    EVENT_CHECK_EVADE,

    EVENT_ICE_SPEAR,
    EVENT_SHATTERED_ICE,
    EVENT_ICE_TOMB,
    EVENT_FOCUSED_ASSAULT,

    EVENT_ICE_WAVES,
    EVENT_ICICLE,
    EVENT_ICE_PHASE_CHECK,
    EVENT_FROSTFLAKE,

    EVENT_LIGHTNING_ELEMENTAL,
    EVENT_LIGHTNING_PHASE_CHECK,

    EVENT_END_FEEDBACK,
    EVENT_SPECIAL_TIMEOUT,
    EVENT_CONDUIT_TICK,
    EVENT_CHARGE_TICK,

    // NPC events
    EVENT_LIGHTNING_CONDUIT,
    EVENT_CRYSTAL_MOVE,
    EVENT_ICICLE_CAST,
    EVENT_ICICLE_DESPAWN
};

enum HagaraSpells
{
    SPELL_FEEDBACK             = 108934,
    SPELL_FOCUSED_ASSAULT      = 107850,
    SPELL_FROSTFLAKE           = 109325,
    SPELL_ICE_TOMB             = 104448,
    SPELL_LIGHTNING_CONDUIT    = 105369,
    SPELL_LIGHTNING_STORM      = 105465,
    SPELL_SHATTERED_ICE        = 105289,
    SPELL_WATER_SHIELD         = 105409,
    SPELL_ICE_SHIELD           = 105256, // Frozen Tempest
    SPELL_ICE_SPEAR            = 105313,
    SPELL_ICE_WAVE             = 105265,
    SPELL_ICICLE               = 109315,
    SPELL_CRYSTALLINE_TETHER   = 105312,
    SPELL_CRYSTALLINE_OVERLOAD = 105311
};

// NPC_CRYSTAL_CONDUCTOR, NPC_BOUND_LIGHTNING_ELEMENTAL, NPC_ICE_WAVE, NPC_ICICLE
// come from dragon_soul.h (redefining them caused the C2365 errors).
enum HagaraNPCs
{
    NPC_FROZEN_BINDING_CRYSTAL = 56136,

    // loot chests (Cache of Hagara) - see ds_hagara_fixes.sql
    GO_HAGARA_LOOT_10N         = 912201,
    GO_HAGARA_LOOT_25N         = 912202,
    GO_HAGARA_LOOT_10H         = 912203,
    GO_HAGARA_LOOT_25H         = 912204,

    // intro event: the platform trash and the Orb of the Stormbinder (new template, see ds_hagara_fixes.sql)
    NPC_HAGARA_ORB             = 912300,
    NPC_TRASH_EVOKER           = 57807,   // Twilight Frost Evoker
    NPC_TRASH_FRAGMENT         = 57819,   // Corrupted Fragment
    NPC_TRASH_MYRMIDON         = 57817,   // Stormborn Myrmidon
    NPC_TRASH_ADEPT            = 57823,   // Stormbinder Adept
    NPC_TRASH_SHARA            = 57821    // Lieutenant Shara
};

// Intro event state per instance: 0 = clear the trash, orb sealed / 1 = orb used, adds attack / 2 = done
static std::map<uint32, uint8> sHagaraIntro;

static uint8 HagaraIntroState(uint32 instanceId)
{
    std::map<uint32, uint8>::const_iterator itr = sHagaraIntro.find(instanceId);
    return itr == sHagaraIntro.end() ? 0 : itr->second;
}

// Every aura Hagara's fight can leave on a player (also removed by the instance script)
static void HagaraCleanPlayers(InstanceScript* instance, bool removeAspectBuffs)
{
    static uint32 const fightAuras[] = { 107850, 107851, 109325, 104448, 104451, 105289, 105313,
        105369, 105367, 105465, 105409, 105256, 105265, 109315, 105312, 105311, 108934 };
    static uint32 const aspectBuffs[] = { LAST_DEFENDER_OF_AZEROTH, TIMELOOP, SOURCE_OF_MAGIC,
        ESSENCE_OF_DREAMS, GIFT_OF_LIFE, 105554, 106368 };
    if (!instance)
        return;
    for (uint32 i = 0; i < sizeof(fightAuras) / sizeof(fightAuras[0]); ++i)
        instance->DoRemoveAurasDueToSpellOnPlayers(fightAuras[i]);
    if (removeAspectBuffs)
        for (uint32 i = 0; i < sizeof(aspectBuffs) / sizeof(aspectBuffs[0]); ++i)
            instance->DoRemoveAurasDueToSpellOnPlayers(aspectBuffs[i]);
}

enum HagaraPhases
{
    PHASE_MAIN = 0,
    PHASE_MOVING,       // walking to the center before a special phase
    PHASE_ICE,
    PHASE_LIGHTNING,
    PHASE_FEEDBACK
};

enum HagaraActions
{
    ACTION_CONDUCTOR_OVERLOAD = 1
};

enum HagaraMisc
{
    POINT_CENTER       = 100,

    TIMER_MAIN_PHASE   = 50000,
    TIMER_FEEDBACK     = 15000,
    TIMER_FOCUSED      = 15000,
    TIMER_FOCUSED_CAST = 5500,
    TIMER_SPECIAL_MAX  = 150000,

    CHARGE_DURATION    = 20000   // ms a player keeps the lightning charge of a dead elemental
};

// ---------------------------------------------------------------------------------------------
// Boss health (retail 4.3 values, Icy Veins / Wowhead):  10 normal / 25 normal / 10 heroic / 25 heroic
// HAGARA_HEALTH_SCALE multiplies all four values (1.0 = retail, 0.5 = half, 2.0 = double).
// The script is the ONLY owner of her health pool: no damage caps, no damage pacing, no debug.
// ---------------------------------------------------------------------------------------------
static float const HAGARA_HEALTH_SCALE = 1.0f;
static uint32 const HAGARA_HEALTH[4] = { 31000000, 95000000, 52000000, 155000000 };

// Feedback (108934): Hagara is stunned for 15 s and takes +100 % damage (= double damage).
static int32 const FEEDBACK_DAMAGE_TAKEN_PCT = 100;

// Safety net: a single hit can never take more than this % of her max health (0 = off). A normal hit of a
// raid member is far below 1 % of 31M, so this only cuts hits that were blown up by a bug.
static float const HAGARA_ANOMALY_HIT_PCT = 1.0f;

// =============================================================================================
// BOSS FIGHT LOG  ->  file "Hagara_BossLog.txt" in the folder where worldserver is started.
// One line per event, every line has the real time + T+seconds since the fight started:
//   FIGHT_START / FIGHT_END / RESET / EVADE / DIED, PHASE changes, EVENT ids, boss CAST spells,
//   SNAP  (every second: HP, max HP, create HP, health modifiers, damage in the last second, hits,
//          biggest hit, HP lost, players alive)
//   ATK   (every second: the biggest damage dealers with their last spell id)
//   HIT   (every hit >= 1 % of the boss max health, with the attacker's auras)
//   AURA+ / AURA- / AURA~  (every aura that appears / disappears / changes on the boss, with the
//          type + amount of every effect)   AURAS_FULL (complete aura table every 10 s)
//   GUARD (aura effects of the boss that the HP guard neutralised)
// Send this file to the developer. Set Hagara_LOG_ENABLED to false to switch the log off.
// =============================================================================================
#ifdef _MSC_VER
#pragma warning(disable:4996)
#endif

static bool const Hagara_LOG_ENABLED = true;
static char const* const Hagara_LOG_FILE = "Hagara_BossLog.txt";
static uint32 sHagaraLogStart = 0;

static void HagaraLog(char const* format, ...)
{
    if (!Hagara_LOG_ENABLED)
        return;

    FILE* f = fopen(Hagara_LOG_FILE, "a");
    if (!f)
        return;

    time_t now = time(NULL);
    struct tm* lt = localtime(&now);
    char stamp[40];
    stamp[0] = '\0';
    if (lt)
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", lt);

    uint32 t = sHagaraLogStart ? getMSTimeDiff(sHagaraLogStart, getMSTime()) : 0;
    fprintf(f, "[%s][T+%u.%03u] ", stamp, t / 1000, t % 1000);

    va_list args;
    va_start(args, format);
    vfprintf(f, format, args);
    va_end(args);

    fputc('\n', f);
    fclose(f);
}

static char HagaraGuidKind(uint64 guid)
{
    if (IS_PLAYER_GUID(guid))
        return 'P';
    if (IS_PET_GUID(guid))
        return 'T';
    return 'C';
}

static uint32 HagaraGuidLow(uint64 guid)
{
    return uint32(guid & UI64LIT(0xFFFFFFFF));
}

static std::string HagaraAuraText(Aura const* aura)
{
    std::ostringstream s;
    uint64 caster = aura->GetCasterGUID();
    s << "spell=" << aura->GetId() << " stack=" << uint32(aura->GetStackAmount())
      << " caster=" << HagaraGuidKind(caster) << HagaraGuidLow(caster) << " eff[";
    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        if (AuraEffect const* eff = aura->GetEffect(i))
            s << uint32(i) << ":type" << uint32(eff->GetAuraType()) << "=" << eff->GetAmount() << " ";
    s << "]";
    return s.str();
}

static void HagaraCollectAuras(Unit* unit, std::map<std::string, std::string>& out)
{
    Unit::AuraApplicationMap const& auras = unit->GetAppliedAuras();
    for (Unit::AuraApplicationMap::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
    {
        if (!itr->second)
            continue;
        Aura const* aura = itr->second->GetBase();
        if (!aura)
            continue;

        std::ostringstream key;
        key << aura->GetId() << ":" << aura->GetCasterGUID();
        out[key.str()] = HagaraAuraText(aura);
    }
}

static void HagaraDumpAuras(Unit* unit, char const* tag)
{
    std::map<std::string, std::string> now;
    HagaraCollectAuras(unit, now);
    HagaraLog("%s count=%u", tag, uint32(now.size()));
    for (std::map<std::string, std::string>::iterator itr = now.begin(); itr != now.end(); ++itr)
        HagaraLog("   %s", itr->second.c_str());
}

struct HagaraAtkInfo
{
    uint32 damage;
    uint32 finalDamage;
    uint32 hits;
    uint32 biggest;
    uint32 spell;
    uint32 level;
    uint32 cls;
    uint32 low;
    float ap;
    char kind;
    std::string name;

    HagaraAtkInfo() : damage(0), finalDamage(0), hits(0), biggest(0), spell(0), level(0), cls(0), low(0), ap(0.0f), kind('?') { }
};

static bool HagaraAtkCmp(std::pair<uint64, HagaraAtkInfo> const& a, std::pair<uint64, HagaraAtkInfo> const& b)
{
    return a.second.damage > b.second.damage;
}

struct HagaraFightLog
{
    std::map<uint64, HagaraAtkInfo> atk;
    std::map<uint64, uint32> lastSpell;
    std::set<uint64> aurasDumped;
    std::map<std::string, std::string> knownAuras;
    uint32 rawDamage;
    uint32 finalDamage;
    uint32 hits;
    uint32 biggest;
    uint32 snapTimer;
    uint32 auraTimer;
    uint32 fullAuraTimer;
    uint32 lastHealth;
    uint32 bigLogged;
    bool active;

    HagaraFightLog() { Clear(); }

    void Clear()
    {
        atk.clear();
        lastSpell.clear();
        aurasDumped.clear();
        knownAuras.clear();
        rawDamage = 0;
        finalDamage = 0;
        hits = 0;
        biggest = 0;
        snapTimer = 1000;
        auraTimer = 250;
        fullAuraTimer = 10000;
        lastHealth = 0;
        bigLogged = 0;
        active = false;
    }
};

static void HagaraLogFightStart(Creature* boss, HagaraFightLog& fl, uint32 targetHealth)
{
    fl.Clear();
    fl.active = true;
    sHagaraLogStart = getMSTime();
    fl.lastHealth = boss->GetHealth();

    HagaraLog("==================================================================================");
    HagaraLog("FIGHT_START boss entry=%u guid=%u instance=%u map=%u mode=%u", boss->GetEntry(), HagaraGuidLow(boss->GetGUID()),
        boss->GetInstanceId(), boss->GetMapId(), boss->GetMap() ? uint32(boss->GetMap()->GetDifficulty()) : 0);
    HagaraLog("FIGHT_START boss level=%u hp=%u max=%u targetMax=%u createHP=%u mod[base=%.0f basePct=%.4f totalVal=%.0f totalPct=%.4f]",
        uint32(boss->getLevel()), boss->GetHealth(), boss->GetMaxHealth(), targetHealth, boss->GetCreateHealth(),
        boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_PCT),
        boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT));

    HagaraCollectAuras(boss, fl.knownAuras);
    HagaraDumpAuras(boss, "BOSS_AURAS_AT_START");

    if (boss->GetMap())
    {
        Map::PlayerList const& players = boss->GetMap()->GetPlayers();
        HagaraLog("PLAYERS in map: %u", uint32(players.getSize()));
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (!player)
                continue;

            std::ostringstream ids;
            Unit::AuraApplicationMap const& auras = player->GetAppliedAuras();
            uint32 n = 0;
            for (Unit::AuraApplicationMap::const_iterator a = auras.begin(); a != auras.end() && n < 60; ++a, ++n)
                if (a->second && a->second->GetBase())
                    ids << a->second->GetBase()->GetId() << " ";

            HagaraLog("PLAYER %s class=%u level=%u hp=%u/%u alive=%u gm=%u auras: %s", player->GetName().c_str(),
                uint32(player->getClass()), uint32(player->getLevel()), player->GetHealth(), player->GetMaxHealth(),
                player->isAlive() ? 1 : 0, player->isGameMaster() ? 1 : 0, ids.str().c_str());
        }
    }
}

static void HagaraLogFightEnd(Creature* boss, HagaraFightLog& fl, char const* reason)
{
    if (fl.active)
        HagaraLog("FIGHT_END reason=%s hp=%u/%u", reason, boss->GetHealth(), boss->GetMaxHealth());
    else
        HagaraLog("%s (no fight active) hp=%u/%u", reason, boss->GetHealth(), boss->GetMaxHealth());

    fl.Clear();
    sHagaraLogStart = 0;
}

static void HagaraLogHit(Creature* boss, HagaraFightLog& fl, Unit* attacker, uint32 raw, uint32 finalDamage)
{
    if (!fl.active)
        return;

    uint64 guid = attacker ? attacker->GetGUID() : 0;
    HagaraAtkInfo& a = fl.atk[guid];
    if (a.name.empty())
    {
        if (attacker)
        {
            a.name = attacker->GetName();
            a.level = attacker->getLevel();
            a.cls = attacker->getClass();
            a.kind = HagaraGuidKind(guid);
            a.low = HagaraGuidLow(guid);
        }
        else
            a.name = "(none)";
    }

    if (attacker)
    {
        float ap = attacker->GetTotalAttackPowerValue(BASE_ATTACK);
        if (ap > a.ap)
            a.ap = ap;
    }

    a.damage += raw;
    a.finalDamage += finalDamage;
    ++a.hits;
    if (raw > a.biggest)
        a.biggest = raw;

    std::map<uint64, uint32>::iterator sp = fl.lastSpell.find(guid);
    a.spell = (sp != fl.lastSpell.end()) ? sp->second : 0;

    fl.rawDamage += raw;
    fl.finalDamage += finalDamage;
    ++fl.hits;
    if (raw > fl.biggest)
        fl.biggest = raw;

    uint32 maxHealth = boss->GetMaxHealth();
    if (maxHealth && raw >= maxHealth / 100 && fl.bigLogged < 150)
    {
        ++fl.bigLogged;
        HagaraLog("HIT big: %s(%c%u) class=%u level=%u spell=%u raw=%u final=%u (%.2f%% of max) bossHP=%u/%u", a.name.c_str(), a.kind,
            a.low, a.cls, a.level, a.spell, raw, finalDamage, 100.0 * double(raw) / double(maxHealth), boss->GetHealth(), maxHealth);

        if (attacker && fl.aurasDumped.find(guid) == fl.aurasDumped.end())
        {
            fl.aurasDumped.insert(guid);
            std::map<std::string, std::string> auras;
            HagaraCollectAuras(attacker, auras);
            HagaraLog("   ATTACKER_AURAS of %s (%u):", a.name.c_str(), uint32(auras.size()));
            uint32 n = 0;
            for (std::map<std::string, std::string>::iterator itr = auras.begin(); itr != auras.end() && n < 50; ++itr, ++n)
                HagaraLog("      %s", itr->second.c_str());
        }
    }
}

static void HagaraLogSpellHit(Creature* /*boss*/, HagaraFightLog& fl, Unit* caster, SpellInfo const* spell)
{
    if (!caster || !spell)
        return;

    fl.lastSpell[caster->GetGUID()] = spell->Id;

    if (fl.active && caster->GetTypeId() != TYPEID_PLAYER)
        HagaraLog("SPELLHIT spell=%u by %s(%c%u)", spell->Id, caster->GetName().c_str(), HagaraGuidKind(caster->GetGUID()),
            HagaraGuidLow(caster->GetGUID()));
}

static void HagaraLogUpdate(Creature* boss, HagaraFightLog& fl, uint32 diff, uint32 phase)
{
    if (!fl.active)
        return;

    // ---- aura changes on the boss (4x per second)
    if (fl.auraTimer > diff)
        fl.auraTimer -= diff;
    else
    {
        fl.auraTimer = 250;

        std::map<std::string, std::string> now;
        HagaraCollectAuras(boss, now);

        for (std::map<std::string, std::string>::iterator itr = now.begin(); itr != now.end(); ++itr)
        {
            std::map<std::string, std::string>::iterator old = fl.knownAuras.find(itr->first);
            if (old == fl.knownAuras.end())
                HagaraLog("AURA+ %s", itr->second.c_str());
            else if (old->second != itr->second)
                HagaraLog("AURA~ %s   (was: %s)", itr->second.c_str(), old->second.c_str());
        }
        for (std::map<std::string, std::string>::iterator itr = fl.knownAuras.begin(); itr != fl.knownAuras.end(); ++itr)
            if (now.find(itr->first) == now.end())
                HagaraLog("AURA- %s", itr->second.c_str());

        fl.knownAuras.swap(now);
    }

    // ---- full aura table every 10 seconds
    if (fl.fullAuraTimer > diff)
        fl.fullAuraTimer -= diff;
    else
    {
        fl.fullAuraTimer = 10000;
        HagaraDumpAuras(boss, "AURAS_FULL");
    }

    // ---- one snapshot per second
    if (fl.snapTimer > diff)
    {
        fl.snapTimer -= diff;
        return;
    }
    fl.snapTimer = 1000;

    uint32 hp = boss->GetHealth();
    uint32 maxHp = boss->GetMaxHealth();
    int32 lost = int32(fl.lastHealth) - int32(hp);
    fl.lastHealth = hp;

    uint32 players = 0, alive = 0;
    if (boss->GetMap())
    {
        Map::PlayerList const& list = boss->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
            if (Player* player = itr->getSource())
            {
                ++players;
                if (player->isAlive())
                    ++alive;
            }
    }

    HagaraLog("SNAP hp=%u/%u (%.2f%%) createHP=%u mod[base=%.0f basePct=%.4f totalVal=%.0f totalPct=%.4f] hpLost1s=%d | hits=%u dmgRaw=%u dmgFinal=%u biggest=%u | players=%u alive=%u | phase=%u stunned=%u casting=%u",
        hp, maxHp, maxHp ? 100.0 * double(hp) / double(maxHp) : 0.0, boss->GetCreateHealth(),
        boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_PCT),
        boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT),
        lost, fl.hits, fl.rawDamage, fl.finalDamage, fl.biggest, players, alive, phase,
        boss->HasUnitState(UNIT_STATE_STUNNED) ? 1u : 0u, boss->HasUnitState(UNIT_STATE_CASTING) ? 1u : 0u);

    if (lost > 0 && uint32(lost) > fl.finalDamage + 1000)
        HagaraLog("   WARNING: boss lost %d HP but only %u final damage went through DamageTaken (HP changed by something else)", lost, fl.finalDamage);

    // Vengeance (76691) of every player: type + amount of each effect
    if (boss->GetMap())
    {
        Map::PlayerList const& vl = boss->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = vl.begin(); itr != vl.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (!player)
                continue;
            Aura const* veng = player->GetAura(76691);
            if (!veng)
                continue;

            std::ostringstream effs;
            for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                if (AuraEffect const* eff = veng->GetEffect(i))
                    effs << uint32(i) << ":type" << uint32(eff->GetAuraType()) << "=" << eff->GetAmount() << " ";

            HagaraLog("   VENGEANCE %s class=%u maxHP=%u ap=%.0f eff[%s]", player->GetName().c_str(), uint32(player->getClass()),
                player->GetMaxHealth(), player->GetTotalAttackPowerValue(BASE_ATTACK), effs.str().c_str());
        }
    }

    std::vector<std::pair<uint64, HagaraAtkInfo> > sorted(fl.atk.begin(), fl.atk.end());
    std::sort(sorted.begin(), sorted.end(), HagaraAtkCmp);
    for (size_t i = 0; i < sorted.size() && i < 8; ++i)
    {
        HagaraAtkInfo const& a = sorted[i].second;
        HagaraLog("   ATK %s(%c%u) class=%u level=%u ap=%.0f dmgRaw=%u dmgFinal=%u hits=%u biggest=%u lastSpell=%u", a.name.c_str(), a.kind, a.low,
            a.cls, a.level, a.ap, a.damage, a.finalDamage, a.hits, a.biggest, a.spell);
    }

    fl.atk.clear();
    fl.rawDamage = 0;
    fl.finalDamage = 0;
    fl.hits = 0;
    fl.biggest = 0;
}

// ---------------------------------------------------------------------------------------------
// BOSS AURA GUARD
// Any aura on the boss that changes her health pool or her damage taken is neutralised here
// (effect amount set to 0), except the ones that belong to the fight (Feedback + the shields).
//   * health effects (max health / health %)       : always neutralised
//   * damage-taken effects (all schools, melee, ranged) : neutralised unless a player or a player's pet
//                                                    applied them (normal raid debuffs stay)
// This is what removes the "buff/spell that makes her take 10x damage": whatever the DBC / spell_dbc
// / creature_template_addon / SmartAI puts on her, it can no longer change her HP or damage taken.
// GMs get a one-time notification with the spell id of every neutralised aura.
// ---------------------------------------------------------------------------------------------
static std::set<uint32> sHagaraGuardReported;

static bool HagaraIsPlayerSide(AuraEffect const* eff)
{
    uint64 guid = eff->GetCasterGUID();
    if (IS_PLAYER_GUID(guid) || IS_PET_GUID(guid))
        return true;

    if (Unit* caster = eff->GetCaster())
        if (caster->GetCharmerOrOwnerPlayerOrPlayerItself())
            return true;

    return false;
}

static void HagaraReportGuard(Unit* boss, uint32 spellId)
{
    if (sHagaraGuardReported.find(spellId) != sHagaraGuardReported.end())
        return;
    sHagaraGuardReported.insert(spellId);

    if (!boss->GetMap())
        return;

    Map::PlayerList const& players = boss->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* player = itr->getSource())
            if (player->isGameMaster())
                player->GetSession()->SendNotification("[Hagara guard] spell %u changed the boss HP/damage taken - neutralised", spellId);
}

static void HagaraGuardBossAuras(Unit* boss)
{
    static AuraType const types[] =
    {
        SPELL_AURA_MOD_INCREASE_HEALTH,
        SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT,
        SPELL_AURA_MOD_MAX_HEALTH,
        SPELL_AURA_MOD_INCREASE_HEALTH_2,
        SPELL_AURA_MOD_DAMAGE_TAKEN,
        SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN,
        SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN,
        SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT,
        SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN,
        SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN_PCT,
        SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT,
        SPELL_AURA_MOD_DAMAGE_FROM_CASTER
    };

    for (uint8 i = 0; i < sizeof(types) / sizeof(types[0]); ++i)
    {
        bool damageType = (i >= 4);   // the first 4 entries are health effects, the rest are damage-taken effects

        // copy: changing an amount touches the live list
        Unit::AuraEffectList list = boss->GetAuraEffectsByType(types[i]);
        for (Unit::AuraEffectList::iterator itr = list.begin(); itr != list.end(); ++itr)
        {
            AuraEffect* eff = *itr;
            if (!eff || eff->GetAmount() == 0)
                continue;

            uint32 id = eff->GetId();

            if (id == SPELL_FEEDBACK || id == SPELL_ICE_SHIELD || id == SPELL_WATER_SHIELD || id == SPELL_LIGHTNING_STORM)
                continue;

            if (damageType && HagaraIsPlayerSide(eff))
                continue;

            HagaraReportGuard(boss, id);
            HagaraLog("GUARD neutralised spell=%u auraType=%u amount=%d caster=%c%u", id, uint32(eff->GetAuraType()), eff->GetAmount(),
                HagaraGuidKind(eff->GetCasterGUID()), HagaraGuidLow(eff->GetCasterGUID()));
            eff->ChangeAmount(0);
        }
    }
}

// A boss never damages itself: a periodic damage aura on the boss that was NOT applied by a player (or a
// player's pet) is removed. (Log of the first test: Watery Entrenchment landed on Hagara herself and
// drained 12 % of her max health every second.)
static void HagaraGuardBossSelfDamage(Unit* boss)
{
    static AuraType const dotTypes[] = { SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_DAMAGE_PERCENT };

    for (uint8 i = 0; i < 2; ++i)
    {
        std::set<uint32> toRemove;
        Unit::AuraEffectList list = boss->GetAuraEffectsByType(dotTypes[i]);
        for (Unit::AuraEffectList::iterator itr = list.begin(); itr != list.end(); ++itr)
        {
            AuraEffect* eff = *itr;
            if (!eff)
                continue;

            uint32 id = eff->GetId();
            if (id == SPELL_FEEDBACK || id == SPELL_ICE_SHIELD || id == SPELL_WATER_SHIELD || id == SPELL_LIGHTNING_STORM)
                continue;

            if (HagaraIsPlayerSide(eff))
                continue;

            toRemove.insert(id);
        }

        for (std::set<uint32>::iterator r = toRemove.begin(); r != toRemove.end(); ++r)
        {
            HagaraReportGuard(boss, *r);
            HagaraLog("GUARD removed periodic damage aura spell=%u from the boss (the boss was damaging itself)", *r);
            boss->RemoveAurasDueToSpell(*r);
        }
    }
}

// Vengeance (76691) of the tanks: in the first log the tanks' damage became ~40x higher exactly when they
// got this aura. Percent attack-power effects are neutralised and the flat attack power is limited to
// 10 % of the player's max health (retail cap) but never more than HAGARA_VENGEANCE_MAX_AP.
static uint32 const HAGARA_VENGEANCE_MAX_AP = 50000;

static void HagaraGuardPlayerVengeance(Creature* boss)
{
    if (!boss->GetMap())
        return;

    Map::PlayerList const& players = boss->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player || !player->isAlive())
            continue;

        Aura* aura = player->GetAura(76691);
        if (!aura)
            continue;

        uint32 cap = std::min<uint32>(player->CountPctFromMaxHealth(10), HAGARA_VENGEANCE_MAX_AP);

        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            AuraEffect* eff = aura->GetEffect(i);
            if (!eff || eff->GetAmount() == 0)
                continue;

            AuraType type = eff->GetAuraType();
            if (type == SPELL_AURA_MOD_ATTACK_POWER_PCT || type == SPELL_AURA_MOD_RANGED_ATTACK_POWER_PCT)
            {
                HagaraLog("GUARD Vengeance of %s: percent attack power effect %u (type %u) amount %d -> 0", player->GetName().c_str(), uint32(i),
                    uint32(type), eff->GetAmount());
                eff->ChangeAmount(0);
            }
            else if ((type == SPELL_AURA_MOD_ATTACK_POWER || type == SPELL_AURA_MOD_RANGED_ATTACK_POWER) && eff->GetAmount() > int32(cap))
            {
                HagaraLog("GUARD Vengeance of %s: attack power effect %u amount %d -> %u (cap)", player->GetName().c_str(), uint32(i), eff->GetAmount(), cap);
                eff->ChangeAmount(int32(cap));
            }
        }
    }
}

static float const CONDUCTOR_ACTIVATE_RANGE = 6.0f;   // yards between a charged player and a conductor
static float const ELEMENTAL_CHARGE_RANGE   = 25.0f;  // the closest player within this range is charged

// Center of the platform (average of the crystal / wave positions)
static float const CenterX = 13587.5f;
static float const CenterY = 13612.0f;
static float const CenterZ = 123.483f;

// Corner positions used by Frozen Binding Crystals and Crystal Conductors
static float const CrystalPositions[4][4] =
{
    {13617.5f, 13580.9f, 123.567f, 0.0f},
    {13557.4f, 13643.1f, 123.567f, 0.0f},
    {13557.7f, 13580.7f, 123.567f, 0.0f},
    {13617.3f, 13643.5f, 123.567f, 0.0f}
};

// LIGHTNING PHASE: exactly 4 Crystal Conductors, in a "+" around the platform center
// (east, north, west, south). They stand still for the whole phase.
static float const ConductorRadius = 35.0f;
static float const ConductorPositions[4][4] =
{
    {CenterX + ConductorRadius, CenterY,                  123.567f, 0.0f},     // east
    {CenterX,                   CenterY + ConductorRadius, 123.567f, 0.0f},     // north
    {CenterX - ConductorRadius, CenterY,                  123.567f, 0.0f},     // west
    {CenterX,                   CenterY - ConductorRadius, 123.567f, 0.0f}      // south
};

// Look of the Crystal Conductors. The creature template of the conductor has several models and one of
// them is a small infernal, so the look is set by the script: one fixed crystal model, a bit bigger so the
// players can see where to carry the charge.
//   CONDUCTOR_DISPLAY_ID = 0  -> same model as the Frozen Binding Crystal (known to look right)
//   CONDUCTOR_DISPLAY_ID = N  -> your own CreatureDisplayInfo id
static uint32 const CONDUCTOR_DISPLAY_ID = 0;
static float const CONDUCTOR_SCALE = 1.5f;

// Ice Wave spokes: 4 spokes, each made of several wave NPCs at fixed radii
static uint8 const WaveSpokes = 4;
static uint8 const WaveRings  = 9;
// the spokes now reach the very edge of the platform (the outermost trash stands ~51 yd from the center)
static float const WaveRadius[WaveRings] = { 8.0f, 15.0f, 22.0f, 29.0f, 36.0f, 43.0f, 50.0f, 57.0f, 63.0f };
static float const WaveOmega  = 0.25f;  // rad/sec  (~25 sec per revolution)
static float const HAGARA_PI = 3.14159265f;

struct IcicleInfo
{
    float x, y, z;
    int32 timer;
};

// Local AI factory. The old GetDragonSoulAI<> returned NULL when the instance script id of
// map 967 did not match, which silently left Hagara and all her NPCs on the default AI
// (no phases, no adds). Creatures only need to be inside an instance to work.
template<class AI>
static CreatureAI* GetHagaraAI(Creature* creature)
{
    if (creature->GetInstanceScript())
        return new AI(creature);

    return NULL;
}

struct WaveInfo
{
    uint64 guid;
    uint8 spoke;
    float radius;
};

// Helper shared by all NPCs: make a summon behave regardless of its DB row
static void ForceHostile(Creature* c, bool attackable)
{
    c->setFaction(14);
    c->SetReactState(REACT_PASSIVE);

    uint32 mask = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE;
    if (attackable)
        c->RemoveFlag(UNIT_FIELD_FLAGS, mask);
    else
        c->SetFlag(UNIT_FIELD_FLAGS, mask);
}

class boss_hagara : public CreatureScript
{
public:
    boss_hagara() : CreatureScript("boss_hagara") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetHagaraAI<boss_hagaraAI>(creature);
    }

    struct boss_hagaraAI : public BossAI
    {
        boss_hagaraAI(Creature* creature)
            : BossAI(creature, BOSS_HAGARA),
              phase(PHASE_MAIN),
              mainPhaseCount(0),
              focusedLeft(0),
              pendingPhase(PHASE_ICE),
              nextSpecialPhase(PHASE_ICE),
              moveTime(0),
              iceCrystals(0),
              lightningConductors(0),
              introTimer(1000)
        {
            instance = creature->GetInstanceScript();
            feedbackScripted = true;
            guardTimer = 250;
            lastHealth = 0;
        }

        InstanceScript* instance;

        uint8 phase;
        uint8 mainPhaseCount;   // 0 = not started; 1 = first main phase (30s)
        uint8 focusedLeft;      // Focused Assaults still to cast in this main phase
        uint8 pendingPhase;
        uint8 nextSpecialPhase;
        uint32 moveTime;
        uint8 iceCrystals;
        uint8 lightningConductors;

        std::vector<uint64> overloadedConductors;
        std::vector<uint64> crystalGuids;
        std::vector<uint64> conductorGuids;
        std::vector<uint64> elementalGuids;
        std::vector<uint64> processedElementals;
        std::vector<IcicleInfo> icicles;
        std::vector<WaveInfo> waves;
        float waveAngle;

        // intro event + lightning charges
        bool feedbackScripted;  // true = the Feedback aura has no damage-taken effect, the script doubles the damage
        uint32 guardTimer;
        uint32 lastHealth;
        HagaraFightLog fl;
        std::vector<uint64> introAdds;
        std::vector<uint32> introQueue;
        uint8 introWave;
        uint32 introWaveTimer;
        uint32 introTimer;
        uint32 introWipe;       // ms with the whole raid dead while the orb adds attack
        std::map<uint64, int32> chargedPlayers;   // guid -> ms left

        void Reset()
        {
            HagaraLog("RESET boss (hp=%u/%u)", me->GetHealth(), me->GetMaxHealth());
            // already killed (saved lockout): keep the state DONE and keep the boss gone
            if (instance && instance->GetBossState(BOSS_HAGARA) == DONE)
            {
                events.Reset();
                me->SetVisible(false);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                me->SetReactState(REACT_PASSIVE);
                return;
            }

            events.Reset();
            ClearTracking();
            waveAngle = 0.0f;
            mainPhaseCount = 0;
            focusedLeft = 0;

            phase = PHASE_MAIN;
            nextSpecialPhase = urand(0, 1) ? PHASE_ICE : PHASE_LIGHTNING;

            iceCrystals = 0;
            lightningConductors = 0;

            ClearPhaseAuras();

            me->SetControlled(false, UNIT_STATE_STUNNED);
            me->SetReactState(REACT_AGGRESSIVE);

            instance->SetBossState(DATA_PORTALS_ON_OFF, DONE);
            instance->SetBossState(DATA_WAVE, NOT_STARTED);

            _Reset();

            ApplyBossHealth();
            feedbackScripted = true;
            introWave = 0;
            introWaveTimer = 0;
            introQueue.clear();
            introTimer = 1000;
            introWipe = 0;
            if (HagaraIntroState(me->GetInstanceId()) < 2)
                HideForIntro();
        }

        // ------------------------------------------------------------------
        // INTRO EVENT (Wowhead): Hagara is NOT on the platform at first.
        //  1. kill the Stormbinder trash  -> the Orb of the Stormbinder in the middle becomes usable
        //  2. the raid leader touches the orb -> the orb vanishes, a wave of adds attacks
        //  3. when the adds are dead Hagara arrives and the encounter starts
        // ------------------------------------------------------------------
        bool IntroPending()
        {
            return instance && instance->GetBossState(BOSS_HAGARA) != DONE
                && HagaraIntroState(me->GetInstanceId()) < 2;
        }

        void HideForIntro()
        {
            me->SetVisible(false);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetReactState(REACT_PASSIVE);
        }

        void RevealBoss()
        {
            sHagaraIntro[me->GetInstanceId()] = 2;

            me->SetVisible(true);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetReactState(REACT_AGGRESSIVE);
            me->SetInCombatWithZone();
        }

        // called by the orb when the raid leader touches it
        // The adds come in 3 groups, one group every 10 seconds (the first one right away).
        void StartIntroAdds()
        {
            if (HagaraIntroState(me->GetInstanceId()) != 0)
                return;

            sHagaraIntro[me->GetInstanceId()] = 1;
            introAdds.clear();
            introQueue.clear();
            introWave = 0;
            introWaveTimer = 0;          // first group immediately
            introTimer = 1000;

            // composition: 10 man = 2 + 2 + 2 + 4, 25 man = double (mixed, then split in 3 groups)
            uint8 mult = RAID_MODE(1, 2, 1, 2);
            uint32 entries[4] = { NPC_TRASH_EVOKER, NPC_TRASH_MYRMIDON, NPC_TRASH_ADEPT, NPC_TRASH_FRAGMENT };
            uint8 counts[4]   = { 2, 2, 2, 4 };

            for (uint8 t = 0; t < 4; ++t)
                for (uint8 n = 0; n < counts[t] * mult; ++n)
                    introQueue.push_back(entries[t]);

            std::random_shuffle(introQueue.begin(), introQueue.end());
        }

        // spawns group number 'introWave' (0, 1, 2) of the queue
        void SpawnIntroWave()
        {
            size_t total = introQueue.size();
            size_t first = total * introWave / 3;
            size_t last  = total * (introWave + 1) / 3;

            for (size_t index = first; index < last; ++index)
            {
                // they run in from the edge of the platform, spread around it
                float angle = index * 0.55f;
                float x = CenterX + 46.0f * cos(angle);
                float y = CenterY + 46.0f * sin(angle);

                if (Creature* add = me->SummonCreature(introQueue[index], x, y, CenterZ, angle + HAGARA_PI,
                    TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000))
                {
                    add->SetReactState(REACT_AGGRESSIVE);
                    add->SetInCombatWithZone();
                    introAdds.push_back(add->GetGUID());
                }
            }

            ++introWave;
        }

        // wipe during the orb event: remove the adds, close the event again; the orb comes back and the
        // raid leader can start the event once more
        void ResetIntro()
        {
            for (std::vector<uint64>::iterator itr = introAdds.begin(); itr != introAdds.end(); ++itr)
                if (Creature* add = Unit::GetCreature(*me, *itr))
                    add->DespawnOrUnsummon();

            introAdds.clear();
            introQueue.clear();
            introWave = 0;
            introWaveTimer = 0;
            introWipe = 0;
            introTimer = 1000;
            sHagaraIntro[me->GetInstanceId()] = 0;

            if (Creature* orb = me->FindNearestCreature(NPC_HAGARA_ORB, 300.0f, true))
                orb->DespawnOrUnsummon();
        }

        void UpdateIntro(uint32 diff)
        {
            uint8 state = HagaraIntroState(me->GetInstanceId());

            if (state == 1)
            {
                bool anyAlive = false;
                Map::PlayerList const& players = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    if (Player* p = itr->getSource())
                        if (p->isAlive() && !p->isGameMaster())
                            anyAlive = true;

                if (anyAlive)
                    introWipe = 0;
                else
                {
                    introWipe += diff;
                    if (introWipe >= 6000)
                    {
                        ResetIntro();
                        return;
                    }
                }
            }

            // group timer: runs every update, a new group every 10 seconds
            if (state == 1 && introWave < 3)
            {
                if (introWaveTimer <= diff)
                {
                    SpawnIntroWave();
                    introWaveTimer = 10000;
                }
                else
                    introWaveTimer -= diff;
            }

            if (introTimer > diff)
            {
                introTimer -= diff;
                return;
            }
            introTimer = 1000;

            if (state == 0)
            {
                // the orb stands in the middle of the platform until it is used
                if (!me->FindNearestCreature(NPC_HAGARA_ORB, 300.0f, true))
                    me->SummonCreature(NPC_HAGARA_ORB, CenterX, CenterY, CenterZ + 2.0f, 0.0f,
                        TEMPSUMMON_MANUAL_DESPAWN);
            }
            else if (state == 1)
            {
                // all 3 groups spawned and dead (or nothing queued because of a restart) -> Hagara arrives
                bool allSpawned = introWave >= 3 || introQueue.empty();
                if (allSpawned && CountAliveGuids(introAdds) == 0)
                    RevealBoss();
            }
        }

        // ------------------------------------------------------------------
        // LIGHTNING: a dead Bound Lightning Elemental charges the closest player; the player has to
        // carry the charge to a Crystal Conductor (within 6 yd) to overload it.
        // ------------------------------------------------------------------
        void GiveCharge(Player* player)
        {
            chargedPlayers[player->GetGUID()] = CHARGE_DURATION;
            player->GetSession()->SendNotification("You are charged with lightning! Carry it to a Crystal Conductor!");
        }

        void UpdateCharges(uint32 diff)
        {
            for (std::map<uint64, int32>::iterator itr = chargedPlayers.begin(); itr != chargedPlayers.end();)
            {
                Player* player = ObjectAccessor::GetPlayer(*me, itr->first);
                if (!player || !player->isAlive())
                {
                    chargedPlayers.erase(itr++);
                    continue;
                }

                itr->second -= int32(diff);
                if (itr->second <= 0)
                {
                    player->GetSession()->SendNotification("The lightning charge has faded.");
                    chargedPlayers.erase(itr++);
                    continue;
                }

                bool used = false;
                for (std::vector<uint64>::iterator c = conductorGuids.begin(); c != conductorGuids.end() && !used; ++c)
                {
                    Creature* conductor = ObjectAccessor::GetCreature(*me, *c);
                    if (!conductor || !conductor->isAlive())
                        continue;

                    if (std::find(overloadedConductors.begin(), overloadedConductors.end(),
                        conductor->GetGUID()) != overloadedConductors.end())
                        continue;

                    if (conductor->GetDistance2d(player) > CONDUCTOR_ACTIVATE_RANGE)
                        continue;

                    overloadedConductors.push_back(conductor->GetGUID());
                    conductor->AddAura(SPELL_CRYSTALLINE_OVERLOAD, conductor);
                    if (lightningConductors)
                        --lightningConductors;

                    player->GetSession()->SendNotification("Crystal Conductor activated!");
                    used = true;
                }

                if (used)
                    chargedPlayers.erase(itr++);
                else
                    ++itr;
            }
        }

        // ------------------------------------------------------------------------------------
        // Boss health from the table above (same method the core uses in Creature::SelectLevel:
        // create health + UNIT_MOD_HEALTH base value + max health + health).
        // UpdateBossGuard() runs 4x per second in combat: it neutralises any aura that changes the
        // health pool / damage taken and, if the max health was recalculated anyway, puts it back
        // WITHOUT changing the damage that was already dealt (no HP jumps up or down).
        // ------------------------------------------------------------------------------------
        uint32 TargetHealth()
        {
            return uint32(float(RAID_MODE(HAGARA_HEALTH[0], HAGARA_HEALTH[1], HAGARA_HEALTH[2], HAGARA_HEALTH[3])) * HAGARA_HEALTH_SCALE);
        }

        void ApplyBossHealth()
        {
            uint32 hp = TargetHealth();

            HagaraGuardBossAuras(me);
            HagaraGuardBossSelfDamage(me);

            me->SetCreateHealth(hp);
            me->SetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE, float(hp));

            if (me->GetMaxHealth() != hp)
            {
                me->SetMaxHealth(hp);
                me->SetHealth(hp);
            }
            else if (!me->isInCombat())
                me->SetHealth(hp);

            lastHealth = me->GetHealth();
            guardTimer = 250;
            HagaraLog("HPAPPLY target=%u -> hp=%u/%u", hp, me->GetHealth(), me->GetMaxHealth());
        }

        void UpdateBossGuard(uint32 diff)
        {
            if (guardTimer > diff)
            {
                guardTimer -= diff;
                return;
            }
            guardTimer = 250;

            HagaraGuardBossAuras(me);
            HagaraGuardBossSelfDamage(me);
            HagaraGuardPlayerVengeance(me);

            if (!me->isAlive())
                return;

            uint32 hp = TargetHealth();
            if (me->GetMaxHealth() == hp)
            {
                lastHealth = me->GetHealth();
                return;
            }

            // the max health was recalculated by something: restore it and keep the current health
            uint32 current = me->GetHealth();
            HagaraLog("HPRESTORE max was %u (target %u) hp=%u lastHp=%u mod[base=%.0f basePct=%.4f totalVal=%.0f totalPct=%.4f]", me->GetMaxHealth(), hp, current, lastHealth,
                me->GetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE), me->GetModifierValue(UNIT_MOD_HEALTH, BASE_PCT),
                me->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_VALUE), me->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT));
            if (me->GetMaxHealth() < hp && lastHealth > current)
                current = lastHealth;           // the shrink also clamped the health: use the last good value

            me->SetCreateHealth(hp);
            me->SetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE, float(hp));
            me->SetMaxHealth(hp);
            me->SetHealth(std::min(current, hp));
            lastHealth = me->GetHealth();
        }

        // Feedback: make sure the aura really is +100 % damage taken. If the spell has no damage-taken
        // effect at all (bad spell data) the script doubles the damage in DamageTaken() instead.
        void SetupFeedbackDamage()
        {
            feedbackScripted = true;

            Aura* aura = me->GetAura(SPELL_FEEDBACK);
            if (!aura)
                return;

            bool done = false;
            for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            {
                AuraEffect* eff = aura->GetEffect(i);
                if (!eff)
                    continue;

                AuraType type = eff->GetAuraType();

                if (type == SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN && !done)
                {
                    // exactly one +100 % effect
                    done = true;
                    feedbackScripted = false;
                    if (eff->GetAmount() != FEEDBACK_DAMAGE_TAKEN_PCT)
                        eff->ChangeAmount(FEEDBACK_DAMAGE_TAKEN_PCT);
                }
                else if (type == SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN || type == SPELL_AURA_MOD_DAMAGE_TAKEN ||
                    type == SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN || type == SPELL_AURA_MOD_MELEE_DAMAGE_TAKEN_PCT ||
                    type == SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN || type == SPELL_AURA_MOD_RANGED_DAMAGE_TAKEN_PCT ||
                    type == SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT || type == SPELL_AURA_MOD_DAMAGE_FROM_CASTER)
                {
                    // any extra damage-taken effect would stack on top of the +100 %
                    if (eff->GetAmount() != 0)
                        eff->ChangeAmount(0);
                }
            }
        }

        void ClearTracking()
        {
            overloadedConductors.clear();
            crystalGuids.clear();
            conductorGuids.clear();
            elementalGuids.clear();
            processedElementals.clear();
            icicles.clear();
            waves.clear();
            chargedPlayers.clear();
        }

        uint32 CountAliveGuids(std::vector<uint64> const& guids)
        {
            uint32 count = 0;
            for (std::vector<uint64>::const_iterator itr = guids.begin(); itr != guids.end(); ++itr)
            {
                Creature* c = ObjectAccessor::GetCreature(*me, *itr);
                if (c && c->isAlive())
                    ++count;
            }
            return count;
        }

        void ClearPhaseAuras()
        {
            me->RemoveAurasDueToSpell(SPELL_ICE_SHIELD);
            me->RemoveAurasDueToSpell(SPELL_WATER_SHIELD);
            me->RemoveAurasDueToSpell(SPELL_FEEDBACK);
            me->RemoveAurasDueToSpell(SPELL_LIGHTNING_STORM);
            me->RemoveAurasDueToSpell(SPELL_CRYSTALLINE_TETHER);
            me->RemoveAurasDueToSpell(SPELL_CRYSTALLINE_OVERLOAD);
        }

        void EnterCombat(Unit* /*who*/)
        {
            _EnterCombat();

            ApplyBossHealth();
            HagaraLogFightStart(me, fl, TargetHealth());
            RemoveStaticArenaNPCs();

            phase = PHASE_MAIN;
            events.ScheduleEvent(EVENT_MAIN_PHASE, 1);

            instance->SetBossState(DATA_PORTALS_ON_OFF, SPECIAL);
        }

        void EnterEvadeMode()
        {
            HagaraLogFightEnd(me, fl, "EVADE");
            events.Reset();
            DespawnSummons();
            ClearTracking();

            phase = PHASE_MAIN;
            ClearPhaseAuras();
            me->SetControlled(false, UNIT_STATE_STUNNED);

            instance->SetBossState(DATA_WAVE, NOT_STARTED);
            instance->SetBossState(DATA_PORTALS_ON_OFF, DONE);
            HagaraCleanPlayers(instance, false);

            BossAI::EnterEvadeMode();
        }

        // Guaranteed immunity in the special phases and while walking there,
        // independent of whether the shield spells apply correctly.
        // Nothing else touches the damage: no caps, no pacing.
        void DamageTaken(Unit* attacker, uint32& damage)
        {
            uint32 raw = damage;

            if (HAGARA_ANOMALY_HIT_PCT > 0.0f)
            {
                uint32 maxHit = uint32(float(me->GetMaxHealth()) * HAGARA_ANOMALY_HIT_PCT / 100.0f);
                if (maxHit && damage > maxHit)
                    damage = maxHit;
            }

            if (phase == PHASE_ICE || phase == PHASE_LIGHTNING || phase == PHASE_MOVING)
                damage = 0;
            // Feedback = +100 % damage taken. The aura normally does it (see SetupFeedbackDamage).
            else if (phase == PHASE_FEEDBACK && feedbackScripted)
                damage *= 2;

            HagaraLogHit(me, fl, attacker, raw, damage);
        }

        // Everything a summon needs is applied here, so the encounter works even when
        // the NPC rows have no ScriptName / wrong faction / wrong flags in the DB.
        void JustSummoned(Creature* summon)
        {
            summons.Summon(summon);

            switch (summon->GetEntry())
            {
                case NPC_FROZEN_BINDING_CRYSTAL:
                    ForceHostile(summon, true);
                    crystalGuids.push_back(summon->GetGUID());
                    break;
                case NPC_CRYSTAL_CONDUCTOR:
                    ForceHostile(summon, false);
                    conductorGuids.push_back(summon->GetGUID());
                    SetConductorLook(summon);
                    me->CastSpell(summon, SPELL_CRYSTALLINE_TETHER, true);
                    break;
                case NPC_BOUND_LIGHTNING_ELEMENTAL:
                    summon->setFaction(14);
                    summon->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    summon->SetReactState(REACT_AGGRESSIVE);
                    summon->SetInCombatWithZone();
                    elementalGuids.push_back(summon->GetGUID());
                    break;
                case NPC_ICE_WAVE:
                    ForceHostile(summon, false);
                    summon->AddAura(SPELL_ICE_WAVE, summon);
                    break;
                default:
                    break;
            }
        }

        // Look of a Crystal Conductor (see CONDUCTOR_DISPLAY_ID)
        void SetConductorLook(Creature* conductor)
        {
            uint32 display = CONDUCTOR_DISPLAY_ID;
            if (!display)
                if (CreatureTemplate const* tmpl = sObjectMgr->GetCreatureTemplate(NPC_FROZEN_BINDING_CRYSTAL))
                    display = tmpl->GetFirstValidModelId();

            if (display)
            {
                conductor->SetDisplayId(display);
                conductor->SetNativeDisplayId(display);
            }

            conductor->SetObjectScale(CONDUCTOR_SCALE);
            conductor->SetVisible(true);
            HagaraLog("CONDUCTOR look: display=%u scale=%.2f at (%.1f, %.1f)", display, CONDUCTOR_SCALE, conductor->GetPositionX(),
                conductor->GetPositionY());
        }

        // Crystal Conductors, Frozen Binding Crystals, elementals, waves and icicles belong to this script only:
        // the script summons them when the phase needs them. Copies that stand in the arena all the time
        // (database spawns, they showed up as small infernals) are removed here.
        void RemoveStaticArenaNPCs()
        {
            uint32 const entries[5] = { NPC_CRYSTAL_CONDUCTOR, NPC_FROZEN_BINDING_CRYSTAL, NPC_BOUND_LIGHTNING_ELEMENTAL, NPC_ICE_WAVE, NPC_ICICLE };

            for (uint8 i = 0; i < 5; ++i)
            {
                std::list<Creature*> list;
                GetCreatureListWithEntryInGrid(list, me, entries[i], 300.0f);

                for (std::list<Creature*>::iterator itr = list.begin(); itr != list.end(); ++itr)
                {
                    Creature* c = *itr;
                    if (!c || c->isSummon())
                        continue;

                    HagaraLog("ARENA removed static spawn entry=%u guid=%u at (%.1f, %.1f)", c->GetEntry(), c->GetDBTableGUIDLow(),
                        c->GetPositionX(), c->GetPositionY());
                    c->DespawnOrUnsummon();
                }
            }
        }

        void DespawnEntry(uint32 entry)
        {
            std::list<Creature*> list;
            GetCreatureListWithEntryInGrid(list, me, entry, 300.0f);

            for (std::list<Creature*>::iterator itr = list.begin(); itr != list.end(); ++itr)
                (*itr)->DespawnOrUnsummon();
        }

        void DespawnSummons()
        {
            DespawnEntry(NPC_ICE_WAVE);
            DespawnEntry(NPC_ICICLE);
            DespawnEntry(NPC_FROZEN_BINDING_CRYSTAL);
            DespawnEntry(NPC_CRYSTAL_CONDUCTOR);
            DespawnEntry(NPC_BOUND_LIGHTNING_ELEMENTAL);
        }

        uint32 CountAlive(uint32 entry)
        {
            std::list<Creature*> list;
            GetCreatureListWithEntryInGrid(list, me, entry, 300.0f);

            uint32 count = 0;
            for (std::list<Creature*>::iterator itr = list.begin(); itr != list.end(); ++itr)
                if ((*itr)->isAlive())
                    ++count;

            return count;
        }

        bool AnyPlayerAlive()
        {
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive())
                        return true;

            return false;
        }

        void GetRandomPlayers(std::vector<Player*>& out, uint8 count, bool skipVictim)
        {
            std::vector<Player*> all;
            Unit* victim = me->GetVictim();

            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (!player || !player->isAlive())
                    continue;

                if (skipVictim && victim && player == victim)
                    continue;

                all.push_back(player);
            }

            std::random_shuffle(all.begin(), all.end());

            for (uint8 i = 0; i < count && i < all.size(); ++i)
                out.push_back(all[i]);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell)
        {
            HagaraLogSpellHit(me, fl, caster, spell);
        }

        void SpellHitTarget(Unit* target, SpellInfo const* spell)
        {
            if (fl.active && target && spell)
                HagaraLog("CAST boss spell=%u -> %s(%c%u)", spell->Id, target->GetName().c_str(), HagaraGuidKind(target->GetGUID()),
                    HagaraGuidLow(target->GetGUID()));
        }

        // ------------------------------------------------------------------
        // MAIN PHASE
        // ------------------------------------------------------------------
        void StartMainPhase()
        {
            HagaraLog("PHASE -> MAIN (mainPhaseCount=%u) hp=%u/%u", uint32(mainPhaseCount), me->GetHealth(), me->GetMaxHealth());
            phase = PHASE_MAIN;

            ClearPhaseAuras();
            me->SetControlled(false, UNIT_STATE_STUNNED);
            me->SetReactState(REACT_AGGRESSIVE);

            if (Unit* target = SelectTarget(SELECT_TARGET_TOPAGGRO, 0, 200.0f, true))
                AttackStart(target);

            ++mainPhaseCount;
            bool first = (mainPhaseCount == 1);

            // Wowhead: the first main phase lasts ~30s with 2 Focused Assaults and NO Ice Tomb,
            // every following main phase lasts ~50s with 3 Focused Assaults and Ice Tomb.
            focusedLeft = first ? 2 : 3;
            events.ScheduleEvent(EVENT_FOCUSED_ASSAULT, 6000);
            events.ScheduleEvent(EVENT_ICE_SPEAR, 9000);
            if (!first)
                events.ScheduleEvent(EVENT_ICE_TOMB, urand(10000, 14000));
            events.ScheduleEvent(EVENT_CHECK_EVADE, 3000);

            events.ScheduleEvent(
                nextSpecialPhase == PHASE_ICE ? EVENT_ICE_PHASE : EVENT_LIGHTNING_PHASE,
                first ? 30000 : TIMER_MAIN_PHASE);
        }

        void CancelMainPhaseEvents()
        {
            events.CancelEvent(EVENT_ICE_SPEAR);
            events.CancelEvent(EVENT_SHATTERED_ICE);
            events.CancelEvent(EVENT_ICE_TOMB);
            events.CancelEvent(EVENT_FOCUSED_ASSAULT);
            events.CancelEvent(EVENT_MAIN_PHASE);
            events.CancelEvent(EVENT_ICE_PHASE);
            events.CancelEvent(EVENT_LIGHTNING_PHASE);
        }

        // ------------------------------------------------------------------
        // Walk to the center, then start the special phase
        // ------------------------------------------------------------------
        void BeginSpecialPhase(uint8 which)
        {
            HagaraLog("PHASE BeginSpecialPhase which=%u hp=%u/%u", uint32(which), me->GetHealth(), me->GetMaxHealth());
            CancelMainPhaseEvents();

            me->InterruptNonMeleeSpells(true);
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();

            phase = PHASE_MOVING;
            pendingPhase = which;
            moveTime = 0;

            nextSpecialPhase = (which == PHASE_ICE) ? PHASE_LIGHTNING : PHASE_ICE;

            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MovePoint(POINT_CENTER, CenterX, CenterY, CenterZ);

            events.ScheduleEvent(EVENT_CHECK_CENTER, 250);
        }

        void StartIcePhase()
        {
            HagaraLog("PHASE -> ICE (Frozen Tempest) hp=%u/%u", me->GetHealth(), me->GetMaxHealth());
            phase = PHASE_ICE;

            me->StopMoving();
            me->RemoveAurasDueToSpell(SPELL_WATER_SHIELD);
            me->AddAura(SPELL_ICE_SHIELD, me);

            me->GetMotionMaster()->MoveIdle();
            instance->SetBossState(DATA_WAVE, SPECIAL);

            crystalGuids.clear();
            icicles.clear();

            // 4 Frozen Binding Crystals - summoned ONCE for the phase
            for (uint8 i = 0; i < 4; ++i)
                me->SummonCreature(NPC_FROZEN_BINDING_CRYSTAL,
                    CrystalPositions[i][0], CrystalPositions[i][1],
                    CrystalPositions[i][2], CrystalPositions[i][3],
                    TEMPSUMMON_MANUAL_DESPAWN);

            iceCrystals = CountAliveGuids(crystalGuids);

            SummonIceWaves();

            events.ScheduleEvent(EVENT_ICE_WAVES, 1000);
            events.ScheduleEvent(EVENT_ICICLE, 4000);
            events.ScheduleEvent(EVENT_ICE_PHASE_CHECK, 3000);
            events.ScheduleEvent(EVENT_SPECIAL_TIMEOUT, TIMER_SPECIAL_MAX);
            events.ScheduleEvent(EVENT_CHECK_EVADE, 3000);

            if (IsHeroic())
                events.ScheduleEvent(EVENT_FROSTFLAKE, 8000);
        }

        void StartLightningPhase()
        {
            HagaraLog("PHASE -> LIGHTNING hp=%u/%u", me->GetHealth(), me->GetMaxHealth());
            phase = PHASE_LIGHTNING;

            me->StopMoving();
            me->RemoveAurasDueToSpell(SPELL_ICE_SHIELD);
            me->AddAura(SPELL_WATER_SHIELD, me);
            DoCast(me, SPELL_LIGHTNING_STORM, true);

            me->GetMotionMaster()->MoveIdle();
            overloadedConductors.clear();
            conductorGuids.clear();
            elementalGuids.clear();
            processedElementals.clear();

            // no conductor (or other phase NPC) may stand in the arena before the phase starts
            RemoveStaticArenaNPCs();
            DespawnEntry(NPC_CRYSTAL_CONDUCTOR);

            // exactly 4 fixed Crystal Conductors in every mode, in a "+" (they never move)
            uint8 const count = 4;
            for (uint8 i = 0; i < count; ++i)
                me->SummonCreature(NPC_CRYSTAL_CONDUCTOR,
                    ConductorPositions[i][0], ConductorPositions[i][1],
                    ConductorPositions[i][2], ConductorPositions[i][3],
                    TEMPSUMMON_MANUAL_DESPAWN);

            chargedPlayers.clear();
            lightningConductors = count;

            events.ScheduleEvent(EVENT_LIGHTNING_ELEMENTAL, 3000);
            events.ScheduleEvent(EVENT_LIGHTNING_PHASE_CHECK, 4000);
            events.ScheduleEvent(EVENT_CONDUIT_TICK, 3000);
            events.ScheduleEvent(EVENT_CHARGE_TICK, 500);
            events.ScheduleEvent(EVENT_SPECIAL_TIMEOUT, TIMER_SPECIAL_MAX);
            events.ScheduleEvent(EVENT_CHECK_EVADE, 3000);
        }

        void StartFeedback()
        {
            HagaraLog("PHASE -> FEEDBACK (stun, +100%% damage taken) hp=%u/%u", me->GetHealth(), me->GetMaxHealth());
            phase = PHASE_FEEDBACK;

            events.Reset();

            me->InterruptNonMeleeSpells(true);
            ClearPhaseAuras();

            instance->SetBossState(DATA_WAVE, NOT_STARTED);

            DespawnSummons();
            ClearTracking();

            me->AddAura(SPELL_FEEDBACK, me);
            SetupFeedbackDamage();
            HagaraLog("FEEDBACK aura present=%u scriptedDoubling=%u", me->HasAura(SPELL_FEEDBACK) ? 1u : 0u, feedbackScripted ? 1u : 0u);
            HagaraDumpAuras(me, "BOSS_AURAS_AT_FEEDBACK");
            me->SetControlled(true, UNIT_STATE_STUNNED);
            me->SetReactState(REACT_AGGRESSIVE);

            events.ScheduleEvent(EVENT_END_FEEDBACK, TIMER_FEEDBACK);
            events.ScheduleEvent(EVENT_CHECK_EVADE, 3000);
        }

        // ------------------------------------------------------------------
        // Ice waves: 4 spokes (5 wave NPCs each) rotating around the center
        // ------------------------------------------------------------------
        void SummonIceWaves()
        {
            waves.clear();
            waveAngle = 0.0f;

            for (uint8 spoke = 0; spoke < WaveSpokes; ++spoke)
            {
                for (uint8 ring = 0; ring < WaveRings; ++ring)
                {
                    float angle = spoke * (HAGARA_PI / 2.0f);
                    float x = CenterX + WaveRadius[ring] * cos(angle);
                    float y = CenterY + WaveRadius[ring] * sin(angle);

                    if (Creature* wave = me->SummonCreature(NPC_ICE_WAVE, x, y, CenterZ, 0.0f,
                        TEMPSUMMON_MANUAL_DESPAWN))
                    {
                        WaveInfo info;
                        info.guid = wave->GetGUID();
                        info.spoke = spoke;
                        info.radius = WaveRadius[ring];
                        waves.push_back(info);

                        // tangential speed of this ring, in run-speed rate (base 7 yd/s)
                        wave->SetSpeed(MOVE_RUN, (WaveRadius[ring] * WaveOmega * 1.1f) / 7.0f, true);
                    }
                }
            }
        }

        void MoveIceWaves()
        {
            waveAngle += WaveOmega * 1.0f; // called once per second

            for (std::vector<WaveInfo>::iterator itr = waves.begin(); itr != waves.end(); ++itr)
            {
                Creature* wave = ObjectAccessor::GetCreature(*me, itr->guid);
                if (!wave || !wave->isAlive())
                    continue;

                float angle = waveAngle + itr->spoke * (HAGARA_PI / 2.0f);
                float x = CenterX + itr->radius * cos(angle);
                float y = CenterY + itr->radius * sin(angle);

                wave->GetMotionMaster()->MovePoint(1, x, y, CenterZ);

                // keep the aura alive; if the DB spell still refuses to apply, hit the
                // players standing in the wave ourselves so the mechanic still exists
                if (!wave->HasAura(SPELL_ICE_WAVE))
                    wave->AddAura(SPELL_ICE_WAVE, wave);

                if (!wave->HasAura(SPELL_ICE_WAVE))
                {
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator pit = players.begin(); pit != players.end(); ++pit)
                    {
                        Player* player = pit->getSource();
                        if (player && player->isAlive() && wave->GetDistance(player) < 3.0f)
                            me->DealDamage(player, player->CountPctFromMaxHealth(8), NULL,
                                SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FROST, NULL, false);
                    }
                }
            }

            WateryEntrenchment();
            ProcessIcicles(1000);
        }

        // Watery Entrenchment: the dome around Hagara drains 12% of the max health per second and
        // slows by 50% (Wowhead). The DBC aura is used when it exists, otherwise the server does it.
        void WateryEntrenchment()
        {
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (!player || !player->isAlive() || player->isGameMaster())
                    continue;

                if (player->GetDistance2d(CenterX, CenterY) > 12.0f)
                    continue;

                if (sSpellMgr->GetSpellInfo(110317))
                {
                    // AddAura puts the aura on the PLAYER. (CastSpell resolved the spell's own target
                    // rules and the 12 %/s drain landed on Hagara herself - that is what killed her.)
                    if (!player->HasAura(110317))
                    {
                        me->AddAura(110317, player);
                        HagaraLog("WATERY_ENTRENCHMENT applied to %s", player->GetName().c_str());
                    }
                }
                else
                    me->DealDamage(player, player->CountPctFromMaxHealth(12), NULL,
                        SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FROST, NULL, false);
            }
        }

        // Icicles are driven by the boss: marked spot, impact 3 sec later (no NPC row needed)
        void ProcessIcicles(int32 diff)
        {
            for (std::vector<IcicleInfo>::iterator itr = icicles.begin(); itr != icicles.end();)
            {
                itr->timer -= diff;
                if (itr->timer <= 0)
                {
                    me->CastSpell(itr->x, itr->y, itr->z, SPELL_ICICLE, true);
                    itr = icicles.erase(itr);
                }
                else
                    ++itr;
            }
        }

        // Falling icicle next to a random player
        void SummonIcicle()
        {
            std::vector<Player*> targets;
            GetRandomPlayers(targets, RAID_MODE(1, 2, 1, 2), false);

            for (uint8 i = 0; i < targets.size(); ++i)
            {
                IcicleInfo info;
                info.x = targets[i]->GetPositionX();
                info.y = targets[i]->GetPositionY();
                info.z = targets[i]->GetPositionZ();
                info.timer = 3000;
                icicles.push_back(info);
            }
        }

        // Called by a dying Bound Lightning Elemental
        void OnElementalKilled(Creature* elemental)
        {
            if (phase != PHASE_LIGHTNING || !elemental)
                return;

            // each elemental counts once (JustDied of the NPC and the boss polling both call this)
            if (std::find(processedElementals.begin(), processedElementals.end(),
                elemental->GetGUID()) != processedElementals.end())
                return;
            processedElementals.push_back(elemental->GetGUID());

            // the closest player is charged with the lightning of the elemental
            Player* nearest = NULL;
            float bestDist = ELEMENTAL_CHARGE_RANGE;

            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (!player || !player->isAlive() || player->isGameMaster())
                    continue;

                float dist = elemental->GetDistance(player);
                if (dist < bestDist)
                {
                    bestDist = dist;
                    nearest = player;
                }
            }

            if (nearest)
                GiveCharge(nearest);
        }

        void PollElementals()
        {
            for (std::vector<uint64>::iterator itr = elementalGuids.begin(); itr != elementalGuids.end(); ++itr)
            {
                Creature* e = ObjectAccessor::GetCreature(*me, *itr);
                if (e && !e->isAlive())
                    OnElementalKilled(e);
            }
        }

        void SummonElemental()
        {
            // pick a conductor that is not overloaded yet and spawn next to it
            std::vector<Creature*> open;
            for (std::vector<uint64>::iterator itr = conductorGuids.begin(); itr != conductorGuids.end(); ++itr)
            {
                Creature* c = ObjectAccessor::GetCreature(*me, *itr);
                if (c && c->isAlive() && std::find(overloadedConductors.begin(),
                    overloadedConductors.end(), c->GetGUID()) == overloadedConductors.end())
                    open.push_back(c);
            }

            float x = CenterX, y = CenterY;

            if (!open.empty())
            {
                Creature* conductor = open[urand(0, open.size() - 1)];
                float dx = CenterX - conductor->GetPositionX();
                float dy = CenterY - conductor->GetPositionY();
                float len = sqrt(dx * dx + dy * dy);
                if (len > 1.0f)
                {
                    x = conductor->GetPositionX() + dx / len * 12.0f;
                    y = conductor->GetPositionY() + dy / len * 12.0f;
                }
            }

            me->SummonCreature(NPC_BOUND_LIGHTNING_ELEMENTAL, x, y, CenterZ, 0.0f,
                TEMPSUMMON_CORPSE_TIMED_DESPAWN, 10000);
        }

        // ------------------------------------------------------------------
        void UpdateAI(const uint32 diff)
        {
            if (IntroPending())
            {
                UpdateIntro(diff);
                return;
            }

            if (me->isInCombat())
            {
                UpdateBossGuard(diff);
                HagaraLogUpdate(me, fl, diff, uint32(phase));
            }

            if (phase == PHASE_MAIN && !UpdateVictim())
                return;

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                if (fl.active)
                    HagaraLog("EVENT %u (phase %u) hp=%u/%u", eventId, uint32(phase), me->GetHealth(), me->GetMaxHealth());
                switch (eventId)
                {
                    case EVENT_MAIN_PHASE:
                    case EVENT_END_FEEDBACK:
                        StartMainPhase();
                        break;

                    case EVENT_ICE_PHASE:
                        BeginSpecialPhase(PHASE_ICE);
                        break;

                    case EVENT_LIGHTNING_PHASE:
                        BeginSpecialPhase(PHASE_LIGHTNING);
                        break;

                    case EVENT_CHECK_CENTER:
                        if (phase == PHASE_MOVING)
                        {
                            moveTime += 250;

                            bool arrived = me->GetDistance2d(CenterX, CenterY) < 2.5f;

                            if (!arrived && moveTime >= 6000)
                            {
                                // took too long (blocked path): put her there
                                me->NearTeleportTo(CenterX, CenterY, CenterZ, me->GetOrientation());
                                arrived = true;
                            }

                            if (arrived)
                            {
                                if (pendingPhase == PHASE_ICE)
                                    StartIcePhase();
                                else
                                    StartLightningPhase();
                            }
                            else
                                events.ScheduleEvent(EVENT_CHECK_CENTER, 250);
                        }
                        break;

                    case EVENT_CHECK_EVADE:
                        // special phases never call UpdateVictim(): detect a wipe ourselves
                        if (!AnyPlayerAlive())
                        {
                            EnterEvadeMode();
                            return;
                        }
                        if (phase != PHASE_MAIN)
                            events.ScheduleEvent(EVENT_CHECK_EVADE, 2000);
                        break;

                    case EVENT_FOCUSED_ASSAULT:
                        if (phase == PHASE_MAIN)
                        {
                            if (Unit* victim = me->GetVictim())
                            {
                                me->InterruptNonMeleeSpells(false);
                                DoCast(victim, SPELL_FOCUSED_ASSAULT);
                            }

                            if (focusedLeft)
                                --focusedLeft;
                            events.ScheduleEvent(EVENT_SHATTERED_ICE, TIMER_FOCUSED_CAST);
                            if (focusedLeft)
                                events.ScheduleEvent(EVENT_FOCUSED_ASSAULT, 14000);
                        }
                        break;

                    case EVENT_SHATTERED_ICE:
                        if (phase == PHASE_MAIN)
                        {
                            if (me->HasUnitState(UNIT_STATE_CASTING))
                            {
                                events.ScheduleEvent(EVENT_SHATTERED_ICE, 500);
                                break;
                            }

                            std::vector<Player*> targets;
                            GetRandomPlayers(targets, 1, true);
                            if (!targets.empty())
                                DoCast(targets[0], SPELL_SHATTERED_ICE);
                        }
                        break;

                    case EVENT_ICE_SPEAR:
                        if (phase == PHASE_MAIN)
                        {
                            if (me->HasUnitState(UNIT_STATE_CASTING))
                            {
                                events.ScheduleEvent(EVENT_ICE_SPEAR, 500);
                                break;
                            }

                            std::vector<Player*> targets;
                            GetRandomPlayers(targets, 1, true);
                            if (!targets.empty())
                                DoCast(targets[0], SPELL_ICE_SPEAR);

                            events.ScheduleEvent(EVENT_ICE_SPEAR, 12000);
                        }
                        break;

                    case EVENT_ICE_TOMB:
                        if (phase == PHASE_MAIN)
                        {
                            if (me->HasUnitState(UNIT_STATE_CASTING))
                            {
                                events.ScheduleEvent(EVENT_ICE_TOMB, 500);
                                break;
                            }

                            // Wowhead: 2 players on 10-man, 5 players on 25-man (normal and heroic)
                            std::vector<Player*> targets;
                            GetRandomPlayers(targets, RAID_MODE(2, 5, 2, 5), true);

                            for (uint8 i = 0; i < targets.size(); ++i)
                                DoCast(targets[i], SPELL_ICE_TOMB, true);

                            events.ScheduleEvent(EVENT_ICE_TOMB, urand(20000, 25000));
                        }
                        break;

                    case EVENT_ICE_WAVES:
                        if (phase == PHASE_ICE)
                        {
                            MoveIceWaves();
                            events.ScheduleEvent(EVENT_ICE_WAVES, 1000);
                        }
                        break;

                    case EVENT_ICICLE:
                        if (phase == PHASE_ICE)
                        {
                            SummonIcicle();
                            events.ScheduleEvent(EVENT_ICICLE, urand(4000, 6000));
                        }
                        break;

                    case EVENT_FROSTFLAKE:
                        if (phase == PHASE_ICE)
                        {
                            std::vector<Player*> targets;
                            GetRandomPlayers(targets, 1, false);
                            if (!targets.empty())
                                DoCast(targets[0], SPELL_FROSTFLAKE, true);

                            events.ScheduleEvent(EVENT_FROSTFLAKE, 10000);
                        }
                        break;

                    case EVENT_ICE_PHASE_CHECK:
                        if (phase == PHASE_ICE)
                        {
                            iceCrystals = CountAliveGuids(crystalGuids);

                            if (iceCrystals == 0)
                                StartFeedback();
                            else
                                events.ScheduleEvent(EVENT_ICE_PHASE_CHECK, 1000);
                        }
                        break;

                    case EVENT_LIGHTNING_ELEMENTAL:
                        if (phase == PHASE_LIGHTNING)
                        {
                            if (CountAliveGuids(elementalGuids) < 2)
                                SummonElemental();

                            events.ScheduleEvent(EVENT_LIGHTNING_ELEMENTAL, 9000);
                        }
                        break;

                    case EVENT_LIGHTNING_PHASE_CHECK:
                        if (phase == PHASE_LIGHTNING)
                        {
                            PollElementals();

                            if (lightningConductors == 0)
                                StartFeedback();
                            else
                                events.ScheduleEvent(EVENT_LIGHTNING_PHASE_CHECK, 1000);
                        }
                        break;

                    case EVENT_CHARGE_TICK:
                        if (phase == PHASE_LIGHTNING)
                        {
                            UpdateCharges(500);
                            events.ScheduleEvent(EVENT_CHARGE_TICK, 500);
                        }
                        break;

                    case EVENT_CONDUIT_TICK:
                        if (phase == PHASE_LIGHTNING)
                        {
                            for (std::vector<uint64>::iterator itr = overloadedConductors.begin();
                                itr != overloadedConductors.end(); ++itr)
                            {
                                Creature* conductor = ObjectAccessor::GetCreature(*me, *itr);
                                if (!conductor || !conductor->isAlive())
                                    continue;

                                Player* player = conductor->FindNearestPlayer(40.0f);
                                if (!player || player->HasAura(SPELL_LIGHTNING_CONDUIT))
                                    continue;

                                conductor->CastSpell(player, SPELL_LIGHTNING_CONDUIT, true);

                                // spell row not working: do the chain damage ourselves
                                if (!player->HasAura(SPELL_LIGHTNING_CONDUIT))
                                    me->DealDamage(player, player->CountPctFromMaxHealth(5), NULL,
                                        SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE, NULL, false);
                            }

                            events.ScheduleEvent(EVENT_CONDUIT_TICK, 2000);
                        }
                        break;

                    case EVENT_SPECIAL_TIMEOUT:
                        // safety net: a special phase can never last forever
                        if (phase == PHASE_ICE || phase == PHASE_LIGHTNING)
                            StartFeedback();
                        break;

                    default:
                        break;
                }
            }

            if (phase == PHASE_MAIN)
                DoMeleeAttackIfReady();
        }

		void JustDied(Unit* killer)
		{
			HagaraLogFightEnd(me, fl, "DIED");
			_JustDied();

			// explicit kill + save: the lockout of Hagara was never written before
			instance->SetBossState(BOSS_HAGARA, DONE);
			instance->SaveToDB();

            me->SetControlled(false, UNIT_STATE_STUNNED);

            instance->SetBossState(DATA_WAVE, DONE);
            instance->SetBossState(DATA_PORTALS_ON_OFF, DONE);
            instance->SetBossState(DATA_TRALL_VS_ULTRAXION, SPECIAL);

            DespawnSummons();
            HagaraCleanPlayers(instance, true);

            // Loot: the Cache of Hagara (own chest per mode, same item pools as the other bosses).
            // It is summoned by a player so it cannot vanish together with the boss.
            {
                Player* chestOwner = killer ? killer->GetCharmerOrOwnerPlayerOrPlayerItself() : NULL;
                if (!chestOwner)
                    chestOwner = me->FindNearestPlayer(200.0f);

                uint32 chestEntry = RAID_MODE(GO_HAGARA_LOOT_10N, GO_HAGARA_LOOT_25N, GO_HAGARA_LOOT_10H, GO_HAGARA_LOOT_25H);
                if (chestOwner)
                    chestOwner->SummonGameObject(chestEntry, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
                        me->GetOrientation(), 0.0f, 0.0f, 0.0f, 0.0f, 1800000);
            }

            if (!me->FindNearestCreature(NPC_PORTAL_WYRMREST_SUMMIT, 30.0f, true))
            {
                me->SummonCreature(
                    NPC_PORTAL_WYRMREST_SUMMIT,
                    me->GetPositionX(),
                    me->GetPositionY(),
                    me->GetPositionZ() + 3.0f,
                    1.5f,
                    DS_PORTAL_SUMMON_TYPE);
            }
        }
    };
};

// ----------------------------------------------------------------------
// Ice Wave: invisible carrier of the Ice Wave aura (moved by the boss)
// ----------------------------------------------------------------------
class npc_hagara_ice_wave : public CreatureScript
{
public:
    npc_hagara_ice_wave() : CreatureScript("npc_ice_wave") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetHagaraAI<npc_hagara_ice_waveAI>(creature);
    }

    struct npc_hagara_ice_waveAI : public ScriptedAI
    {
        npc_hagara_ice_waveAI(Creature* creature) : ScriptedAI(creature), prepared(false) { }

        bool prepared;

        void Reset()
        {
            prepared = false;
        }

        void UpdateAI(const uint32 /*diff*/)
        {
            if (prepared)
                return;

            prepared = true;

            ForceHostile(me, false);
            me->AddAura(SPELL_ICE_WAVE, me);
        }
    };
};

// ----------------------------------------------------------------------
// Frozen Binding Crystal: attackable, circles the edge of the platform
// ----------------------------------------------------------------------
class npc_hagara_frozen_binding_crystal : public CreatureScript
{
public:
    npc_hagara_frozen_binding_crystal() : CreatureScript("npc_frozen_binding_crystal") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetHagaraAI<npc_hagara_frozen_binding_crystalAI>(creature);
    }

    struct npc_hagara_frozen_binding_crystalAI : public ScriptedAI
    {
        npc_hagara_frozen_binding_crystalAI(Creature* creature)
            : ScriptedAI(creature), prepared(false), radius(43.0f), clockwise(false) { }

        EventMap events;
        bool prepared;
        float radius;
        bool clockwise;

        void Reset()
        {
            events.Reset();
            prepared = false;
        }

        void UpdateAI(const uint32 diff)
        {
            if (!prepared)
            {
                prepared = true;

                ForceHostile(me, true);

                float dx = me->GetPositionX() - CenterX;
                float dy = me->GetPositionY() - CenterY;
                radius = sqrt(dx * dx + dy * dy);
                clockwise = (me->GetGUIDLow() % 2) != 0;

                // ~5 yd/s along the edge
                me->SetSpeed(MOVE_RUN, 5.0f / 7.0f, true);

                events.ScheduleEvent(EVENT_CRYSTAL_MOVE, 1000);
            }

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == EVENT_CRYSTAL_MOVE)
                {
                    float angle = atan2(me->GetPositionY() - CenterY, me->GetPositionX() - CenterX);
                    float step = 5.0f / radius;                     // 5 yards of arc per second
                    angle += clockwise ? -step : step;

                    me->GetMotionMaster()->MovePoint(1,
                        CenterX + radius * cos(angle),
                        CenterY + radius * sin(angle),
                        me->GetPositionZ());

                    events.ScheduleEvent(EVENT_CRYSTAL_MOVE, 1000);
                }
            }
        }
    };
};

// ----------------------------------------------------------------------
// Icicle: impact after a short delay
// ----------------------------------------------------------------------
class npc_hagara_icicle : public CreatureScript
{
public:
    npc_hagara_icicle() : CreatureScript("npc_hagara_icicle") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetHagaraAI<npc_hagara_icicleAI>(creature);
    }

    struct npc_hagara_icicleAI : public ScriptedAI
    {
        npc_hagara_icicleAI(Creature* creature) : ScriptedAI(creature), prepared(false) { }

        EventMap events;
        bool prepared;

        void Reset()
        {
            events.Reset();
            prepared = false;
        }

        void UpdateAI(const uint32 diff)
        {
            if (!prepared)
            {
                prepared = true;

                ForceHostile(me, false);

                events.ScheduleEvent(EVENT_ICICLE_CAST, 2500);
                events.ScheduleEvent(EVENT_ICICLE_DESPAWN, 5500);
            }

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == EVENT_ICICLE_CAST)
                    DoCast(me, SPELL_ICICLE, true);
                else if (eventId == EVENT_ICICLE_DESPAWN)
                    me->DespawnOrUnsummon();
            }
        }
    };
};

// ----------------------------------------------------------------------
// Bound Lightning Elemental: its death overloads the nearest conductor
// ----------------------------------------------------------------------
class npc_hagara_lightning_elemental : public CreatureScript
{
public:
    npc_hagara_lightning_elemental() : CreatureScript("npc_bound_lightning_elemental") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetHagaraAI<npc_hagara_lightning_elementalAI>(creature);
    }

    struct npc_hagara_lightning_elementalAI : public ScriptedAI
    {
        npc_hagara_lightning_elementalAI(Creature* creature)
            : ScriptedAI(creature), prepared(false) { }

        bool prepared;

        void Reset()
        {
            prepared = false;
        }

        void JustDied(Unit* /*killer*/)
        {
            if (Creature* hagara = me->FindNearestCreature(NPC_HAGARA, 300.0f, true))
                if (boss_hagara::boss_hagaraAI* ai = CAST_AI(boss_hagara::boss_hagaraAI, hagara->AI()))
                    ai->OnElementalKilled(me);
        }

        void UpdateAI(const uint32 /*diff*/)
        {
            if (!prepared)
            {
                prepared = true;

                // attackable, aggressive, never left idle by a bad DB row
                me->setFaction(14);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                me->SetReactState(REACT_AGGRESSIVE);
                me->SetInCombatWithZone();
            }

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

// ----------------------------------------------------------------------
// Crystal Conductor: tethered to Hagara; once overloaded it chains
// Lightning Conduit onto the nearest player
// ----------------------------------------------------------------------
class npc_hagara_crystal_conductor : public CreatureScript
{
public:
    npc_hagara_crystal_conductor() : CreatureScript("npc_crystal_conductor") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetHagaraAI<npc_hagara_crystal_conductorAI>(creature);
    }

    struct npc_hagara_crystal_conductorAI : public ScriptedAI
    {
        npc_hagara_crystal_conductorAI(Creature* creature)
            : ScriptedAI(creature), prepared(false), overloaded(false) { }

        EventMap events;
        bool prepared;
        bool overloaded;

        void Reset()
        {
            events.Reset();
            prepared = false;
            overloaded = false;
        }

        void DoAction(const int32 action)
        {
            return; // overload and Lightning Conduit are driven by the boss (see OnElementalKilled)

            if (action != ACTION_CONDUCTOR_OVERLOAD || overloaded)
                return;

            overloaded = true;

            me->AddAura(SPELL_CRYSTALLINE_OVERLOAD, me);

            events.Reset();
            events.ScheduleEvent(EVENT_LIGHTNING_CONDUIT, 500);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!prepared)
            {
                prepared = true;

                ForceHostile(me, false);

                // visible connection to Hagara
                if (Creature* hagara = me->FindNearestCreature(NPC_HAGARA, 300.0f, true))
                    hagara->CastSpell(me, SPELL_CRYSTALLINE_TETHER, true);
            }

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                if (eventId == EVENT_LIGHTNING_CONDUIT)
                {
                    // Only an overloaded conductor casts the conduit - on the
                    // closest player that is not chained yet.
                    if (Player* player = me->FindNearestPlayer(40.0f))
                        if (!player->HasAura(SPELL_LIGHTNING_CONDUIT))
                            me->CastSpell(player, SPELL_LIGHTNING_CONDUIT, true);

                    events.ScheduleEvent(EVENT_LIGHTNING_CONDUIT, 2000);
                }
            }
        }
    };
};

// ----------------------------------------------------------------------
// Orb of the Stormbinder: big orb in the middle of the platform.
// It becomes usable when all the platform trash is dead; the raid leader touches it.
// ----------------------------------------------------------------------
#define HAGARA_ORB_MENU "Touch the orb."

class npc_hagara_orb : public CreatureScript
{
public:
    npc_hagara_orb() : CreatureScript("npc_hagara_orb") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        Group* group = player->GetGroup();

        if (group && !group->IsLeader(player->GetGUID()))
        {
            player->CLOSE_GOSSIP_MENU();
            player->GetSession()->SendNotification("Only the raid leader can touch the orb.");
            return true;
        }

        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, HAGARA_ORB_MENU, GOSSIP_SENDER_MAIN, 1);
        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->CLOSE_GOSSIP_MENU();

        if (action != 1)
            return true;

        Group* group = player->GetGroup();
        if (group && !group->IsLeader(player->GetGUID()))
            return true;

        creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

        if (Creature* hagara = creature->FindNearestCreature(NPC_HAGARA, 300.0f, true))
            if (boss_hagara::boss_hagaraAI* ai = CAST_AI(boss_hagara::boss_hagaraAI, hagara->AI()))
                ai->StartIntroAdds();

        creature->DespawnOrUnsummon(500);      // the orb vanishes
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_hagara_orbAI(creature);
    }

    struct npc_hagara_orbAI : public ScriptedAI
    {
        npc_hagara_orbAI(Creature* creature) : ScriptedAI(creature), timer(1000), ready(false) { }

        uint32 timer;
        bool ready;

        void Reset()
        {
            me->setFaction(35);
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->SetObjectScale(3.5f);
            ready = false;
        }

        uint32 CountTrash()
        {
            uint32 count = 0;
            uint32 entries[5] = { NPC_TRASH_EVOKER, NPC_TRASH_FRAGMENT, NPC_TRASH_MYRMIDON, NPC_TRASH_ADEPT, NPC_TRASH_SHARA };

            for (uint8 i = 0; i < 5; ++i)
            {
                std::list<Creature*> list;
                GetCreatureListWithEntryInGrid(list, me, entries[i], 200.0f);
                for (std::list<Creature*>::iterator itr = list.begin(); itr != list.end(); ++itr)
                    if ((*itr)->isAlive())
                        ++count;
            }
            return count;
        }

        void UpdateAI(const uint32 diff)
        {
            if (ready)
                return;

            if (timer > diff)
            {
                timer -= diff;
                return;
            }
            timer = 1000;

            if (CountTrash() == 0)
            {
                ready = true;
                me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);   // now the leader can touch it
            }
        }
    };
};

void AddSC_boss_hagara()
{
    new boss_hagara();
    new npc_hagara_ice_wave();
    new npc_hagara_frozen_binding_crystal();
    new npc_hagara_icicle();
    new npc_hagara_lightning_elemental();
    new npc_hagara_crystal_conductor();
    new npc_hagara_orb();
}
