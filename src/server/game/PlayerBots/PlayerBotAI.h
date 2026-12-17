/*
 * PlayerBots (Cataclysm 4.3.4) - base AI.
 * GPL v2+, see PlayerBotMgr.h
 */

#ifndef PLAYERBOTAI_H
#define PLAYERBOTAI_H

#include "Common.h"
#include "PlayerBotMgr.h"
#include <vector>
#include <G3D/Vector3.h>
#include "Object.h"
#include <map>

class Player;
class Unit;
class WorldSession;

// Everything that prepares a freshly created character: level, spells, talents, gear.
namespace PlayerBotSetup
{
    // Number of the spec tree slots a class has (always 3 in Cataclysm).
    enum { SPEC_COUNT = 3 };

    // TalentTab id for the given class and spec index (0..2, in the order the client shows them), 0 on failure.
    uint32 GetTalentTab(uint8 classId, uint8 specIndex);

    // Which spec index (0..2) the role/class pair should use by default.
    uint8  DefaultSpecForRole(uint8 classId, BotRole role);

    // Default role for a class (used by "auto").
    BotRole DefaultRoleForClass(uint8 classId);

    // Role that a given spec of a class naturally fulfils.
    BotRole RoleForSpec(uint8 classId, uint8 specIndex);

    void SetLevel(Player* player, uint8 level);
    void LearnClassSpells(Player* player);
    // EVERYTHING the character may know: class spells, spells taught by the learned talents, spec / mastery spells
    // (see BotSetup.cpp). Safe to call again and again: it only adds what is missing.
    void LearnAllSpells(Player* player);
    // cheap fingerprint of the talent state (active spec, primary tree, talent count, level): changes when anybody
    // (a player through the advanced talent window, a script, a GM command) changes the talents of the bot
    uint32 TalentSignature(Player* player);
    // spec index (0..2) of the primary talent tree of the active spec, -1 when no tree is chosen yet
    int8   SpecIndexOfPrimaryTree(Player* player);
    // learns the given spells when the class may have them at the current level (rotation spells the generic scan misses)
    void EnsureSpells(Player* player, std::vector<uint32> const& spells);
    void LearnProficiencies(Player* player);
    void ApplyTalents(Player* player, uint8 specIndex);
    void EquipBestGear(Player* player, uint8 specIndex);
    void CopyGearAndSpec(Player* source, Player* target);       // used by .partybot clone
    void FullRestore(Player* player);
    // repairs every equipped / carried item for free (bots have no gold and never visit a vendor)
    void RepairAll(Player* player);
    // Raid finder helpers. They live in BotSetup.cpp because that file may include the DBC and chat headers
    // (PlayerBotMgr.cpp may not: they clash with the database 'Field' type there).
    // First raid among LFGDungeons.dbc ids (the upper byte of an id is ignored); false when there is none.
    bool FindRaidDungeon(std::vector<uint32> const& ids, uint32& dungeonId, uint32& mapId);
    // system message in the chat window of a real player
    void TellPlayer(Player* player, char const* text);
    void GiveHunterPet(Player* player);                         // tames a suitable beast into the first stable slot
    void ClearEquipment(Player* player);

    // Builds the gear candidate lists. Safe to call more than once.
    void BuildGearCache();
}

class PlayerBotAI
{
    public:
        PlayerBotAI(Player* me, BotKind kind, uint64 ownerGuid, BotRole role, int8 specIndex);
        virtual ~PlayerBotAI() { }

        Player*  Me() const { return m_me; }
        BotKind  GetKind() const { return m_kind; }
        uint64   GetOwnerGuid() const { return m_ownerGuid; }
        BotRole  GetRole() const { return m_role; }
        uint8    GetSpecIndex() const { return uint8(m_specIndex < 0 ? 0 : m_specIndex); }
        bool     IsPaused() const { return m_paused; }
        void     SetPaused(bool v) { m_paused = v; }
        void     SetTargetLevel(uint8 level) { m_targetLevel = level; }

        // Called by the manager exactly once, when the character is in the world.
        virtual void OnEnterWorld();

        // Called every world tick by the manager.
        void Update(uint32 diff);

        // Changes role (re-specs the character when the current talents do not fit the role).
        void SetRole(BotRole role, int8 specIndex);

        // Teleports the bot next to a player so that it ends up in the SAME map, the SAME instance copy and the SAME phase.
        bool TeleportToPlayer(Player* target, float angle, float dist = 3.0f);

        // Learns every spell the character may have and refreshes the rotation (after any talent change).
        void RefreshSpells(bool followTree);

        // Hook for subclasses.
        virtual void UpdateAI(uint32 diff) = 0;
        virtual void OnRoleChanged() { }

    protected:
        // Handles pending teleports (the client normally acks them), returns true while busy.
        bool HandleTeleports();
        // Keeps phase mask and instance copy equal to the owner's (a bot that stands in another phase is invisible to the player).
        void SyncWithOwner(uint32 diff);
        // Notices talent changes done from the outside and learns the new spells.
        void WatchTalents(uint32 diff);
        // ground contact: bots have no client that places them on the floor
        float GroundZ(float x, float y, float zref, float tol = 4.0f) const;
        void  KeepOnGround(uint32 diff);
        // walking like a character: a spline of points every 2.5 yd, every point on the real floor (no straight lines through the air)
        void  WalkGround(std::vector<G3D::Vector3> const& corners, float cut);    // cut = yards left out at the end
        bool  WalkTo(float x, float y, float z, float stop);                      // path finder route + WalkGround
        void  AnnounceName(uint32 diff);      // pushes the bot name to the clients (no more "Unknown")
        // Returns true when the bot is dead and handled the death logic.
        virtual bool HandleDeath(uint32 diff);

        Player*  m_me;
        BotKind  m_kind;
        uint64   m_ownerGuid;
        BotRole  m_role;
        int8     m_specIndex;
        bool     m_paused;
        bool     m_setupDone;
        uint8    m_targetLevel;
        uint32   m_aiTimer;
        uint32   m_deadTimer;
        uint32   m_now;                 // ms, monotonic inside the AI (sum of diffs)
        uint32   m_groundTimer;
        uint32   m_walkTime;            // last WalkTo order
        uint64   m_nameKey;             // map the bot's name was last pushed to the real players of
        uint32   m_nameBurst;           // pushes left
        uint32   m_nameTimer;
        uint32   m_nameReal;            // number of real players that got the last push
        uint32   m_phaseTimer;          // SyncWithOwner
        uint32   m_unseenTicks;         // SyncWithOwner: half seconds in which the owner's client did not have this bot
        uint32   m_instFixAt;           // m_now before which an instance repair is not tried again
        uint32   m_talentTimer;         // WatchTalents
        uint32   m_talentSig;           // last seen TalentSignature
        bool     m_talentSigValid;
        bool     m_talentPending;       // talents changed from the outside, waiting for the burst to end
        bool     m_needRepair;          // died since the last repair: the items are repaired as soon as the bot is alive again
};

#endif
