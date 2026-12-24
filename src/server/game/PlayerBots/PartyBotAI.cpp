/*
* PlayerBots (Cataclysm 4.3.4) - party bot: follows its owner, assists, tanks / heals / deals damage.
* GPL v2+, see PlayerBotMgr.h
*/

#include "PartyBotAI.h"
#include "BossTactics.h"
#include "Player.h"
#include "Pet.h"
#include "Group.h"
#include "GroupReference.h"
#include "ObjectAccessor.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "CreatureAI.h"
#include "MotionMaster.h"
#include "WorldSession.h"
#include "MoveSpline.h"
#include "LFGMgr.h"
#include "Creature.h"
#include "Timer.h"
#include <algorithm>

using namespace BotClassData;

namespace
{
	// ---- Dragon Soul catch-up settings ----
	uint32 const DS_MAP_ID          = 967;        // Dragon Soul raid map
	float  const DS_FAR_DIST        = 50.0f;      // yards: further away than this = the bot is lost
	float  const DS_ARRIVE_DIST     = 25.0f;      // yards: the speed run ends when the bot is this close
	uint32 const DS_CHECK_DELAY     = 2500;       // ms to wait after a teleport / summon before looking again
	uint32 const DS_BOOST_TIMEOUT   = 15000;      // ms: a speed run that does not arrive is stopped and the cycle restarts
	float  const DS_SPEED_RATE      = 40.0f;      // run speed multiplier of the last stage
}

namespace
{
	// One crowd control spell per class that is good enough for "ccmark".
	uint32 const* CcSpellsFor(uint8 classId, uint32& count)
	{
		static uint32 mage[] = { 118 };                  // Polymorph
		static uint32 priest[] = { 9484 };                 // Shackle Undead
		static uint32 warlock[] = { 710, 5782 };            // Banish, Fear
		static uint32 druid[] = { 33786, 339 };           // Cyclone, Entangling Roots
		static uint32 shaman[] = { 51514 };                // Hex
		static uint32 paladin[] = { 20066 };                // Repentance
		static uint32 rogue[] = { 2094 };                 // Blind
		switch (classId)
		{
		case CLASS_MAGE:    count = 1; return mage;
		case CLASS_PRIEST:  count = 1; return priest;
		case CLASS_WARLOCK: count = 2; return warlock;
		case CLASS_DRUID:   count = 2; return druid;
		case CLASS_SHAMAN:  count = 1; return shaman;
		case CLASS_PALADIN: count = 1; return paladin;
		case CLASS_ROGUE:   count = 1; return rogue;
		default:            count = 0; return NULL;
		}
	}

	bool IsControlled(Unit* unit)
	{
		return unit->HasAuraType(SPELL_AURA_MOD_CONFUSE) || unit->HasAuraType(SPELL_AURA_MOD_FEAR)
			|| unit->HasAuraType(SPELL_AURA_MOD_STUN) || unit->HasAuraType(SPELL_AURA_MOD_ROOT)
			|| unit->HasAuraType(SPELL_AURA_TRANSFORM);
	}
}

PartyBotAI::PartyBotAI(Player* me, uint64 ownerGuid, BotRole role, int8 specIndex)
	: PlayerBotAI(me, BOT_KIND_PARTY, ownerGuid, role, specIndex), m_combat(me), m_boss(me),
	m_followAngle(frand(0.0f, 2.0f * float(M_PI))), m_restTimer(0), m_moveMode(MOVE_NONE), m_moveTarget(0),
	m_stay(false), m_lastEnemy(0), m_nextManaCheat(0), m_lfgTimer(0), m_lfgRoleSent(false), m_lfgAcceptTries(0), m_forcedTarget(0), m_ownerPosValid(false), m_ownerPosMap(0), m_ownerPosX(0), m_ownerPosY(0), m_ownerPosZ(0), m_wasDead(false), m_dsStage(0), m_dsStageAt(0), m_dsBoosted(false)
{
	m_lastSwitch = 0;
	m_lastPick = 0;
}

void PartyBotAI::OnEnterWorld()
{
	PlayerBotAI::OnEnterWorld();
	LoadRotation();
}

void PartyBotAI::OnRoleChanged()
{
	LoadRotation();
	StopMovement();
}

void PartyBotAI::LoadRotation()
{
	Rotation const* rot = BotClassData::Get(m_me->getClass(), GetSpecIndex(), m_role);
	m_combat.SetRotation(rot);

	// make sure every spell of the rotation that the class may have at this level is known
	std::vector<uint32> wanted;
	if (rot)
	{
		ActionList const* lists[3] = { &rot->buffs, &rot->support, &rot->combat };
		for (int l = 0; l < 3; ++l)
			for (size_t k = 0; k < lists[l]->size(); ++k)
				wanted.push_back((*lists[l])[k].spell);
	}
	PlayerBotSetup::EnsureSpells(m_me, wanted);
}

Player* PartyBotAI::GetOwner() const
{
	Player* owner = ObjectAccessor::FindPlayer(m_ownerGuid);
	return (owner && owner->IsInWorld()) ? owner : NULL;
}

// The owner changed position by more than any walking / mounted speed allows inside one AI tick: an NPC or spell teleported him.
bool PartyBotAI::OwnerJumped(Player* owner)
{
	if (!owner || owner->IsBeingTeleported() || owner->isInFlight())
	{
		return false;
	}
	bool jumped = false;
	if (m_ownerPosValid && m_ownerPosMap != owner->GetMapId())
		jumped = true;                                  // portal / summon / dungeon entrance: follow at once
	else if (m_ownerPosValid)
	{
		float dx = owner->GetPositionX() - m_ownerPosX;
		float dy = owner->GetPositionY() - m_ownerPosY;
		float dz = owner->GetPositionZ() - m_ownerPosZ;
		if (dx * dx + dy * dy + dz * dz > 20.0f * 20.0f)
			jumped = true;
	}
	m_ownerPosValid = true;
	m_ownerPosMap = owner->GetMapId();
	m_ownerPosX = owner->GetPositionX();
	m_ownerPosY = owner->GetPositionY();
	m_ownerPosZ = owner->GetPositionZ();
	return jumped;
}

