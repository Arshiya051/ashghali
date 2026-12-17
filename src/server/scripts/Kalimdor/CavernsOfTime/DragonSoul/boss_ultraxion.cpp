/*
*
* Copyright (C) 2012-2014 Cerber Project <https://bitbucket.org/mojitoice/>
*
*/

/* ScriptData
SDName: boss_ultraxion
SD%Complete: 95%
SDComment:Base Script By Alex And Fixes By Me
SDCategory: Boss Ultraxion
EndScriptData
*/


#include "ScriptPCH.h"
#include "Containers.h"
#include "dragon_soul.h" 
#include <map>
#include <set>
#include <algorithm>
#include "DBCStores.h"
#include <sstream>
#include <cstdio>
#include <cstdarg>
#include <ctime>
#include <utility>
#include <vector>

#define TRALL_MENU "We are ready!"
#define ASPECT_MENU_1 "Last Defender of Azeroth"
#define ASPECT_MENU_2 "Revolution Time"
#define ASPECT_MENU_3 "The essence nova"
#define ASPECT_MENU_4 "The gift of life"
#define ASPECT_MENU_5 "magical power"


#define H_TARGETS_10 1
#define H_TARGETS_25 3
#define H_TARGETS_10_HEROIC 2
#define H_TARGETS_25_HEROIC 5

#define F_TARGETS_10 2
#define F_TARGETS_25 3
#define F_TARGETS_10_HEROIC 2
#define F_TARGETS_25_HEROIC 6



enum ScriptedTexts
{
    SAY_AGGRO       = 3,
    SAY_BERSERK     = 4,
    SAY_DEATH       = 11,
    SAY_INTRO_1     = 1,
    SAY_INTRO_2     = 2,
    SAY_KILL        = 8,
    SAY_TWILIGHT    = 6,
    SAY_UNSTABLE    = 7,
};

enum Spells
{
	SPELL_UNSTABLE_MONSTROSITY_1 = 106372, // 6 secs
	SPELL_UNSTABLE_MONSTROSITY_2 = 106376, // 5 secs
	SPELL_UNSTABLE_MONSTROSITY_3 = 106377, // 4 secs
	SPELL_UNSTABLE_MONSTROSITY_4 = 106378, // 3 secs
	SPELL_UNSTABLE_MONSTROSITY_5 = 106379, // 2 secs
	SPELL_UNSTABLE_MONSTROSITY_6 = 106380, // 1 secs
	SPELL_TWILIGHT_INSTABILITY_AOE_1 = 109176,
	SPELL_TWILIGHT_INSTABILITY_AOE_2 = 106374,
	SPELL_TWILIGHT_INSTABILITY_DMG = 106375,
	SPELL_UNSTABLE_MONSTROSITY_DUMMY_1 = 106390, // prevents from casting those auras for 4 secs
	SPELL_UNSTABLE_MONSTROSITY_DUMMY_2 = 106381, // ? 8/6 secs in normal/heroic

	SPELL_LIGHT = 109405, // Lightning Cosmetic

	SPELL_TWILIGHT_SHIFT_AOE = 106369,
	SPELL_TWILIGHT_SHIFT = 106368,
	SPELL_HEROIC_WILL_AOE = 105554,
	SPELL_HEROIC_WILL = 106108,
	SPELL_FADED_INTO_TWILIGHT = 105927,
	SPELL_ULTRAXION_NORMAL_REALM_COSMETIC = 105929,

	SPELL_HOUR_OF_TWILIGHT = 106371,
	SPELL_HOUR_OF_TWILIGHT_DMG = 103327, // dmg + forse cast 109231, force cast 106370
	SPELL_HOUR_OF_TWILIGHT_1 = 106174, // remove heroic will
	SPELL_HOUR_OF_TWILIGHT_2 = 106370, // from player, force cast achievement

	SPELL_LOOMING_DARKNESS_DUMMY = 106498,
	SPELL_LOOMING_DARKNESS_DMG = 109231,

	SPELL_FADING_LIGHT_1 = 105925, // from boss to player, triggered by hour of twilight, tank only
	SPELL_FADING_LIGHT_KILL = 105926, // kill player
	SPELL_FADING_LIGHT_AOE_1 = 109075, // from boss, triggered by 105925, dps
	SPELL_FADING_LIGHT_DUMMY = 109200, // ?

	SPELL_TWILIGHT_BURST = 106415,
	SPELL_TWILIGHT_ERUPTION = 106388,

	SPELL_LAST_DEFENDER_OF_AZEROTH = 106182, // scale + force cast 110327
	SPELL_LAST_DEFENDER_OF_AZEROTH_DUMMY = 110327,
	SPELL_LAST_DEFENDER_OF_AZEROTH_SCRIPT = 106218, // ?
	SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID = 106224,
	SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN = 106226,
	SPELL_LAST_DEFENDER_OF_AZEROTH_DK = 106227,
	SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR = 106080,

	SPELL_GIFT_OF_LIVE_AURA = 105896,
	SPELL_GIFT_OF_LIVE_1 = 106042,
	SPELL_GIFT_OF_LIVE_SUMMON_1 = 106044,
	SPELL_GIFT_OF_LIVE_2 = 109345, // triggered by 106042 in 25 ppl
	SPELL_GIFT_OF_LIVE_SUMMON_2 = 109440,

	SPELL_ESSENCE_OF_DREAMS_AURA = 105900,
	SPELL_ESSENCE_OF_DREAMS_HEAL = 105996,
	SPELL_ESSENCE_OF_DREAMS_1 = 106049,
	SPELL_ESSENCE_OF_DREAMS_SUMMON_1 = 106047,
	SPELL_ESSENCE_OF_DREAMS_2 = 109344, // triggered by 106049 in 25 ppl
	SPELL_ESSENCE_OF_DREAMS_SUMMON_2 = 109342,

	SPELL_SOURCE_OF_MAGIC_AURA = 105903,
	SPELL_SOURCE_OF_MAGIC_1 = 106050,
	SPELL_SOURCE_OF_MAGIC_SUMMON_1 = 106048,
	SPELL_SOURCE_OF_MAGIC_2 = 109347, // triggered by 106050 in 25 ppl
	SPELL_SOURCE_OF_MAGIC_SUMMON_2 = 109346,

	SPELL_TIMELOOP = 105984,
	SPELL_TIMELOOP_HEAL = 105992,

	SPELL_ULTRAXION_ACHIEVEMENT_AURA = 109188,
	SPELL_ULTRAXION_AHCIEVEMENT_FAILED = 109194,

	SPELL_WARD_OF_MAGIC = 108162,
	SPELL_WARD_OF_TIME = 108160,
	SPELL_WARD_OF_DREAMS = 108164,
	SPELL_WARD_OF_EARTH = 108161,
	SPELL_WARD_OF_LIFE = 108163,
};

enum Events
{
	EVENT_CHARGING_UP = 1,
	EVENT_YSERA_TALK = 2,
	EVENT_MOVE = 3,
	EVENT_LIGHT = 4,
	EVENT_TALK_1 = 5,
	EVENT_UNSTABLE_MONSTROSITY = 6,
	EVENT_HOUR_OF_TWILIGHT = 7,
	EVENT_CHECK_TARGET = 8,
	EVENT_THRALL = 9,
	EVENT_ALEXTRASZA = 10,
	EVENT_YSERA = 11,
	EVENT_KALECGOS = 12,
	EVENT_NOZDORMU = 13,
	EVENT_END_TALK = 14,
    EVENT_GAUNTLET_SPAWN = 15,
    EVENT_GAUNTLET_SUMMON_BOSS = 16,
    EVENT_FADING_LIGHT = 17,
    EVENT_FADING_LIGHT_CHECK = 18,
    EVENT_GAUNTLET_BREATH = 19,
};

enum Adds
{
	NPC_ULTRAXION_GAUNTLET = 56305,
	GO_GIFT_OF_LIFE = 209873,
	GO_ESSENCE_OF_DREAMS = 209874,
	GO_SOURCE_OF_MAGIC = 209875,
};

enum Actions
{
    ACTION_TWILIGHT_ERUPTION = 1,
    ACTION_START_ULTRAXION_GAUNTLET = 10,
    ACTION_ULTRAXION_GAUNTLET_COMPLETE = 11,
    ACTION_RESET_ULTRAXION_GAUNTLET = 12,
};

// Ultraxion's intended hover position beside the northern edge of Wyrmrest Summit.
// This is a community-documented 4.3.4 coordinate, not a Wowhead-sourced coordinate.
static float const UltraxionSpawnX = -1714.46f;
static float const UltraxionSpawnY = -2389.03f;
static float const UltraxionSpawnZ = 357.241f;
static float const UltraxionSpawnO = 0.09909f;

// true  = Twilight Burst is applied server-side (no spell packet, no client crash)
// false = cast the real spell 106415
static bool const ULTRAXION_SAFE_TWILIGHT_BURST = true;
// damage of the safe Twilight Burst, in % of each player's max health
static uint32 const TWILIGHT_BURST_HEALTH_PCT = 15;

// Damage limits so that a single spell can no longer one-shot the tank
// (the DBC values of these spells are far above what players can survive here).
// Twilight Instability tick: % of the victim's max health
static uint32 const TWILIGHT_INSTABILITY_HEALTH_PCT = 4;
// ---------------------------------------------------------------------------------------------
// Boss health (retail 4.3 values, Icy Veins / Wowhead):  10 normal / 25 normal / 10 heroic / 25 heroic
// ULTRAXION_HEALTH_SCALE multiplies all four values (1.0 = retail, 0.5 = half, 2.0 = double).
// The script is the ONLY owner of his health pool: no damage caps, no damage pacing, no debug.
// ---------------------------------------------------------------------------------------------
static float const ULTRAXION_HEALTH_SCALE = 1.0f;

// Safety net: a single hit can never take more than this % of his max health (0 = off). A normal hit of a
// raid member is far below 1 % of 57M, so this only cuts hits that were blown up by a bug.
static float const ULTRAXION_ANOMALY_HIT_PCT = 1.0f;
static uint32 const ULTRAXION_HEALTH[4] = { 57000000, 184000000, 85000000, 276000000 };

// =============================================================================================
// BOSS FIGHT LOG  ->  file "Ultraxion_BossLog.txt" in the folder where worldserver is started.
// One line per event, every line has the real time + T+seconds since the fight started:
//   FIGHT_START / FIGHT_END / RESET / EVADE / DIED, PHASE changes, EVENT ids, boss CAST spells,
//   SNAP  (every second: HP, max HP, create HP, health modifiers, damage in the last second, hits,
//          biggest hit, HP lost, players alive)
//   ATK   (every second: the biggest damage dealers with their last spell id)
//   HIT   (every hit >= 1 % of the boss max health, with the attacker's auras)
//   AURA+ / AURA- / AURA~  (every aura that appears / disappears / changes on the boss, with the
//          type + amount of every effect)   AURAS_FULL (complete aura table every 10 s)
//   GUARD (aura effects of the boss that the HP guard neutralised)
// Send this file to the developer. Set Ultraxion_LOG_ENABLED to false to switch the log off.
// =============================================================================================
#ifdef _MSC_VER
#pragma warning(disable:4996)
#endif

static bool const Ultraxion_LOG_ENABLED = true;
static char const* const Ultraxion_LOG_FILE = "Ultraxion_BossLog.txt";
static uint32 sUltraxionLogStart = 0;

