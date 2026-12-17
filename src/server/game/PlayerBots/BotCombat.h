/*
 * PlayerBots (Cataclysm 4.3.4) - generic rotation executor.
 * GPL v2+, see PlayerBotMgr.h
 */

#ifndef BOTCOMBAT_H
#define BOTCOMBAT_H

#include "Common.h"
#include "BotClassData.h"
#include <map>
#include <set>
#include <vector>

class Player;
class Unit;
class SpellInfo;
struct BossTactic;
#include "BossTactics.h"

struct BotCombatContext
{
    BotCombatContext() : enemy(NULL), tauntTarget(NULL), tank(NULL), enemiesNearTarget(0), enemiesNearMe(0),
        inCombat(false), moving(false), now(0), boss(NULL), tactic(NULL), raidDamage(false),
        mainTank(NULL), myTank(NULL), healerIndex(0), healerCount(1), lowestHp(100.0f) { }

    Unit*               enemy;              // current attack target (may be NULL)
    Unit*               tauntTarget;        // enemy that attacks a non-tank ally (may be NULL)
    Unit*               tank;               // group tank (may be NULL)
    std::vector<Unit*>  allies;             // living group members incl. the bot itself
    std::vector<Unit*>  deadAllies;         // dead group members in range
    uint32              enemiesNearTarget;
    uint32              enemiesNearMe;
    bool                inCombat;
    bool                moving;
    uint32              now;                // ms
    Unit*               boss;               // dungeon / raid boss that is being fought (may be NULL)
    BossTactic const*   tactic;             // what the bots know about this encounter (may be NULL)
    bool                raidDamage;         // raid wide damage is incoming
    BossRuleState       rules;              // what the phase rules of the encounter ask for right now

    // ---- group analysis (filled by the party AI every tick) ----
    Unit*               mainTank;           // the tank that holds the boss (lowest guid when no boss is fought)
    Unit*               myTank;             // the tank THIS healer looks after first (several healers share several tanks)
    uint32              healerIndex;        // position of this bot among the living healers of the group (0 = first)
    uint32              healerCount;
    float               lowestHp;           // lowest hp percent of the living group members
    std::vector<Unit*>  tanks;              // all living tanks, main tank first
    std::map<uint64, float>   dtps;         // guid -> damage taken, percent of max health per second (smoothed)
    std::map<uint64, BotRole> roles;        // guid -> role of every living group member
    std::vector<Unit*>  loose;              // enemies that fight the group and do not hit a tank
    std::vector<Unit*>  adds;               // adds of a boss fight (summoned / much weaker than the boss) that fight the group

    bool  IsTank(Unit const* u) const;
    float DamageRate(Unit const* u) const;
};

class BotCombat
{
    public:
        explicit BotCombat(Player* me) : m_me(me), m_rotation(NULL) { }

        void SetRotation(BotClassData::Rotation const* rotation) { m_rotation = rotation; m_failUntil.clear(); m_lastCast.clear(); m_pending.clear(); m_buffTries.clear(); m_buffBlock.clear(); }
        BotClassData::Rotation const* GetRotation() const { return m_rotation; }

        // Walks a list top to bottom and executes actions. Returns true if a GCD consuming spell was started.
        bool RunList(BotClassData::ActionList const& list, BotCombatContext& ctx, bool buffPhase);

        // Interrupts the most dangerous cast among these enemies (adds that cast, not only the current target).
        bool InterruptAny(std::vector<Unit*> const& enemies, BotCombatContext& ctx);

        // Casts a spell with all the usual pre-checks (range, LOS, cost). Returns true when the cast was started.
        bool CastOn(SpellInfo const* info, Unit* target, uint32 now);

        // Item (weapon enchant) target cast
        bool CastOnItem(SpellInfo const* info, class Item* item, uint32 now);

        // Helpers shared with the AI
        static bool IsStrongEnemy(Player* me, Unit* enemy);
        static uint32 CountEnemiesAround(Player* me, Unit* center, float radius);

    private:
        bool CheckCommon(BotClassData::Action const& a, SpellInfo const* info, BotCombatContext const& ctx) const;
        bool IntervalOk(uint32 spell, uint64 guid, uint32 interval, uint32 now) const;
        void MarkCast(uint32 spell, uint64 guid, uint32 now) { m_lastCast[std::make_pair(spell, guid)] = now; }
        bool HasOwnAura(Unit* unit, uint32 auraId) const;

        // ---- buff bookkeeping ----
        // true when the unit carries the buff the spell gives (explicit aura id, the spell id itself or an aura learned at runtime)
        bool HasBuff(Unit* unit, SpellInfo const* info, uint32 auraId) const;
        // protects against endless re-casting of a buff whose aura we cannot detect: false while (spell,target) is blocked
        bool BuffYieldsToOther(SpellInfo const* info) const;
        bool BuffAllowed(uint32 spell, uint64 guid, uint32 now) const;
        void NoteBuffCast(uint32 spell, uint64 guid, uint32 now);
        void ClearBuffTries(uint32 spell, uint64 guid);
        bool ManaOkForBuff(SpellInfo const* info) const;
        // after a cast has finished: remember which auras the spell really applied
        void TrackPending(SpellInfo const* info, Unit* target, uint32 now);
        void ResolvePending(uint32 now);

        Player*                                     m_me;
        BotClassData::Rotation const*               m_rotation;
        std::map<uint32, uint32>                    m_failUntil;        // spell -> time until which it is not retried
        std::map<std::pair<uint32, uint64>, uint32> m_lastCast;         // (spell, target guid) -> time

        struct PendingBuff
        {
            uint32 spell;
            uint64 target;
            uint32 time;
            std::set<uint32> before;
        };
        std::vector<PendingBuff>                    m_pending;
        std::map<uint32, std::set<uint32> >         m_learnedAuras;     // spell -> aura ids it really applies
        std::map<std::pair<uint32, uint64>, std::vector<uint32> > m_buffTries;
        std::map<std::pair<uint32, uint64>, uint32> m_buffBlock;        // (spell, target) -> blocked until
};

#endif