void PartyBotAI::TeleportToOwner(Player* owner)
{
	if (!owner || m_me->IsBeingTeleported() || owner->IsBeingTeleported())
		return;
	StopMovement();
	m_me->CombatStop(true);
	m_me->GetMotionMaster()->Clear();
	m_moveMode = MOVE_NONE;
	m_moveTarget = 0;
	m_lastEnemy = 0;
	// same map, same instance copy, same phase as the owner
	TeleportToPlayer(owner, m_followAngle);
}

bool PartyBotAI::HandleDeath(uint32 diff)
{
	m_wasDead = true;
	if (Player* o = GetOwner())
		if (OwnerJumped(o))
			m_deadTimer = sPlayerBotMgr->Cfg().reviveDelaySec * 1000;     // revive at once and follow the teleport
	return PlayerBotAI::HandleDeath(diff);
}

void PartyBotAI::SetStay(bool stay)
{
	m_stay = stay;
	if (stay)
		StopMovement();
}

void PartyBotAI::StopMovement()
{
	if (m_moveMode != MOVE_NONE || m_me->isMoving())
	{
		m_me->GetMotionMaster()->Clear();
		m_me->GetMotionMaster()->MoveIdle();
		m_me->StopMoving();
	}
	m_moveMode = MOVE_NONE;
	m_moveTarget = 0;
}

void PartyBotAI::StartFollow(Player* owner, float dist)
{
	// own walk (floor following), re-planned at most twice a second
	bool changed = (m_moveMode != MOVE_FOLLOW || m_moveTarget != owner->GetGUID());
	m_moveMode = MOVE_FOLLOW;
	m_moveTarget = owner->GetGUID();
	if (!changed && m_me->isMoving() && m_now - m_walkTime < 1500)
		return;
	if (!changed && m_now - m_walkTime < 500)
		return;
	m_walkTime = m_now ? m_now : 1;
	float x, y, z;
	owner->GetClosePoint(x, y, z, m_me->GetObjectSize(), dist * 0.6f, m_followAngle);
	if (!WalkTo(x, y, z, 1.5f))
	{
		// No validated ground route: hold position and retry on the next planning interval.
		if (m_me->isMoving())
		{
			m_me->GetMotionMaster()->Clear();
			m_me->StopMoving();
		}
	}
}

void PartyBotAI::StartChase(Unit* target, float dist)
{
	bool changed = (m_moveMode != MOVE_CHASE || m_moveTarget != target->GetGUID());
	m_moveMode = MOVE_CHASE;
	m_moveTarget = target->GetGUID();
	if (!changed && m_me->isMoving() && m_now - m_walkTime < 700)
		return;
	if (!changed && m_now - m_walkTime < 350)
		return;
	m_walkTime = m_now ? m_now : 1;
	// A ground bot cannot path to a flying / vertically separated target. Do not hand this case
	// to MoveChase, which may attempt a direct pursuit through geometry.
	float vertical = std::fabs(target->GetPositionZ() - m_me->GetPositionZ());
	if (target->CanFly() || target->IsFlying() || vertical > 8.0f)
	{
		if (m_me->isMoving())
		{
			m_me->GetMotionMaster()->Clear();
			m_me->StopMoving();
		}
		return;
	}
	float stop = dist > 1.0f ? std::max(dist - 2.0f, 2.0f) : 1.5f;
	if (!WalkTo(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), stop))
	{
		if (m_me->isMoving())
		{
			m_me->GetMotionMaster()->Clear();
			m_me->StopMoving();
		}
	}
}

// -------------------------------------------------------------------------------------------------------
// Context / targets
// -------------------------------------------------------------------------------------------------------

namespace
{
	// Role of any player in the group: bots know it, a real player is read from his talent tree and his stance / form / aura.
	BotRole RoleOfPlayer(Player* p)
	{
		if (PlayerBotAI* ai = sPlayerBotMgr->GetAI(p))
			return ai->GetRole();
		BotRole role = PlayerBotSetup::DefaultRoleForClass(p->getClass());
		int8 idx = PlayerBotSetup::SpecIndexOfPrimaryTree(p);
		if (idx >= 0)
			role = PlayerBotSetup::RoleForSpec(p->getClass(), uint8(idx));
		if (role != BOT_ROLE_HEALER && role != BOT_ROLE_TANK)
		{
			// Defensive Stance, Bear Form, Righteous Fury, Blood Presence: somebody who tanks
			if (p->HasAura(71) || p->HasAura(5487) || p->HasAura(9634) || p->HasAura(25780) || p->HasAura(48263))
				role = BOT_ROLE_TANK;
		}
		return role;
	}

	struct GuidLess
	{
		bool operator()(Unit const* a, Unit const* b) const { return a->GetGUID() < b->GetGUID(); }
	};
}

void PartyBotAI::BuildContext(Player* owner, BotCombatContext& ctx)
{
	ctx.now = m_now;
	ctx.allies.push_back(m_me);

	Group* group = m_me->GetGroup();
	if (group)
	{
		for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
		{
			Player* p = ref->getSource();
			if (!p || p == m_me || !p->IsInWorld() || p->GetMapId() != m_me->GetMapId() || p->GetInstanceId() != m_me->GetInstanceId())
				continue;
			if (p->GetPhaseMask() != m_me->GetPhaseMask() && !(p->GetPhaseMask() & m_me->GetPhaseMask()))
				continue;
			if (!p->IsWithinDistInMap(m_me, 80.0f))
				continue;
			if (p->isAlive())
				ctx.allies.push_back(p);
			else if (p->IsWithinDistInMap(m_me, 40.0f))
				ctx.deadAllies.push_back(p);
		}
	}
	AnalyseGroup(ctx);

	Unit* tank = ctx.mainTank;
	if (!tank && m_role == BOT_ROLE_TANK)
		tank = m_me;
	if (!tank && owner && owner->isAlive())
		tank = owner;
	ctx.tank = tank;
	if (!ctx.myTank)
		ctx.myTank = tank;
}