static void UltraxionLog(char const* format, ...)
{
    if (!Ultraxion_LOG_ENABLED)
        return;

    FILE* f = fopen(Ultraxion_LOG_FILE, "a");
    if (!f)
        return;

    time_t now = time(NULL);
    struct tm* lt = localtime(&now);
    char stamp[40];
    stamp[0] = '\0';
    if (lt)
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", lt);

    uint32 t = sUltraxionLogStart ? getMSTimeDiff(sUltraxionLogStart, getMSTime()) : 0;
    fprintf(f, "[%s][T+%u.%03u] ", stamp, t / 1000, t % 1000);

    va_list args;
    va_start(args, format);
    vfprintf(f, format, args);
    va_end(args);

    fputc('\n', f);
    fclose(f);
}

static char UltraxionGuidKind(uint64 guid)
{
    if (IS_PLAYER_GUID(guid))
        return 'P';
    if (IS_PET_GUID(guid))
        return 'T';
    return 'C';
}

static uint32 UltraxionGuidLow(uint64 guid)
{
    return uint32(guid & UI64LIT(0xFFFFFFFF));
}

static std::string UltraxionAuraText(Aura const* aura)
{
    std::ostringstream s;
    uint64 caster = aura->GetCasterGUID();
    s << "spell=" << aura->GetId() << " stack=" << uint32(aura->GetStackAmount())
      << " caster=" << UltraxionGuidKind(caster) << UltraxionGuidLow(caster) << " eff[";
    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        if (AuraEffect const* eff = aura->GetEffect(i))
            s << uint32(i) << ":type" << uint32(eff->GetAuraType()) << "=" << eff->GetAmount() << " ";
    s << "]";
    return s.str();
}

static void UltraxionCollectAuras(Unit* unit, std::map<std::string, std::string>& out)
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
        out[key.str()] = UltraxionAuraText(aura);
    }
}

static void UltraxionDumpAuras(Unit* unit, char const* tag)
{
    std::map<std::string, std::string> now;
    UltraxionCollectAuras(unit, now);
    UltraxionLog("%s count=%u", tag, uint32(now.size()));
    for (std::map<std::string, std::string>::iterator itr = now.begin(); itr != now.end(); ++itr)
        UltraxionLog("   %s", itr->second.c_str());
}

struct UltraxionAtkInfo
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

    UltraxionAtkInfo() : damage(0), finalDamage(0), hits(0), biggest(0), spell(0), level(0), cls(0), low(0), ap(0.0f), kind('?') { }
};

static bool UltraxionAtkCmp(std::pair<uint64, UltraxionAtkInfo> const& a, std::pair<uint64, UltraxionAtkInfo> const& b)
{
    return a.second.damage > b.second.damage;
}

struct UltraxionFightLog
{
    std::map<uint64, UltraxionAtkInfo> atk;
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

    UltraxionFightLog() { Clear(); }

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

static void UltraxionLogFightStart(Creature* boss, UltraxionFightLog& fl, uint32 targetHealth)
{
    fl.Clear();
    fl.active = true;
    sUltraxionLogStart = getMSTime();
    fl.lastHealth = boss->GetHealth();

    UltraxionLog("==================================================================================");
    UltraxionLog("FIGHT_START boss entry=%u guid=%u instance=%u map=%u mode=%u", boss->GetEntry(), UltraxionGuidLow(boss->GetGUID()),
        boss->GetInstanceId(), boss->GetMapId(), boss->GetMap() ? uint32(boss->GetMap()->GetDifficulty()) : 0);
    UltraxionLog("FIGHT_START boss level=%u hp=%u max=%u targetMax=%u createHP=%u mod[base=%.0f basePct=%.4f totalVal=%.0f totalPct=%.4f]",
        uint32(boss->getLevel()), boss->GetHealth(), boss->GetMaxHealth(), targetHealth, boss->GetCreateHealth(),
        boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_PCT),
        boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT));

    UltraxionCollectAuras(boss, fl.knownAuras);
    UltraxionDumpAuras(boss, "BOSS_AURAS_AT_START");

    if (boss->GetMap())
    {
        Map::PlayerList const& players = boss->GetMap()->GetPlayers();
        UltraxionLog("PLAYERS in map: %u", uint32(players.getSize()));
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

            UltraxionLog("PLAYER %s class=%u level=%u hp=%u/%u alive=%u gm=%u auras: %s", player->GetName().c_str(),
                uint32(player->getClass()), uint32(player->getLevel()), player->GetHealth(), player->GetMaxHealth(),
                player->isAlive() ? 1 : 0, player->isGameMaster() ? 1 : 0, ids.str().c_str());
        }
    }
}

static void UltraxionLogFightEnd(Creature* boss, UltraxionFightLog& fl, char const* reason)
{
    if (fl.active)
        UltraxionLog("FIGHT_END reason=%s hp=%u/%u", reason, boss->GetHealth(), boss->GetMaxHealth());
    else
        UltraxionLog("%s (no fight active) hp=%u/%u", reason, boss->GetHealth(), boss->GetMaxHealth());

    fl.Clear();
    sUltraxionLogStart = 0;
}

static void UltraxionLogHit(Creature* boss, UltraxionFightLog& fl, Unit* attacker, uint32 raw, uint32 finalDamage)
{
    if (!fl.active)
        return;

    uint64 guid = attacker ? attacker->GetGUID() : 0;
    UltraxionAtkInfo& a = fl.atk[guid];
    if (a.name.empty())
    {
        if (attacker)
        {
            a.name = attacker->GetName();
            a.level = attacker->getLevel();
            a.cls = attacker->getClass();
            a.kind = UltraxionGuidKind(guid);
            a.low = UltraxionGuidLow(guid);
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
        UltraxionLog("HIT big: %s(%c%u) class=%u level=%u spell=%u raw=%u final=%u (%.2f%% of max) bossHP=%u/%u", a.name.c_str(), a.kind,
            a.low, a.cls, a.level, a.spell, raw, finalDamage, 100.0 * double(raw) / double(maxHealth), boss->GetHealth(), maxHealth);

        if (attacker && fl.aurasDumped.find(guid) == fl.aurasDumped.end())
        {
            fl.aurasDumped.insert(guid);
            std::map<std::string, std::string> auras;
            UltraxionCollectAuras(attacker, auras);
            UltraxionLog("   ATTACKER_AURAS of %s (%u):", a.name.c_str(), uint32(auras.size()));
            uint32 n = 0;
            for (std::map<std::string, std::string>::iterator itr = auras.begin(); itr != auras.end() && n < 50; ++itr, ++n)
                UltraxionLog("      %s", itr->second.c_str());
        }
    }
}

static void UltraxionLogSpellHit(Creature* /*boss*/, UltraxionFightLog& fl, Unit* caster, SpellInfo const* spell)
{
    if (!caster || !spell)
        return;

    fl.lastSpell[caster->GetGUID()] = spell->Id;

    if (fl.active && caster->GetTypeId() != TYPEID_PLAYER)
        UltraxionLog("SPELLHIT spell=%u by %s(%c%u)", spell->Id, caster->GetName().c_str(), UltraxionGuidKind(caster->GetGUID()),
            UltraxionGuidLow(caster->GetGUID()));
}

static void UltraxionLogUpdate(Creature* boss, UltraxionFightLog& fl, uint32 diff, uint32 phase)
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
        UltraxionCollectAuras(boss, now);

        for (std::map<std::string, std::string>::iterator itr = now.begin(); itr != now.end(); ++itr)
        {
            std::map<std::string, std::string>::iterator old = fl.knownAuras.find(itr->first);
            if (old == fl.knownAuras.end())
                UltraxionLog("AURA+ %s", itr->second.c_str());
            else if (old->second != itr->second)
                UltraxionLog("AURA~ %s   (was: %s)", itr->second.c_str(), old->second.c_str());
        }
        for (std::map<std::string, std::string>::iterator itr = fl.knownAuras.begin(); itr != fl.knownAuras.end(); ++itr)
            if (now.find(itr->first) == now.end())
                UltraxionLog("AURA- %s", itr->second.c_str());

        fl.knownAuras.swap(now);
    }

    // ---- full aura table every 10 seconds
    if (fl.fullAuraTimer > diff)
        fl.fullAuraTimer -= diff;
    else
    {
        fl.fullAuraTimer = 10000;
        UltraxionDumpAuras(boss, "AURAS_FULL");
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

    UltraxionLog("SNAP hp=%u/%u (%.2f%%) createHP=%u mod[base=%.0f basePct=%.4f totalVal=%.0f totalPct=%.4f] hpLost1s=%d | hits=%u dmgRaw=%u dmgFinal=%u biggest=%u | players=%u alive=%u | phase=%u stunned=%u casting=%u",
        hp, maxHp, maxHp ? 100.0 * double(hp) / double(maxHp) : 0.0, boss->GetCreateHealth(),
        boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, BASE_PCT),
        boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_VALUE), boss->GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT),
        lost, fl.hits, fl.rawDamage, fl.finalDamage, fl.biggest, players, alive, phase,
        boss->HasUnitState(UNIT_STATE_STUNNED) ? 1u : 0u, boss->HasUnitState(UNIT_STATE_CASTING) ? 1u : 0u);

    if (lost > 0 && uint32(lost) > fl.finalDamage + 1000)
        UltraxionLog("   WARNING: boss lost %d HP but only %u final damage went through DamageTaken (HP changed by something else)", lost, fl.finalDamage);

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

            UltraxionLog("   VENGEANCE %s class=%u maxHP=%u ap=%.0f eff[%s]", player->GetName().c_str(), uint32(player->getClass()),
                player->GetMaxHealth(), player->GetTotalAttackPowerValue(BASE_ATTACK), effs.str().c_str());
        }
    }

    std::vector<std::pair<uint64, UltraxionAtkInfo> > sorted(fl.atk.begin(), fl.atk.end());
    std::sort(sorted.begin(), sorted.end(), UltraxionAtkCmp);
    for (size_t i = 0; i < sorted.size() && i < 8; ++i)
    {
        UltraxionAtkInfo const& a = sorted[i].second;
        UltraxionLog("   ATK %s(%c%u) class=%u level=%u ap=%.0f dmgRaw=%u dmgFinal=%u hits=%u biggest=%u lastSpell=%u", a.name.c_str(), a.kind, a.low,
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
// Ultraxion never takes extra damage from any mechanic of this fight (Twilight Burst, Twilight Shift,
// Looming Darkness ... all hit the PLAYERS). Any aura on him that changes his health pool or his
// damage taken is neutralised here (effect amount set to 0):
//   * health effects (max health / health %)       : always neutralised
//   * damage-taken effects (all schools, melee, ranged) : neutralised unless a player or a player's pet
//                                                    applied them (normal raid debuffs stay)
// This is what removes the "buff/spell that makes him take 10x damage" from the very start of the
// fight, whatever the DBC / spell_dbc / creature_template_addon / SmartAI puts on him.
// GMs get a one-time notification with the spell id of every neutralised aura.
// ---------------------------------------------------------------------------------------------
static std::set<uint32> sUltraxionGuardReported;

static bool UltraxionIsPlayerSide(AuraEffect const* eff)
{
    uint64 guid = eff->GetCasterGUID();
    if (IS_PLAYER_GUID(guid) || IS_PET_GUID(guid))
        return true;

    if (Unit* caster = eff->GetCaster())
        if (caster->GetCharmerOrOwnerPlayerOrPlayerItself())
            return true;

    return false;
}

static void UltraxionReportGuard(Unit* boss, uint32 spellId)
{
    if (sUltraxionGuardReported.find(spellId) != sUltraxionGuardReported.end())
        return;
    sUltraxionGuardReported.insert(spellId);

    if (!boss->GetMap())
        return;

    Map::PlayerList const& players = boss->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* player = itr->getSource())
            if (player->isGameMaster())
                player->GetSession()->SendNotification("[Ultraxion guard] spell %u changed the boss HP/damage taken - neutralised", spellId);
}

static void UltraxionGuardBossAuras(Unit* boss)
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

            if (damageType && UltraxionIsPlayerSide(eff))
                continue;

            UltraxionReportGuard(boss, eff->GetId());
            UltraxionLog("GUARD neutralised spell=%u auraType=%u amount=%d caster=%c%u", eff->GetId(), uint32(eff->GetAuraType()), eff->GetAmount(),
                UltraxionGuidKind(eff->GetCasterGUID()), UltraxionGuidLow(eff->GetCasterGUID()));
            eff->ChangeAmount(0);
        }
    }
}

