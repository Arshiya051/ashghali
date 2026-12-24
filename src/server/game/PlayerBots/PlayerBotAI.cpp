/*
 * PlayerBots (Cataclysm 4.3.4) - base AI: setup, teleports, death.
 * GPL v2+, see PlayerBotMgr.h
 */

#include "PlayerBotAI.h"
#include <cmath>
#include <vector>
#include "Player.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "WorldSession.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "PathGenerator.h"
#include "MoveSplineInit.h"
#include "Group.h"
#include "BotLog.h"
#include "Pet.h"
#include "InstanceSaveMgr.h"

PlayerBotAI::PlayerBotAI(Player* me, BotKind kind, uint64 ownerGuid, BotRole role, int8 specIndex)
    : m_me(me), m_kind(kind), m_ownerGuid(ownerGuid), m_role(role), m_specIndex(specIndex), m_paused(false),
      m_setupDone(false), m_targetLevel(0), m_aiTimer(0), m_deadTimer(0), m_now(0), m_groundTimer(0), m_walkTime(0), m_nameKey(0), m_nameBurst(0), m_nameTimer(0), m_nameReal(0), m_phaseTimer(0), m_unseenTicks(0), m_instFixAt(0), m_talentTimer(0), m_talentSig(0), m_talentSigValid(false), m_talentPending(false), m_needRepair(false)
{
}

void PlayerBotAI::OnEnterWorld()
{
    if (m_setupDone)
        return;
    m_setupDone = true;

    PlayerBotConfig const& cfg = sPlayerBotMgr->Cfg();
    uint8 cls = m_me->getClass();

    if (m_role == BOT_ROLE_AUTO || m_role == BOT_ROLE_INVALID)
        m_role = (m_specIndex >= 0) ? PlayerBotSetup::RoleForSpec(cls, uint8(m_specIndex)) : PlayerBotSetup::DefaultRoleForClass(cls);
    if (m_specIndex < 0)
        m_specIndex = int8(PlayerBotSetup::DefaultSpecForRole(cls, m_role));

    PlayerBotSetup::SetLevel(m_me, m_targetLevel ? m_targetLevel : 1);
    PlayerBotSetup::LearnProficiencies(m_me);
    PlayerBotSetup::LearnClassSpells(m_me);

    if (cfg.autoTalents)
        PlayerBotSetup::ApplyTalents(m_me, uint8(m_specIndex));
    // every spell of the class AND of the chosen talent tree (talent taught spells, spec spells, mastery)
    PlayerBotSetup::LearnAllSpells(m_me);
    m_talentSig = PlayerBotSetup::TalentSignature(m_me);
    m_talentSigValid = true;

    m_me->UpdateSkillsToMaxSkillsForLevel();

    if (cfg.autoGear)
        PlayerBotSetup::EquipBestGear(m_me, uint8(m_specIndex));

    if (cls == CLASS_HUNTER)
        PlayerBotSetup::GiveHunterPet(m_me);

    PlayerBotSetup::FullRestore(m_me);
}

void PlayerBotAI::SetRole(BotRole role, int8 specIndex)
{
    uint8 cls = m_me->getClass();
    if (role == BOT_ROLE_AUTO || role == BOT_ROLE_INVALID)
        role = (specIndex >= 0) ? PlayerBotSetup::RoleForSpec(cls, uint8(specIndex)) : PlayerBotSetup::DefaultRoleForClass(cls);
    if (specIndex < 0)
        specIndex = int8(PlayerBotSetup::DefaultSpecForRole(cls, role));

    bool specChanged = (specIndex != m_specIndex);
    m_role = role;
    m_specIndex = specIndex;

    PlayerBotConfig const& cfg = sPlayerBotMgr->Cfg();
    if (specChanged)
    {
        if (cfg.autoTalents)
        {
            m_me->ResetTalents(true);
            m_me->InitTalentForLevel();
            PlayerBotSetup::ApplyTalents(m_me, uint8(m_specIndex));
        }
    }
    PlayerBotSetup::LearnAllSpells(m_me);
    m_talentSig = PlayerBotSetup::TalentSignature(m_me);
    m_talentSigValid = true;
    if (cfg.autoGear)
        PlayerBotSetup::EquipBestGear(m_me, uint8(m_specIndex));

    PlayerBotSetup::FullRestore(m_me);
    OnRoleChanged();
}