// Who is who: roles, tanks (the mainTankU tank is the one holding the boss), the position of this healer among the healers, the damage
// rate of everybody, the lowest hp, enemies that hit somebody who is not a tank.
void PartyBotAI::AnalyseGroup(BotCombatContext& ctx)
{
	uint32 now = getMSTime();
	std::vector<Unit*> healers;
	float lowest = 100.0f;

	for (size_t i = 0; i < ctx.allies.size(); ++i)
	{
		Unit* u = ctx.allies[i];
		Player* p = u->ToPlayer();
		BotRole role = (u == m_me) ? m_role : (p ? RoleOfPlayer(p) : BOT_ROLE_MELEE_DPS);
		ctx.roles[u->GetGUID()] = role;
		if (role == BOT_ROLE_TANK)
			ctx.tanks.push_back(u);
		else if (role == BOT_ROLE_HEALER)
			healers.push_back(u);

		float hp = u->GetHealthPct();
		lowest = std::min(lowest, hp);

		// damage rate: percent of max health lost per second, smoothed, healing does not count
		HpTrack& t = m_hpTrack[u->GetGUID()];
		if (t.time == 0)
		{
			t.pct = hp;
			t.time = now;
		}
		else if (now - t.time >= 200)
		{
			float dt = float(now - t.time) / 1000.0f;
			float drop = std::max(0.0f, t.pct - hp);
			t.dtps = t.dtps * 0.65f + (drop / dt) * 0.35f;
			if (now - t.time > 3000)
				t.dtps = 0.0f;
			t.pct = hp;
			t.time = now;
		}
		ctx.dtps[u->GetGUID()] = t.dtps;
	}
	ctx.lowestHp = lowest;
	if (m_hpTrack.size() > 80)
		m_hpTrack.clear();

	std::sort(ctx.tanks.begin(), ctx.tanks.end(), GuidLess());
	std::sort(healers.begin(), healers.end(), GuidLess());

	// mainTankU tank: the tank the boss (or the most dangerous enemy) is hitting, otherwise the first tank
	Unit* mainTankU = NULL;
	for (size_t i = 0; i < ctx.tanks.size() && !mainTankU; ++i)
	{
		Unit* victimOf = ctx.tanks[i]->GetVictim();
		if (victimOf && BossTactics::IsBossLike(victimOf))
			mainTankU = ctx.tanks[i];
	}
	if (!mainTankU && !ctx.tanks.empty())
		mainTankU = ctx.tanks[0];
	if (mainTankU && ctx.tanks.size() > 1 && ctx.tanks[0] != mainTankU)
	{
		ctx.tanks.erase(std::find(ctx.tanks.begin(), ctx.tanks.end(), mainTankU));
		ctx.tanks.insert(ctx.tanks.begin(), mainTankU);
	}
	ctx.mainTank = mainTankU;

	ctx.healerCount = uint32(std::max<size_t>(healers.size(), 1));
	ctx.healerIndex = 0;
	for (size_t i = 0; i < healers.size(); ++i)
		if (healers[i] == m_me)
			ctx.healerIndex = uint32(i);
	if (!ctx.tanks.empty())
		ctx.myTank = ctx.tanks[ctx.healerIndex % ctx.tanks.size()];
}

// Everything that fights the group (attackers of every member), plus the current target.
void PartyBotAI::CollectEnemies(Player* owner, BotCombatContext& ctx, std::vector<Unit*>& out)
{
	if (ctx.enemy)
		out.push_back(ctx.enemy);
	for (size_t i = 0; i < ctx.allies.size(); ++i)
	{
		Unit::AttackerSet const& set = ctx.allies[i]->getAttackers();
		for (Unit::AttackerSet::const_iterator itr = set.begin(); itr != set.end(); ++itr)
			if (IsValidEnemy(*itr, owner) && std::find(out.begin(), out.end(), *itr) == out.end())
				out.push_back(*itr);
	}
}

bool PartyBotAI::IsValidEnemy(Unit* unit, Player* owner) const
{
	if (!unit || !unit->isAlive() || unit == m_me)
		return false;
	if (!m_me->IsValidAttackTarget(unit))
		return false;
	if (!m_me->canSeeOrDetect(unit))
		return false;
	if (unit->GetTypeId() == TYPEID_UNIT && unit->ToCreature()->isTotem() && false)
		return false;
	// do not run into the next county after something
	if (owner && !unit->IsWithinDistInMap(owner, 70.0f))
		return false;
	// never break crowd control
	BotMarks marks = sPlayerBotMgr->GetMarks(m_ownerGuid);
	if (marks.cc >= 0)
		if (Group* group = m_me->GetGroup())
			if (group->GetTargetIcon(uint8(marks.cc)) == unit->GetGUID())
				return false;
	if (IsControlled(unit) && unit->HasBreakableByDamageCrowdControlAura())
		return false;
	return true;
}

