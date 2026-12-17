/*
 * PlayerBots (Cataclysm 4.3.4) - character preparation: level, spells, talents, gear.
 * GPL v2+, see PlayerBotMgr.h
 */

#include "PlayerBotAI.h"
#include "Player.h"
#include "Item.h"
#include "Pet.h"
#include "Creature.h"
#include "ItemPrototype.h"
#include "ObjectMgr.h"
#include "DBCStores.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "World.h"
#include "Log.h"
#include "LFGMgr.h"
#include "Chat.h"
#include "WorldSession.h"
#include <set>
#include <algorithm>
#include <cstring>

namespace PlayerBotSetup
{

// ----------------------------------------------------------------------------------------
// Talent tabs / specs
// ----------------------------------------------------------------------------------------

uint32 GetTalentTab(uint8 classId, uint8 specIndex)
{
    static std::vector<uint32> tabs[MAX_CLASSES];
    static bool built = false;
    if (!built)
    {
        built = true;
        for (uint8 cls = 1; cls < MAX_CLASSES; ++cls)
        {
            std::vector<std::pair<uint32, uint32> > list;       // (order index, tab id)
            for (uint32 i = 0; i < sTalentTabStore.GetNumRows(); ++i)
            {
                TalentTabEntry const* tab = sTalentTabStore.LookupEntry(i);
                if (!tab || !tab->ClassMask)
                    continue;
                if (tab->ClassMask & (1u << (cls - 1)))
                    list.push_back(std::make_pair(tab->tabpage, i));
            }
            std::sort(list.begin(), list.end());
            for (size_t k = 0; k < list.size(); ++k)
                tabs[cls].push_back(list[k].second);
        }
    }

    if (classId == 0 || classId >= MAX_CLASSES || specIndex >= tabs[classId].size())
        return 0;
    return tabs[classId][specIndex];
}

BotRole DefaultRoleForClass(uint8 classId)
{
    switch (classId)
    {
        case CLASS_WARRIOR:       return BOT_ROLE_MELEE_DPS;
        case CLASS_PALADIN:       return BOT_ROLE_MELEE_DPS;
        case CLASS_ROGUE:         return BOT_ROLE_MELEE_DPS;
        case CLASS_DEATH_KNIGHT:  return BOT_ROLE_MELEE_DPS;
        case CLASS_PRIEST:        return BOT_ROLE_HEALER;
        case CLASS_SHAMAN:        return BOT_ROLE_RANGE_DPS;
        case CLASS_DRUID:         return BOT_ROLE_RANGE_DPS;
        default:                  return BOT_ROLE_RANGE_DPS;
    }
}

uint8 DefaultSpecForRole(uint8 classId, BotRole role)
{
    switch (classId)
    {
        case CLASS_WARRIOR:       return role == BOT_ROLE_TANK ? 2 : 0;
        case CLASS_PALADIN:       return role == BOT_ROLE_TANK ? 1 : (role == BOT_ROLE_HEALER ? 0 : 2);
        case CLASS_HUNTER:        return 0;
        case CLASS_ROGUE:         return 1;
        case CLASS_PRIEST:        return role == BOT_ROLE_HEALER ? 1 : 2;
        case CLASS_DEATH_KNIGHT:  return role == BOT_ROLE_TANK ? 0 : 1;
        case CLASS_SHAMAN:        return role == BOT_ROLE_HEALER ? 2 : (role == BOT_ROLE_MELEE_DPS ? 1 : 0);
        case CLASS_MAGE:          return 2;
        case CLASS_WARLOCK:       return 0;
        case CLASS_DRUID:
            switch (role)
            {
                case BOT_ROLE_TANK:
                case BOT_ROLE_MELEE_DPS: return 1;
                case BOT_ROLE_HEALER:    return 2;
                default:                 return 0;
            }
        default:                  return 0;
    }
}

BotRole RoleForSpec(uint8 classId, uint8 specIndex)
{
    switch (classId)
    {
        case CLASS_WARRIOR:       return specIndex == 2 ? BOT_ROLE_TANK : BOT_ROLE_MELEE_DPS;
        case CLASS_PALADIN:       return specIndex == 0 ? BOT_ROLE_HEALER : (specIndex == 1 ? BOT_ROLE_TANK : BOT_ROLE_MELEE_DPS);
        case CLASS_HUNTER:        return BOT_ROLE_RANGE_DPS;
        case CLASS_ROGUE:         return BOT_ROLE_MELEE_DPS;
        case CLASS_PRIEST:        return specIndex == 2 ? BOT_ROLE_RANGE_DPS : BOT_ROLE_HEALER;
        case CLASS_DEATH_KNIGHT:  return specIndex == 0 ? BOT_ROLE_TANK : BOT_ROLE_MELEE_DPS;
        case CLASS_SHAMAN:        return specIndex == 0 ? BOT_ROLE_RANGE_DPS : (specIndex == 1 ? BOT_ROLE_MELEE_DPS : BOT_ROLE_HEALER);
        case CLASS_MAGE:          return BOT_ROLE_RANGE_DPS;
        case CLASS_WARLOCK:       return BOT_ROLE_RANGE_DPS;
        case CLASS_DRUID:         return specIndex == 0 ? BOT_ROLE_RANGE_DPS : (specIndex == 2 ? BOT_ROLE_HEALER : BOT_ROLE_MELEE_DPS);
        default:                  return BOT_ROLE_MELEE_DPS;
    }
}

// ----------------------------------------------------------------------------------------
// Level / spells / skills
// ----------------------------------------------------------------------------------------

void SetLevel(Player* player, uint8 level)
{
    uint8 maxLevel = uint8(sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL));
    if (level > maxLevel)
        level = maxLevel;
    if (level < 1)
        level = 1;

    if (player->getLevel() != level)
    {
        player->GiveLevel(level);
        player->InitTalentForLevel();
        player->SetUInt32Value(PLAYER_XP, 0);
    }
    else
        player->InitTalentForLevel();
}

void LearnClassSpells(Player* player)
{
    ChrClassesEntry const* classEntry = sChrClassesStore.LookupEntry(player->getClass());
    if (!classEntry)
        return;

    uint32 family = classEntry->spellfamily;
    uint32 level = player->getLevel();

    player->learnDefaultSpells();

    for (uint32 i = 0; i < sSkillLineAbilityStore.GetNumRows(); ++i)
    {
        SkillLineAbilityEntry const* entry = sSkillLineAbilityStore.LookupEntry(i);
        if (!entry)
            continue;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(entry->spellId);
        if (!spellInfo)
            continue;

        // skip server-side/triggered spells
        if (spellInfo->SpellLevel == 0)
            continue;

        if (spellInfo->SpellLevel > level)
            continue;

        if (!player->IsSpellFitByClassAndRace(spellInfo->Id))
            continue;

        if (spellInfo->SpellFamilyName != family)
            continue;

        // skip spells with first rank learned as talent (and all talents then also)
        uint32 firstRank = sSpellMgr->GetFirstSpellInChain(spellInfo->Id);
        if (GetTalentSpellCost(firstRank) > 0)
            continue;

        if (!SpellMgr::IsSpellValid(spellInfo, player, false))
            continue;

        if (player->HasSpell(spellInfo->Id))
            continue;

        player->learnSpell(spellInfo->Id, false);
    }
}

void EnsureSpells(Player* player, std::vector<uint32> const& spells)
{
    ChrClassesEntry const* classEntry = sChrClassesStore.LookupEntry(player->getClass());
    if (!classEntry)
        return;
    for (size_t i = 0; i < spells.size(); ++i)
    {
        uint32 id = spells[i];
        if (player->HasSpell(id))
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(id);
        if (!info || info->SpellLevel > player->getLevel())
            continue;
        if (!player->IsSpellFitByClassAndRace(id))
            continue;
        // talent spells come from the talent tree, never from here
        if (GetTalentSpellCost(sSpellMgr->GetFirstSpellInChain(id)) > 0)
            continue;
        player->learnSpell(id, false);
    }
}

// ----------------------------------------------------------------------------------------
// Every spell of the class and of the learned talents
// ----------------------------------------------------------------------------------------

int8 SpecIndexOfPrimaryTree(Player* player)
{
    uint32 tree = player->GetPrimaryTalentTree(player->GetActiveSpec());
    if (!tree)
        return -1;
    for (uint8 i = 0; i < SPEC_COUNT; ++i)
        if (GetTalentTab(player->getClass(), i) == tree)
            return int8(i);
    return -1;
}