// A boss never damages itself: a periodic damage aura on the boss that was NOT applied by a player (or a
// player's pet) is removed. (Log of the first test: Watery Entrenchment landed on Hagara herself and
// drained 12 % of her max health every second.)
static void UltraxionGuardBossSelfDamage(Unit* boss)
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
            if (UltraxionIsPlayerSide(eff))
                continue;

            toRemove.insert(id);
        }

        for (std::set<uint32>::iterator r = toRemove.begin(); r != toRemove.end(); ++r)
        {
            UltraxionReportGuard(boss, *r);
            UltraxionLog("GUARD removed periodic damage aura spell=%u from the boss (the boss was damaging itself)", *r);
            boss->RemoveAurasDueToSpell(*r);
        }
    }
}

// Vengeance (76691) of the tanks: in the first log the tanks' damage became ~40x higher exactly when they
// got this aura. Percent attack-power effects are neutralised and the flat attack power is limited to
// 10 % of the player's max health (retail cap) but never more than ULTRAXION_VENGEANCE_MAX_AP.
static uint32 const ULTRAXION_VENGEANCE_MAX_AP = 50000;

static void UltraxionGuardPlayerVengeance(Creature* boss)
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

        uint32 cap = std::min<uint32>(player->CountPctFromMaxHealth(10), ULTRAXION_VENGEANCE_MAX_AP);

        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            AuraEffect* eff = aura->GetEffect(i);
            if (!eff || eff->GetAmount() == 0)
                continue;

            AuraType type = eff->GetAuraType();
            if (type == SPELL_AURA_MOD_ATTACK_POWER_PCT || type == SPELL_AURA_MOD_RANGED_ATTACK_POWER_PCT)
            {
                UltraxionLog("GUARD Vengeance of %s: percent attack power effect %u (type %u) amount %d -> 0", player->GetName().c_str(), uint32(i),
                    uint32(type), eff->GetAmount());
                eff->ChangeAmount(0);
            }
            else if ((type == SPELL_AURA_MOD_ATTACK_POWER || type == SPELL_AURA_MOD_RANGED_ATTACK_POWER) && eff->GetAmount() > int32(cap))
            {
                UltraxionLog("GUARD Vengeance of %s: attack power effect %u amount %d -> %u (cap)", player->GetName().c_str(), uint32(i), eff->GetAmount(), cap);
                eff->ChangeAmount(int32(cap));
            }
        }
    }
}

// ---------------------------------------------------------------------------------------------
// HEROIC TWILIGHT SPELLS
// In heroic (10H / 25H) the core replaces Ultraxion's Twilight spells by their heroic-only versions
// (spelldifficulty table) and the WoW client gives an error when they are cast. While this switch is on,
// the heroic modes use the SAME Twilight spells as normal mode (Hour of Twilight, Twilight Shift,
// Twilight Instability, Twilight Burst, Twilight Eruption). 10N and 25N are not touched.
// Set it to false to go back to the heroic-only spells.
// ---------------------------------------------------------------------------------------------
static bool const ULTRAXION_NORMAL_TWILIGHT_IN_HEROIC = true;

static void UltraxionUseNormalTwilightInHeroic()
{
    static bool done = false;
    if (done || !ULTRAXION_NORMAL_TWILIGHT_IN_HEROIC)
        return;
    done = true;

    static uint32 const spells[] =
    {
        106371,     // Hour of Twilight
        106388,     // Twilight Eruption
        106368,     // Twilight Shift
        106369,     // Twilight Shift (area)
        109176,     // Twilight Instability
        106374,     // Twilight Instability (area)
        106375,     // Twilight Instability (damage)
        106415,     // Twilight Burst
        103327,     // Hour of Twilight (damage)
        106174,     // Hour of Twilight (heroic will)
        106370,     // Hour of Twilight (achievement)
        106389,     // Hour of Twilight
        105927      // Faded Into Twilight
    };

    for (uint8 i = 0; i < sizeof(spells) / sizeof(spells[0]); ++i)
    {
        uint32 difficultyId = sSpellMgr->GetSpellDifficultyId(spells[i]);
        if (!difficultyId)
            continue;

        SpellDifficultyEntry const* entry = sSpellDifficultyStore.LookupEntry(difficultyId);
        if (!entry)
            continue;

        SpellDifficultyEntry* e = const_cast<SpellDifficultyEntry*>(entry);
        UltraxionLog("TWILIGHT heroic variants of spell %u (10H %d, 25H %d) replaced by the normal spell", spells[i], e->SpellID[2], e->SpellID[3]);
        e->SpellID[2] = int32(spells[i]);       // 10 man heroic
        e->SpellID[3] = int32(spells[i]);       // 25 man heroic
    }
}

// Hour of Twilight: a hit can never take more than this % of the victim's max health
static uint32 const HOUR_OF_TWILIGHT_MAX_HEALTH_PCT = 35;

// Twilight Breath used by the Twilight Assaulters (same spell the SmartAI of entry 56249 uses)
static uint32 const SPELL_TWILIGHT_BREATH_GAUNTLET = 105858;

// display id of the Twilight Assaulter (twilight drake) used by the Ultraxion gauntlet adds
static uint32 const ULTRAXION_GAUNTLET_DISPLAY = 39346;

// Players who left the boss phase (portal spells, Twilight Shift, ...) must never be hit by
// the Twilight spells of Ultraxion: only units that share a phase with the caster are valid.
static bool UltraxionSamePhase(WorldObject const* caster, WorldObject const* target)
{
    if (!caster || !target)
        return false;

    // Ultraxion himself sits in phase 17; players that were moved out of every phase
    // the boss lives in are "outside" the encounter.
    return (caster->GetPhaseMask() & target->GetPhaseMask()) != 0;
}

// ---------------------------------------------------------------------------------------------
//  Heroic Will protection
//  A player who pressed Heroic Will is OUT of the Twilight Realm for 5 seconds and must not be hit
//  by Hour of Twilight / Twilight Instability / Twilight Burst. The server removes the Heroic Will
//  aura (spell 106174) in the same moment the damage is calculated, so the plain "has the aura"
//  check missed those players. The boss therefore remembers every player that had Heroic Will
//  during the last few seconds (it checks on every update, also while casting Hour of Twilight).
// ---------------------------------------------------------------------------------------------
static std::map<uint64, uint32> sUltraxionHeroicWill;          // guid -> time (ms) last seen with Heroic Will
static uint32 const ULTRAXION_HEROIC_WILL_GRACE = 3000;         // ms of protection after it faded

static bool UltraxionIsShielded(Unit const* unit)
{
    if (!unit)
        return false;

    if (unit->HasAura(SPELL_HEROIC_WILL))
        return true;

    std::map<uint64, uint32>::const_iterator itr = sUltraxionHeroicWill.find(unit->GetGUID());
    if (itr == sUltraxionHeroicWill.end())
        return false;

    return getMSTimeDiff(itr->second, getMSTime()) <= ULTRAXION_HEROIC_WILL_GRACE;
}

// removes every unit that is currently out of the Twilight Realm because of Heroic Will
class UltraxionShieldedCheck
{
public:
    bool operator()(WorldObject* target) const
    {
        if (!target || !target->ToUnit())
            return true;

        return UltraxionIsShielded(target->ToUnit());
    }
};

// Ultraxion hovers high above the ledge: horizontal distance is what counts for "in melee reach"
static float const ULTRAXION_MELEE_REACH_2D = 20.0f;
// seconds with nobody in reach before Twilight Burst starts (it then hits every second)
static uint32 const ULTRAXION_BURST_GRACE_SECONDS = 6;

// removes every target that is not in the caster's phase (used by the spell scripts)
class UltraxionOutOfPhaseCheck
{
public:
    UltraxionOutOfPhaseCheck(WorldObject const* caster) : _caster(caster) { }

    bool operator()(WorldObject* target) const
    {
        return !UltraxionSamePhase(_caster, target);
    }

private:
    WorldObject const* _caster;
};

class boss_ultraxion : public CreatureScript
{
public:
	boss_ultraxion() : CreatureScript("boss_ultraxion")
	{}

	CreatureAI* GetAI(Creature* pCreature) const
	{
		return new boss_ultraxionAI(pCreature);
	}

	struct boss_ultraxionAI : public BossAI
	{
		boss_ultraxionAI(Creature* pCreature) : BossAI(pCreature, BOSS_ULTRAXION)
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
			me->SetReactState(REACT_DEFENSIVE);
            unstableCount = 0;
            phase = 0;
            noMeleeSeconds = 0;
            guardTimer = 250;
            lastHealth = 0;
            UltraxionUseNormalTwilightInHeroic();
		}

		void InitializeAI()
		{
            // Do not dereference/cast the map until the creature is attached to one.
            if (!instance || !me->GetMap())
                me->IsAIEnabled = false;
            else if (!me->isDead())
                Reset();
		}

		void Reset()
		{
			UltraxionLog("RESET boss (hp=%u/%u)", me->GetHealth(), me->GetMaxHealth());
			// already killed (saved lockout): never reset the state back to NOT_STARTED
			if (instance && instance->GetBossState(BOSS_ULTRAXION) == DONE)
			{
				events.Reset();
				phase = 0;
				me->SetVisible(false);
				me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
				me->SetReactState(REACT_PASSIVE);
				return;
			}
			_Reset();
			events.Reset();
            phase = 0;
            me->SetVisible(false);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            me->SetSpeed(MOVE_FLIGHT, 2.5f);
			me->SetPhaseMask(17, true);
			me->SetCanFly(true);
            me->SetHover(true);
            me->SetReactState(REACT_PASSIVE);
			instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

			RemoveEncounterAuras();
			DeleteGameObjects(GO_GIFT_OF_LIFE);
			DeleteGameObjects(GO_ESSENCE_OF_DREAMS);
			DeleteGameObjects(GO_SOURCE_OF_MAGIC);

			me->setActive(true);

			unstableCount = 0;
			noMeleeSeconds = 0;
			ClearHeroicWillImmunity();
			sUltraxionHeroicWill.clear();
			ApplyBossHealth();
		}

		void AttackStart(Unit* victim)
		{
            if (!victim || phase)
                return;

            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_ATTACKABLE_1 |
                UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
            me->SetReactState(REACT_AGGRESSIVE);

            if (me->Attack(victim, true))
                DoStartNoMovement(victim);
		}

		void IsSummonedBy(Unit* /*owner*/)
		{
			me->SetVisible(false);
			me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
            me->SetCanFly(true);
            me->SetHover(true);
            me->SetReactState(REACT_PASSIVE);

			unstableCount = 0;
			phase = 1;

			RemoveEncounterAuras();
			DeleteGameObjects(GO_GIFT_OF_LIFE);
			DeleteGameObjects(GO_ESSENCE_OF_DREAMS);
			DeleteGameObjects(GO_SOURCE_OF_MAGIC);

			events.ScheduleEvent(EVENT_CHARGING_UP, 1000);
		}

