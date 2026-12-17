/*
 * PlayerBots (Cataclysm 4.3.4) - battleground / arena bot.
 * Queues through the core queues, accepts the invitation, plays the objectives of the battleground (flags,
 * bases, towers) or fights an arena match, and leaves when the match is over. GPL v2+, see PlayerBotMgr.h
 */

#ifndef BATTLEBOTAI_H
#define BATTLEBOTAI_H

#include <vector>
#include "PlayerBotAI.h"
#include "BotCombat.h"

class Battleground;
class GameObject;

// Orders a real player can give to the battleground bots of his team (action bar of the addon)
enum BotOrder
{
    ORDER_NONE    = 0,
    ORDER_FLAG    = 1,      // take the enemy flag and bring it home (flag battlegrounds), take the flag in Eye of the Storm
    ORDER_CAPTURE = 2,      // capture the node / banner / tower closest to the commander and hold it
    ORDER_ATTACK  = 3,      // hunt the commander's target, otherwise the enemy
    ORDER_DEFEND  = 4,      // defend the own base / flag / boss
    ORDER_FOLLOW  = 5,      // follow the commander
    ORDER_STAY    = 6,      // hold the position (still fights what comes close)
    ORDER_ASSIST  = 7,      // attack what the commander attacks
    ORDER_MAX
};

class BattleBotAI : public PlayerBotAI
{
    public:
        BattleBotAI(Player* me, BotRole role, int8 specIndex);

        void OnEnterWorld();
        void UpdateAI(uint32 diff);
        void OnRoleChanged();

        // 0 = do nothing, otherwise the BattlegroundTypeId to queue for as soon as possible (cleared once queued)
        void SetPendingBattleground(uint32 bgTypeId) { m_pendingBg = bgTypeId; }
        uint32 GetPendingBattleground() const { return m_pendingBg; }
        void SetSlot(uint8 slot) { m_slot = slot; }
        uint8 GetSlot() const { return m_slot; }

        // order of a real player (see BotOrder); the commander is the player who gave it
        void SetOrder(uint32 order, uint64 commander, uint64 target = 0);
        uint32 GetOrder() const { return m_order; }

        // true when the bot is neither in a battleground nor in a queue
        bool IsIdle() const;
        // leaves every queue the bot is in (invited or not)
        void LeaveQueues();

    protected:
        bool HandleDeath(uint32 diff);

    private:
        struct Goal
        {
            Goal() : valid(false), x(0), y(0), z(0), stop(5.0f), prio(0) { }
            bool  valid;
            float x, y, z;
            float stop;
            int   prio;                 // 1 = objective bot (flag / banner taker): fights only what is close, the objective comes first
        };

        void LoadRotation();
        bool TryQueue();
        bool TryAcceptInvite();
        void UpdateInBattleground(uint32 diff);
        void Prepare(Battleground* bg);
        bool LeavePipe();                       // Dalaran Sewers: jump out of the starting pipe

        // targeting
        Player* FindEnemy(Battleground* bg, float range, bool arena) const;
        Player* FindPlayer(uint64 guid) const;
        Unit*   FindNpcEnemy(float range) const;

        // movement
        void MoveTo(float x, float y, float z, float stop);
        void MoveToEnemyBase(Battleground* bg);
        void FightMovement(Unit* enemy, BotClassData::Rotation const* rot);   // legacy, unused
        // "real character" movement: every step is on the ground, nothing is chased by the core's pet-like chase generator
        void StepTo(float x, float y, float z, float stop);     // short walk straight over the ground (<= 16 yd, line of sight)
        void Approach(float x, float y, float z, float stop);   // StepTo near, routed MoveTo far
        void CombatMove(Unit* enemy, BotClassData::Rotation const* rot);
        bool HealerAct(BotCombatContext& ctx, BotClassData::Rotation const* rot, Unit* enemy, bool& acted);
        void Watchdog(Unit* enemy, Goal const& goal, bool hold);
        void AddIgnore(uint64 guid, uint32 ms);
        bool IsIgnored(uint64 guid) const;
        bool HasBehindSpell(BotClassData::Rotation const* rot) const;