void PlayerBotAI::Update(uint32 diff)
{
    m_now += diff;

    if (HandleTeleports())
        return;

    KeepOnGround(diff);
    AnnounceName(diff);
    SyncWithOwner(diff);
    WatchTalents(diff);

    if (!m_me->isAlive())
    {
        m_needRepair = true;
        HandleDeath(diff);
        return;
    }
    m_deadTimer = 0;

    // Resurrected (own revive timer, a resurrection spell of another bot or player, a spirit healer ...): the death cost
    // durability and may have broken items, so the equipment is repaired at once. Checked here, in the one place every
    // resurrection leads to, so that no kind of resurrection is missed.
    if (m_needRepair && !m_me->IsBeingTeleported())
    {
        m_needRepair = false;
        if (sPlayerBotMgr->Cfg().repairOnResurrect)
            PlayerBotSetup::RepairAll(m_me);
    }

    if (m_paused)
        return;

    m_aiTimer += diff;
    if (m_aiTimer < 250)
        return;
    uint32 elapsed = m_aiTimer;
    m_aiTimer = 0;
    UpdateAI(elapsed);
}

// The real client acknowledges teleports; a bot has to do it itself.
bool PlayerBotAI::HandleTeleports()
{
    if (m_me->IsBeingTeleportedFar())
    {
        m_me->GetSession()->HandleMoveWorldportAckOpcode();
        return true;
    }

    if (m_me->IsBeingTeleportedNear())
    {
        m_me->SetSemaphoreTeleportNear(false);

        WorldLocation const& dest = m_me->GetTeleportDest();
        m_me->UpdatePosition(dest, true);

        uint32 newZone, newArea;
        m_me->GetZoneAndAreaId(newZone, newArea);
        m_me->UpdateZone(newZone, newArea);

        m_me->ResummonPetTemporaryUnSummonedIfAny();
        m_me->ProcessDelayedOperations();
        m_me->UpdateObjectVisibility(true);             // everybody around the new place gets the bot at once
        m_phaseTimer = 10000;                           // phase / visibility check of SyncWithOwner on the next tick
        return true;
    }
    return false;
}

bool PlayerBotAI::HandleDeath(uint32 diff)
{
    PlayerBotConfig const& cfg = sPlayerBotMgr->Cfg();

    m_deadTimer += diff;

    // release the spirit shortly after dying
    if (m_deadTimer >= 1500 && !m_me->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST) && !m_me->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST))
    {
        if (m_me->getDeathState() == CORPSE || m_me->getDeathState() == DEAD)
        {
            m_me->BuildPlayerRepop();
            m_me->RepopAtGraveyard();
        }
    }

    if (m_deadTimer >= cfg.reviveDelaySec * 1000)
    {
        Player* owner = m_ownerGuid ? ObjectAccessor::FindPlayer(m_ownerGuid) : NULL;
        m_me->ResurrectPlayer(0.6f, false);
        m_me->SpawnCorpseBones();
        PlayerBotSetup::FullRestore(m_me);
        m_deadTimer = 0;

        if (owner && owner->IsInWorld())
            TeleportToPlayer(owner, frand(0.0f, 6.28f));
        return true;
    }
    return true;
}


// Height of the walkable surface at x,y closest to zref (never more than tol away: a roof above or a floor far below is not "the ground").
float PlayerBotAI::GroundZ(float x, float y, float zref, float tol) const
{
    Map* map = m_me->GetMap();
    if (!map)
        return zref;
    float h = map->GetHeight(m_me->GetPhaseMask(), x, y, zref + 2.5f, true, tol + 3.0f);
    if (h > INVALID_HEIGHT + 1.0f && std::fabs(h - zref) <= tol)
        return h;
    return zref;
}