		void SetFly(bool command = false)
		{
			if (command)
			{
				me->HandleEmoteCommand(EMOTE_ONESHOT_FLY_SIT_GROUND_UP);
				me->SetCanFly(true);
			}
			else
			{
				me->SetCanFly(false);
			}
		}

		void EnterCombat(Unit* who)
		{
			Talk(SAY_AGGRO);

			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ULTRAXION_ACHIEVEMENT_AURA);
			RemoveEncounterAuras();
			DeleteGameObjects(GO_GIFT_OF_LIFE);
			DeleteGameObjects(GO_ESSENCE_OF_DREAMS);
			DeleteGameObjects(GO_SOURCE_OF_MAGIC);

			unstableCount = 0;
			phase = 0;
			noMeleeSeconds = 0;
			sUltraxionHeroicWill.clear();
			ApplyBossHealth();
			UltraxionLogFightStart(me, fl, TargetHealth());

			DoCastAOE(SPELL_TWILIGHT_SHIFT_AOE, true);
			DoCastAOE(SPELL_HEROIC_WILL_AOE, true);
			DoCastAOE(SPELL_LAST_DEFENDER_OF_AZEROTH_DUMMY, true);

			events.ScheduleEvent(EVENT_UNSTABLE_MONSTROSITY, 1000);
			events.ScheduleEvent(EVENT_HOUR_OF_TWILIGHT, 45000);
			events.ScheduleEvent(EVENT_CHECK_TARGET, 1000);
			events.ScheduleEvent(EVENT_LIGHT, 4000);
			events.ScheduleEvent(EVENT_THRALL, 10000);
			events.ScheduleEvent(EVENT_ALEXTRASZA, 90000);
			events.ScheduleEvent(EVENT_YSERA, 150000);
			events.ScheduleEvent(EVENT_KALECGOS, 210000);
			events.ScheduleEvent(EVENT_NOZDORMU, 5 * MINUTE * IN_MILLISECONDS);