uint32 TalentSignature(Player* player)
{
    uint32 h = 2166136261u;
    uint32 vals[6];
    PlayerTalentMap const* tm = player->GetTalentMap(player->GetActiveSpec());
    vals[0] = player->GetActiveSpec();
    vals[1] = player->GetPrimaryTalentTree(player->GetActiveSpec());
    vals[2] = tm ? uint32(tm->size()) : 0;
    vals[3] = player->getLevel();
    vals[4] = player->GetFreeTalentPoints();
    vals[5] = player->getClass();
    for (int i = 0; i < 6; ++i)
        h = (h ^ vals[i]) * 16777619u;
    return h;
}

// Learns a spell and (recursively, shallow) the spells it teaches (SPELL_EFFECT_LEARN_SPELL), every rank of the chain below it too.
static void LearnWithTaught(Player* player, uint32 spellId, int depth)
{
    if (depth > 3 || !spellId)
        return;
    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
    if (!info)
        return;
    for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
    {
        if (info->Effects[i].Effect != SPELL_EFFECT_LEARN_SPELL)
            continue;
        uint32 taught = info->Effects[i].TriggerSpell;
        if (!taught || player->HasSpell(taught))
            continue;
        if (!sSpellMgr->GetSpellInfo(taught))
            continue;
        player->learnSpell(taught, false);
        LearnWithTaught(player, taught, depth + 1);
    }
}

void LearnAllSpells(Player* player)
{
    if (!player)
        return;

    // 1. everything the class gets by level (all ranks)
    LearnClassSpells(player);

    // 2. what the learned talents teach: many talents (Bladestorm, Typhoon, Pyroblast!, Beacon of Light ...) hand out a second spell
    //    through a "learn spell" effect, and spells that appear together with a talent rank
    uint8 cls = player->getClass();
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* t = sTalentStore.LookupEntry(i);
        if (!t)
            continue;
        TalentTabEntry const* tab = sTalentTabStore.LookupEntry(t->TalentTab);
        if (!tab || !(tab->ClassMask & (1u << (cls - 1))))
            continue;
        for (uint32 r = 0; r < MAX_TALENT_RANK; ++r)
            if (t->RankID[r] && player->HasSpell(t->RankID[r]))
                LearnWithTaught(player, t->RankID[r], 0);
    }

#ifdef PLAYERBOTS_HAS_PRIMARY_TREE_SPELLS
    // 3. the spells of the primary tree (spec passives, mastery): handed out by the core when the first talent of a tree is learned,
    //    repeated here for talents that were set by a script that bypasses that code. Define the macro when the core has this table.
    if (uint32 tree = player->GetPrimaryTalentTree(player->GetActiveSpec()))
        if (std::vector<uint32> const* spells = GetTalentTreePrimarySpells(tree))
            for (size_t k = 0; k < spells->size(); ++k)
                if (!player->HasSpell((*spells)[k]))
                    player->learnSpell((*spells)[k], false);
#endif

    // 4. spells the class got from the above (they may have their own trainer ranks)
    LearnClassSpells(player);
    player->UpdateMastery();
}

static void AddSkill(Player* player, uint32 skill)
{
    if (!player->HasSkill(skill))
    {
        uint16 maxv = uint16(std::max<uint32>(5u * player->getLevel(), 5u));
        player->SetSkill(skill, 1, maxv, maxv);
    }
}

void LearnProficiencies(Player* player)
{
    static const uint32 armorCloth = SKILL_CLOTH, armorLeather = SKILL_LEATHER, armorMail = SKILL_MAIL, armorPlate = SKILL_PLATE_MAIL;

    AddSkill(player, SKILL_UNARMED);
    AddSkill(player, SKILL_DEFENSE);
    AddSkill(player, armorCloth);

    switch (player->getClass())
    {
        case CLASS_WARRIOR:
            AddSkill(player, armorLeather); AddSkill(player, armorMail); AddSkill(player, armorPlate); AddSkill(player, SKILL_SHIELD);
            AddSkill(player, SKILL_AXES); AddSkill(player, SKILL_2H_AXES); AddSkill(player, SKILL_MACES); AddSkill(player, SKILL_2H_MACES);
            AddSkill(player, SKILL_SWORDS); AddSkill(player, SKILL_2H_SWORDS); AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_FIST_WEAPONS);
            AddSkill(player, SKILL_POLEARMS); AddSkill(player, SKILL_STAVES); AddSkill(player, SKILL_BOWS); AddSkill(player, SKILL_CROSSBOWS);
            AddSkill(player, SKILL_GUNS); AddSkill(player, SKILL_THROWN);
            break;
        case CLASS_PALADIN:
            AddSkill(player, armorLeather); AddSkill(player, armorMail); AddSkill(player, armorPlate); AddSkill(player, SKILL_SHIELD);
            AddSkill(player, SKILL_AXES); AddSkill(player, SKILL_2H_AXES); AddSkill(player, SKILL_MACES); AddSkill(player, SKILL_2H_MACES);
            AddSkill(player, SKILL_SWORDS); AddSkill(player, SKILL_2H_SWORDS); AddSkill(player, SKILL_POLEARMS);
            break;
        case CLASS_HUNTER:
            AddSkill(player, armorLeather); AddSkill(player, armorMail);
            AddSkill(player, SKILL_AXES); AddSkill(player, SKILL_2H_AXES); AddSkill(player, SKILL_SWORDS); AddSkill(player, SKILL_2H_SWORDS);
            AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_FIST_WEAPONS); AddSkill(player, SKILL_POLEARMS); AddSkill(player, SKILL_STAVES);
            AddSkill(player, SKILL_BOWS); AddSkill(player, SKILL_CROSSBOWS); AddSkill(player, SKILL_GUNS); AddSkill(player, SKILL_THROWN);
            break;
        case CLASS_ROGUE:
            AddSkill(player, armorLeather);
            AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_FIST_WEAPONS); AddSkill(player, SKILL_AXES); AddSkill(player, SKILL_MACES);
            AddSkill(player, SKILL_SWORDS); AddSkill(player, SKILL_THROWN); AddSkill(player, SKILL_BOWS); AddSkill(player, SKILL_CROSSBOWS);
            AddSkill(player, SKILL_GUNS);
            break;
        case CLASS_PRIEST:
            AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_MACES); AddSkill(player, SKILL_STAVES); AddSkill(player, SKILL_WANDS);
            break;
        case CLASS_DEATH_KNIGHT:
            AddSkill(player, armorLeather); AddSkill(player, armorMail); AddSkill(player, armorPlate);
            AddSkill(player, SKILL_AXES); AddSkill(player, SKILL_2H_AXES); AddSkill(player, SKILL_MACES); AddSkill(player, SKILL_2H_MACES);
            AddSkill(player, SKILL_SWORDS); AddSkill(player, SKILL_2H_SWORDS); AddSkill(player, SKILL_POLEARMS);
            break;
        case CLASS_SHAMAN:
            AddSkill(player, armorLeather); AddSkill(player, armorMail); AddSkill(player, SKILL_SHIELD);
            AddSkill(player, SKILL_AXES); AddSkill(player, SKILL_2H_AXES); AddSkill(player, SKILL_MACES); AddSkill(player, SKILL_2H_MACES);
            AddSkill(player, SKILL_FIST_WEAPONS); AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_STAVES);
            break;
        case CLASS_MAGE:
        case CLASS_WARLOCK:
            AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_SWORDS); AddSkill(player, SKILL_STAVES); AddSkill(player, SKILL_WANDS);
            break;
        case CLASS_DRUID:
            AddSkill(player, armorLeather);
            AddSkill(player, SKILL_DAGGERS); AddSkill(player, SKILL_FIST_WEAPONS); AddSkill(player, SKILL_MACES); AddSkill(player, SKILL_2H_MACES);
            AddSkill(player, SKILL_POLEARMS); AddSkill(player, SKILL_STAVES);
            break;
    }

    // dual wield (spell 674) is learned by classes that rely on it
    if ((player->getClass() == CLASS_ROGUE || player->getClass() == CLASS_DEATH_KNIGHT) && !player->HasSpell(674))
        player->learnSpell(674, false);
}

void FullRestore(Player* player)
{
    player->SetFullHealth();
    if (player->getPowerType() == POWER_MANA)
        player->SetPower(POWER_MANA, player->GetMaxPower(POWER_MANA));
    player->RemoveAllSpellCooldown();
}

