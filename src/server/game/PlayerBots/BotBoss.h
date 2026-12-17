/*
 * PlayerBots (Cataclysm 4.3.4) - encounter mechanics for bots: leave ground effects and frontal cones,
 * spread, run out with bombs, stay behind the boss, swap tanks, interrupt / dispel the right things,
 * heroism at the right time. The data comes from BossTactics, the generic rules work on every boss.
 * GPL v2+, see PlayerBotMgr.h
 */

#ifndef BOTBOSS_H
#define BOTBOSS_H

#include "Common.h"
#include "BotCombat.h"
#include "BossTactics.h"
#include <vector>

class Player;
class Unit;

namespace BossActions
{
    // interrupt rules + one interrupter per cast
    bool InterruptWanted(Player* me, BotCombatContext const& ctx, Unit* enemy, uint32 now);
    void NoteInterrupt(Player* me, Unit* enemy, uint32 now);
}

class BotBoss
{
    public:
        explicit BotBoss(Player* me) : m_me(me), m_busyUntil(0), m_nextCheck(0), m_lustBoss(0), m_lastBoss(0), m_faceCheck(0), m_ruleSpread(0.0f) { }

        // fills ctx.boss / ctx.tactic / ctx.raidDamage and lets a tank bot take over a boss from the other tank
        void Prepare(BotCombatContext& ctx, BotRole role, bool melee);

        // Evaluates the phase rules of a boss for this bot (what the encounter asks for right now)
        void Evaluate(Unit* boss, BotRole role, bool melee, std::vector<Unit*> const& allies, BossRuleState& rs);

        // Encounter movement. Returns true when the bot is busy with a mechanic (do not follow / chase this tick).
        bool Move(BotCombatContext& ctx, BotRole role, bool melee, bool stay);

        // Bloodlust / Heroism / Time Warp at the right moment
        bool Heroism(BotCombatContext& ctx, BotCombat& combat);

        bool Busy(uint32 now) const { return now < m_busyUntil; }

    private:
        struct Hazard
        {
            uint64 caster;
            uint32 spell;
            float  x, y, z, radius;
            uint32 until;
            bool   cone;
            float  arc, range;
        };

        void   ScanHazards(BotCombatContext const& ctx);
        bool   InHazard(float x, float y, float z, float margin, std::vector<Hazard> const& dyn) const;
        bool   FindSpot(BotCombatContext const& ctx, Unit* center, float const* radii, uint32 radiiCount,
                        int mode, float limit, float& ox, float& oy, float& oz, std::vector<Hazard> const& dyn) const;
        bool   GoTo(float x, float y, float z, uint32 now);
        float  BossLimit(BotRole role, bool melee) const;

        Player*             m_me;
        std::vector<Hazard> m_casts;        // ground casts that were seen (kept until they are done)
        uint32              m_busyUntil;
        uint32              m_nextCheck;
        uint64              m_lustBoss;
        uint64              m_lastBoss;
        uint32              m_faceCheck;        // next time the tank may turn the boss away from the group
        float               m_ruleSpread;       // spread distance asked by a rule (0 = none)
};

#endif