			DoZoneInCombat();
			instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
			instance->SetBossState(BOSS_ULTRAXION, IN_PROGRESS);
		}

		bool AllowAchieve()
		{
			Map::PlayerList const &playerList = instance->instance->GetPlayers();
			if (!playerList.isEmpty())
			{
				for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
				if (Player* pPlayer = itr->getSource())
				{
					if (Aura const* aur = pPlayer->GetAura(SPELL_ULTRAXION_ACHIEVEMENT_AURA))
					if (aur->GetStackAmount() > 1)
						return false;
				}
			}
			return true;
		}

		void DoAction(const int32 action)
		{
			if (action == ACTION_TWILIGHT_ERUPTION)
			{
				// Next EVENT_UNSTABLE_MONSTROSITY tick increments this to 7 = eruption
				unstableCount = 6;
				events.RescheduleEvent(EVENT_UNSTABLE_MONSTROSITY, 1000);
			}
		}

		void JustDied(Unit* killer)
		{
			UltraxionLogFightEnd(me, fl, "DIED");
			_JustDied();
			ClearHeroicWillImmunity();
			sUltraxionHeroicWill.clear();
			// explicit kill + save (Hagara/Ultraxion used to rely on _JustDied only and were not saved)
			instance->SetBossState(BOSS_ULTRAXION, DONE);
			instance->SaveToDB();
            instance->SetBossState(DATA_TRALL_VS_ULTRAXION, DONE);

			instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

			Talk(SAY_DEATH);

			RemoveEncounterAuras();
			DeleteGameObjects(GO_GIFT_OF_LIFE);
			DeleteGameObjects(GO_ESSENCE_OF_DREAMS);
			DeleteGameObjects(GO_SOURCE_OF_MAGIC);
            // Lesser Cache of the Aspects: Ultraxion's own chest (loot: see the SQL file).
            // The chest is created by Ultraxion himself (a chest of a gameobject does not depend on its
            // creator), it is visible in EVERY phase (Ultraxion lives in phase 17, the raid may be in the
            // twilight phase) and it is created exactly once per kill.
            {
                uint32 cacheEntry = RAID_MODE(GO_ULTRAXION_LOOT_10N, GO_ULTRAXION_LOOT_25N, GO_ULTRAXION_LOOT_10H, GO_ULTRAXION_LOOT_25H);
                if (GameObject* cache = me->SummonGameObject(cacheEntry, -1753.63f, -2370.01f, 340.845f, 0.0f, 0.0f, 0.0f, -0.66913f, 0.743145f, 100000))
                {
                    cache->SetPhaseMask(PHASEMASK_ANYWHERE, true);
                    // IMPORTANT: a gameobject summoned by a unit is owned by it and is deleted together with
                    // it (Unit::RemoveAllGameObjects). Ultraxion despawns 3 s after death, which used to
                    // remove the chest too. Release the ownership (without deleting) so the chest stays.
                    me->RemoveGameObject(cache, false);
                }
                else
                    UltraxionLog("LOOT chest %u could not be created (gameobject_template missing?)", cacheEntry);
            }

			if (Creature* pThrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f))
			{
				pThrall->InterruptNonMeleeSpells(true);
				pThrall->RemoveAllAuras();
				pThrall->AI()->DoAction(1); // ACTION_ULTRAXION_WIN
			}
			if (Creature* pYsera = me->FindNearestCreature(NPC_YSERA_THE_AWAKENED, 300.0f))
			{
				pYsera->InterruptNonMeleeSpells(true);
				pYsera->RemoveAllAuras();
			}
			if (Creature* pAlextrasza = me->FindNearestCreature(NPC_ALEXTRASZA_THE_LIFE_BINDER, 300.0f))
			{
				pAlextrasza->InterruptNonMeleeSpells(true);
				pAlextrasza->RemoveAllAuras();
			}
			if (Creature* pNozdormu = me->FindNearestCreature(NPC_NOZDORMU_THE_TIMELESS_ONE, 300.0f))
			{
				pNozdormu->InterruptNonMeleeSpells(true);
				pNozdormu->RemoveAllAuras();
			}
			if (Creature* pKalecgos = me->FindNearestCreature(NPC_KALECGOS, 300.0f))
			{
				pKalecgos->InterruptNonMeleeSpells(true);
				pKalecgos->RemoveAllAuras();
			}

            // The instance script creates the Skyfire portal when this encounter
            // is marked DONE. Do not create the Wyrmrest-base or Eye portals here.
			me->DespawnOrUnsummon(3000);
		}

		void KilledUnit(Unit* victim)
		{
			if (victim && victim->GetTypeId() == TYPEID_PLAYER)
				Talk(SAY_KILL);
		}

		void UpdateAI(const uint32 diff)
		{
			if (!UpdateVictim() && !phase)
				return;

			UpdateBossGuard(diff);
			UltraxionLogUpdate(me, fl, diff, uint32(phase));

			if (!phase)
				TrackHeroicWill();      // must also run while Hour of Twilight is being cast

			events.Update(diff);

			if (me->HasUnitState(UNIT_STATE_CASTING))
				return;

			if (uint32 eventId = events.ExecuteEvent())
			{
				if (fl.active)
					UltraxionLog("EVENT %u (phase %u, unstableCount %u) hp=%u/%u", eventId, uint32(phase), uint32(unstableCount), me->GetHealth(), me->GetMaxHealth());
				switch (eventId)
				{
				case EVENT_CHARGING_UP:
					if (Creature* pThrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f))
						pThrall->CastSpell(pThrall, SPELL_WARD_OF_EARTH);
					if (Creature* pYsera = me->FindNearestCreature(NPC_YSERA_THE_AWAKENED, 300.0f))
						pYsera->CastSpell(pYsera, SPELL_WARD_OF_DREAMS);
					if (Creature* pAlextrasza = me->FindNearestCreature(NPC_ALEXTRASZA_THE_LIFE_BINDER, 300.0f))
						pAlextrasza->CastSpell(pAlextrasza, SPELL_WARD_OF_LIFE);
					if (Creature* pNozdormu = me->FindNearestCreature(NPC_NOZDORMU_THE_TIMELESS_ONE, 300.0f))
						pNozdormu->CastSpell(pNozdormu, SPELL_WARD_OF_TIME);
					if (Creature* pKalecgos = me->FindNearestCreature(NPC_KALECGOS, 300.0f))
						pKalecgos->CastSpell(pKalecgos, SPELL_WARD_OF_MAGIC);
					events.ScheduleEvent(EVENT_YSERA_TALK, 5000);
					break;
				case EVENT_YSERA_TALK:
					if (Creature* pYsera = me->FindNearestCreature(NPC_YSERA_THE_AWAKENED, 300.0f))
						pYsera->AI()->Talk(0); // SAY_PRE_ULTRAXION
					events.ScheduleEvent(EVENT_MOVE, 7000);
					break;
				case EVENT_MOVE:
				{
								   me->SetVisible(true);
								   me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_ATTACKABLE_1 | UNIT_FLAG_NOT_SELECTABLE);
								   me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
								   me->SetSpeed(MOVE_FLIGHT, 1.0f);
								   Talk(SAY_INTRO_1);
								   events.ScheduleEvent(EVENT_TALK_1, 13000);
								   break;
				}
				case EVENT_TALK_1:
					Talk(SAY_INTRO_2);
					events.ScheduleEvent(EVENT_END_TALK, 10000);
					break;
				case EVENT_END_TALK:
                    // The RP is over: make Ultraxion fully targetable by melee and ranged players.
                    phase = 0;
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_ATTACKABLE_1 |
                        UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->SetCanFly(true);
                    me->SetHover(true);
                    break;
				case EVENT_CHECK_TARGET:
					// Twilight Burst: only if NOBODY is in reach of his claws. A short grace period
					// avoids false alarms (knock-backs, tank swaps, Heroic Will). Then it hits every second.
					if (!phase)
					{
						if (HasPlayerInMeleeReach())
							noMeleeSeconds = 0;
						else
						{
							++noMeleeSeconds;
							if (noMeleeSeconds > ULTRAXION_BURST_GRACE_SECONDS)
								CastTwilightBurst();
						}
					}
					events.ScheduleEvent(EVENT_CHECK_TARGET, 1000);
					break;
				case EVENT_LIGHT:
					if (noMeleeSeconds > 0)
						DoCastAOE(SPELL_LIGHT);
					events.ScheduleEvent(EVENT_LIGHT, 4000);
					break;
				case EVENT_FADING_LIGHT:
				{
					// Fading Light: current tank + 1 DPS (10 man) / 3 DPS (25 man) / more on heroic (the spell
					// script picks the DPS targets). Cast twice between two Hours of Twilight.
					bool alreadyActive = false;
					Map::PlayerList const& fl = me->GetMap()->GetPlayers();
					for (Map::PlayerList::const_iterator itr = fl.begin(); itr != fl.end(); ++itr)
						if (Player* p = itr->getSource())
							if (p->HasAura(SPELL_FADING_LIGHT_1))
								alreadyActive = true;

					if (!alreadyActive)
					{
						if (Unit* tank = me->GetVictim())
							DoCast(tank, SPELL_FADING_LIGHT_1, true);
						events.ScheduleEvent(EVENT_FADING_LIGHT_CHECK, 700);
					}
					break;
				}
				case EVENT_FADING_LIGHT_CHECK:
				{
					// if the tank spell did not chain into the DPS part, cast it here
					uint32 debuffed = 0;
					Map::PlayerList const& fl2 = me->GetMap()->GetPlayers();
					for (Map::PlayerList::const_iterator itr = fl2.begin(); itr != fl2.end(); ++itr)
						if (Player* p = itr->getSource())
							if (p->HasAura(SPELL_FADING_LIGHT_1))
								++debuffed;

					if (debuffed <= 1)
						DoCastAOE(SPELL_FADING_LIGHT_AOE_1, true);
					break;
				}
				case EVENT_THRALL:
					if (Creature* pThrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f))
					{
						pThrall->AI()->Talk(0); // SAY_ULTRAXION
						pThrall->CastSpell(pThrall, SPELL_LAST_DEFENDER_OF_AZEROTH, true);
					}
					break;
				case EVENT_ALEXTRASZA:
					if (Creature* pAlextrasza = me->FindNearestCreature(NPC_ALEXTRASZA_THE_LIFE_BINDER, 300.0f))
					{
						pAlextrasza->AI()->Talk(1); // SAY_ULTRAXION
						pAlextrasza->CastSpell(pAlextrasza, SPELL_GIFT_OF_LIVE_1, true);
					}
					break;
				case EVENT_YSERA:
					if (Creature* pYsera = me->FindNearestCreature(NPC_YSERA_THE_AWAKENED, 300.0f))
					{
						pYsera->AI()->Talk(1); // SAY_ULTRAXION
						pYsera->CastSpell(pYsera, SPELL_ESSENCE_OF_DREAMS_1, true);
					}
					break;
				case EVENT_KALECGOS:
					if (Creature* pKalecgos = me->FindNearestCreature(NPC_KALECGOS, 300.0f))
					{
						pKalecgos->AI()->Talk(0); // SAY_ULTRAXION
						pKalecgos->CastSpell(pKalecgos, SPELL_SOURCE_OF_MAGIC_1, true);
					}
					break;
				case EVENT_NOZDORMU:
					if (Creature* pNozdormu = me->FindNearestCreature(NPC_NOZDORMU_THE_TIMELESS_ONE, 300.0f))
					{
						pNozdormu->AI()->Talk(0); // SAY_ULTRAXION
						pNozdormu->CastSpell(pNozdormu, SPELL_TIMELOOP, true);
					}
					break;
				case EVENT_UNSTABLE_MONSTROSITY:
					unstableCount++;
					switch (unstableCount)
					{
					case 1:
						DoCast(me, SPELL_UNSTABLE_MONSTROSITY_1, true);
						break;
					case 2:
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_1);
						DoCast(me, SPELL_UNSTABLE_MONSTROSITY_2, true);
						break;
					case 3:
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_2);
						DoCast(me, SPELL_UNSTABLE_MONSTROSITY_3, true);
						break;
					case 4:
						Talk(SAY_UNSTABLE);
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_3);
						DoCast(me, SPELL_UNSTABLE_MONSTROSITY_4, true);
						break;
					case 5:
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_4);
						DoCast(me, SPELL_UNSTABLE_MONSTROSITY_5, true);
						break;
					case 6:
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_5);
						DoCast(me, SPELL_UNSTABLE_MONSTROSITY_6, true);
						break;
					case 7:
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_6);
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_5);
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_4);
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_3);
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_2);
						me->RemoveAura(SPELL_UNSTABLE_MONSTROSITY_1);
						break;
					default:
						break;
					}
					// Stages 1-6 at 0:00 .. 5:00 (one per minute), Twilight Eruption at 6:00
					if (unstableCount >= 7)
					{
						Talk(SAY_BERSERK);
						DoCast(me, SPELL_TWILIGHT_ERUPTION);
					}
					else
						events.ScheduleEvent(EVENT_UNSTABLE_MONSTROSITY, MINUTE * IN_MILLISECONDS);
					break;
				case EVENT_HOUR_OF_TWILIGHT:
					Talk(SAY_TWILIGHT);
					DoCast(SPELL_HOUR_OF_TWILIGHT);
					events.ScheduleEvent(EVENT_HOUR_OF_TWILIGHT, 45000);
					// Fading Light starts after the first Hour of Twilight and is used twice per 45 s
					events.ScheduleEvent(EVENT_FADING_LIGHT, 15000);
					events.ScheduleEvent(EVENT_FADING_LIGHT, 30000);
					break;
				default:
					break;
				}
			}

			UltraxionMelee();
		}

		// every hit is applied as the core calculated it; only hits above ULTRAXION_ANOMALY_HIT_PCT of his
		// max health (bug-inflated hits) are cut down to that value
		void DamageTaken(Unit* attacker, uint32& damage)
		{
			uint32 raw = damage;

			if (ULTRAXION_ANOMALY_HIT_PCT > 0.0f)
			{
				uint32 maxHit = uint32(float(me->GetMaxHealth()) * ULTRAXION_ANOMALY_HIT_PCT / 100.0f);
				if (maxHit && damage > maxHit)
					damage = maxHit;
			}

			UltraxionLogHit(me, fl, attacker, raw, damage);
		}

		void SpellHit(Unit* caster, SpellInfo const* spell)
		{
			UltraxionLogSpellHit(me, fl, caster, spell);
		}

		void SpellHitTarget(Unit* target, SpellInfo const* spell)
		{
			if (fl.active && target && spell)
				UltraxionLog("CAST boss spell=%u -> %s(%c%u)", spell->Id, target->GetName().c_str(), UltraxionGuidKind(target->GetGUID()),
					UltraxionGuidLow(target->GetGUID()));
		}

		void EnterEvadeMode()
		{
			UltraxionLogFightEnd(me, fl, "EVADE");
			BossAI::EnterEvadeMode();
		}

	private:

		uint8 unstableCount;
		uint8 phase;
		uint32 noMeleeSeconds;
		uint32 guardTimer;
		uint32 lastHealth;
		UltraxionFightLog fl;

		// ------------------------------------------------------------------------------------
		// Boss health from the table above (same method the core uses in Creature::SelectLevel:
		// create health + UNIT_MOD_HEALTH base value + max health + health).
		// UpdateBossGuard() runs 4x per second: it neutralises any aura that changes the health pool /
		// damage taken and, if the max health was recalculated anyway, puts it back WITHOUT changing the
		// damage that was already dealt (no HP jumps up or down). DamageTaken is not overridden: every
		// hit is applied exactly as the core calculated it.
		// ------------------------------------------------------------------------------------
		uint32 TargetHealth()
		{
			uint32 index = 0;
			switch (me->GetMap()->GetDifficulty())
			{
				case RAID_DIFFICULTY_25MAN_NORMAL: index = 1; break;
				case RAID_DIFFICULTY_10MAN_HEROIC: index = 2; break;
				case RAID_DIFFICULTY_25MAN_HEROIC: index = 3; break;
				default: index = 0; break;
			}
			return uint32(float(ULTRAXION_HEALTH[index]) * ULTRAXION_HEALTH_SCALE);
		}

		void ApplyBossHealth()
		{
			uint32 hp = TargetHealth();

			UltraxionGuardBossAuras(me);
			UltraxionGuardBossSelfDamage(me);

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
			UltraxionLog("HPAPPLY target=%u -> hp=%u/%u", hp, me->GetHealth(), me->GetMaxHealth());
		}

		void UpdateBossGuard(uint32 diff)
		{
			if (guardTimer > diff)
			{
				guardTimer -= diff;
				return;
			}
			guardTimer = 250;

			UltraxionGuardBossAuras(me);
			UltraxionGuardBossSelfDamage(me);
			UltraxionGuardPlayerVengeance(me);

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
			UltraxionLog("HPRESTORE max was %u (target %u) hp=%u lastHp=%u mod[base=%.0f basePct=%.4f totalVal=%.0f totalPct=%.4f]", me->GetMaxHealth(), hp, current, lastHealth,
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

		// true if at least one player is in reach of Ultraxion's claws (horizontal distance, he hovers)
		bool HasPlayerInMeleeReach()
		{
			Map::PlayerList const& players = me->GetMap()->GetPlayers();
			for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
			{
				Player* player = itr->getSource();
				if (!player || !player->isAlive() || player->isGameMaster())
					continue;

				if (!UltraxionSamePhase(me, player) || UltraxionIsShielded(player))
					continue;

				if (me->IsWithinMeleeRange(player) || me->GetDistance2d(player) <= ULTRAXION_MELEE_REACH_2D)
					return true;
			}
			return false;
		}

		// players that carry the "Heroic Will immunity" flag set by this boss
		std::set<uint64> hwImmune;

		// removes the temporary immunity from everybody (reset, wipe, death)
		void ClearHeroicWillImmunity()
		{
			for (std::set<uint64>::iterator itr = hwImmune.begin(); itr != hwImmune.end(); ++itr)
				if (Player* player = ObjectAccessor::FindPlayer(*itr))
					player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
			hwImmune.clear();
		}

		// Remembers who is out of the Twilight Realm because of Heroic Will AND makes those players
		// untargetable for the boss while it lasts (+ a short grace time). Hour of Twilight is an area
		// spell of the boss: a player with UNIT_FLAG_IMMUNE_TO_NPC is simply not chosen as a target,
		// in every difficulty and independent of which spell id the DBC chain uses.
		void TrackHeroicWill()
		{
			uint32 now = getMSTime();
			Map::PlayerList const& players = me->GetMap()->GetPlayers();
			for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
			{
				Player* player = itr->getSource();
				if (!player)
					continue;

				uint64 guid = player->GetGUID();

				if (player->HasAura(SPELL_HEROIC_WILL))
					sUltraxionHeroicWill[guid] = now;

				bool shielded = player->isAlive() && UltraxionIsShielded(player);
				bool flagged = hwImmune.find(guid) != hwImmune.end();

				if (shielded && !flagged)
				{
					player->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
					hwImmune.insert(guid);
				}
				else if (!shielded && flagged)
				{
					player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_NPC);
					hwImmune.erase(guid);
				}
			}
		}

		// the melee swing also works while he hovers above the tank
		void UltraxionMelee()
		{
			Unit* victim = me->GetVictim();
			if (!victim || me->HasUnitState(UNIT_STATE_CASTING) || !me->isAttackReady())
				return;

			if (me->IsWithinMeleeRange(victim) || me->GetDistance2d(victim) <= ULTRAXION_MELEE_REACH_2D)
			{
				me->AttackerStateUpdate(victim);
				me->resetAttackTimer();
			}
		}

		// Casting spell 106415 (Twilight Burst) makes EVERY client in the raid crash
		// ("WoW error") - the spell's client-side visual/DBC data is broken on this
		// client. Nothing server-side can repair that, so in safe mode the server no
		// longer sends the spell packet and applies the damage directly instead.
		// Set ULTRAXION_SAFE_TWILIGHT_BURST to false to go back to the real spell
		// (only do that after patching the client data).
		void CastTwilightBurst()
		{
			if (!ULTRAXION_SAFE_TWILIGHT_BURST)
			{
				DoCastAOE(SPELL_TWILIGHT_BURST);
				return;
			}

			Map::PlayerList const& players = me->GetMap()->GetPlayers();
			for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
			{
				Player* player = itr->getSource();
				if (!player || !player->isAlive())
					continue;

				// players that are out of the boss phase (portal spell) are not hit
				if (!UltraxionSamePhase(me, player))
					continue;

				// same rule as Hour of Twilight: players with Heroic Will are not hit
				if (UltraxionIsShielded(player))
					continue;

				uint32 damage = player->CountPctFromMaxHealth(TWILIGHT_BURST_HEALTH_PCT);
				me->DealDamage(player, damage, NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, NULL, false);
			}
		}

		void DespawnCreatures(uint32 entry)
		{
			std::list<Creature*> creatures;
			GetCreatureListWithEntryInGrid(creatures, me, entry, 1000.0f);

			if (creatures.empty())
				return;

			for (std::list<Creature*>::iterator iter = creatures.begin(); iter != creatures.end(); ++iter)
				(*iter)->DespawnOrUnsummon();
		}

		void DeleteGameObjects(uint32 entry)
		{
			std::list<GameObject*> gameobjects;
			me->GetGameObjectListWithEntryInGrid(gameobjects, entry, 300.0f);
			if (!gameobjects.empty())
			for (std::list<GameObject*>::iterator itr = gameobjects.begin(); itr != gameobjects.end(); ++itr)
				(*itr)->Delete();
		}

		void RemoveEncounterAuras()
		{
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TWILIGHT_SHIFT);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_HEROIC_WILL_AOE);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GIFT_OF_LIVE_AURA);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_ESSENCE_OF_DREAMS_AURA);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SOURCE_OF_MAGIC_AURA);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TIMELOOP);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LAST_DEFENDER_OF_AZEROTH_DK);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR);
		}
	};
};