// A real client keeps the character on the floor, a bot has to be told: standing in the air (a spline over a slope, a knock back,
// a cliff) the bot is dropped to the surface below, standing in the void under the terrain it is lifted onto the terrain.
void PlayerBotAI::KeepOnGround(uint32 diff)
{
    m_groundTimer += diff;
    if (m_groundTimer < 350)
        return;
    m_groundTimer = 0;

    if (!m_me->IsInWorld() || m_me->IsBeingTeleported() || m_me->isInFlight() || m_me->GetTransport() || m_me->GetVehicle())
        return;
    if (!m_me->isAlive() && !m_me->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST))
        return;
    if (m_me->HasUnitState(UNIT_STATE_JUMPING) || m_me->HasUnitState(UNIT_STATE_CHARGING))
        return;
    bool splineActive = !m_me->movespline->Finalized();
    // nobody flies here: a fly flag left by a GM command / a spell that is gone is removed (the bot would hang in the air for ever)
    if ((m_me->CanFly() || m_me->IsFlying()) && !m_me->HasAuraType(SPELL_AURA_FLY) && !m_me->HasAuraType(SPELL_AURA_MOD_INCREASE_FLIGHT_SPEED) &&
        (m_me->InBattleground() || !m_me->IsMounted()))
    {
        m_me->SetCanFly(false);
        m_me->SetDisableGravity(false);
        m_me->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    }
    if (m_me->CanFly() || m_me->IsFlying() || m_me->IsInWater() || m_me->IsUnderWater() ||
        m_me->HasAuraType(SPELL_AURA_WATER_WALK) || m_me->HasAuraType(SPELL_AURA_HOVER) || m_me->HasAuraType(SPELL_AURA_FLY))
        return;
    Map* map = m_me->GetMap();
    if (!map)
        return;

    float x = m_me->GetPositionX(), y = m_me->GetPositionY(), z = m_me->GetPositionZ();
    float g = map->GetHeight(m_me->GetPhaseMask(), x, y, z + 2.0f, true, 60.0f);
    float newZ = z;
    if (g > INVALID_HEIGHT + 1.0f)
    {
        if (z - g > (splineActive ? 2.0f : 1.0f))
        {
            if (splineActive)
                m_me->StopMoving();                      // a walk that carries the bot through the air is cancelled
            newZ = g;                                    // hovering above a floor: land
        }
    }
    else if (splineActive)
        return;
    else
    {
        // no floor under the feet at all: under the terrain?
        float t = map->GetHeight(x, y, z + 40.0f, false, 120.0f);
        if (t > INVALID_HEIGHT + 1.0f && t > z + 0.5f && t - z < 80.0f)
            newZ = t + 0.1f;
    }
    if (newZ != z)
    {
        m_me->UpdatePosition(x, y, newZ, m_me->GetOrientation(), false);
        m_me->SendMovementFlagUpdate();
    }
}


// The client shows "Unknown" for a player whose name query was answered while the bot was in the middle of a teleport (a dungeon
// finder group teleports into the instance together). The name is pushed to every real player on the bot's map after each map
// change and when a real player arrives, a few times, so the client replaces the "Unknown".
void PlayerBotAI::AnnounceName(uint32 diff)
{
    m_nameTimer += diff;
    if (m_nameTimer < 1500)
        return;
    m_nameTimer = 0;
    if (!m_me->IsInWorld() || m_me->IsBeingTeleported())
        return;
    Map* map = m_me->GetMap();
    if (!map)
        return;
    uint64 key = (uint64(m_me->GetMapId()) << 32) | uint64(map->GetInstanceId());
    std::vector<Player*> real;
    Map::PlayerList const& pl = map->GetPlayers();
    for (Map::PlayerList::const_iterator it = pl.begin(); it != pl.end(); ++it)
    {
        Player* p = it->getSource();
        if (p && p != m_me && p->GetSession() && !p->GetSession()->IsBot())
            real.push_back(p);
    }
    if (key != m_nameKey || uint32(real.size()) != m_nameReal)
    {
        m_nameKey = key;
        m_nameReal = uint32(real.size());
        m_nameBurst = 6;
    }
    if (!m_nameBurst || real.empty())
        return;
    --m_nameBurst;
    for (size_t i = 0; i < real.size(); ++i)
        real[i]->GetSession()->SendNameQueryOpcode(m_me->GetGUID());
}