        // objectives (return the place to go to; carrier = bot carries a flag and must not stop to fight)
        void ObjectiveFlags(Battleground* bg, Goal& goal, Player*& forcedEnemy, bool& carrier);
        void ObjectiveEyeOfTheStorm(Battleground* bg, Goal& goal, Player*& forcedEnemy, bool& carrier);
        void ObjectiveNodes(Battleground* bg, Goal& goal);
        void ObjectiveBoss(Battleground* bg, Goal& goal);      // Alfterac Valley: kill the enemy general
        bool ClickObject(GameObject* go);
        void SendAreaTrigger(uint32 trigger);
        uint32 Duty() const;            // 0 = attacker, 1 = support, 2 = defender

        BotCombat   m_combat;
        uint32      m_pendingBg;
        uint32      m_queueTimer;
        uint32      m_moveTimer;
        uint32      m_leaveTimer;
        bool        m_resQueued;        // waiting in the spirit guide queue
        uint32      m_resWait;          // time spent as a ghost
        uint32      m_restoreTimer;
        uint32      m_actTimer;         // throttle for click / trigger actions
        uint64      m_target;
        uint8       m_slot;
        float       m_goalX, m_goalY, m_goalZ;
        // own long distance navigation (see MoveTo)
        std::vector<float> m_route;     // x,y,z triplets of the corners of the route to the goal
        float       m_routeGoalX, m_routeGoalY, m_routeGoalZ;
        uint32      m_routeTime;        // when the route was computed
        uint32      m_navIssue;         // when the last hop was ordered
        uint32      m_lastNav;          // last call of MoveTo (stuck sampling is only valid for consecutive calls)
        float       m_stuckX, m_stuckY;
        uint32      m_stuckSince;
        uint32      m_stuckLevel;
        bool        m_standStill;       // set while a banner / flag is being used: do not walk away
        uint32      m_clickGuid;        // banner the bot is currently "channeling"
        uint32      m_clickStart;
        uint32      m_clickLast;
        void        OnStuck(float gx, float gy, float gz);
        void        MoveToLegacy(float x, float y, float z);
        bool        m_routeComplete;    // the route really reaches the goal
        uint32      m_blindUntil;       // walk straight along the ground until then (dead end of the navigation mesh)
        uint32      m_incLog;           // last log of an incomplete route
        uint32      m_noPath;           // consecutive "no route" answers of the path finder
        uint32      m_sweepSince;       // generic battlegrounds: time the current patrol point was chosen
        uint32      m_sweepIdx;
        uint32      m_order;
        uint64      m_commander;
        uint64      m_orderTarget;      // the enemy that was selected when the attack order was given
        bool        m_orderInit;        // the order still has to pick its node / tower
        int32       m_orderTower;
        uint32      m_pipeSince;        // Dalaran Sewers: time the bot was first seen inside the pipe
        uint32      m_pipeTries;
        // node battlegrounds
        int32       m_node;
        uint32      m_nodeSince;
        uint32      m_nodeClicks;
        // eye of the storm tower rotation
        int32       m_tower;
        uint32      m_towerSince;
        // own brain of this bot (no state is shared with other bots)
        uint32      m_stepTime;
        uint32      m_snapTimer;        // report file: snapshot of this bot's decision
        uint64      m_logEnemy;
        bool        m_deathLogged;
        uint32      m_deathStart;
        float       m_stepGX, m_stepGY;
        uint32      m_faceTime;
        uint32      m_kiteTime;
        uint32      m_lastAct;          // last time the bot cast, swung, or walked (idle watchdog)
        float       m_wdX, m_wdY;
        uint64      m_ignoreGuid[4];    // enemies that could not be reached / hit for a while
        uint32      m_ignoreUntil[4];
};

#endif