class npc_trall_vs_ultraxion : public CreatureScript
{
public:
    npc_trall_vs_ultraxion() : CreatureScript("npc_trall_vs_ultraxion") { }

    struct npc_trall_vs_ultraxionAI : public ScriptedAI
    {
        npc_trall_vs_ultraxionAI(Creature* creature) : ScriptedAI(creature), instance(creature->GetInstanceScript()),
            spawnedCount(0), requiredCount(0), eventStarted(false), bossSummoned(false) { }

        void Reset()
        {
            events.Reset();
            spawnedCount = 0;
            requiredCount = 0;
            eventStarted = false;
            bossSummoned = false;
        }

        void DoAction(const int32 action)
        {
            if (action == ACTION_RESET_ULTRAXION_GAUNTLET)
            {
                events.Reset();
                spawnedCount = 0;
                requiredCount = 0;
                eventStarted = false;
                bossSummoned = false;
                return;
            }

            if (action == ACTION_START_ULTRAXION_GAUNTLET)
            {
                if (eventStarted || bossSummoned || !instance)
                    return;

                eventStarted = true;
                spawnedCount = 0;
                requiredCount = me->GetMap()->IsHeroic() ? 5 : 15;
                instance->SetData(DATA_ULTRAXION_GAUNTLET_KILLS, 0);

                // Remove stale/pre-placed copies. The event owns its own controlled wave set.
                std::list<Creature*> staleAdds;
                GetCreatureListWithEntryInGrid(staleAdds, me, NPC_ULTRAXION_GAUNTLET, 300.0f);
                for (std::list<Creature*>::iterator itr = staleAdds.begin(); itr != staleAdds.end(); ++itr)
                    (*itr)->DespawnOrUnsummon();

                events.Reset();
                events.ScheduleEvent(EVENT_GAUNTLET_SPAWN, 1000);
                return;
            }

            if (action == ACTION_ULTRAXION_GAUNTLET_COMPLETE && eventStarted && !bossSummoned)
            {
                bossSummoned = true;
                events.CancelEvent(EVENT_GAUNTLET_SPAWN);
                events.ScheduleEvent(EVENT_GAUNTLET_SUMMON_BOSS, 5000);
            }
        }

        void UpdateAI(const uint32 diff)
        {
            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_GAUNTLET_SPAWN:
                    {
                        if (!eventStarted || bossSummoned || spawnedCount >= requiredCount)
                            break;

                        // Waves of 3 Twilight Assaulters. They appear high above the summit, side by
                        // side in parallel lanes (on the side where Ultraxion hovers) and dive at the raid.
                        uint8 batch = 3;
                        if (requiredCount - spawnedCount < batch)
                            batch = uint8(requiredCount - spawnedCount);

                        float dirX = UltraxionSpawnX - me->GetPositionX();
                        float dirY = UltraxionSpawnY - me->GetPositionY();
                        float len = sqrt(dirX * dirX + dirY * dirY);
                        if (len < 1.0f)
                        {
                            dirX = 1.0f;
                            dirY = 0.0f;
                            len = 1.0f;
                        }
                        dirX /= len;
                        dirY /= len;
                        float perpX = -dirY;
                        float perpY = dirX;

                        static float const lanes[3] = { -16.0f, 0.0f, 16.0f };
                        float facing = atan2(-dirY, -dirX);          // looking towards the raid

                        for (uint8 i = 0; i < batch; ++i)
                        {
                            float x = me->GetPositionX() + dirX * 45.0f + perpX * lanes[i];
                            float y = me->GetPositionY() + dirY * 45.0f + perpY * lanes[i];
                            float z = me->GetPositionZ() + 28.0f;
                            if (me->SummonCreature(NPC_ULTRAXION_GAUNTLET, x, y, z,
                                facing, TEMPSUMMON_CORPSE_DESPAWN, 300000))
                                ++spawnedCount;
                        }

                        if (spawnedCount < requiredCount)
                            events.ScheduleEvent(EVENT_GAUNTLET_SPAWN, 15000);
                        else if (instance->GetData(DATA_ULTRAXION_GAUNTLET_KILLS) >= requiredCount)
                            DoAction(ACTION_ULTRAXION_GAUNTLET_COMPLETE);
                        break;
                    }
                    case EVENT_GAUNTLET_SUMMON_BOSS:
                    {
                        if (!instance || !eventStarted)
                            break;

                        // Remove any hidden DB spawn/failed attempt before creating the encounter boss.
                        if (Creature* previous = instance->instance->GetCreature(instance->GetData64(NPC_ULTRAXION)))
                            previous->DespawnOrUnsummon();

                        Creature* ultraxion = me->SummonCreature(NPC_ULTRAXION,
                            UltraxionSpawnX, UltraxionSpawnY, UltraxionSpawnZ, UltraxionSpawnO,
                            TEMPSUMMON_CORPSE_DESPAWN, 1000000);

                        if (!ultraxion)
                        {
                            bossSummoned = false;
                            events.ScheduleEvent(EVENT_GAUNTLET_SUMMON_BOSS, 5000);
                        }
                        break;
                    }
                    default:
                        break;
                }
            }
        }

    private:
        InstanceScript* instance;
        EventMap events;
        uint8 spawnedCount;
        uint8 requiredCount;
        bool eventStarted;
        bool bossSummoned;
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_trall_vs_ultraxionAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            bool prerequisitesDone =
                instance->GetBossState(BOSS_MORCHOK) == DONE &&
                instance->GetBossState(BOSS_WARLORD) == DONE &&
                instance->GetBossState(BOSS_UNSLEEPING) == DONE &&
                instance->GetBossState(BOSS_HAGARA) == DONE;

            if (prerequisitesDone &&
                instance->GetBossState(BOSS_ULTRAXION) != DONE &&
                instance->GetData(DATA_ULTRAXION_SUMMONED) == 0)
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, TRALL_MENU, GOSSIP_SENDER_MAIN, 10);

            if (instance->GetBossState(DATA_TRALL_VS_ULTRAXION) == DONE)
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, ASPECT_MENU_1, GOSSIP_SENDER_MAIN, 11);
        }

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 uiAction)
    {
        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        player->PlayerTalkClass->ClearMenus();
        if (uiAction == 10)
        {
            InstanceScript* instance = creature->GetInstanceScript();
            if (!instance)
            {
                player->CLOSE_GOSSIP_MENU();
                return true;
            }

            bool prerequisitesDone =
                instance->GetBossState(BOSS_MORCHOK) == DONE &&
                instance->GetBossState(BOSS_WARLORD) == DONE &&
                instance->GetBossState(BOSS_UNSLEEPING) == DONE &&
                instance->GetBossState(BOSS_HAGARA) == DONE;

            if (prerequisitesDone &&
                instance->GetBossState(BOSS_ULTRAXION) != DONE &&
                instance->GetData(DATA_ULTRAXION_SUMMONED) == 0)
            {
                // Guard against duplicate gossip clicks before the first wave is created.
                if (creature->AI())
                {
                    creature->AI()->DoAction(ACTION_RESET_ULTRAXION_GAUNTLET);
                    instance->SetData(DATA_ULTRAXION_SUMMONED, 1);
                    creature->AI()->DoAction(ACTION_START_ULTRAXION_GAUNTLET);
                    creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                }
            }
            player->CLOSE_GOSSIP_MENU();
        }
        else if (uiAction == 11)
        {
            player->CLOSE_GOSSIP_MENU();
            player->AddAura(LAST_DEFENDER_OF_AZEROTH, player);
            player->RemoveAurasDueToSpell(TIMELOOP);
            player->RemoveAurasDueToSpell(SOURCE_OF_MAGIC);
            player->RemoveAurasDueToSpell(ESSENCE_OF_DREAMS);
            player->RemoveAurasDueToSpell(GIFT_OF_LIFE);
        }
        return true;
    }
};

// Twilight Assaulters of the Thrall gauntlet event. They fly in from above, pick a random player,
// attack him in melee and breathe Twilight Breath. A kill is counted once and the final boss is
// released only after the required number.
class npc_ultraxion_gauntlet : public CreatureScript
{
public:
    npc_ultraxion_gauntlet() : CreatureScript("npc_ultraxion_gauntlet") { }

    struct npc_ultraxion_gauntletAI : public ScriptedAI
    {
        npc_ultraxion_gauntletAI(Creature* creature) : ScriptedAI(creature), instance(creature->GetInstanceScript()), retargetTimer(1500) { }

        void Reset()
        {
            // The gauntlet adds are Twilight Assaulters (twilight drakes).
            me->SetDisplayId(ULTRAXION_GAUNTLET_DISPLAY);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_ATTACKABLE_1 |
                UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_DISABLE_MOVE);
            me->SetReactState(REACT_AGGRESSIVE);
            me->SetCanFly(true);
            me->SetHover(true);
            me->SetSpeed(MOVE_FLIGHT, 1.8f);
            events.Reset();
            retargetTimer = 1500;
        }

        // flies to its victim and fights it in melee
        void AttackStart(Unit* victim)
        {
            if (victim && me->Attack(victim, true))
                me->GetMotionMaster()->MoveChase(victim);
        }

        void EnterCombat(Unit* /*who*/)
        {
            events.ScheduleEvent(EVENT_GAUNTLET_BREATH, urand(4000, 9000));
        }

        // picks a random living player (nobody has threat on a freshly summoned add)
        bool FindNewTarget()
        {
            std::vector<Player*> candidates;
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (p && p->isAlive() && !p->isGameMaster() && me->GetDistance(p) <= 250.0f)
                    candidates.push_back(p);
            }

            if (candidates.empty())
                return false;

