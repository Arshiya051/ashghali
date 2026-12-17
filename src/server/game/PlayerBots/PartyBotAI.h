/*
 * PlayerBots (Cataclysm 4.3.4) - party bot: follows its owner, assists, tanks / heals / deals damage.
 * GPL v2+, see PlayerBotMgr.h
 */

#ifndef PARTYBOTAI_H
#define PARTYBOTAI_H

#include "PlayerBotAI.h"
#include "BotCombat.h"
#include "BotBoss.h"
#include <string>
#include <vector>
#include <map>

class Group;

class PartyBotAI : public PlayerBotAI
{
    public:
        PartyBotAI(Player* me, uint64 ownerGuid, BotRole role, int8 specIndex);

        void OnEnterWorld();
        void UpdateAI(uint32 diff);
        void OnRoleChanged();

        void SetStay(bool stay);
        bool IsStay() const { return m_stay; }
        // the owner ordered an attack on this unit (0 = no order): it is fought before anything else until it dies
        void SetForcedTarget(uint64 guid) { m_forcedTarget = guid; }
        uint64 GetForcedTarget() const { return m_forcedTarget; }

        // human readable diagnostics for .partybot status
        void Describe(std::vector<std::string>& lines) const;

    protected:
        bool HandleDeath(uint32 diff);
        bool OwnerJumped(Player* owner);
        void TeleportToOwner(Player* owner);

    private:
        enum MoveMode { MOVE_NONE = 0, MOVE_FOLLOW, MOVE_CHASE };

        Player* GetOwner() const;
        void    LoadRotation();
        void    BuildContext(Player* owner, BotCombatContext& ctx);
        Unit*   PickTarget(Player* owner, BotCombatContext& ctx);
        Unit*   PickTargetRaw(Player* owner, BotCombatContext& ctx);
        bool    IsValidEnemy(Unit* unit, Player* owner) const;
        void    UpdateMovement(Player* owner, BotCombatContext& ctx);
        void    ManagePet(BotCombatContext& ctx);
        bool    TryCrowdControl(Player* owner, BotCombatContext& ctx);
        void    CheatRestore(uint32 diff, bool inCombat);
        void    UpdateLfg(uint32 diff);
        // Dragon Soul only: bot too far from the owner -> teleport, then summon, then 40x speed run (see PartyBotAI.cpp)
        bool    UpdateDragonSoulCatchUp(Player* owner);
        void    DsRestoreSpeed();
        void    StopMovement();
        void    StartFollow(Player* owner, float dist);
        void    StartChase(Unit* target, float dist);

        struct HpTrack { HpTrack() : pct(100.0f), time(0), dtps(0.0f) { } float pct; uint32 time; float dtps; };
        void    AnalyseGroup(BotCombatContext& ctx);
        void    CollectEnemies(Player* owner, BotCombatContext& ctx, std::vector<Unit*>& attackers);
        std::map<uint64, HpTrack> m_hpTrack;        // damage rate of every group member (healers look ahead with it)
        uint32      m_lastSwitch;                   // time the target was last changed (no flip flopping between adds)
        uint64      m_lastPick;

        BotCombat   m_combat;
        BotBoss     m_boss;
        float       m_followAngle;
        uint32      m_restTimer;
        MoveMode    m_moveMode;
        uint64      m_moveTarget;
        bool        m_stay;
        uint64      m_lastEnemy;
        uint32      m_nextManaCheat;
        uint32      m_lfgTimer;
        bool        m_lfgRoleSent;
        uint8       m_lfgAcceptTries;
        uint64      m_forcedTarget;
        bool        m_ownerPosValid;    // owner position sampled: used to notice an in-instance teleport of the owner
        uint32      m_ownerPosMap;
        float       m_ownerPosX, m_ownerPosY, m_ownerPosZ;
        bool        m_wasDead;          // died since the last AI update: the movement state is stale after the resurrection
        uint8       m_dsStage;          // Dragon Soul catch-up: 0 idle, 1 teleported, 2 summoned, 3 speed run
        uint32      m_dsStageAt;        // m_now when the current stage started
        bool        m_dsBoosted;        // run speed currently multiplied by the catch-up
};

#endif