// Target choice plus the phase rules of the encounter: kill the adds the rules name, do not hit a boss that is shielded / the
// rules ask the bots to leave alone.
Unit* PartyBotAI::PickTarget(Player* owner, BotCombatContext& ctx)
{
	Unit* r = PickTargetRaw(owner, ctx);
	if (m_forcedTarget && r && r->GetGUID() == m_forcedTarget)
		return r;                                   // an explicit order of the owner wins

	std::vector<Unit*> attackers;
	for (size_t i = 0; i < ctx.allies.size(); ++i)
	{
		Unit::AttackerSet const& set = ctx.allies[i]->getAttackers();
		for (Unit::AttackerSet::const_iterator itr = set.begin(); itr != set.end(); ++itr)
			if (IsValidEnemy(*itr, owner) && std::find(attackers.begin(), attackers.end(), *itr) == attackers.end())
				attackers.push_back(*itr);
	}
	Unit* boss = (r && BossTactics::IsBossLike(r)) ? r : NULL;
	for (size_t i = 0; i < attackers.size() && !boss; ++i)
		if (BossTactics::IsBossLike(attackers[i]))
			boss = attackers[i];
	if (!boss)
		return r;

	// Adds of a boss fight (summoned, or much weaker than the boss): they are killed first, the tank collects them and the damage
	// dealers burn them down at once instead of hitting the boss while the adds kill the healer. Not in the last seconds of the
	// boss, and never when the encounter data says to ignore them.
	ctx.adds.clear();
	{
		BossTactic const* bt = BossTactics::Find(boss);
		for (size_t i = 0; i < attackers.size(); ++i)
		{
			Unit* e = attackers[i];
			if (e == boss || e->GetTypeId() != TYPEID_UNIT || BossTactics::IsBossLike(e))
				continue;
			if (e->ToCreature() && e->ToCreature()->isTotem())
				continue;
			if (BossTactics::IsIgnored(bt, e))
				continue;
			if (e->isSummon() || e->GetMaxHealth() * 3 < boss->GetMaxHealth())
				ctx.adds.push_back(e);
		}
	}
	if (!ctx.adds.empty() && m_role != BOT_ROLE_TANK && m_role != BOT_ROLE_HEALER && boss->GetHealthPct() > 8.0f)
	{
		Unit* pick = NULL;
		float bestScore = 1e9f;
		for (size_t i = 0; i < ctx.adds.size(); ++i)
		{
			Unit* e = ctx.adds[i];
			float score = float(e->GetHealth()) / std::max(1.0f, float(e->GetMaxHealth())) * 40.0f + m_me->GetDistance(e) * 1.5f;
			if (e->IsNonMeleeSpellCasted(false))
				score -= 25.0f;                         // casters first
			if (e->GetVictim() && e->GetVictim()->GetTypeId() == TYPEID_PLAYER && ctx.roles.count(e->GetVictim()->GetGUID()) &&
				ctx.roles[e->GetVictim()->GetGUID()] == BOT_ROLE_HEALER)
				score -= 20.0f;                         // the ones that hit a healer
			if (m_lastPick == e->GetGUID())
				score -= 15.0f;                         // stay on a target
			if (score < bestScore)
			{
				bestScore = score;
				pick = e;
			}
		}
		if (pick && m_me->GetDistance(pick) < 40.0f)
		{
			m_lastPick = pick->GetGUID();
			return pick;
		}
	}

	Rotation const* rot = m_combat.GetRotation();
	BossRuleState rs;
	m_boss.Evaluate(boss, m_role, rot && rot->melee, ctx.allies, rs);
	if (!rs.active)
		return r;

	if (!rs.kill.empty() && m_role != BOT_ROLE_HEALER)
	{
		for (size_t k = 0; k < rs.kill.size(); ++k)
			for (size_t i = 0; i < attackers.size(); ++i)
			{
				std::string n = attackers[i]->GetName();
				for (size_t c = 0; c < n.size(); ++c)
					if (n[c] >= 'A' && n[c] <= 'Z')
						n[c] = char(n[c] - 'A' + 'a');
				if (n == rs.kill[k])
					return attackers[i];
			}
	}
	if (rs.noAttack && r == boss)
	{
		for (size_t i = 0; i < attackers.size(); ++i)
			if (attackers[i] != boss && !BossTactics::IsIgnored(BossTactics::Find(boss), attackers[i]))
				return attackers[i];
		return NULL;                                // nothing else to hit: wait for the phase to end
	}
	return r;
}