            Player* target = candidates[urand(0, candidates.size() - 1)];
            me->SetInCombatWith(target);
            target->SetInCombatWith(me);
            me->AddThreat(target, 100.0f);
            AttackStart(target);
            return true;
        }

        void JustDied(Unit* /*killer*/)
        {
            if (!instance)
                return;

            uint32 kills = instance->GetData(DATA_ULTRAXION_GAUNTLET_KILLS) + 1;
            instance->SetData(DATA_ULTRAXION_GAUNTLET_KILLS, kills);
            uint32 required = me->GetMap()->IsHeroic() ? 5 : 15;

            if (kills >= required)
                if (Creature* thrall = me->FindNearestCreature(NPC_THRALL_1, 300.0f, true))
                    if (thrall->AI())
                        thrall->AI()->DoAction(ACTION_ULTRAXION_GAUNTLET_COMPLETE);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
            {
                // no target (just summoned, or the old one died): look for the next player
                if (retargetTimer <= diff)
                {
                    retargetTimer = 1000;
                    FindNewTarget();
                }
                else
                    retargetTimer -= diff;
                return;
            }

            events.Update(diff);

            if (!me->HasUnitState(UNIT_STATE_CASTING))
            {
                while (uint32 eventId = events.ExecuteEvent())
                {
                    switch (eventId)
                    {
                        case EVENT_GAUNTLET_BREATH:
                            // Twilight Breath (frontal cone), only when the victim is close enough
                            if (Unit* victim = me->GetVictim())
                                if (me->GetDistance(victim) <= 35.0f)
                                    DoCast(victim, SPELL_TWILIGHT_BREATH_GAUNTLET);
                            events.ScheduleEvent(EVENT_GAUNTLET_BREATH, urand(18000, 26000));
                            break;
                        default:
                            break;
                    }
                }
            }

            DoMeleeAttackIfReady();
        }

    private:
        InstanceScript* instance;
        EventMap events;
        uint32 retargetTimer;
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_ultraxion_gauntletAI(creature);
    }
};

class npc_nozdormu : public CreatureScript
{
public:
	npc_nozdormu() : CreatureScript("npc_nozdormu")
	{}

	bool OnGossipHello(Player* player, Creature* creature)
	{
		if (InstanceScript* instance = creature->GetInstanceScript())
		{
			if (instance->GetBossState(DATA_TRALL_VS_ULTRAXION) == DONE)
			{
				player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, ASPECT_MENU_2, GOSSIP_SENDER_MAIN, 20);
			}
		}

		player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
		return true;
	}

	bool OnGossipSelect(Player *player, Creature *creature, uint32 sender, uint32 uiAction)
	{
		if (sender == GOSSIP_SENDER_MAIN)
		{
			player->PlayerTalkClass->ClearMenus();
			switch (uiAction)
			{
			case 20:
				player->CLOSE_GOSSIP_MENU();
				player->CastSpell(player, TIMELOOP);
				player->RemoveAurasDueToSpell(LAST_DEFENDER_OF_AZEROTH);
				player->RemoveAurasDueToSpell(SOURCE_OF_MAGIC);
				player->RemoveAurasDueToSpell(ESSENCE_OF_DREAMS);
				player->RemoveAurasDueToSpell(GIFT_OF_LIFE);
				break;
			default:
				break;
			}
		}
		return true;
	}
};

class npc_ysera : public CreatureScript
{
public:
	npc_ysera() : CreatureScript("npc_ysera")
	{}

	bool OnGossipHello(Player* player, Creature* creature)
	{
		if (InstanceScript* instance = creature->GetInstanceScript())
		{
			if (instance->GetBossState(DATA_TRALL_VS_ULTRAXION) == DONE)
			{
				player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, ASPECT_MENU_3, GOSSIP_SENDER_MAIN, 30);
			}
		}

		player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
		return true;
	}

	bool OnGossipSelect(Player *player, Creature *creature, uint32 sender, uint32 uiAction)
	{
		if (sender == GOSSIP_SENDER_MAIN)
		{
			player->PlayerTalkClass->ClearMenus();
			switch (uiAction)
			{
			case 30:
				player->CLOSE_GOSSIP_MENU();
				player->CastSpell(player, ESSENCE_OF_DREAMS);
				player->RemoveAurasDueToSpell(LAST_DEFENDER_OF_AZEROTH);
				player->RemoveAurasDueToSpell(SOURCE_OF_MAGIC);
				player->RemoveAurasDueToSpell(TIMELOOP);
				player->RemoveAurasDueToSpell(GIFT_OF_LIFE);
				break;
			default:
				break;
			}
		}
		return true;
	}
};

class npc_alexstrasza : public CreatureScript
{
public:
	npc_alexstrasza() : CreatureScript("npc_alexstrasza")
	{}

	bool OnGossipHello(Player* player, Creature* creature)
	{
		if (InstanceScript* instance = creature->GetInstanceScript())
		{
			if (instance->GetBossState(DATA_TRALL_VS_ULTRAXION) == DONE)
			{
				player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, ASPECT_MENU_4, GOSSIP_SENDER_MAIN, 40);
			}
		}

		player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
		return true;
	}

	bool OnGossipSelect(Player *player, Creature *creature, uint32 sender, uint32 uiAction)
	{
		if (sender == GOSSIP_SENDER_MAIN)
		{
			player->PlayerTalkClass->ClearMenus();
			switch (uiAction)
			{
			case 40:
				player->CLOSE_GOSSIP_MENU();
				player->CastSpell(player, GIFT_OF_LIFE);
				player->RemoveAurasDueToSpell(LAST_DEFENDER_OF_AZEROTH);
				player->RemoveAurasDueToSpell(SOURCE_OF_MAGIC);
				player->RemoveAurasDueToSpell(TIMELOOP);
				player->RemoveAurasDueToSpell(ESSENCE_OF_DREAMS);
				break;
			default:
				break;
			}
		}
		return true;
	}
};

class npc_aspect_of_magic : public CreatureScript
{
public:
	npc_aspect_of_magic() : CreatureScript("npc_aspect_of_magic")
	{}

	bool OnGossipHello(Player* player, Creature* creature)
	{
		if (InstanceScript* instance = creature->GetInstanceScript())
		{
			if (instance->GetBossState(DATA_TRALL_VS_ULTRAXION) == DONE)
			{
				player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, ASPECT_MENU_5, GOSSIP_SENDER_MAIN, 50);
			}
		}

		player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
		return true;
	}

	bool OnGossipSelect(Player *player, Creature *creature, uint32 sender, uint32 uiAction)
	{
		if (sender == GOSSIP_SENDER_MAIN)
		{
			player->PlayerTalkClass->ClearMenus();
			switch (uiAction)
			{
			case 50:
				player->CLOSE_GOSSIP_MENU();
				player->CastSpell(player, SOURCE_OF_MAGIC);
				player->RemoveAurasDueToSpell(LAST_DEFENDER_OF_AZEROTH);
				player->RemoveAurasDueToSpell(GIFT_OF_LIFE);
				player->RemoveAurasDueToSpell(TIMELOOP);
				player->RemoveAurasDueToSpell(ESSENCE_OF_DREAMS);
				break;
			default:
				break;
			}
		}
		return true;
	}
};

class spell_ultraxion_twilight_instability : public SpellScriptLoader
{
public:
	spell_ultraxion_twilight_instability() : SpellScriptLoader("spell_ultraxion_twilight_instability")
	{}

	class spell_ultraxion_twilight_instability_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_ultraxion_twilight_instability_SpellScript);

		void FilterTargets(std::list<WorldObject*>& targets)
		{
			if (!GetCaster())
				return;

			targets.remove_if(UltraxionOutOfPhaseCheck(GetCaster()));
			targets.remove_if(UltraxionShieldedCheck());
		}

		void HandleScript()
		{
			if (!GetCaster() || !GetHitUnit())
				return;

			if (GetCaster()->HasUnitState(UNIT_STATE_CASTING))
				return;

			// Capped, server-side damage instead of spell 106375 (its raw value one-shots the tank)
			Unit* target = GetHitUnit();
			if (!target->isAlive() || !UltraxionSamePhase(GetCaster(), target) || UltraxionIsShielded(target))
				return;

			uint32 damage = target->CountPctFromMaxHealth(TWILIGHT_INSTABILITY_HEALTH_PCT);
			GetCaster()->DealDamage(target, damage, NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, NULL, false);
		}

		void Register()
		{
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_twilight_instability_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
			AfterHit += SpellHitFn(spell_ultraxion_twilight_instability_SpellScript::HandleScript);
		}

	private:
		class AuraCheck
		{
		public:
			AuraCheck(uint32 spellId, bool present) : _spellId(spellId), _present(present)
			{}

			bool operator()(WorldObject* unit)
			{
				if (!unit->ToUnit())
					return true;

				if (_present)
					return unit->ToUnit()->HasAura(_spellId);
				else
					return !unit->ToUnit()->HasAura(_spellId);
			}

		private:
			uint32 _spellId;
			bool _present;
		};
	};

	SpellScript* GetSpellScript() const
	{
		return new spell_ultraxion_twilight_instability_SpellScript();
	}
};

class spell_ultraxion_hour_of_twilight_dmg : public SpellScriptLoader
{
public:
	spell_ultraxion_hour_of_twilight_dmg() : SpellScriptLoader("spell_ultraxion_hour_of_twilight_dmg")
	{}

	class spell_ultraxion_hour_of_twilight_dmg_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_ultraxion_hour_of_twilight_dmg_SpellScript);

		void FilterTargetsDamage(std::list<WorldObject*>& targets)
		{
			if (!GetCaster())
				return;

			targets.remove_if(UltraxionOutOfPhaseCheck(GetCaster()));
			targets.remove_if(UltraxionShieldedCheck());

			uint32 min_players = 1;

			switch (GetCaster()->GetMap()->GetDifficulty())
			{
			case RAID_DIFFICULTY_10MAN_HEROIC: min_players = 2; break;
			case RAID_DIFFICULTY_25MAN_NORMAL: min_players = 3; break;
			case RAID_DIFFICULTY_25MAN_HEROIC: min_players = 5; break;
			default: min_players = 1; break;
			}

			if (targets.size() < min_players)
			if (Creature* pUltraxion = GetCaster()->ToCreature())
				pUltraxion->AI()->DoAction(ACTION_TWILIGHT_ERUPTION);
		}

		void FilterTargetsDarkness(std::list<WorldObject*>& targets)
		{
			if (!GetCaster())
				return;

			targets.remove_if(UltraxionOutOfPhaseCheck(GetCaster()));
			targets.remove_if(UltraxionShieldedCheck());
			targets.remove_if(AuraCheck(SPELL_LOOMING_DARKNESS_DUMMY, false));
		}

		void CapHourOfTwilightDamage()
		{
			Unit* target = GetHitUnit();
			if (!target)
				return;

			if (!UltraxionSamePhase(GetCaster(), target) || UltraxionIsShielded(target))
			{
				SetHitDamage(0);
				return;
			}

			int32 cap = int32(target->CountPctFromMaxHealth(HOUR_OF_TWILIGHT_MAX_HEALTH_PCT));
			if (GetHitDamage() > cap)
				SetHitDamage(cap);
		}

		void FilterTargetsAchievement(std::list<WorldObject*>& targets)
		{
			if (!GetCaster())
				return;

			targets.remove_if(UltraxionOutOfPhaseCheck(GetCaster()));
			targets.remove_if(UltraxionShieldedCheck());
		}

		void Register()
		{
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_hour_of_twilight_dmg_SpellScript::FilterTargetsDamage, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_hour_of_twilight_dmg_SpellScript::FilterTargetsDarkness, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_hour_of_twilight_dmg_SpellScript::FilterTargetsAchievement, EFFECT_2, TARGET_UNIT_SRC_AREA_ENTRY);
			OnHit += SpellHitFn(spell_ultraxion_hour_of_twilight_dmg_SpellScript::CapHourOfTwilightDamage);
		}

	private:
		class AuraCheck
		{
		public:
			AuraCheck(uint32 spellId, bool present) : _spellId(spellId), _present(present)
			{}

			bool operator()(WorldObject* unit)
			{
				if (!unit->ToUnit())
					return true;

				if (_present)
					return unit->ToUnit()->HasAura(_spellId);
				else
					return !unit->ToUnit()->HasAura(_spellId);
			}

		private:
			uint32 _spellId;
			bool _present;
		};
	};

	SpellScript* GetSpellScript() const
	{
		return new spell_ultraxion_hour_of_twilight_dmg_SpellScript();
	}
};