// Free repair of everything the bot wears or carries (no cost, no vendor, no guild bank). Broken items (durability 0) work again:
// the core re-applies their stats when they are repaired.
void RepairAll(Player* player)
{
    if (!player)
        return;
    player->DurabilityRepairAll(false, 0.0f, false);
}

// type / map of an LFG dungeon: first what the core's dungeon finder loaded (the data it uses itself), else the dbc
static bool LfgDungeonInfo(uint32 id, uint32& type, int32& map)
{
    if (lfg::LFGDungeonData const* d = sLFGMgr->GetLFGDungeon(id))
    {
        type = uint32(d->type);
        map  = int32(d->map);
        return true;
    }
    if (LFGDungeonEntry const* e = sLFGDungeonStore.LookupEntry(id))
    {
        type = uint32(e->type);
        map  = int32(e->map);
        return true;
    }
    return false;
}

bool FindRaidDungeon(std::vector<uint32> const& ids, uint32& dungeonId, uint32& mapId)
{
    for (size_t i = 0; i < ids.size(); ++i)
    {
        // the selection may carry the type in the upper byte (id + (type << 24)): the lower 24 bits are the dbc id
        uint32 id = ids[i] & 0x00FFFFFFu;
        uint32 type = 0;
        int32 map = 0;
        if (!LfgDungeonInfo(id, type, map) && !LfgDungeonInfo(ids[i], type, map))
            continue;
        if (map <= 0)
            continue;
        bool raid = type == 2;                       // LFG type "raid"
        if (!raid)
            if (MapEntry const* me = sMapStore.LookupEntry(uint32(map)))
                raid = me->IsRaid();
        if (!raid)
            continue;
        dungeonId = id;
        mapId = uint32(map);
        return true;
    }
    return false;
}

bool GetLfgEntrance(uint32 dungeonId, uint32& mapId, float& x, float& y, float& z, float& o)
{
    lfg::LFGDungeonData const* d = sLFGMgr->GetLFGDungeon(dungeonId);
    if (!d || d->map == 0 || (d->x == 0.0f && d->y == 0.0f && d->z == 0.0f))
        return false;
    mapId = uint32(d->map);
    x = d->x;
    y = d->y;
    z = d->z;
    o = d->o;
    return true;
}

std::string DescribeLfgSelection(std::vector<uint32> const& ids)
{
    std::string out;
    char buf[96];
    for (size_t i = 0; i < ids.size() && i < 12; ++i)
    {
        uint32 id = ids[i] & 0x00FFFFFFu;
        uint32 type = 0;
        int32 map = 0;
        if (LfgDungeonInfo(id, type, map))
            snprintf(buf, sizeof(buf), "%u(type %u, map %d) ", ids[i], type, map);
        else
            snprintf(buf, sizeof(buf), "%u(unknown) ", ids[i]);
        out += buf;
    }
    return out;
}

void TellPlayer(Player* player, char const* text)
{
    if (player && player->GetSession() && text)
        ChatHandler(player->GetSession()).SendSysMessage(text);
}

// ----------------------------------------------------------------------------------------
// Talents
// ----------------------------------------------------------------------------------------

struct TalentLess
{
    bool operator()(TalentEntry const* a, TalentEntry const* b) const
    {
        if (a->Row != b->Row) return a->Row < b->Row;
        if (a->Col != b->Col) return a->Col < b->Col;
        return a->TalentID < b->TalentID;
    }
};
struct TalentDeeperFirst
{
    bool operator()(TalentEntry const* a, TalentEntry const* b) const
    {
        if (a->Row != b->Row) return a->Row > b->Row;
        if (a->Col != b->Col) return a->Col < b->Col;
        return a->TalentID < b->TalentID;
    }
};

static uint32 TalentMaxRank(TalentEntry const* t)
{
    uint32 maxRank = 0;
    for (uint32 r = 0; r < MAX_TALENT_RANK; ++r)
        if (t->RankID[r])
            maxRank = r + 1;
    return maxRank;
}

static uint32 TalentCurrentRank(Player* player, TalentEntry const* t)
{
    for (int32 r = MAX_TALENT_RANK - 1; r >= 0; --r)
        if (t->RankID[r] && player->HasSpell(t->RankID[r]))
            return uint32(r) + 1;
    return 0;
}

static uint32 PointsSpentInTab(Player* player, uint32 tab)
{
    uint32 spent = 0;
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
        if (TalentEntry const* t = sTalentStore.LookupEntry(i))
            if (t->TalentTab == tab)
                spent += TalentCurrentRank(player, t);
    return spent;
}

// Learns as many ranks as possible of one talent. Returns number of points spent.
static uint32 LearnTalentRanks(Player* player, TalentEntry const* t, uint32 pointBudget)
{
    uint32 spent = 0;
    uint32 maxRank = TalentMaxRank(t);
    uint32 cur = TalentCurrentRank(player, t);
    while (cur < maxRank && spent < pointBudget && player->GetFreeTalentPoints() > 0)
    {
        if (!player->LearnTalent(t->TalentID, cur))
            break;
        ++cur;
        ++spent;
    }
    return spent;
}

static void FillTab(Player* player, uint32 tab, uint32 maxPoints, bool reserveCapstone)
{
    if (!tab || !maxPoints)
        return;

    std::vector<TalentEntry const*> talents;
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
        if (TalentEntry const* t = sTalentStore.LookupEntry(i))
            if (t->TalentTab == tab && TalentMaxRank(t) > 0)
                talents.push_back(t);

    if (talents.empty())
        return;

    std::sort(talents.begin(), talents.end(), TalentLess());

    uint32 startSpent = PointsSpentInTab(player, tab);
    uint32 budget = maxPoints;

    // Phase A: fill top-down, but keep one point back so that the capstone (deepest talent) can be reached.
    uint32 phaseA = (reserveCapstone && budget > 0) ? budget - 1 : budget;
    for (int pass = 0; pass < 16 && phaseA > 0 && player->GetFreeTalentPoints() > 0; ++pass)
    {
        bool progress = false;
        for (size_t i = 0; i < talents.size() && phaseA > 0; ++i)
        {
            uint32 got = LearnTalentRanks(player, talents[i], phaseA);
            if (got)
            {
                progress = true;
                phaseA -= got;
            }
        }
        if (!progress)
            break;
    }

    // Phase B: whatever is left goes to the deepest talents first.
    uint32 used = PointsSpentInTab(player, tab) - startSpent;
    uint32 remaining = budget > used ? budget - used : 0;
    if (remaining && player->GetFreeTalentPoints() > 0)
    {
        std::sort(talents.begin(), talents.end(), TalentDeeperFirst());
        for (int pass = 0; pass < 8 && remaining > 0 && player->GetFreeTalentPoints() > 0; ++pass)
        {
            bool progress = false;
            for (size_t i = 0; i < talents.size() && remaining > 0; ++i)
            {
                uint32 got = LearnTalentRanks(player, talents[i], remaining);
                if (got)
                {
                    progress = true;
                    remaining -= got;
                }
            }
            if (!progress)
                break;
        }
    }
}

void ApplyTalents(Player* player, uint8 specIndex)
{
    if (player->getLevel() < 10)
        return;

    uint8 cls = player->getClass();
    uint32 primary = GetTalentTab(cls, specIndex);
    if (!primary)
        return;

    // Fresh character: nothing to reset. Only wipe if a different primary tree is already chosen.
    uint32 current = player->GetPrimaryTalentTree(player->GetActiveSpec());
    if (current && current != primary)
        player->ResetTalents(true);

    uint32 total = player->GetFreeTalentPoints();
    // The primary tree takes up to 31 points (the game requires 31 before a second tree can be used).
    uint32 primaryPoints = std::min<uint32>(total, 31);
    FillTab(player, primary, primaryPoints, true);

    // Remaining points (levels 80+) into a secondary tree.
    if (player->GetFreeTalentPoints() > 0 && PointsSpentInTab(player, primary) >= 31)
    {
        uint32 secondary = GetTalentTab(cls, uint8((specIndex + 1) % SPEC_COUNT));
        FillTab(player, secondary, player->GetFreeTalentPoints(), false);
    }

    player->UpdateMastery();
}

// ----------------------------------------------------------------------------------------
// Gear
// ----------------------------------------------------------------------------------------

namespace
{
    enum StatProfile
    {
        SP_STR_DPS,
        SP_STR_TANK,
        SP_AGI_DPS,
        SP_AGI_RANGED,
        SP_AGI_TANK,
        SP_CASTER,
        SP_HEALER,
        SP_SPIRIT_CASTER,        // shadow priest
        SP_COUNT
    };