Unit* PartyBotAI::PickTargetRaw(Player* owner, BotCombatContext& ctx)
{
	Group* group = m_me->GetGroup();

	// 0. an explicit order of the owner (action bar "Attack")
	if (m_forcedTarget)
	{
		Unit* u = ObjectAccessor::GetUnit(*m_me, m_forcedTarget);
		if (u && u->isAlive() && m_me->IsValidAttackTarget(u) && m_me->canSeeOrDetect(u) && u->GetMapId() == m_me->GetMapId())
			return u;
		m_forcedTarget = 0;
	}

	// 1. the focus mark of the owner
	BotMarks marks = sPlayerBotMgr->GetMarks(m_ownerGuid);
	if (marks.focus >= 0 && group)
		if (uint64 guid = group->GetTargetIcon(uint8(marks.focus)))
		{
			Unit* u = ObjectAccessor::GetUnit(*m_me, guid);
			if (IsValidEnemy(u, owner))
				return u;
		}

	// collect everything that attacks the group
	std::vector<Unit*> attackers;
	for (size_t i = 0; i < ctx.allies.size(); ++i)
	{
		Unit::AttackerSet const& set = ctx.allies[i]->getAttackers();
		for (Unit::AttackerSet::const_iterator itr = set.begin(); itr != set.end(); ++itr)
			if (IsValidEnemy(*itr, owner) && std::find(attackers.begin(), attackers.end(), *itr) == attackers.end())
				attackers.push_back(*itr);
	}

	// encounter knowledge: ignore what must not be attacked, kill the important adds first
	{
		BossTactic const* tac = NULL;
		for (size_t i = 0; i < attackers.size() && !tac; ++i)
			tac = BossTactics::Find(attackers[i]);
		if (!tac && owner && owner->GetVictim())
			tac = BossTactics::Find(owner->GetVictim());
		if (tac)
		{
			for (size_t i = 0; i < attackers.size();)
			{
				if (BossTactics::IsIgnored(tac, attackers[i]))
					attackers.erase(attackers.begin() + i);
				else
					++i;
			}
			if (m_role != BOT_ROLE_TANK && m_role != BOT_ROLE_HEALER)
			{
				Unit* prio = NULL;
				int best = 1000;
				for (size_t i = 0; i < attackers.size(); ++i)
				{
					int pr = BossTactics::KillPriority(tac, attackers[i]);
					if (pr >= 0 && pr < best)
					{
						best = pr;
						prio = attackers[i];
					}
				}
				if (prio)
					return prio;
			}
		}
	}

	// loose enemies: everything that hits somebody who is not a tank (a caster, a healer, a hunter pet ...)
	ctx.loose.clear();
	for (size_t i = 0; i < attackers.size(); ++i)
	{
		Unit* victim = attackers[i]->GetVictim();
		if (!victim)
			continue;
		if (victim->GetTypeId() == TYPEID_PLAYER && ctx.IsTank(victim))
			continue;
		ctx.loose.push_back(attackers[i]);
	}

	// 2. tank: grab what is not on a tank, the most dangerous first
	//    healer / caster beaten up  >  melee dps  >  pets;  the mainTankU tank wants the boss, the off tank the adds;
	//    taunts work at range, so the tank does not wait until the add has reached the healer.
	if (m_role == BOT_ROLE_TANK)
	{
		bool iAmMain = !ctx.mainTank || ctx.mainTank == m_me;
		Unit* best = NULL;
		float bestScore = 1e9f;
		for (size_t i = 0; i < ctx.loose.size(); ++i)
		{
			Unit* e = ctx.loose[i];
			Unit* v = e->GetVictim();
			if (!v || v == m_me)
				continue;
			float score = 12.0f;
			if (v->GetTypeId() == TYPEID_PLAYER)
			{
				std::map<uint64, BotRole>::const_iterator rr = ctx.roles.find(v->GetGUID());
				BotRole vr = rr != ctx.roles.end() ? rr->second : BOT_ROLE_MELEE_DPS;
				score = vr == BOT_ROLE_HEALER ? 0.0f : (vr == BOT_ROLE_RANGE_DPS ? 4.0f : 8.0f);
			}
			if (BossTactics::IsBossLike(e))
				score += iAmMain ? -20.0f : 30.0f;
			if (e->IsNonMeleeSpellCasted(false))
				score -= 2.0f;
			score += m_me->GetDistance(e) * 0.1f;
			if (score < bestScore)
			{
				bestScore = score;
				best = e;
			}
		}
		if (best)
		{
			ctx.tauntTarget = best;
			return best;
		}
	}
	else
	{
		// everybody else only needs to know the taunt candidate for the status output
		for (size_t i = 0; i < ctx.loose.size() && !ctx.tauntTarget; ++i)
			if (ctx.loose[i]->GetVictim() != m_me)
				ctx.tauntTarget = ctx.loose[i];
	}

	// 3. what the owner fights
	if (owner)
	{
		Unit* u = owner->GetVictim();
		if (IsValidEnemy(u, owner))
			return u;
		if (owner->isInCombat())
		{
			u = owner->GetSelectedUnit();
			if (IsValidEnemy(u, owner) && (u->isInCombat() || attackers.empty()))
				return u;
		}
	}

	// 4. whatever hits us / the group
	Unit* myVictim = m_me->GetVictim();
	if (myVictim && IsValidEnemy(myVictim, owner))
		return myVictim;
	for (size_t i = 0; i < attackers.size(); ++i)
		if (attackers[i]->GetVictim() == m_me)
			return attackers[i];
	if (!attackers.empty())
		return attackers[0];

	return NULL;
}

// -------------------------------------------------------------------------------------------------------
// Crowd control (owner sets a raid icon with .partybot ccmark)
// -------------------------------------------------------------------------------------------------------

bool PartyBotAI::TryCrowdControl(Player* owner, BotCombatContext& ctx)
{
	if (m_role == BOT_ROLE_TANK || m_role == BOT_ROLE_HEALER)
		return false;
	BotMarks marks = sPlayerBotMgr->GetMarks(m_ownerGuid);
	Group* group = m_me->GetGroup();
	if (marks.cc < 0 || !group)
		return false;
	uint64 guid = group->GetTargetIcon(uint8(marks.cc));
	if (!guid)
		return false;
	Unit* target = ObjectAccessor::GetUnit(*m_me, guid);
	if (!target || !target->isAlive() || !m_me->IsValidAttackTarget(target) || !m_me->canSeeOrDetect(target))
		return false;
	if (!target->IsWithinDistInMap(owner, 60.0f) || IsControlled(target))
		return false;

	uint32 count = 0;
	uint32 const* spells = CcSpellsFor(m_me->getClass(), count);
	for (uint32 i = 0; i < count; ++i)
	{
		if (!m_me->HasSpell(spells[i]) || m_me->HasSpellCooldown(spells[i]))
			continue;
		SpellInfo const* info = sSpellMgr->GetSpellInfo(spells[i]);
		if (!info || m_me->IsNonMeleeSpellCasted(false))
			continue;
		if (m_combat.CastOn(info, target, m_now))
			return true;
	}
	return false;
}

// -------------------------------------------------------------------------------------------------------
// Movement
// -------------------------------------------------------------------------------------------------------

void PartyBotAI::UpdateMovement(Player* owner, BotCombatContext& ctx)
{
	PlayerBotConfig const& cfg = sPlayerBotMgr->Cfg();
	Rotation const* rot = m_combat.GetRotation();

	if (m_stay)
		return;

	// too far or other map: come to the owner
	// Dragon Soul has its own staged catch-up (UpdateDragonSoulCatchUp): the plain distance teleport is not used there.
	bool dsHere = (m_me->GetMapId() == DS_MAP_ID && owner->GetMapId() == DS_MAP_ID);
	if (owner->GetMapId() != m_me->GetMapId() || (!dsHere && m_me->GetDistance(owner) > cfg.teleportDist))
	{
		if (!owner->isInFlight() && !m_me->IsBeingTeleported() && !owner->IsBeingTeleported())
		{
			StopMovement();
			TeleportToPlayer(owner, m_followAngle);
		}
		return;
	}

	Unit* enemy = ctx.enemy;
	bool fighting = enemy && ctx.inCombat;

	if (fighting && m_role != BOT_ROLE_HEALER && rot)
	{
		if (rot->melee)
		{
			if (!m_me->IsWithinMeleeRange(enemy))
				StartChase(enemy, 0.0f);
			else if (m_moveMode == MOVE_CHASE && !m_me->isMoving())
			{
				// arrived: let the chase generator idle, face the target
				m_me->SetInFront(enemy);
			}
		}
		else
		{
			float want = std::min(rot->idealRange, 25.0f);
			float dist = m_me->GetDistance(enemy);
			if (dist > want + 3.0f || !m_me->IsWithinLOSInMap(enemy))
				StartChase(enemy, want);
			else if (m_me->isMoving())
			{
				StopMovement();
				m_me->SetInFront(enemy);
			}
			else
				m_me->SetInFront(enemy);
		}
		return;
	}

	// otherwise stay with the owner
	float dist = (m_role == BOT_ROLE_HEALER || (rot && !rot->melee)) ? cfg.followMaxDist + 3.0f : cfg.followMinDist;
	if (m_me->GetDistance(owner) > cfg.followMaxDist + 1.0f || m_moveMode != MOVE_FOLLOW)
		StartFollow(owner, dist);
}