void PlayerBotAI::WalkGround(std::vector<G3D::Vector3> const& corners, float cut)
{
    Map* map = m_me->GetMap();
    if (!map || corners.empty())
        return;
    float px = m_me->GetPositionX(), py = m_me->GetPositionY(), pz = m_me->GetPositionZ();

    // total length of the way (capped)
    std::vector<G3D::Vector3> dense;
    dense.push_back(G3D::Vector3(px, py, pz));
    float cx = px, cy = py, cz = pz;
    float total = 0.0f;
    for (size_t k = 0; k < corners.size() && total < 60.0f; ++k)
    {
        float tx = corners[k].x, ty = corners[k].y, tz = corners[k].z;
        float dx = tx - cx, dy = ty - cy;
        float seg = std::sqrt(dx * dx + dy * dy);
        if (seg < 0.5f)
            continue;
        uint32 steps = uint32(std::ceil(seg / 2.5f));
        for (uint32 s = 1; s <= steps; ++s)
        {
            float t = float(s) / float(steps);
            dense.push_back(G3D::Vector3(cx + dx * t, cy + dy * t, cz + (tz - cz) * t));
        }
        total += seg;
        cx = tx; cy = ty; cz = tz;
    }
    if (dense.size() < 2)
        return;
    // leave 'cut' yards out at the end
    float keepLen = total - cut;
    if (keepLen < 1.0f)
        return;
    std::vector<G3D::Vector3> pts;
    pts.push_back(dense[0]);
    float acc = 0.0f;
    float prevZ = pz;
    for (size_t i = 1; i < dense.size(); ++i)
    {
        float sx = dense[i].x - dense[i - 1].x, sy = dense[i].y - dense[i - 1].y;
        acc += std::sqrt(sx * sx + sy * sy);
        if (acc > keepLen + 1.0f)
            break;
        float ref = dense[i].z;
        float h = map->GetHeight(m_me->GetPhaseMask(), dense[i].x, dense[i].y, std::max(ref, prevZ) + 3.0f, true, 14.0f);
        float z = (h > INVALID_HEIGHT + 1.0f && std::fabs(h - prevZ) <= 8.0f) ? h : prevZ + (ref - prevZ) * 0.5f;
        prevZ = z;
        pts.push_back(G3D::Vector3(dense[i].x, dense[i].y, z));
    }
    if (pts.size() < 2)
        return;
    m_me->GetMotionMaster()->Clear();
    Movement::MoveSplineInit init(m_me);
    init.MovebyPath(pts);
    init.SetWalk(false);
    init.Launch();
}

bool PlayerBotAI::WalkTo(float x, float y, float z, float stop)
{
    float d = m_me->GetDistance(x, y, z);
    if (d <= stop)
    {
        if (m_me->isMoving())
            m_me->StopMoving();
        return true;
    }
    PathGenerator path(m_me);
    path.CalculatePath(x, y, z, false);
    uint32 pathType = uint32(path.GetPathType());
    // A straight-line fallback or a partial route is not a safe ground route.
    if (pathType & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH | PATHFIND_SHORTCUT))
        return false;
    std::vector<G3D::Vector3> const& pp = path.GetPath();
    if (pp.size() < 2)
        return false;
    WalkGround(pp, stop > 0.5f ? stop : 0.0f);
    return true;
}


// ---------------------------------------------------------------------------------------------------------
// Same place, same instance, same phase as the owner
// ---------------------------------------------------------------------------------------------------------