    struct StatWeights
    {
        float w[ITEM_MOD_EXTRA_ARMOR + 1];
    };

    StatWeights g_weights[SP_COUNT];
    bool g_weightsBuilt = false;

    void BuildWeights()
    {
        if (g_weightsBuilt)
            return;
        g_weightsBuilt = true;

        for (int p = 0; p < SP_COUNT; ++p)
            for (int i = 0; i <= ITEM_MOD_EXTRA_ARMOR; ++i)
                g_weights[p].w[i] = 0.0f;

        // helper lambda-like macro (C++03 friendly)
        #define W(profile, stat, val) g_weights[profile].w[stat] = val

        // Strength melee DPS
        W(SP_STR_DPS, ITEM_MOD_STRENGTH, 1.0f);  W(SP_STR_DPS, ITEM_MOD_AGILITY, -0.1f); W(SP_STR_DPS, ITEM_MOD_STAMINA, 0.2f);
        W(SP_STR_DPS, ITEM_MOD_INTELLECT, -0.6f); W(SP_STR_DPS, ITEM_MOD_SPIRIT, -0.6f); W(SP_STR_DPS, ITEM_MOD_SPELL_POWER, -0.6f);
        W(SP_STR_DPS, ITEM_MOD_HIT_RATING, 0.8f); W(SP_STR_DPS, ITEM_MOD_EXPERTISE_RATING, 0.7f); W(SP_STR_DPS, ITEM_MOD_CRIT_RATING, 0.55f);
        W(SP_STR_DPS, ITEM_MOD_HASTE_RATING, 0.5f); W(SP_STR_DPS, ITEM_MOD_MASTERY_RATING, 0.55f); W(SP_STR_DPS, ITEM_MOD_ATTACK_POWER, 0.4f);
        W(SP_STR_DPS, ITEM_MOD_HIT_MELEE_RATING, 0.8f); W(SP_STR_DPS, ITEM_MOD_CRIT_MELEE_RATING, 0.55f); W(SP_STR_DPS, ITEM_MOD_HASTE_MELEE_RATING, 0.5f);
        W(SP_STR_DPS, ITEM_MOD_DODGE_RATING, -0.1f); W(SP_STR_DPS, ITEM_MOD_PARRY_RATING, 0.1f); W(SP_STR_DPS, ITEM_MOD_RESILIENCE_RATING, 0.0f);

        // Strength tank
        W(SP_STR_TANK, ITEM_MOD_STRENGTH, 0.6f); W(SP_STR_TANK, ITEM_MOD_STAMINA, 1.0f); W(SP_STR_TANK, ITEM_MOD_AGILITY, 0.0f);
        W(SP_STR_TANK, ITEM_MOD_INTELLECT, -0.5f); W(SP_STR_TANK, ITEM_MOD_SPIRIT, -0.5f); W(SP_STR_TANK, ITEM_MOD_SPELL_POWER, -0.4f);
        W(SP_STR_TANK, ITEM_MOD_DODGE_RATING, 0.7f); W(SP_STR_TANK, ITEM_MOD_PARRY_RATING, 0.7f); W(SP_STR_TANK, ITEM_MOD_MASTERY_RATING, 0.6f);
        W(SP_STR_TANK, ITEM_MOD_HIT_RATING, 0.4f); W(SP_STR_TANK, ITEM_MOD_EXPERTISE_RATING, 0.5f); W(SP_STR_TANK, ITEM_MOD_HIT_MELEE_RATING, 0.4f);
        W(SP_STR_TANK, ITEM_MOD_CRIT_RATING, 0.1f); W(SP_STR_TANK, ITEM_MOD_HASTE_RATING, 0.1f); W(SP_STR_TANK, ITEM_MOD_BLOCK_RATING, 0.3f);
        W(SP_STR_TANK, ITEM_MOD_BLOCK_VALUE, 0.2f); W(SP_STR_TANK, ITEM_MOD_DEFENSE_SKILL_RATING, 0.5f);

        // Agility melee DPS
        W(SP_AGI_DPS, ITEM_MOD_AGILITY, 1.0f); W(SP_AGI_DPS, ITEM_MOD_STRENGTH, -0.1f); W(SP_AGI_DPS, ITEM_MOD_STAMINA, 0.2f);
        W(SP_AGI_DPS, ITEM_MOD_INTELLECT, -0.3f); W(SP_AGI_DPS, ITEM_MOD_SPIRIT, -0.6f); W(SP_AGI_DPS, ITEM_MOD_SPELL_POWER, -0.4f);
        W(SP_AGI_DPS, ITEM_MOD_HIT_RATING, 0.8f); W(SP_AGI_DPS, ITEM_MOD_EXPERTISE_RATING, 0.7f); W(SP_AGI_DPS, ITEM_MOD_CRIT_RATING, 0.6f);
        W(SP_AGI_DPS, ITEM_MOD_HASTE_RATING, 0.55f); W(SP_AGI_DPS, ITEM_MOD_MASTERY_RATING, 0.55f); W(SP_AGI_DPS, ITEM_MOD_ATTACK_POWER, 0.4f);
        W(SP_AGI_DPS, ITEM_MOD_HIT_MELEE_RATING, 0.8f); W(SP_AGI_DPS, ITEM_MOD_CRIT_MELEE_RATING, 0.6f); W(SP_AGI_DPS, ITEM_MOD_HASTE_MELEE_RATING, 0.55f);

        // Agility ranged (hunter)
        W(SP_AGI_RANGED, ITEM_MOD_AGILITY, 1.0f); W(SP_AGI_RANGED, ITEM_MOD_STRENGTH, -0.3f); W(SP_AGI_RANGED, ITEM_MOD_STAMINA, 0.2f);
        W(SP_AGI_RANGED, ITEM_MOD_INTELLECT, -0.2f); W(SP_AGI_RANGED, ITEM_MOD_SPIRIT, -0.6f); W(SP_AGI_RANGED, ITEM_MOD_SPELL_POWER, -0.4f);
        W(SP_AGI_RANGED, ITEM_MOD_HIT_RATING, 0.8f); W(SP_AGI_RANGED, ITEM_MOD_CRIT_RATING, 0.6f); W(SP_AGI_RANGED, ITEM_MOD_HASTE_RATING, 0.55f);
        W(SP_AGI_RANGED, ITEM_MOD_MASTERY_RATING, 0.6f); W(SP_AGI_RANGED, ITEM_MOD_ATTACK_POWER, 0.35f); W(SP_AGI_RANGED, ITEM_MOD_RANGED_ATTACK_POWER, 0.4f);
        W(SP_AGI_RANGED, ITEM_MOD_HIT_RANGED_RATING, 0.8f); W(SP_AGI_RANGED, ITEM_MOD_CRIT_RANGED_RATING, 0.6f); W(SP_AGI_RANGED, ITEM_MOD_HASTE_RANGED_RATING, 0.55f);

        // Agility tank (bear)
        W(SP_AGI_TANK, ITEM_MOD_AGILITY, 1.0f); W(SP_AGI_TANK, ITEM_MOD_STAMINA, 0.9f); W(SP_AGI_TANK, ITEM_MOD_STRENGTH, -0.2f);
        W(SP_AGI_TANK, ITEM_MOD_INTELLECT, -0.3f); W(SP_AGI_TANK, ITEM_MOD_SPIRIT, -0.4f); W(SP_AGI_TANK, ITEM_MOD_SPELL_POWER, -0.3f);
        W(SP_AGI_TANK, ITEM_MOD_DODGE_RATING, 0.7f); W(SP_AGI_TANK, ITEM_MOD_MASTERY_RATING, 0.6f); W(SP_AGI_TANK, ITEM_MOD_HIT_RATING, 0.4f);
        W(SP_AGI_TANK, ITEM_MOD_EXPERTISE_RATING, 0.5f); W(SP_AGI_TANK, ITEM_MOD_HIT_MELEE_RATING, 0.4f); W(SP_AGI_TANK, ITEM_MOD_PARRY_RATING, -0.1f);
        W(SP_AGI_TANK, ITEM_MOD_CRIT_RATING, 0.2f); W(SP_AGI_TANK, ITEM_MOD_HASTE_RATING, 0.15f);

        // Caster DPS
        W(SP_CASTER, ITEM_MOD_INTELLECT, 0.9f); W(SP_CASTER, ITEM_MOD_SPELL_POWER, 1.0f); W(SP_CASTER, ITEM_MOD_STAMINA, 0.2f);
        W(SP_CASTER, ITEM_MOD_STRENGTH, -1.0f); W(SP_CASTER, ITEM_MOD_AGILITY, -0.8f); W(SP_CASTER, ITEM_MOD_ATTACK_POWER, -0.6f);
        W(SP_CASTER, ITEM_MOD_SPIRIT, -0.1f); W(SP_CASTER, ITEM_MOD_HIT_RATING, 0.85f); W(SP_CASTER, ITEM_MOD_HIT_SPELL_RATING, 0.85f);
        W(SP_CASTER, ITEM_MOD_HASTE_RATING, 0.65f); W(SP_CASTER, ITEM_MOD_HASTE_SPELL_RATING, 0.65f); W(SP_CASTER, ITEM_MOD_CRIT_RATING, 0.6f);
        W(SP_CASTER, ITEM_MOD_CRIT_SPELL_RATING, 0.6f); W(SP_CASTER, ITEM_MOD_MASTERY_RATING, 0.6f); W(SP_CASTER, ITEM_MOD_DODGE_RATING, -0.3f);
        W(SP_CASTER, ITEM_MOD_PARRY_RATING, -0.3f); W(SP_CASTER, ITEM_MOD_EXPERTISE_RATING, -0.5f);

        // Healer
        W(SP_HEALER, ITEM_MOD_INTELLECT, 0.9f); W(SP_HEALER, ITEM_MOD_SPELL_POWER, 1.0f); W(SP_HEALER, ITEM_MOD_SPIRIT, 0.6f);
        W(SP_HEALER, ITEM_MOD_STAMINA, 0.2f); W(SP_HEALER, ITEM_MOD_STRENGTH, -1.0f); W(SP_HEALER, ITEM_MOD_AGILITY, -0.8f);
        W(SP_HEALER, ITEM_MOD_ATTACK_POWER, -0.6f); W(SP_HEALER, ITEM_MOD_HASTE_RATING, 0.6f); W(SP_HEALER, ITEM_MOD_HASTE_SPELL_RATING, 0.6f);
        W(SP_HEALER, ITEM_MOD_CRIT_RATING, 0.5f); W(SP_HEALER, ITEM_MOD_CRIT_SPELL_RATING, 0.5f); W(SP_HEALER, ITEM_MOD_MASTERY_RATING, 0.55f);
        W(SP_HEALER, ITEM_MOD_MANA_REGENERATION, 0.4f); W(SP_HEALER, ITEM_MOD_HIT_RATING, -0.2f); W(SP_HEALER, ITEM_MOD_DODGE_RATING, -0.3f);
        W(SP_HEALER, ITEM_MOD_PARRY_RATING, -0.3f); W(SP_HEALER, ITEM_MOD_EXPERTISE_RATING, -0.5f);

        // Shadow priest
        g_weights[SP_SPIRIT_CASTER] = g_weights[SP_CASTER];
        W(SP_SPIRIT_CASTER, ITEM_MOD_SPIRIT, 0.45f);

        #undef W
    }

