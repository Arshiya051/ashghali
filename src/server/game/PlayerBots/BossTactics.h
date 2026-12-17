/*
 * PlayerBots (Cataclysm 4.3.4) - boss knowledge: what the bots know about dungeon / raid encounters.
 * GPL v2+, see PlayerBotMgr.h
 */

#ifndef BOSSTACTICS_H
#define BOSSTACTICS_H

#include "Common.h"
#include <set>
#include <string>
#include <vector>

class Unit;

struct BossTactic
{
    struct Swap
    {
        std::set<uint32> auras;     // debuff ids (all spells with the name)
        uint32           stacks;    // swap tanks at this many stacks
    };

    std::string                 names;
    std::string                 instance;
    std::string                 note;
    std::vector<std::string>    nameList;       // lower case creature names this entry applies to
    std::set<uint32>            avoid;          // ground / cone effects that must be left
    std::set<uint32>            interrupt;      // casts that must be interrupted
    std::set<uint32>            dispel;         // harmful auras to dispel at once
    std::set<uint32>            nodispel;       // auras that must not be dispelled
    std::set<uint32>            runout;         // self aura: leave the group
    std::set<uint32>            stack;          // self aura: join the tank
    std::set<uint32>            raiddmg;        // casts that deal raid wide damage (healer cooldowns)
    std::vector<Swap>           swaps;
    std::vector<std::string>    kill;           // lower case add names, first = most important
    std::vector<std::string>    ignore;         // lower case unit names that are never attacked
    float                       spread;         // yards, 0 = default
    uint32                      burn;           // boss hp% below which heroism / bloodlust is used (0 = default 30)
};

// Phase / situation rules: "when <condition> the bots <do something>". Conditions and effects are data (BossRules.inc and
// the text file playerbot_rules.txt), the engine in BotBoss evaluates them every tick for every bot.
enum RuleRoles
{
    RR_TANK   = 1,
    RR_HEALER = 2,
    RR_MELEE  = 4,
    RR_RANGED = 8,
    RR_ALL    = 15
};

struct BossRule
{
    BossRule() : hpMin(0.0f), hpMax(100.0f), roles(RR_TANK | RR_HEALER | RR_MELEE | RR_RANGED), away(0.0f), hide(false),
        noAttack(false), spread(0.0f), stack(false), raid(false) { }

    std::vector<std::string> names;             // lower case boss names
    // ---- conditions (all that are given must hold) ----
    float                    hpMin, hpMax;      // boss health window in percent
    std::set<uint32>         bossAura;          // the boss has one of these auras
    std::set<uint32>         bossCast;          // the boss is casting one of these right now
    std::set<uint32>         selfAura;          // the bot itself has one of these auras
    std::set<uint32>         allyAura;          // any group member has one of these auras
    std::vector<std::string> addAlive;          // enemies whose name contains this are alive close by
    std::vector<std::string> addGone;           // ... and none of these are
    uint32                   roles;             // RuleRoles mask the rule applies to
    // ---- effects ----
    float                    away;              // stay at least this far from the boss
    bool                     hide;              // break the line of sight to the boss
    bool                     noAttack;          // do not attack the boss (switch to adds / wait)
    float                    spread;            // keep this distance to the group mates
    bool                     stack;             // stand with the tank
    bool                     raid;              // raid wide damage: healer cooldowns
    std::vector<std::string> kill;              // lower case names, first = most important (exact)
    std::string              text;
};

// what the rules of the moment ask the bot to do
struct BossRuleState
{
    BossRuleState() : away(0.0f), hide(false), noAttack(false), spread(0.0f), stack(false), raid(false), active(0) { }
    float                    away;
    bool                     hide;
    bool                     noAttack;
    float                    spread;
    bool                     stack;
    bool                     raid;
    uint32                   active;            // number of rules that matched
    std::vector<std::string> kill;
};

namespace BossTactics
{
    // rules of an encounter (empty when there are none)
    void FindRules(Unit const* boss, std::vector<BossRule const*>& out);
    uint32 RuleCount();

    // builds the tables, resolves spell names with the loaded Spell.dbc
    void Load();

    // tactic for a creature (by name) or NULL
    BossTactic const* Find(Unit const* unit);

    // dungeon / raid boss without special data
    bool IsBossLike(Unit const* unit);

    // 0 = most important ... -1 = not in the list
    int KillPriority(BossTactic const* tactic, Unit const* unit);
    bool IsIgnored(BossTactic const* tactic, Unit const* unit);

    // text lines for .partybot tactic
    void Describe(BossTactic const* tactic, std::vector<std::string>& lines);

    // find an entry by (part of) a name, for the .partybot tactic command
    BossTactic const* FindByName(std::string const& name);

    uint32 Count();
}

#endif
