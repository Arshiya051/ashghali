/*
 * PlayerBots (Cataclysm 4.3.4) - data driven class rotations.
 *
 * Every class/spec has a Rotation made of three priority lists. A generic executor (BotCombat) walks the lists
 * top to bottom and casts the first action whose conditions are met. Spells the character does not know (not
 * learned yet, wrong spec, wrong id for this DBC build) are skipped silently, so the tables are safe to extend.
 *
 * GPL v2+, see PlayerBotMgr.h
 */

#ifndef BOTCLASSDATA_H
#define BOTCLASSDATA_H

#include "Common.h"
#include "PlayerBotMgr.h"
#include <vector>

namespace BotClassData
{
    enum ActionKind
    {
        AK_DAMAGE,          // direct attack on the enemy target
        AK_DEBUFF,          // like AK_DAMAGE, but only when the target does not carry our aura yet
        AK_PBAOE,           // cast on self, hits enemies around us (needs minTargets)
        AK_AOE_DAMAGE,      // cast on the enemy, only when at least minTargets enemies are close to it
        AK_INTERRUPT,       // enemy that is casting
        AK_TAUNT,           // enemy attacking somebody else than us
        AK_AUTOSHOT,        // auto repeat ranged spell (Auto Shot, Shoot)
        AK_SELF_BUFF,       // self, when the aura is missing
        AK_COOLDOWN,        // self, in combat, usually only against strong enemies (AF_ELITE)
        AK_STANCE,          // self, when the aura (stance / form / presence) is missing
        AK_SELF_HEAL,       // self, when own hp is within window (defensives, self heals)
        AK_MANA_RESTORE,    // self, when own power is within window
        AK_GROUP_BUFF,      // every group member missing the aura
        AK_HEAL,            // lowest hp ally within window
        AK_HOT,             // lowest hp ally within window that misses the aura
        AK_AOE_HEAL,        // when at least minTargets allies are within the hp window
        AK_DISPEL,          // ally with a harmful aura of the given dispel mask (param)
        AK_RESURRECT,       // dead group member
        AK_PET_SUMMON,      // when no pet is out
        AK_PET_HEAL,        // pet hp within window
        AK_TOTEM,           // totem slot (param = summon slot 1..4) empty
        AK_WEAPON_IMBUE,    // weapon enchant missing (param 0 = main hand, 1 = off hand)
        AK_PET_COMMAND      // generic self cast that affects the pet / misc (always allowed in combat)
    };

    enum ActionFlags
    {
        AF_COMBAT      = 0x0001,    // only while in combat
        AF_OOC         = 0x0002,    // only while out of combat
        AF_MELEE       = 0x0004,    // needs melee range
        AF_BEHIND      = 0x0008,    // needs to stand behind the target
        AF_ELITE       = 0x0010,    // only against elites / bosses / much stronger enemies
        AF_HOLY_POWER  = 0x0020,    // comboMin / comboMax refer to holy power
        AF_NOT_MOVING  = 0x0040,    // do not use while moving
        AF_TANK_ONLY   = 0x0080,    // heal target preference: the tank
        AF_IGNORE_GCD  = 0x0100,    // off the global cooldown (interrupts, cooldowns)
        AF_RUNES       = 0x0200,    // death knight: comboMin refers to free (non death) runes of any kind
        AF_ECLIPSE_SOLAR = 0x0400,  // balance druid: Starfire: only while NOT in Solar Eclipse
        AF_ECLIPSE_LUNAR = 0x0800,  // balance druid: Wrath: only while NOT in Lunar Eclipse
        AF_RAGE_DUMP   = 0x1000,    // rage / runic power spender, only used when power is above pMin
        AF_RAID_CD     = 0x4000,    // raid wide cooldown: only while the boss casts raid damage / many allies are hurt
        AF_FALLBACK    = 0x2000     // only used when the previous entry of the list is NOT known (mutually exclusive buffs / pets)
    };

    struct Action
    {
        uint32 spell;
        uint8  kind;
        uint32 flags;
        uint32 aura;            // aura to look for (0 = same id as spell)
        uint32 reqSelfAura;     // aura the caster must have (proc based abilities), 0 = none
        uint32 noTargetAura;    // do not cast while the target carries this (e.g. Weakened Soul)
        int32  tHpMin, tHpMax;  // target hp window in percent
        int32  sHpMin, sHpMax;  // own hp window in percent
        int32  pMin, pMax;      // own primary power window in percent
        int32  comboMin, comboMax;
        int32  minTargets;
        int32  minDist;         // do not cast at targets closer than this (gap closers)
        int32  param;
        uint32 minInterval;     // ms between two casts of this action on the same target

        explicit Action(uint32 s, uint8 k, uint32 f = 0)
            : spell(s), kind(k), flags(f), aura(0), reqSelfAura(0), noTargetAura(0),
              tHpMin(0), tHpMax(100), sHpMin(0), sHpMax(100), pMin(0), pMax(100),
              comboMin(0), comboMax(255), minTargets(0), minDist(0), param(0), minInterval(0) { }

        Action& Aura(uint32 a)                  { aura = a; return *this; }
        Action& NeedSelfAura(uint32 a)          { reqSelfAura = a; return *this; }
        Action& NotOnTarget(uint32 a)           { noTargetAura = a; return *this; }
        Action& TargetHp(int32 mn, int32 mx)    { tHpMin = mn; tHpMax = mx; return *this; }
        Action& SelfHp(int32 mn, int32 mx)      { sHpMin = mn; sHpMax = mx; return *this; }
        Action& Power(int32 mn, int32 mx)       { pMin = mn; pMax = mx; return *this; }
        Action& Combo(int32 mn, int32 mx = 255) { comboMin = mn; comboMax = mx; return *this; }
        Action& Targets(int32 n)                { minTargets = n; return *this; }
        Action& MinDist(int32 d)                { minDist = d; return *this; }
        Action& Param(int32 p)                  { param = p; return *this; }
        Action& Interval(uint32 ms)             { minInterval = ms; return *this; }
    };

    typedef std::vector<Action> ActionList;

    struct Rotation
    {
        ActionList buffs;       // preparation: stances, self/group buffs, pets, weapon imbues, totems, resurrection
        ActionList support;     // reactive: heals, dispels, defensives, interrupts, taunts, mana restore
        ActionList combat;      // damage / threat dealing on the enemy target
        // positioning hints
        bool   melee;           // fights in melee range
        float  idealRange;      // preferred distance to the target for ranged users (0 = melee)
    };

    // Returns the rotation for the class + spec index (0..2) + role. Never NULL for valid classes.
    Rotation const* Get(uint8 classId, uint8 specIndex, BotRole role);

    // Logs every spell id in the tables that the loaded DBC does not know (helps to spot wrong ids quickly).
    void Validate();
}

#endif