    StatProfile ProfileFor(uint8 cls, BotRole role, uint8 spec)
    {
        switch (cls)
        {
            case CLASS_WARRIOR:
            case CLASS_PALADIN:
            case CLASS_DEATH_KNIGHT:
                if (cls == CLASS_PALADIN && role == BOT_ROLE_HEALER)
                    return SP_HEALER;
                return role == BOT_ROLE_TANK ? SP_STR_TANK : SP_STR_DPS;
            case CLASS_HUNTER:   return SP_AGI_RANGED;
            case CLASS_ROGUE:    return SP_AGI_DPS;
            case CLASS_PRIEST:   return role == BOT_ROLE_HEALER ? SP_HEALER : SP_SPIRIT_CASTER;
            case CLASS_SHAMAN:
                if (role == BOT_ROLE_HEALER) return SP_HEALER;
                if (role == BOT_ROLE_MELEE_DPS) return SP_AGI_DPS;
                return SP_CASTER;
            case CLASS_DRUID:
                if (role == BOT_ROLE_HEALER) return SP_HEALER;
                if (role == BOT_ROLE_TANK) return SP_AGI_TANK;
                if (role == BOT_ROLE_MELEE_DPS) return SP_AGI_DPS;
                return SP_CASTER;
            default:             return SP_CASTER;
        }
        (void)spec;
    }

    // Which armor subclass (1 cloth, 2 leather, 3 mail, 4 plate) the class wears at this level.
    uint32 ArmorTypeFor(uint8 cls, uint8 level)
    {
        switch (cls)
        {
            case CLASS_WARRIOR:
            case CLASS_PALADIN:      return level >= 40 ? 4 : 3;
            case CLASS_DEATH_KNIGHT: return 4;
            case CLASS_HUNTER:
            case CLASS_SHAMAN:       return level >= 40 ? 3 : 2;
            case CLASS_ROGUE:
            case CLASS_DRUID:        return 2;
            default:                 return 1;
        }
    }

    std::vector<ItemTemplate const*> g_gearCache;
    bool g_gearBuilt = false;

    // PvP gear of the battleground / arena bots: ONLY epic items of the last Cataclysm season (Season 11, "Cataclysmic Gladiator's",
    // which also matches the "Elite Cataclysmic Gladiator's" weapons). The season is recognised by the item name
    // (PlayerBots.Gear.PvPSeasonName), so items of other seasons / expansions that may exist in item_template never qualify.
    // Items of the season that the general cache refuses (required skill / reputation / honor rank ...) are kept apart in
    // g_pvpCache and are only used for battleground / arena bots, so the gear of party and dungeon bots stays as it was.
    std::vector<ItemTemplate const*> g_pvpCache;
    std::set<uint32> g_pvpIds;                  // every PvP item (both caches)
    std::string g_pvpSeasonLow;                 // lower case season name; empty = no PvP items

    bool IsPvpItemTemplate(ItemTemplate const& t)
    {
        if (g_pvpSeasonLow.empty() || t.Quality != ITEM_QUALITY_EPIC)
            return false;
        std::string low = t.Name1;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        return low.find(g_pvpSeasonLow) != std::string::npos;
    }

    bool NameLooksBroken(std::string const& name)
    {
        static char const* bad[] = { "deprecated", "test ", "[ph]", "zzold", "(old)", "unused", "monster", "npc equip", "qa ", "dnd", "obsolete", NULL };
        std::string low = name;
        std::transform(low.begin(), low.end(), low.begin(), ::tolower);
        for (int i = 0; bad[i]; ++i)
            if (low.find(bad[i]) != std::string::npos)
                return true;
        return false;
    }
}

void BuildGearCache()
{
    if (g_gearBuilt)
        return;
    g_gearBuilt = true;
    BuildWeights();

    g_pvpSeasonLow = sPlayerBotMgr->Cfg().gearPvpSeason;
    std::transform(g_pvpSeasonLow.begin(), g_pvpSeasonLow.end(), g_pvpSeasonLow.begin(), ::tolower);

    ItemTemplateContainer const* store = sObjectMgr->GetItemTemplateStore();
    g_gearCache.reserve(30000);
    for (ItemTemplateContainer::const_iterator itr = store->begin(); itr != store->end(); ++itr)
    {
        ItemTemplate const& t = itr->second;
        if (t.Class != ITEM_CLASS_WEAPON && t.Class != ITEM_CLASS_ARMOR)
            continue;
        if (t.ItemLevel == 0 || t.InventoryType == INVTYPE_NON_EQUIP || t.InventoryType == INVTYPE_BAG || t.InventoryType == INVTYPE_TABARD || t.InventoryType == INVTYPE_BODY
            || t.InventoryType == INVTYPE_AMMO || t.InventoryType == INVTYPE_QUIVER || t.InventoryType == INVTYPE_RELIC || t.InventoryType == INVTYPE_THROWN)
            continue;
        if (t.Quality > ITEM_QUALITY_LEGENDARY || t.Quality == ITEM_QUALITY_ARTIFACT || t.Quality == ITEM_QUALITY_HEIRLOOM)
            continue;
        if (t.RandomProperty != 0 || t.RandomSuffix != 0 || t.ScalingStatDistribution != 0)
            continue;
        if (t.HolidayId != 0 || t.Duration != 0)
            continue;
        bool pvp = IsPvpItemTemplate(t);
        bool restricted = t.RequiredSkill != 0 || t.RequiredSpell != 0 || t.RequiredReputationFaction != 0 || t.RequiredHonorRank != 0;
        if (restricted && !pvp)
            continue;
        if (t.Bonding == BIND_QUEST_ITEM)
            continue;
        if (t.StartQuest != 0)
            continue;
        if (NameLooksBroken(t.Name1))
            continue;
        if (pvp)
            g_pvpIds.insert(t.ItemId);
        if (restricted)
            g_pvpCache.push_back(&t);               // PvP item with a requirement: only for battleground / arena bots
        else
            g_gearCache.push_back(&t);
    }

    sLog->outInfo(LOG_FILTER_SERVER_LOADING, ">> PlayerBots: gear cache built, %u candidate items, %u PvP items", uint32(g_gearCache.size()), uint32(g_pvpIds.size()));
}