void PartyBotAI::ManagePet(BotCombatContext& ctx)
{
	Pet* pet = m_me->GetPet();
	if (!pet || !pet->isAlive() || !pet->AI())
		return;
	Unit* enemy = ctx.enemy;
	if (enemy && ctx.inCombat)
	{
		if (pet->GetVictim() != enemy && m_me->IsValidAttackTarget(enemy))
			pet->AI()->AttackStart(enemy);
	}
}

void PartyBotAI::CheatRestore(uint32 diff, bool inCombat)
{
	PlayerBotConfig const& cfg = sPlayerBotMgr->Cfg();
	if (!cfg.cheatRestore)
		return;
	if (inCombat)
	{
		m_restTimer = 0;
		// bots never drink: top up a nearly empty mana pool now and then so casters/healers do not go silent
		if (cfg.combatManaCheat && m_me->getPowerType() == POWER_MANA && m_me->GetMaxPower(POWER_MANA) > 0
			&& m_me->GetPower(POWER_MANA) * 100 < m_me->GetMaxPower(POWER_MANA) * 10 && m_now >= m_nextManaCheat)
		{
			m_me->SetPower(POWER_MANA, m_me->GetMaxPower(POWER_MANA) * 40 / 100);
			m_nextManaCheat = m_now + 30000;
		}
		return;
	}
	m_restTimer += diff;
	if (m_restTimer < cfg.restoreDelaySec * 1000)
		return;
	m_restTimer = 0;

	if (m_me->GetHealth() < m_me->GetMaxHealth())
		m_me->SetFullHealth();
	if (m_me->getPowerType() == POWER_MANA && m_me->GetPower(POWER_MANA) < m_me->GetMaxPower(POWER_MANA))
		m_me->SetPower(POWER_MANA, m_me->GetMaxPower(POWER_MANA));
}

// -------------------------------------------------------------------------------------------------------
// Main update
// -------------------------------------------------------------------------------------------------------

// Dungeon finder: a bot answers the role check with its own role and accepts the dungeon proposal, like a human clicking the buttons.
void PartyBotAI::UpdateLfg(uint32 diff)
{
	m_lfgTimer += diff;
	if (m_lfgTimer < 1000)
		return;
	m_lfgTimer = 0;

	uint64 guid = m_me->GetGUID();
	lfg::LfgState state = sLFGMgr->GetState(guid);

	if (state == lfg::LFG_STATE_ROLECHECK)
	{
		if (!m_lfgRoleSent)
		{
			if (Group* grp = m_me->GetGroup())
			{
				uint8 roles = lfg::PLAYER_ROLE_DAMAGE;
				if (m_role == BOT_ROLE_TANK)
					roles = lfg::PLAYER_ROLE_TANK;
				else if (m_role == BOT_ROLE_HEALER)
					roles = lfg::PLAYER_ROLE_HEALER;
				m_lfgRoleSent = true;
				sLFGMgr->UpdateRoleCheck(grp->GetGUID(), guid, roles);
			}
		}
	}
	else
		m_lfgRoleSent = false;

	if (state == lfg::LFG_STATE_PROPOSAL)
	{
		// The proposal id is not exposed by the dungeon finder; UpdateProposal ignores ids that do not exist or do not
		// contain this player, so trying the ids is harmless. Ids count up from 1 for the whole uptime.
		if (m_lfgAcceptTries < 3)
		{
			++m_lfgAcceptTries;
			for (uint32 id = 1; id <= 60000; ++id)
				sLFGMgr->UpdateProposal(id, guid, true);
		}
	}
	else
		m_lfgAcceptTries = 0;
}

// -------------------------------------------------------------------------------------------------------
// Dragon Soul catch-up. Only active while bot AND owner are inside the Dragon Soul raid (map 967).
//   stage 0: normal. Bot further than DS_FAR_DIST from the owner -> teleport next to the owner  (stage 1)
//   stage 1: after DS_CHECK_DELAY the bot looks for the owner. Not seen / still far -> "summon": phase + instance copy are
//            forced to the owner's and the bot is teleported again                                 (stage 2)
//   stage 2: same check. Still not seen -> run speed x40 and run to the owner                       (stage 3)
//   stage 3: ends when the bot is within DS_ARRIVE_DIST (speed restored) or after DS_BOOST_TIMEOUT (cycle restarts).
// -------------------------------------------------------------------------------------------------------

void PartyBotAI::DsRestoreSpeed()
{
	if (!m_dsBoosted)
		return;
	m_dsBoosted = false;
	m_me->UpdateSpeed(MOVE_RUN, true);                  // recalculated from the real auras / mount
}