// A far teleport sends the bot to the instance copy ITS OWN save points to. A bot that once stood in a raid / dungeon alone (the
// raid finder creates and teleports the bots before every one of them is in the group, a graveyard run, a previous run) has a
// bind of its own, goes to another copy of the map and is then "somewhere" the player never sees: no error, but invisible.
// So before every teleport into an instance map the own bind is dropped when it differs from the owner's copy; the group bind
// of the (now complete) group is used instead.
bool PlayerBotAI::TeleportToPlayer(Player* target, float angle, float dist)
{
    if (!target || !target->IsInWorld() || m_me->IsBeingTeleported() || target->IsBeingTeleported())
        return false;
    Map* tmap = target->GetMap();
    if (!tmap)
        return false;

    if (tmap->Instanceable())
    {
        uint32 mapId = target->GetMapId();
        Difficulty diff = tmap->GetDifficulty();
        if (m_me->GetGroup() != target->GetGroup() || !m_me->GetGroup())
        {
            // not in the owner's group (yet): the instance copy cannot be derived from the group - join first
            Group* g = target->GetGroup();
            if (g && !m_me->GetGroup() && !g->IsFull())
                g->AddMember(m_me);
        }
        if (InstancePlayerBind* bind = m_me->GetBoundInstance(mapId, diff))
        {
            if (bind->save && bind->save->GetInstanceId() != target->GetInstanceId())
                m_me->UnbindInstance(mapId, diff);
        }
    }

    float x, y, z;
    target->GetClosePoint(x, y, z, m_me->GetObjectSize(), dist, angle);
    bool ok = m_me->TeleportTo(target->GetMapId(), x, y, z, target->GetOrientation());
    if (ok)
    {
        // the phase is carried over as soon as the bot has arrived (SyncWithOwner), set it already for the near teleports
        m_phaseTimer = 10000;
    }
    return ok;
}

// Every half second: a bot of a player has the player's phase mask and, in an instance, the player's instance copy.
void PlayerBotAI::SyncWithOwner(uint32 diff)
{
    m_phaseTimer += diff;
    if (m_phaseTimer < 500)
        return;
    m_phaseTimer = 0;

    if (m_kind != BOT_KIND_PARTY || !m_ownerGuid)
        return;
    if (!m_me->IsInWorld() || m_me->IsBeingTeleported())
        return;
    Player* owner = ObjectAccessor::FindPlayer(m_ownerGuid);
    if (!owner || !owner->IsInWorld() || owner->IsBeingTeleported() || owner->isInFlight())
        return;
    if (owner->GetMapId() != m_me->GetMapId())
        return;                                         // the AI brings the bot to the map first

    // same map id but another copy of the instance: the bot is "in the raid" but nobody can see it - go to the right copy
    if (owner->GetInstanceId() != m_me->GetInstanceId())
    {
        if (m_now >= m_instFixAt)
        {
            m_instFixAt = m_now + 4000;
            TeleportToPlayer(owner, frand(0.0f, 6.28f));
        }
        return;
    }

    // same phase (quest phases, raid encounter phases, phase spells of the player, GM phases ...)
    uint32 want = owner->GetPhaseMask();
    if (m_me->GetPhaseMask() != want)
    {
        m_me->SetPhaseMask(want, true);
        if (Pet* pet = m_me->GetPet())
            if (pet->GetPhaseMask() != want)
                pet->SetPhaseMask(want, true);
        m_nameBurst = 6;                                // show the name again for the player who sees the bot now
        m_unseenTicks = 0;
    }

    // Self check: the bot is close to the owner but the owner's client does not have it (invisible bot). Whatever the reason is
    // (phase that was changed by the core after our check, the visibility update of the teleport that never ran, a stale grid
    // notify) the bot is repaired step by step: forced visibility update -> phase again -> new teleport to the owner.
    if (m_me->GetDistance(owner) < 70.0f)
    {
        if (owner->HaveAtClient(m_me))
        {
            m_unseenTicks = 0;
            return;
        }
        ++m_unseenTicks;
        if (m_unseenTicks == 2)
        {
            m_me->UpdateObjectVisibility(true);
        }
        else if (m_unseenTicks == 5)
        {
            BotLog::Write(1, "VIS  ", "%s is invisible for %s: phase bot=%u owner=%u map=%u inst bot=%u owner=%u dist=%.1f -> phase reset",
                m_me->GetName().c_str(), owner->GetName().c_str(), m_me->GetPhaseMask(), owner->GetPhaseMask(),
                m_me->GetMapId(), m_me->GetInstanceId(), owner->GetInstanceId(), m_me->GetDistance(owner));
            m_me->SetPhaseMask(want, true);
            m_me->UpdateObjectVisibility(true);
            if (owner->GetPhaseMask() != want)
                owner->UpdateObjectVisibility(true);
        }
        else if (m_unseenTicks >= 10)
        {
            m_unseenTicks = 0;
            if (m_now >= m_instFixAt)
            {
                m_instFixAt = m_now + 8000;
                BotLog::Write(1, "VIS  ", "%s still invisible for %s -> teleport again", m_me->GetName().c_str(), owner->GetName().c_str());
                TeleportToPlayer(owner, frand(0.0f, 6.28f));
            }
        }
    }
    else
        m_unseenTicks = 0;
}