namespace
{
    float ScoreItem(ItemTemplate const* t, StatWeights const& wt, bool tank)
    {
        float score = 0.0f;
        for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            uint32 type = t->ItemStat[i].ItemStatType;
            int32 val = t->ItemStat[i].ItemStatValue;
            if (!val)
                continue;
            if (type <= ITEM_MOD_EXTRA_ARMOR)
                score += wt.w[type] * float(val);
        }
        // armor value matters for tanks, dps / dmg for weapons handled by the caller
        if (tank)
            score += 0.02f * float(t->Armor);
        // tiny ilvl tie-breaker so that equal stat sums prefer higher item level
        score += 0.05f * float(t->ItemLevel);
        return score;
    }

    // PvP items of a bot that fights in battlegrounds / arenas: they always beat non-PvP items, and among them the highest
    // item level (= the last rank / season) wins; the stat weights decide between pieces of the same level. A piece whose
    // primary stat does not suit the class (intellect plate for a warrior) gets no bonus.
    float PvpBonus(ItemTemplate const* t, StatWeights const& wt, float baseScore)
    {
        if (baseScore <= 0.0f)
            return 0.0f;
        for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            uint32 type = t->ItemStat[i].ItemStatType;
            if (t->ItemStat[i].ItemStatValue > 0 && (type == ITEM_MOD_STRENGTH || type == ITEM_MOD_AGILITY || type == ITEM_MOD_INTELLECT) && wt.w[type] < 0.0f)
                return 0.0f;
        }
        return 100000.0f + 8.0f * float(t->ItemLevel);
    }

    float WeaponDpsScore(ItemTemplate const* t, bool preferSlow)
    {
        float s = t->DPS * 6.0f;
        if (preferSlow)
            s += float(t->Delay) / 1000.0f * 2.0f;
        return s;
    }

    struct Pick
    {
        Pick() : item(NULL), score(-1e9f) { }
        ItemTemplate const* item;
        float score;
    };
}

void ClearEquipment(Player* player)
{
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (slot == EQUIPMENT_SLOT_TABARD || slot == EQUIPMENT_SLOT_BODY)
            continue;
        if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            player->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
    }
}

void GiveHunterPet(Player* player)
{
    if (player->getClass() != CLASS_HUNTER || player->GetPet())
        return;

    PetSlot slot = player->getSlotForNewPet();
    if (slot == PET_SLOT_FULL_LIST)
        return;

    // best matching tameable (non exotic) normal beast for the level
    CreatureTemplateContainer const* store = sObjectMgr->GetCreatureTemplates();
    uint32 bestEntry = 0;
    int32 bestDiff = 1000;
    uint32 seen = 0;
    int32 lvl = player->getLevel();
    for (CreatureTemplateContainer::const_iterator itr = store->begin(); itr != store->end(); ++itr)
    {
        CreatureTemplate const& ct = itr->second;
        if (!ct.isTameable(false) || ct.rank != 0)
            continue;
        int32 diff = std::abs(int32(ct.minlevel) - lvl);
        if (diff < bestDiff)
        {
            bestDiff = diff;
            bestEntry = ct.Entry;
            seen = 1;
        }
        else if (diff == bestDiff && urand(0, seen++) == 0)       // random pick among equals (reservoir sampling)
            bestEntry = ct.Entry;
    }
    if (!bestEntry)
        return;

    if (Pet* pet = player->CreateTamedPetFrom(bestEntry, 13481))
    {
        pet->SavePet(slot);
        // The pet was never added to the world, but InitStatsForLevel applied auras to it: without this cleanup
        // ~Unit() hits ASSERT(m_appliedAuras.empty()) and the whole server crashes.
        pet->CleanupsBeforeDelete();
        delete pet;                         // the AI summons it with Call Pet (883)
    }
}