// returns true while the catch-up is busy with the bot (the rest of the AI is skipped for this tick)
bool PartyBotAI::UpdateDragonSoulCatchUp(Player* owner)
{
	bool inDs = owner && m_me->GetMapId() == DS_MAP_ID && owner->GetMapId() == DS_MAP_ID;
	if (!inDs || m_stay || !m_me->isAlive() || m_me->GetVehicle() || m_me->GetTransport())
	{
		// left the raid / ordered to stay / dead / inside a boss vehicle: leave everything as it is, drop a running boost
		if (m_dsStage || m_dsBoosted)
		{
			m_dsStage = 0;
			DsRestoreSpeed();
		}
		return false;
	}

	if (m_me->IsBeingTeleported())
		return m_dsStage != 0;

	// another copy of the instance counts as "very far" (TeleportToPlayer repairs the copy)
	float dist = (m_me->GetInstanceId() == owner->GetInstanceId()) ? m_me->GetDistance(owner) : 99999.0f;

	if (m_dsStage == 0)
	{
		if (dist <= DS_FAR_DIST)
			return false;
		StopMovement();
		m_me->CombatStop(true);
		m_me->GetMotionMaster()->Clear();
		m_moveMode = MOVE_NONE;
		m_moveTarget = 0;
		m_lastEnemy = 0;
		if (TeleportToPlayer(owner, m_followAngle))         // step 1: teleport to the owner
		{
			m_dsStage = 1;
			m_dsStageAt = m_now;
			return true;
		}
		return false;                                       // could not teleport right now: try again next tick
	}

	uint32 elapsed = m_now - m_dsStageAt;

	if (m_dsStage == 1 || m_dsStage == 2)
	{
		if (elapsed < DS_CHECK_DELAY)
			return true;
		// does the bot "see" the owner: close enough, the bot can see him and his client has the bot
		bool seen = dist <= DS_FAR_DIST && m_me->canSeeOrDetect(owner) && owner->HaveAtClient(m_me);
		if (seen)
		{
			m_dsStage = 0;
			return false;
		}
		if (m_dsStage == 1)
		{
			// step 2: summon - same phase as the owner, then teleport again (TeleportToPlayer also joins the group / fixes the copy)
			m_me->SetPhaseMask(owner->GetPhaseMask(), true);
			m_instFixAt = m_now + 4000;                     // keep SyncWithOwner quiet meanwhile
			m_dsStage = 2;
			m_dsStageAt = m_now;
			TeleportToPlayer(owner, frand(0.0f, 2.0f * float(M_PI)), 2.0f);
			return true;
		}
		// step 3: still not seen - speed x40 and run to the owner
		m_dsStage = 3;
		m_dsStageAt = m_now;
		m_me->SetSpeed(MOVE_RUN, DS_SPEED_RATE, true);
		m_dsBoosted = true;
		return true;
	}

	// stage 3: speed run
	if (dist <= DS_ARRIVE_DIST)
	{
		DsRestoreSpeed();
		m_dsStage = 0;
		m_moveMode = MOVE_NONE;
		m_moveTarget = 0;
		return false;
	}
	if (elapsed > DS_BOOST_TIMEOUT)
	{
		DsRestoreSpeed();
		m_dsStage = 0;                                      // next tick: teleport again
		return false;
	}
	if (m_me->GetSpeedRate(MOVE_RUN) < DS_SPEED_RATE - 1.0f)    // an aura update reset the speed
		m_me->SetSpeed(MOVE_RUN, DS_SPEED_RATE, true);
	if (dist >= 99999.0f)
	{
		// other instance copy: running is pointless, teleport (this restarts the cycle)
		DsRestoreSpeed();
		m_dsStage = 0;
		return false;
	}
	StartFollow(owner, sPlayerBotMgr->Cfg().followMinDist);
	return true;
}