// ---------------------------------------------------------------------------------------------------------
// Talent changes from the outside (advanced talent window, scripts, commands)
// ---------------------------------------------------------------------------------------------------------

void PlayerBotAI::WatchTalents(uint32 diff)
{
    m_talentTimer += diff;
    if (m_talentTimer < 1000)
        return;
    m_talentTimer = 0;
    if (!m_me->IsInWorld() || m_me->IsBeingTeleported() || !m_setupDone)
        return;

    uint32 sig = PlayerBotSetup::TalentSignature(m_me);
    if (!m_talentSigValid)
    {
        m_talentSig = sig;
        m_talentSigValid = true;
        return;
    }
    if (sig != m_talentSig)
    {
        // something changed the talents: wait until it is finished (a window learns talent after talent), then learn once
        m_talentSig = sig;
        m_talentPending = true;
        return;
    }
    if (!m_talentPending)
        return;
    m_talentPending = false;

    // the primary tree has to be a real choice (a reset leaves 0 and the new talents follow)
    if (PlayerBotSetup::SpecIndexOfPrimaryTree(m_me) < 0 && m_me->getLevel() >= 10)
    {
        m_talentPending = true;
        if (m_me->GetFreeTalentPoints() == 0)
            m_talentPending = false;
        return;
    }
    RefreshSpells(true);
}

// Learns everything that belongs to the current talents, follows the tree the talents now point to (role + rotation) and
// reloads the rotation, so a bot whose talents were changed by a player is fully usable at once.
void PlayerBotAI::RefreshSpells(bool followTree)
{
    PlayerBotSetup::LearnAllSpells(m_me);

    if (followTree && m_kind == BOT_KIND_PARTY)
    {
        int8 idx = PlayerBotSetup::SpecIndexOfPrimaryTree(m_me);
        if (idx >= 0 && idx != m_specIndex)
        {
            m_specIndex = idx;
            m_role = PlayerBotSetup::RoleForSpec(m_me->getClass(), uint8(idx));
        }
    }
    PlayerBotSetup::LearnAllSpells(m_me);               // the rotation of the (new) role needs its own spells, they are added by OnRoleChanged
    OnRoleChanged();                                    // reloads the rotation (EnsureSpells of every rotation spell)
    if (sPlayerBotMgr->Cfg().autoGear && followTree)
        PlayerBotSetup::EquipBestGear(m_me, uint8(m_specIndex < 0 ? 0 : m_specIndex));
    PlayerBotSetup::FullRestore(m_me);
    m_talentSig = PlayerBotSetup::TalentSignature(m_me);
    m_talentSigValid = true;
    m_talentPending = false;
}