void EquipBestGear(Player* player, uint8 specIndex)
{
    if (!g_gearBuilt)
        BuildGearCache();
    ClearEquipment(player);

    PlayerBotConfig const& cfg = sPlayerBotMgr->Cfg();
    uint8 cls = player->getClass();
    uint8 level = player->getLevel();
    BotRole role = RoleForSpec(cls, specIndex);
    // The caller may have a different role in mind than the spec implies (e.g. feral druid tank). It passes the role through spec only,
    // so for druid/paladin feral/prot we additionally look at what the AI wants via the stored role on the session's AI.
    // Bots of the battleground / arena system wear the best PvP gear (highest rank / item level) there is.
    bool pvpMode = false;
    if (PlayerBotAI* ai = sPlayerBotMgr->GetAI(player))
    {
        role = ai->GetRole();
        pvpMode = cfg.gearPvp && ai->GetKind() == BOT_KIND_BATTLE;
    }

    StatWeights const& wt = g_weights[ProfileFor(cls, role, specIndex)];
    bool tank = (role == BOT_ROLE_TANK);
    uint32 armorType = ArmorTypeFor(cls, level);
    uint32 classMask = player->getClassMask();

    // ---- weapon policy ----
    bool wants2H = false, wantsShield = false, wantsDual = false, wantsDaggers = false, wantsCasterWeapon = false, wantsRangedWeapon = false;
    switch (cls)
    {
        case CLASS_WARRIOR:       wants2H = (role != BOT_ROLE_TANK); wantsShield = (role == BOT_ROLE_TANK); break;
        case CLASS_PALADIN:       wants2H = (role == BOT_ROLE_MELEE_DPS); wantsShield = (role != BOT_ROLE_MELEE_DPS); break;
        case CLASS_DEATH_KNIGHT:  wants2H = true; break;
        case CLASS_HUNTER:        wants2H = true; wantsRangedWeapon = true; break;
        case CLASS_ROGUE:         wantsDual = true; wantsDaggers = (specIndex == 0 || specIndex == 2); break;
        case CLASS_SHAMAN:        wantsDual = (role == BOT_ROLE_MELEE_DPS); wantsShield = (role != BOT_ROLE_MELEE_DPS); break;
        case CLASS_DRUID:         wants2H = true; break;
        case CLASS_PRIEST:
        case CLASS_MAGE:
        case CLASS_WARLOCK:       wantsCasterWeapon = true; wantsRangedWeapon = true; break;
        default: break;
    }

    // Up to 8 attempts: an item the core refuses to equip is blacklisted and the next best candidate is tried for that slot.
    std::set<uint32> excluded;
    for (int attempt = 0; attempt < 8; ++attempt)
    {
        bool anyFailed = false;
        // Best candidate per slot type
        Pick head, neck, shoulders, chest, waist, legs, feet, wrists, hands, back;
        Pick rings[2], trinkets[2];
        Pick mh2H, mh1H, ohWeapon, ohShield, ohHeld, ranged;

        size_t candidates = g_gearCache.size() + (pvpMode ? g_pvpCache.size() : 0);
        for (size_t n = 0; n < candidates; ++n)
        {
            ItemTemplate const* t = n < g_gearCache.size() ? g_gearCache[n] : g_pvpCache[n - g_gearCache.size()];
            bool pvpItem = pvpMode && g_pvpIds.find(t->ItemId) != g_pvpIds.end();
            if (t->RequiredLevel > level)
                continue;
            // battle bots never wear legendary (or better) items: epic at most, even where the config allows more
            if (!pvpItem && t->Quality > (pvpMode ? std::min<uint32>(cfg.gearMaxQuality, ITEM_QUALITY_EPIC) : cfg.gearMaxQuality))
                continue;
            if (pvpMode && t->Quality > ITEM_QUALITY_EPIC)
                continue;
            if (!(t->AllowableClass & classMask) || !(t->AllowableRace & player->getRaceMask()))
                continue;
            if ((t->Flags2 & ITEM_FLAGS_EXTRA_HORDE_ONLY) && player->GetTeam() != HORDE)
                continue;
            if ((t->Flags2 & ITEM_FLAGS_EXTRA_ALLIANCE_ONLY) && player->GetTeam() != ALLIANCE)
                continue;
            if (!pvpItem && cfg.gearMaxIlvl && t->ItemLevel > cfg.gearMaxIlvl)
                continue;
            if (!excluded.empty() && excluded.find(t->ItemId) != excluded.end())
                continue;
            // never let a low level bot wear items far above its level (unscaled green "of the Whale" style stuff is already excluded)
            if (t->RequiredLevel + 20 < level && level < 80 && t->Quality >= ITEM_QUALITY_EPIC && false)
                continue;

            if (t->Class == ITEM_CLASS_ARMOR)
            {
                bool armorPiece = false;
                switch (t->InventoryType)
                {
                    case INVTYPE_HEAD: case INVTYPE_SHOULDERS: case INVTYPE_CHEST: case INVTYPE_ROBE: case INVTYPE_WAIST:
                    case INVTYPE_LEGS: case INVTYPE_FEET: case INVTYPE_WRISTS: case INVTYPE_HANDS:
                        armorPiece = true; break;
                    default: break;
                }
                if (armorPiece && t->SubClass != armorType)
                {
                    // allow the next lower type only if nothing better exists for this class at this level (handled by score penalty)
                    continue;
                }
                if (t->InventoryType == INVTYPE_CLOAK && t->SubClass != ITEM_SUBCLASS_ARMOR_CLOTH)
                    continue;
                if (t->InventoryType == INVTYPE_SHIELD && t->SubClass != ITEM_SUBCLASS_ARMOR_SHIELD)
                    continue;
                if ((t->InventoryType == INVTYPE_FINGER || t->InventoryType == INVTYPE_NECK || t->InventoryType == INVTYPE_TRINKET) && t->SubClass != ITEM_SUBCLASS_ARMOR_MISCELLANEOUS)
                    continue;

                float s = ScoreItem(t, wt, tank);
                if (pvpItem)
                    s += PvpBonus(t, wt, s);
                Pick* slotPick = NULL;
                switch (t->InventoryType)
                {
                    case INVTYPE_HEAD:      slotPick = &head; break;
                    case INVTYPE_NECK:      slotPick = &neck; break;
                    case INVTYPE_SHOULDERS: slotPick = &shoulders; break;
                    case INVTYPE_CHEST:
                    case INVTYPE_ROBE:      slotPick = &chest; break;
                    case INVTYPE_WAIST:     slotPick = &waist; break;
                    case INVTYPE_LEGS:      slotPick = &legs; break;
                    case INVTYPE_FEET:      slotPick = &feet; break;
                    case INVTYPE_WRISTS:    slotPick = &wrists; break;
                    case INVTYPE_HANDS:     slotPick = &hands; break;
                    case INVTYPE_CLOAK:     slotPick = &back; break;
                    case INVTYPE_SHIELD:    slotPick = wantsShield ? &ohShield : NULL; break;
                    case INVTYPE_HOLDABLE:  slotPick = (wantsCasterWeapon || (cls == CLASS_PRIEST)) ? &ohHeld : NULL; break;
                    case INVTYPE_FINGER:
                        if (s > rings[0].score) { rings[1] = rings[0]; rings[0].item = t; rings[0].score = s; }
                        else if (t != rings[0].item && s > rings[1].score) { rings[1].item = t; rings[1].score = s; }
                        continue;
                    case INVTYPE_TRINKET:
                        if (s > trinkets[0].score) { trinkets[1] = trinkets[0]; trinkets[0].item = t; trinkets[0].score = s; }
                        else if (t != trinkets[0].item && s > trinkets[1].score) { trinkets[1].item = t; trinkets[1].score = s; }
                        continue;
                    default: break;
                }
                if (slotPick && s > slotPick->score)
                {
                    slotPick->item = t;
                    slotPick->score = s;
                }
                continue;
            }

            // ---- weapons ----
            // does the class know the skill? (we granted them in LearnProficiencies)
            uint32 skill = 0;
            switch (t->SubClass)
            {
                case ITEM_SUBCLASS_WEAPON_AXE:     skill = SKILL_AXES; break;
                case ITEM_SUBCLASS_WEAPON_AXE2:    skill = SKILL_2H_AXES; break;
                case ITEM_SUBCLASS_WEAPON_BOW:     skill = SKILL_BOWS; break;
                case ITEM_SUBCLASS_WEAPON_GUN:     skill = SKILL_GUNS; break;
                case ITEM_SUBCLASS_WEAPON_MACE:    skill = SKILL_MACES; break;
                case ITEM_SUBCLASS_WEAPON_MACE2:   skill = SKILL_2H_MACES; break;
                case ITEM_SUBCLASS_WEAPON_POLEARM: skill = SKILL_POLEARMS; break;
                case ITEM_SUBCLASS_WEAPON_SWORD:   skill = SKILL_SWORDS; break;
                case ITEM_SUBCLASS_WEAPON_SWORD2:  skill = SKILL_2H_SWORDS; break;
                case ITEM_SUBCLASS_WEAPON_STAFF:   skill = SKILL_STAVES; break;
                case ITEM_SUBCLASS_WEAPON_FIST_WEAPON:    skill = SKILL_FIST_WEAPONS; break;
                case ITEM_SUBCLASS_WEAPON_DAGGER:  skill = SKILL_DAGGERS; break;
                case ITEM_SUBCLASS_WEAPON_CROSSBOW:skill = SKILL_CROSSBOWS; break;
                case ITEM_SUBCLASS_WEAPON_WAND:    skill = SKILL_WANDS; break;
                default: break;
            }
            if (!skill || !player->HasSkill(skill))
                continue;

            float pb = pvpItem ? PvpBonus(t, wt, ScoreItem(t, wt, false)) : 0.0f;
            float s = ScoreItem(t, wt, false) + WeaponDpsScore(t, cls == CLASS_ROGUE && wantsDaggers && false) + pb;

            switch (t->InventoryType)
            {
                case INVTYPE_2HWEAPON:
                    if (!wants2H && !(wantsCasterWeapon && t->SubClass == ITEM_SUBCLASS_WEAPON_STAFF))
                        break;
                    if (cls == CLASS_DRUID && t->SubClass != ITEM_SUBCLASS_WEAPON_STAFF && t->SubClass != ITEM_SUBCLASS_WEAPON_MACE2 && t->SubClass != ITEM_SUBCLASS_WEAPON_POLEARM)
                        break;
                    if (cls == CLASS_HUNTER)
                        s = ScoreItem(t, wt, false) + pb;         // stat stick only
                    if (s > mh2H.score) { mh2H.item = t; mh2H.score = s; }
                    break;
                case INVTYPE_WEAPON:
                case INVTYPE_WEAPONMAINHAND:
                case INVTYPE_WEAPONOFFHAND:
                {
                    if (wantsDaggers && t->SubClass != ITEM_SUBCLASS_WEAPON_DAGGER && t->InventoryType != INVTYPE_WEAPONOFFHAND)
                        break;
                    if (t->InventoryType != INVTYPE_WEAPONOFFHAND && (wantsShield || wantsCasterWeapon || wantsDual || wants2H == false))
                    {
                        if (s > mh1H.score) { mh1H.item = t; mh1H.score = s; }
                    }
                    if (wantsDual && t->InventoryType != INVTYPE_WEAPONMAINHAND)
                    {
                        if (t->SubClass != ITEM_SUBCLASS_WEAPON_DAGGER || !wantsDaggers || true)
                            if (s > ohWeapon.score && t != mh1H.item) { ohWeapon.item = t; ohWeapon.score = s; }
                    }
                    break;
                }
                case INVTYPE_RANGED:
                case INVTYPE_RANGEDRIGHT:
                    if (!wantsRangedWeapon)
                        break;
                    if (cls == CLASS_HUNTER)
                    {
                        if (t->SubClass != ITEM_SUBCLASS_WEAPON_BOW && t->SubClass != ITEM_SUBCLASS_WEAPON_GUN && t->SubClass != ITEM_SUBCLASS_WEAPON_CROSSBOW)
                            break;
                        s = WeaponDpsScore(t, false) + ScoreItem(t, wt, false) + pb;
                    }
                    else if (t->SubClass != ITEM_SUBCLASS_WEAPON_WAND)
                        break;
                    if (s > ranged.score) { ranged.item = t; ranged.score = s; }
                    break;
                default:
                    break;
            }
        }

        // A dual wielder needs two one-handers; make sure the off-hand differs when only one candidate was found
        if (wantsDual && mh1H.item && ohWeapon.item == mh1H.item)
            ohWeapon = Pick();

        struct SlotItem { uint8 slot; ItemTemplate const* item; };
        std::vector<SlotItem> plan;
        #define ADD(slot, pick) if ((pick).item) { SlotItem si = { slot, (pick).item }; plan.push_back(si); }
        ADD(EQUIPMENT_SLOT_HEAD, head)
        ADD(EQUIPMENT_SLOT_NECK, neck)
        ADD(EQUIPMENT_SLOT_SHOULDERS, shoulders)
        ADD(EQUIPMENT_SLOT_CHEST, chest)
        ADD(EQUIPMENT_SLOT_WAIST, waist)
        ADD(EQUIPMENT_SLOT_LEGS, legs)
        ADD(EQUIPMENT_SLOT_FEET, feet)
        ADD(EQUIPMENT_SLOT_WRISTS, wrists)
        ADD(EQUIPMENT_SLOT_HANDS, hands)
        ADD(EQUIPMENT_SLOT_BACK, back)
        ADD(EQUIPMENT_SLOT_FINGER1, rings[0])
        ADD(EQUIPMENT_SLOT_FINGER2, rings[1])
        ADD(EQUIPMENT_SLOT_TRINKET1, trinkets[0])
        ADD(EQUIPMENT_SLOT_TRINKET2, trinkets[1])

        // weapons: choose between a two-hander and a 1H(+OH) setup
        if (wants2H && mh2H.item)
        {
            ADD(EQUIPMENT_SLOT_MAINHAND, mh2H)
        }
        else if (wantsCasterWeapon && mh2H.item && (!mh1H.item || mh2H.score >= mh1H.score + ohHeld.score))
        {
            ADD(EQUIPMENT_SLOT_MAINHAND, mh2H)
        }
        else
        {
            ADD(EQUIPMENT_SLOT_MAINHAND, mh1H)
            if (wantsShield) { ADD(EQUIPMENT_SLOT_OFFHAND, ohShield) }
            else if (wantsDual) { ADD(EQUIPMENT_SLOT_OFFHAND, ohWeapon) }
            else if (wantsCasterWeapon) { ADD(EQUIPMENT_SLOT_OFFHAND, ohHeld) }
        }
        ADD(EQUIPMENT_SLOT_RANGED, ranged)
        #undef ADD

        if (attempt == 0 && pvpMode)
        {
            static bool warnedNoPvp = false;
            uint32 pvpPieces = 0;
            for (size_t i = 0; i < plan.size(); ++i)
                if (g_pvpIds.find(plan[i].item->ItemId) != g_pvpIds.end())
                    ++pvpPieces;
            if (!pvpPieces && !warnedNoPvp)
            {
                warnedNoPvp = true;
                sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: battle bot %s (class %u level %u) got no PvP item: item_template has %u epic items named \"%s\"",
                               player->GetName().c_str(), uint32(cls), uint32(level), uint32(g_pvpIds.size()), cfg.gearPvpSeason.c_str());
            }
        }
        if (attempt == 0 && plan.size() < 8)
            sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: %s (race %u class %u level %u team %u): gear plan has only %u items out of %u candidates",
                           player->GetName().c_str(), uint32(player->getRace()), uint32(cls), uint32(level), uint32(player->GetTeam()), uint32(plan.size()), uint32(g_gearCache.size()));
        for (size_t i = 0; i < plan.size(); ++i)
        {
            uint16 dest = 0;
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, plan[i].slot))
                continue;                                   // filled in an earlier attempt
            InventoryResult res = player->CanEquipNewItem(plan[i].slot, dest, plan[i].item->ItemId, false);
            if (res != EQUIP_ERR_OK && attempt >= 7)
            {
                // last resort: nothing the core accepts was found for this slot - equip the pick anyway so the bot is never left naked
                sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: %s (race %u): forcing item %u into slot %u (core error %u)", player->GetName().c_str(), uint32(player->getRace()), plan[i].item->ItemId, uint32(plan[i].slot), uint32(res));
                player->EquipNewItem(uint16((INVENTORY_SLOT_BAG_0 << 8) | plan[i].slot), plan[i].item->ItemId, true);
                continue;
            }
            if (res != EQUIP_ERR_OK)
            {
                // the best candidate cannot be worn (race / skill / rule of the core): blacklist it and pick the next best on the next attempt
                excluded.insert(plan[i].item->ItemId);
                anyFailed = true;
                sLog->outInfo(LOG_FILTER_GENERAL, "PlayerBots: %s cannot equip item %u in slot %u (error %u), trying the next best", player->GetName().c_str(), plan[i].item->ItemId, uint32(plan[i].slot), uint32(res));
                continue;
            }
            player->EquipNewItem(dest, plan[i].item->ItemId, true);
        }
        if (!anyFailed)
            break;
    }

    // Hunters need ammo in 4.3.4? No - ammo was removed with Cataclysm. Nothing to do.
    player->AutoUnequipOffhandIfNeed();

    {
        uint32 worn = 0;
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                ++worn;
        if (worn < 8)
            sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: %s (race %u class %u level %u) only wears %u items, check item_template / DB2 data for this race (candidates scanned: %u)",
                           player->GetName().c_str(), uint32(player->getRace()), uint32(cls), uint32(level), worn, uint32(g_gearCache.size()));
    }

    // The dungeon finder caches what a player may queue for (level / item level) at login, when a bot is still naked and level 1.
    sLFGMgr->InitializeLockedDungeons(player);
}