class spell_ultraxion_fading_light : public SpellScriptLoader
{
public:
	spell_ultraxion_fading_light() : SpellScriptLoader("spell_ultraxion_fading_light")
	{}

	class spell_ultraxion_fading_light_AuraScript : public AuraScript
	{
		PrepareAuraScript(spell_ultraxion_fading_light_AuraScript);

		void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
		{
			if (!GetCaster())
				return;

			Aura* aura = aurEff->GetBase();

			uint32 duration = 4000 + 2000 * urand(0, 2);   // 4, 6 or 8 seconds
			aura->SetDuration(duration);
			aura->SetMaxDuration(duration);
		}

		void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
		{
			if (GetTarget())
			{
				if (GetTarget()->HasAura(SPELL_TWILIGHT_SHIFT))
					GetTarget()->CastSpell(GetTarget(), SPELL_FADING_LIGHT_KILL, true);
				else if (GetTarget()->HasAura(SPELL_HEROIC_WILL))
					GetTarget()->CastSpell(GetTarget(), SPELL_TWILIGHT_SHIFT, true);
			}
		}

		void Register()
		{
			AfterEffectApply += AuraEffectApplyFn(spell_ultraxion_fading_light_AuraScript::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
			AfterEffectRemove += AuraEffectRemoveFn(spell_ultraxion_fading_light_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);

		}
	};

	AuraScript* GetAuraScript() const
	{
		return new spell_ultraxion_fading_light_AuraScript();
	}

	class spell_ultraxion_fading_light_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_ultraxion_fading_light_SpellScript);

		void FilterTargets(std::list<WorldObject*>& targets)
		{
			if (!GetCaster())
				return;

			targets.remove_if(DPSCheck());
			if (Creature* pUltraxion = GetCaster()->ToCreature())
			if (Unit* pTarget = pUltraxion->AI()->SelectTarget(SELECT_TARGET_TOPAGGRO, 0, 0.0f, true))
				targets.remove(pTarget);

			uint32 min_players = 1;
			switch (GetCaster()->GetMap()->GetDifficulty())
			{
			case RAID_DIFFICULTY_10MAN_HEROIC: min_players = 2; break;
			case RAID_DIFFICULTY_25MAN_NORMAL: min_players = 3; break;
			case RAID_DIFFICULTY_25MAN_HEROIC: min_players = 6; break;
			default: min_players = 1; break;
			}

			if (targets.size() > min_players)
				Trinity::Containers::RandomResizeList(targets, min_players);
		}

		void Register()
		{
			if (m_scriptSpellId == SPELL_FADING_LIGHT_AOE_1 ||
				m_scriptSpellId == 110080 ||
				m_scriptSpellId == 110079 ||
				m_scriptSpellId == 110078)
				OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_fading_light_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
		}

	private:
		class DPSCheck
		{
		public:
			DPSCheck()
			{}

			bool operator()(WorldObject* unit)
			{
				if (unit->GetTypeId() != TYPEID_PLAYER)
					return true;

				switch (unit->ToPlayer()->GetPrimaryTalentTree(unit->ToPlayer()->GetActiveSpec()))
				{
				case TALENT_TREE_WARRIOR_PROTECTION:
				case TALENT_TREE_PALADIN_HOLY:
				case TALENT_TREE_PALADIN_PROTECTION:
				case TALENT_TREE_PRIEST_DISCIPLINE:
				case TALENT_TREE_PRIEST_HOLY:
				case TALENT_TREE_DEATH_KNIGHT_BLOOD:
				case TALENT_TREE_SHAMAN_RESTORATION:
				case TALENT_TREE_DRUID_RESTORATION:
					return true;
				default:
					return false;
				}
				return false;
			}

		private:
			uint32 _spellId;
		};
	};

	SpellScript* GetSpellScript() const
	{
		return new spell_ultraxion_fading_light_SpellScript();
	}
};

class spell_ultraxion_last_defender_of_azeroth : public SpellScriptLoader
{
public:
	spell_ultraxion_last_defender_of_azeroth() : SpellScriptLoader("spell_ultraxion_last_defender_of_azeroth")
	{}

	class spell_ultraxion_last_defender_of_azeroth_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_ultraxion_last_defender_of_azeroth_SpellScript);

		void FilterTargets(std::list<WorldObject*>& targets)
		{
			if (!GetCaster())
				return;

			targets.remove_if(TankCheck());
		}

		void Register()
		{
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_last_defender_of_azeroth_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_ultraxion_last_defender_of_azeroth_SpellScript::FilterTargets, EFFECT_1, TARGET_UNIT_SRC_AREA_ENTRY);
		}

	private:
		class TankCheck
		{
		public:
			TankCheck()
			{}

			bool operator()(WorldObject* unit)
			{
				if (unit->GetTypeId() != TYPEID_PLAYER)
					return true;

				switch (unit->ToPlayer()->GetPrimaryTalentTree(unit->ToPlayer()->GetActiveSpec()))
				{
				case TALENT_TREE_WARRIOR_PROTECTION:
				case TALENT_TREE_PALADIN_PROTECTION:
				case TALENT_TREE_DEATH_KNIGHT_BLOOD:
					return false;
				case TALENT_TREE_DRUID_FERAL_COMBAT:
					if (unit->ToPlayer()->HasAura(5487))
						return false;
					else
						return true;
				default:
					return true;
				}
				return true;
			}

		private:
			uint32 _spellId;
		};
	};
	SpellScript* GetSpellScript() const
	{
		return new spell_ultraxion_last_defender_of_azeroth_SpellScript();
	}
};

class spell_ultraxion_last_defender_of_azeroth_dummy : public SpellScriptLoader
{
public:
	spell_ultraxion_last_defender_of_azeroth_dummy() : SpellScriptLoader("spell_ultraxion_last_defender_of_azeroth_dummy")
	{}

	class spell_ultraxion_last_defender_of_azeroth_dummy_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_ultraxion_last_defender_of_azeroth_dummy_SpellScript);

		void HandleDummy(SpellEffIndex /*effIndex*/)
		{
			if (!GetCaster() || !GetHitUnit())
				return;

			if (GetHitUnit()->GetTypeId() != TYPEID_PLAYER)
				return;

			switch (GetHitUnit()->ToPlayer()->GetPrimaryTalentTree(GetHitUnit()->ToPlayer()->GetActiveSpec()))
			{
			case TALENT_TREE_WARRIOR_PROTECTION:
				GetHitUnit()->CastSpell(GetHitUnit(), SPELL_LAST_DEFENDER_OF_AZEROTH_WARRIOR, true);
				break;
			case TALENT_TREE_PALADIN_PROTECTION:
				GetHitUnit()->CastSpell(GetHitUnit(), SPELL_LAST_DEFENDER_OF_AZEROTH_PALADIN, true);
				break;
			case TALENT_TREE_DEATH_KNIGHT_BLOOD:
				GetHitUnit()->CastSpell(GetHitUnit(), SPELL_LAST_DEFENDER_OF_AZEROTH_DK, true);
				break;
			case TALENT_TREE_DRUID_FERAL_COMBAT:
				GetHitUnit()->CastSpell(GetHitUnit(), SPELL_LAST_DEFENDER_OF_AZEROTH_DRUID, true);
				break;
			}
		}

		void Register()
		{
			OnEffectHitTarget += SpellEffectFn(spell_ultraxion_last_defender_of_azeroth_dummy_SpellScript::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
		}
	};

	SpellScript* GetSpellScript() const
	{
		return new spell_ultraxion_last_defender_of_azeroth_dummy_SpellScript();
	}
};

class spell_ultraxion_heroic_will : public SpellScriptLoader
{
public:
	spell_ultraxion_heroic_will() : SpellScriptLoader("spell_ultraxion_heroic_will")
	{}

	class spell_ultraxion_heroic_will_AuraScript : public AuraScript
	{
		PrepareAuraScript(spell_ultraxion_heroic_will_AuraScript);

		void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
		{
			if (GetTarget())
				GetTarget()->CastSpell(GetTarget(), SPELL_FADED_INTO_TWILIGHT, true);
		}

		void Register()
		{
			AfterEffectRemove += AuraEffectRemoveFn(spell_ultraxion_heroic_will_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_MOD_PACIFY_SILENCE, AURA_EFFECT_HANDLE_REAL);
		}
	};

	AuraScript* GetAuraScript() const
	{
		return new spell_ultraxion_heroic_will_AuraScript();
	}
};

class spell_ultraxion_time_loop : public SpellScriptLoader
{
public:
	spell_ultraxion_time_loop() : SpellScriptLoader("spell_ultraxion_time_loop")
	{}

	class spell_ultraxion_time_loop_AuraScript : public AuraScript
	{
		PrepareAuraScript(spell_ultraxion_time_loop_AuraScript);

		bool Load()
		{
			return GetUnitOwner()->GetTypeId() == TYPEID_PLAYER;
		}

		void CalculateAmount(AuraEffect const* /*aurEff*/, int32 & amount, bool& /*canBeRecalculated*/)
		{
			amount = -1;
		}

		void Absorb(AuraEffect* aurEff, DamageInfo & dmgInfo, uint32 & absorbAmount)
		{
			Unit* victim = GetTarget();
			int32 remainingHealth = victim->GetHealth() - dmgInfo.GetDamage();

			if (remainingHealth <= 0)
			{
				absorbAmount = dmgInfo.GetDamage();
				int32 healAmount = int32(victim->GetMaxHealth());
				victim->CastCustomSpell(victim, SPELL_TIMELOOP_HEAL, &healAmount, NULL, NULL, true, NULL, aurEff);
				aurEff->GetBase()->Remove();
			}
			else
			{
				absorbAmount = 0;
			}
		}

		void Register()
		{
			DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_ultraxion_time_loop_AuraScript::CalculateAmount, EFFECT_1, SPELL_AURA_SCHOOL_ABSORB);
			OnEffectAbsorb += AuraEffectAbsorbFn(spell_ultraxion_time_loop_AuraScript::Absorb, EFFECT_1);
		}
	};

	AuraScript* GetAuraScript() const
	{
		return new spell_ultraxion_time_loop_AuraScript();
	}
};

typedef boss_ultraxion::boss_ultraxionAI UltraxionAI;

class achievement_minutes_to_midnight : public AchievementCriteriaScript
{
public:
	achievement_minutes_to_midnight() : AchievementCriteriaScript("achievement_minutes_to_midnight")
	{}

	bool OnCheck(Player* source, Unit* target)
	{
		if (!target)
			return false;

		if (UltraxionAI* ultraxionAI = CAST_AI(UltraxionAI, target->GetAI()))
			return ultraxionAI->AllowAchieve();

		return false;
	}
};

void AddSC_boss_ultraxion()
{
	new boss_ultraxion();
	new spell_ultraxion_twilight_instability();
	new spell_ultraxion_hour_of_twilight_dmg();
	new spell_ultraxion_fading_light();
	new spell_ultraxion_last_defender_of_azeroth();
	new spell_ultraxion_last_defender_of_azeroth_dummy();
	new spell_ultraxion_heroic_will();
	new spell_ultraxion_time_loop();
	new npc_trall_vs_ultraxion();
    new npc_ultraxion_gauntlet();
	new npc_nozdormu();
	new npc_ysera();
	new npc_aspect_of_magic();
	new npc_alexstrasza();
	new achievement_minutes_to_midnight();
}