void PartyBotAI::UpdateAI(uint32 diff)
{
	UpdateLfg(diff);

	// a dungeon finder bot waiting alone in the queue stays where it is until the core groups and teleports it
	if (!m_me->GetGroup())
	{
		lfg::LfgState ls = sLFGMgr->GetState(m_me->GetGUID());
		if (ls == lfg::LFG_STATE_QUEUED || ls == lfg::LFG_STATE_PROPOSAL || ls == lfg::LFG_STATE_ROLECHECK)
			return;
	}

	// The owner was teleported inside the instance (NPC, spell, portal): follow at once, whatever the bot is doing.
	if (Player* jo = GetOwner())
	{
		if (OwnerJumped(jo))
		{
			TeleportToOwner(jo);
			return;
		}
	}

	// Back from the dead: the motion master and the combat state were wiped by the death / the graveyard teleport, but the AI
	// still believes it is following / chasing, so it would never issue a new move order and would stand still forever.
	if (m_wasDead)
	{
		if (m_me->IsBeingTeleported())
			return;
		m_wasDead = false;
		m_me->CombatStop(true);
		m_me->GetMotionMaster()->Clear();
		m_me->GetMotionMaster()->MoveIdle();
		m_moveMode = MOVE_NONE;
		m_moveTarget = 0;
		m_lastEnemy = 0;
		if (Player* o = GetOwner())
			if (!m_stay && (o->GetMapId() != m_me->GetMapId() || o->GetInstanceId() != m_me->GetInstanceId() || m_me->GetDistance(o) > 15.0f) && !o->IsBeingTeleported() && !o->isInFlight())
			{
				TeleportToPlayer(o, m_followAngle);
				return;
			}
	}

	Player* owner = GetOwner();
	if (!owner || !owner->isAlive() && false)
		return;
	if (owner->IsBeingTeleported() || owner->isInFlight())
	{
		// taxi: just keep up through the distance teleport once the owner lands
		return;
	}

	// Dragon Soul only: far from the owner -> teleport, summon, 40x speed run
	if (UpdateDragonSoulCatchUp(owner))
		return;

	Rotation const* rot = m_combat.GetRotation();
	if (!rot)
	{
		LoadRotation();
		rot = m_combat.GetRotation();
		if (!rot)
			return;
	}

	BotCombatContext ctx;
	BuildContext(owner, ctx);
	ctx.enemy = PickTarget(owner, ctx);
	ctx.inCombat = m_me->isInCombat() || (ctx.enemy && (owner->isInCombat() || ctx.enemy->isInCombat() || ctx.enemy->GetGUID() == m_forcedTarget));
	ctx.moving = m_me->isMoving() || !m_me->movespline->Finalized();

	if (ctx.enemy)
	{
		ctx.enemiesNearTarget = BotCombat::CountEnemiesAround(m_me, ctx.enemy, 10.0f);
		ctx.enemiesNearMe = BotCombat::CountEnemiesAround(m_me, m_me, 8.0f);
		m_lastEnemy = ctx.enemy->GetGUID();
	}

	CheatRestore(diff, ctx.inCombat);
	if (!ctx.enemy && m_me->GetVictim() && ctx.inCombat && BossTactics::IsBossLike(m_me->GetVictim()))
		m_me->AttackStop();                            // the rules ask to leave the boss alone for now

	// encounter knowledge and mechanics
	m_boss.Prepare(ctx, m_role, rot->melee);
	bool mechanic = m_boss.Move(ctx, m_role, rot->melee, m_stay);
	if (mechanic)
	{
		m_moveMode = MOVE_NONE;
		m_moveTarget = 0;
		ctx.moving = true;
	}
	else
		UpdateMovement(owner, ctx);
	ManagePet(ctx);

	if (ctx.enemy && ctx.inCombat)
	{
		// be sure we are "in combat" with the target so that melee swings / auto shot / threat work
		if (m_me->GetVictim() != ctx.enemy)
			m_me->Attack(ctx.enemy, rot->melee);
		m_me->SetTarget(ctx.enemy->GetGUID());

		// interrupts: every casting enemy around the group is looked at (adds too), one interrupter per cast
		if (m_role != BOT_ROLE_HEALER || ctx.lowestHp > 60.0f)
		{
			std::vector<Unit*> foes;
			CollectEnemies(owner, ctx, foes);
			if (m_combat.InterruptAny(foes, ctx))
				return;
		}
		if (TryCrowdControl(owner, ctx))
			return;
		if (m_boss.Heroism(ctx, m_combat))
			return;
		if (m_combat.RunList(rot->support, ctx, false))
			return;
		// healers only damage when nobody needs healing (their combat list is a low priority filler)
		m_combat.RunList(rot->combat, ctx, false);
		m_combat.RunList(rot->buffs, ctx, true);        // stances / combat flagged buffs only
		return;
	}

	if (ctx.inCombat)
	{
		// in combat but nothing to hit (e.g. enemy out of sight): heal and buff
		m_combat.RunList(rot->support, ctx, false);
		return;
	}

	// peaceful: top up, buff, resurrect, heal
	if (TryCrowdControl(owner, ctx))
		return;
	if (m_combat.RunList(rot->support, ctx, false))
		return;
	m_combat.RunList(rot->buffs, ctx, true);
	if (m_me->GetVictim())
		m_me->AttackStop();
}

// -------------------------------------------------------------------------------------------------------
// Diagnostics
// -------------------------------------------------------------------------------------------------------

namespace
{
	char const* ListName(int i) { return i == 0 ? "buffs" : (i == 1 ? "support" : "combat"); }
}

void PartyBotAI::Describe(std::vector<std::string>& lines) const
{
	char buf[256];
	Rotation const* rot = m_combat.GetRotation();
	Player* owner = GetOwner();

	snprintf(buf, sizeof(buf), "%s: level %u %s, role %s, tree %u, map %u, hp %u%%, %s %u%%",
		m_me->GetName().c_str(), uint32(m_me->getLevel()), PlayerBotMgr::ClassName(m_me->getClass()),
		PlayerBotMgr::RoleName(m_role), uint32(GetSpecIndex()), m_me->GetMapId(), uint32(m_me->GetHealthPct()),
		m_me->getPowerType() == POWER_MANA ? "mana" : "power",
		m_me->GetMaxPower(m_me->getPowerType()) ? uint32(uint64(m_me->GetPower(m_me->getPowerType())) * 100 / m_me->GetMaxPower(m_me->getPowerType())) : 0u);
	lines.push_back(buf);

	snprintf(buf, sizeof(buf), "state: %s%s%s%s, in combat: %s, moving: %s",
		m_me->isAlive() ? "alive" : "dead", m_paused ? ", paused" : "", m_stay ? ", staying" : "",
		m_me->IsBeingTeleported() ? ", teleporting" : "", m_me->isInCombat() ? "yes" : "no", m_me->isMoving() ? "yes" : "no");
	lines.push_back(buf);
	if (!owner)
		lines.push_back("owner not found");
	else if (owner->GetMapId() != m_me->GetMapId())
		lines.push_back("owner is on another map");
	else
	{
		snprintf(buf, sizeof(buf), "owner distance: %.1f yards", m_me->GetDistance(owner));
		lines.push_back(buf);
	}

	if (!rot)
	{
		lines.push_back("no rotation loaded");
		return;
	}

	for (int i = 0; i < 3; ++i)
	{
		ActionList const& list = i == 0 ? rot->buffs : (i == 1 ? rot->support : rot->combat);
		uint32 known = 0;
		std::string missing;
		for (size_t k = 0; k < list.size(); ++k)
		{
			if (m_me->HasSpell(list[k].spell))
				++known;
			else if (missing.size() < 160)
			{
				SpellInfo const* si = sSpellMgr->GetSpellInfo(list[k].spell);
				if (!missing.empty())
					missing += ", ";
				missing += si && si->SpellName ? si->SpellName : "?";
			}
		}
		snprintf(buf, sizeof(buf), "%s list: %u of %u spells known%s%s", ListName(i), known, uint32(list.size()),
			missing.empty() ? "" : " - missing: ", missing.c_str());
		lines.push_back(buf);
	}
	uint32 items = 0;
	for (uint8 s = 0; s < EQUIPMENT_SLOT_END; ++s)
		if (m_me->GetItemByPos(INVENTORY_SLOT_BAG_0, s))
			++items;
	snprintf(buf, sizeof(buf), "free talent points: %u, equipped items: %u", uint32(m_me->GetFreeTalentPoints()), items);
	lines.push_back(buf);
}