// ----------------------------------------------------------------------------------------
// Clone
// ----------------------------------------------------------------------------------------

void CopyGearAndSpec(Player* source, Player* target)
{
    // talents of the active spec
    PlayerTalentMap const* talents = source->GetTalentMap(source->GetActiveSpec());
    if (talents && target->getLevel() >= 10)
    {
        std::vector<TalentEntry const*> wanted;
        for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
        {
            TalentEntry const* t = sTalentStore.LookupEntry(i);
            if (!t)
                continue;
            for (uint32 r = 0; r < MAX_TALENT_RANK; ++r)
                if (t->RankID[r] && talents->find(t->RankID[r]) != talents->end())
                {
                    wanted.push_back(t);
                    break;
                }
        }
        std::sort(wanted.begin(), wanted.end(), TalentLess());

        uint32 srcPrimary = source->GetPrimaryTalentTree(source->GetActiveSpec());
        if (target->GetPrimaryTalentTree(target->GetActiveSpec()) && target->GetPrimaryTalentTree(target->GetActiveSpec()) != srcPrimary)
            target->ResetTalents(true);

        // main tree first so that the secondary tree requirement (31 points) is satisfied in order
        for (int phase = 0; phase < 2; ++phase)
            for (int pass = 0; pass < 12; ++pass)
            {
                bool progress = false;
                for (size_t i = 0; i < wanted.size(); ++i)
                {
                    bool isMain = (wanted[i]->TalentTab == srcPrimary);
                    if ((phase == 0) != isMain)
                        continue;
                    uint32 want = TalentCurrentRank(source, wanted[i]);
                    uint32 cur = TalentCurrentRank(target, wanted[i]);
                    while (cur < want && target->GetFreeTalentPoints() > 0 && target->LearnTalent(wanted[i]->TalentID, cur))
                    {
                        ++cur;
                        progress = true;
                    }
                }
                if (!progress)
                    break;
            }
        target->UpdateMastery();
    }

    // gear
    ClearEquipment(target);
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (slot == EQUIPMENT_SLOT_TABARD || slot == EQUIPMENT_SLOT_BODY)
            continue;
        Item* item = source->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!item)
            continue;
        uint16 dest = 0;
        if (target->CanEquipNewItem(slot, dest, item->GetEntry(), false) == EQUIP_ERR_OK)
        {
            if (Item* newItem = target->EquipNewItem(dest, item->GetEntry(), true))
            {
                // keep enchants of the original
                for (uint32 ench = PERM_ENCHANTMENT_SLOT; ench < MAX_ENCHANTMENT_SLOT; ++ench)
                    if (uint32 id = item->GetEnchantmentId(EnchantmentSlot(ench)))
                        newItem->SetEnchantment(EnchantmentSlot(ench), id, 0, 0);
            }
        }
    }
    target->AutoUnequipOffhandIfNeed();
    sLFGMgr->InitializeLockedDungeons(target);
}

} // namespace PlayerBotSetup
