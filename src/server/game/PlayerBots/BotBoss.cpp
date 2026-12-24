/*
 * PlayerBots (Cataclysm 4.3.4) - encounter mechanics.
 * GPL v2+, see PlayerBotMgr.h
 */

#include "BotBoss.h"
#include "PlayerBotMgr.h"
#include "PlayerBotAI.h"
#include "Player.h"
#include "Creature.h"
#include "DynamicObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CellImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "ObjectAccessor.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace
{
    enum SpotMode
    {
        SPOT_ESCAPE = 0,    // just leave the hazard
        SPOT_RUNOUT,        // far away from everybody
        SPOT_SPREAD,        // away from the neighbours
        SPOT_NOFRONT,       // not in the front arc of the boss
        SPOT_REAR,          // around the boss, behind it
        SPOT_HIDE,          // no line of sight to the boss
        SPOT_AWAY           // at least `limit` yards from the boss
    };

    float const  FRONT_ARC    = 2.0f;           // ~115 degrees: the part of the boss that cleaves / breathes

    // interrupt bookkeeping, shared by all bots: caster guid -> (interrupter, time)
    struct Claim { uint64 who; uint32 time; };
    std::map<uint64, Claim> s_claims;

    bool IsCone(SpellInfo const* si)
    {
        if (si->AttributesCu & (SPELL_ATTR0_CU_CONE_BACK | SPELL_ATTR0_CU_CONE_LINE))
            return true;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            uint32 a = si->Effects[i].TargetA.GetTarget(), b = si->Effects[i].TargetB.GetTarget();
            if (a == TARGET_UNIT_CONE_ENEMY_24 || a == TARGET_UNIT_CONE_ENEMY_54 || a == TARGET_UNIT_CONE_ENEMY_104 ||
                b == TARGET_UNIT_CONE_ENEMY_24 || b == TARGET_UNIT_CONE_ENEMY_54 || b == TARGET_UNIT_CONE_ENEMY_104)
                return true;
        }
        return false;
    }

    float MaxRadius(SpellInfo const* si, Unit* caster)
    {
        float r = 0.0f;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (si->Effects[i].Effect)
                r = std::max(r, si->Effects[i].CalcRadius(caster));
        return r;
    }

    // the spell a unit is casting right now (generic or channeled), NULL when none
    Spell* CurrentCast(Unit* u)
    {
        if (Spell* s = u->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            if (s->getState() != SPELL_STATE_FINISHED)
                return s;
        if (Spell* s = u->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (s->getState() != SPELL_STATE_FINISHED)
                return s;
        return NULL;
    }
}

// ---------------------------------------------------------------------------------------------------------
// interrupts
// ---------------------------------------------------------------------------------------------------------

bool BossActions::InterruptWanted(Player* me, BotCombatContext const& ctx, Unit* enemy, uint32 now)
{
    Spell* spell = CurrentCast(enemy);
    if (!spell)
        return false;
    SpellInfo const* si = spell->GetSpellInfo();
    if (!si)
        return false;

    // somebody already takes care of this cast
    std::map<uint64, Claim>::iterator c = s_claims.find(enemy->GetGUID());
    if (c != s_claims.end() && c->second.who != me->GetGUID() && now < c->second.time + 1500 && now >= c->second.time)
        return false;

    // encounter knowledge: exactly the listed casts (+ heals and crowd control casts of any enemy)
    bool listed = ctx.tactic && ctx.tactic->interrupt.count(si->Id);
    if (ctx.tactic && !ctx.tactic->interrupt.empty() && enemy == ctx.boss && !listed)
    {
        bool heal = false;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (si->Effects[i].Effect == SPELL_EFFECT_HEAL || si->Effects[i].Effect == SPELL_EFFECT_HEAL_PCT)
                heal = true;
        if (!heal)
            return false;
    }

    if (listed)
        return true;

    // generic: skip trivial casts, they are not worth the cooldown
    int32 castTime = spell->GetCastTime();
    if (si->IsChanneled())
        return true;
    return castTime >= 1500 || si->IsPositive() == false && castTime >= 1000;
}

void BossActions::NoteInterrupt(Player* me, Unit* enemy, uint32 now)
{
    Claim c;
    c.who = me->GetGUID();
    c.time = now;
    s_claims[enemy->GetGUID()] = c;
    if (s_claims.size() > 64)
        s_claims.clear();
}

// ---------------------------------------------------------------------------------------------------------
// context
// ---------------------------------------------------------------------------------------------------------

void BotBoss::Evaluate(Unit* boss, BotRole role, bool melee, std::vector<Unit*> const& allies, BossRuleState& rs)
{
    rs = BossRuleState();
    if (!boss || !boss->isAlive())
        return;

    // generic: a boss that cannot be hurt right now (phase shield, Divine Shield ...): stop hitting it
    if (boss->IsImmunedToDamage(SPELL_SCHOOL_MASK_NORMAL) && boss->IsImmunedToDamage(SPELL_SCHOOL_MASK_MAGIC))
    {
        rs.noAttack = true;
        ++rs.active;
    }

    std::vector<BossRule const*> rules;
    BossTactics::FindRules(boss, rules);
    if (rules.empty())
        return;

    uint32 mask = role == BOT_ROLE_TANK ? RR_TANK : (role == BOT_ROLE_HEALER ? RR_HEALER : (melee ? RR_MELEE : RR_RANGED));
    float hp = boss->GetHealthPct();
    uint32 castId = 0;
    if (Spell* c = CurrentCast(boss))
        castId = c->GetSpellInfo()->Id;

    bool namesDone = false;
    std::vector<std::string> names;
    for (size_t i = 0; i < rules.size(); ++i)
    {
        BossRule const* r = rules[i];
        if (!(r->roles & mask))
            continue;
        if (hp > r->hpMax || hp < r->hpMin)
            continue;
        if (!r->bossAura.empty())
        {
            bool any = false;
            for (std::set<uint32>::const_iterator a = r->bossAura.begin(); a != r->bossAura.end() && !any; ++a)
                any = boss->HasAura(*a);
            if (!any)
                continue;
        }
        if (!r->bossCast.empty() && !(castId && r->bossCast.count(castId)))
            continue;
        if (!r->selfAura.empty())
        {
            bool any = false;
            for (std::set<uint32>::const_iterator a = r->selfAura.begin(); a != r->selfAura.end() && !any; ++a)
                any = m_me->HasAura(*a);
            if (!any)
                continue;
        }
        if (!r->allyAura.empty())
        {
            bool any = false;
            for (size_t k = 0; k < allies.size() && !any; ++k)
                for (std::set<uint32>::const_iterator a = r->allyAura.begin(); a != r->allyAura.end() && !any; ++a)
                    any = allies[k]->HasAura(*a);
            if (!any)
                continue;
        }
        if (!r->addAlive.empty() || !r->addGone.empty())
        {
            if (!namesDone)
            {
                namesDone = true;
                std::list<Unit*> units;
                Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(m_me, m_me, 70.0f);
                Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(m_me, units, check);
                m_me->VisitNearbyObject(70.0f, searcher);
                for (std::list<Unit*>::const_iterator itr = units.begin(); itr != units.end(); ++itr)
                    if ((*itr)->isAlive() && *itr != boss)
                    {
                        std::string n = (*itr)->GetName();
                        for (size_t c = 0; c < n.size(); ++c)
                            if (n[c] >= 'A' && n[c] <= 'Z')
                                n[c] = char(n[c] - 'A' + 'a');
                        names.push_back(n);
                    }
            }
            bool ok = true;
            for (size_t k = 0; k < r->addAlive.size() && ok; ++k)
            {
                bool found = false;
                for (size_t n = 0; n < names.size() && !found; ++n)
                    found = names[n].find(r->addAlive[k]) != std::string::npos;
                ok = found;
            }
            for (size_t k = 0; k < r->addGone.size() && ok; ++k)
                for (size_t n = 0; n < names.size() && ok; ++n)
                    if (names[n].find(r->addGone[k]) != std::string::npos)
                        ok = false;
            if (!ok)
                continue;
        }

        ++rs.active;
        rs.away = std::max(rs.away, r->away);
        rs.hide = rs.hide || r->hide;
        rs.noAttack = rs.noAttack || r->noAttack;
        rs.spread = std::max(rs.spread, r->spread);
        rs.stack = rs.stack || r->stack;
        rs.raid = rs.raid || r->raid;
        for (size_t k = 0; k < r->kill.size(); ++k)
            rs.kill.push_back(r->kill[k]);
    }
}

void BotBoss::Prepare(BotCombatContext& ctx, BotRole role, bool melee)
{
    if (!ctx.inCombat)
    {
        m_lastBoss = 0;
        return;
    }

    // the boss: the target if it is one, otherwise a boss close to the bot that fights the group
    Unit* boss = NULL;
    if (ctx.enemy && BossTactics::IsBossLike(ctx.enemy))
        boss = ctx.enemy;
    else
    {
        std::list<Unit*> units;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(m_me, m_me, 60.0f);
        Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(m_me, units, check);
        m_me->VisitNearbyObject(60.0f, searcher);
        for (std::list<Unit*>::const_iterator itr = units.begin(); itr != units.end(); ++itr)
            if ((*itr)->isAlive() && (*itr)->isInCombat() && BossTactics::IsBossLike(*itr))
            {
                boss = *itr;
                break;
            }
    }
    ctx.boss = boss;
    if (!boss)
        return;
    ctx.tactic = BossTactics::Find(boss);
    m_lastBoss = boss->GetGUID();
    Evaluate(boss, role, melee, ctx.allies, ctx.rules);
    if (ctx.rules.raid)
        ctx.raidDamage = true;

    // raid damage incoming?
    if (ctx.tactic && !ctx.tactic->raiddmg.empty())
        if (Spell* s = CurrentCast(boss))
            if (ctx.tactic->raiddmg.count(s->GetSpellInfo()->Id))
                ctx.raidDamage = true;
    if (!ctx.raidDamage && ctx.allies.size() >= 4)
    {
        uint32 hurt = 0;
        for (size_t i = 0; i < ctx.allies.size(); ++i)
            if (ctx.allies[i]->GetHealthPct() < 55.0f)
                ++hurt;
        if (hurt >= 3 && hurt * 2 >= ctx.allies.size())
            ctx.raidDamage = true;
    }

    // tank swap: the other tank takes over when the debuff on the boss' target stacks up
    if (role == BOT_ROLE_TANK && ctx.tactic && !ctx.tactic->swaps.empty())
    {
        Unit* victim = boss->GetVictim();
        if (victim && victim != m_me && victim->GetTypeId() == TYPEID_PLAYER)
        {
            PlayerBotAI* ai = sPlayerBotMgr->GetAI(victim->ToPlayer());
            if (ai && ai->GetRole() == BOT_ROLE_TANK)
                for (size_t s = 0; s < ctx.tactic->swaps.size(); ++s)
                {
                    BossTactic::Swap const& sw = ctx.tactic->swaps[s];
                    uint32 theirs = 0, mine = 0;
                    for (std::set<uint32>::const_iterator a = sw.auras.begin(); a != sw.auras.end(); ++a)
                    {
                        if (Aura* aura = victim->GetAura(*a))
                            theirs = std::max<uint32>(theirs, aura->GetStackAmount());
                        if (Aura* aura = m_me->GetAura(*a))
                            mine = std::max<uint32>(mine, aura->GetStackAmount());
                    }
                    if (theirs >= sw.stacks && mine + 1 < theirs)
                    {
                        ctx.tauntTarget = boss;
                        break;
                    }
                }
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// hazards
// ---------------------------------------------------------------------------------------------------------

void BotBoss::ScanHazards(BotCombatContext const& ctx)
{
    uint32 now = ctx.now;
    for (size_t i = 0; i < m_casts.size(); )
    {
        if (now > m_casts[i].until)
            m_casts.erase(m_casts.begin() + i);
        else
            ++i;
    }

    std::list<Unit*> units;
    Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(m_me, m_me, 50.0f);
    Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(m_me, units, check);
    m_me->VisitNearbyObject(50.0f, searcher);

    for (std::list<Unit*>::const_iterator itr = units.begin(); itr != units.end(); ++itr)
    {
        Unit* u = *itr;
        if (!u->isAlive())
            continue;
        Spell* spell = CurrentCast(u);
        if (!spell)
            continue;
        SpellInfo const* si = spell->GetSpellInfo();
        if (!si || si->IsPositive())
            continue;

        uint32 left = uint32(std::max<int32>(spell->GetCastTime() > 0 ? spell->GetTimer() : 0, 0));

        // ground target with a radius
        if (spell->m_targets.HasDst())
        {
            float r = MaxRadius(si, u);
            if (r >= 3.0f && r <= 40.0f)
            {
                WorldLocation const* dst = spell->m_targets.GetDstPos();
                if (dst)
                {
                    Hazard h;
                    h.caster = u->GetGUID(); h.spell = si->Id; h.x = dst->GetPositionX(); h.y = dst->GetPositionY(); h.z = dst->GetPositionZ();
                    h.radius = r + 0.5f; h.until = now + left + 3500; h.cone = false; h.arc = 0; h.range = 0;
                    bool known = false;
                    for (size_t k = 0; k < m_casts.size(); ++k)
                        if (m_casts[k].caster == h.caster && m_casts[k].spell == h.spell && !m_casts[k].cone)
                        {
                            m_casts[k] = h;
                            known = true;
                        }
                    if (!known && m_casts.size() < 24)
                        m_casts.push_back(h);
                }
            }
        }
        // frontal cone of somebody who does not attack us
        else if (IsCone(si) && u->GetVictim() != m_me)
        {
            float range = MaxRadius(si, u);
            if (range < 5.0f)
                range = std::max(si->GetMaxRange(false, u), 10.0f);
            if (range > 45.0f)
                range = 45.0f;
            Hazard h;
            h.caster = u->GetGUID(); h.spell = si->Id; h.x = u->GetPositionX(); h.y = u->GetPositionY(); h.z = u->GetPositionZ();
            h.radius = 0; h.until = now + left + 1500; h.cone = true; h.arc = FRONT_ARC; h.range = range + 1.0f;
            bool known = false;
            for (size_t k = 0; k < m_casts.size(); ++k)
                if (m_casts[k].caster == h.caster && m_casts[k].spell == h.spell && m_casts[k].cone)
                {
                    m_casts[k] = h;
                    known = true;
                }
            if (!known && m_casts.size() < 24)
                m_casts.push_back(h);
        }
    }
}

bool BotBoss::InHazard(float x, float y, float z, float margin, std::vector<Hazard> const& dyn) const
{
    Position p;
    p.Relocate(x, y, z);
    for (int pass = 0; pass < 2; ++pass)
    {
        std::vector<Hazard> const& list = pass == 0 ? m_casts : dyn;
        for (size_t i = 0; i < list.size(); ++i)
        {
            Hazard const& h = list[i];
            if (h.cone)
            {
                Unit* caster = ObjectAccessor::GetUnit(*m_me, h.caster);
                if (!caster)
                    continue;
                float dx = x - caster->GetPositionX(), dy = y - caster->GetPositionY();
                if (dx * dx + dy * dy <= (h.range + margin) * (h.range + margin) && caster->HasInArc(h.arc, &p, 0.0f))
                    return true;
            }
            else
            {
                float dx = x - h.x, dy = y - h.y;
                float r = h.radius + margin;
                if (dx * dx + dy * dy <= r * r)
                    return true;
            }
        }
    }
    return false;
}

float BotBoss::BossLimit(BotRole role, bool melee) const
{
    if (melee || role == BOT_ROLE_TANK)
        return 9.0f;
    return role == BOT_ROLE_HEALER ? 36.0f : 32.0f;
}

// Looks for a position around `center` that satisfies the mode. Returns false when nothing better is found.
bool BotBoss::FindSpot(BotCombatContext const& ctx, Unit* center, float const* radii, uint32 radiiCount,
                       int mode, float limit, float& ox, float& oy, float& oz, std::vector<Hazard> const& dyn) const
{
    float bestCost = 1e9f;
    bool found = false;
    float cx = center->GetPositionX(), cy = center->GetPositionY();
    Unit* boss = ctx.boss;

    for (uint32 ri = 0; ri < radiiCount; ++ri)
    {
        for (int k = 0; k < 16; ++k)
        {
            float ang = float(k) * float(M_PI) / 8.0f;
            // rear spots are measured around the boss, behind its back
            if (mode == SPOT_REAR && boss)
                ang = boss->GetOrientation() + float(M_PI) + (float(k) - 7.5f) * 0.12f;
            float px = cx + std::cos(ang) * radii[ri];
            float py = cy + std::sin(ang) * radii[ri];
            float pz = center->GetPositionZ();
            m_me->UpdateAllowedPositionZ(px, py, pz);

            if (std::fabs(pz - m_me->GetPositionZ()) > 6.0f)
                continue;
            if (InHazard(px, py, pz, 1.2f, dyn))
                continue;
            if (!m_me->IsWithinLOS(px, py, pz + 1.5f))
                continue;
            if (mode == SPOT_HIDE && boss)
            {
                // the boss must not see the spot, but the bot must be able to get there
                if (boss->IsWithinLOS(px, py, pz + 1.5f))
                    continue;
            }
            if (mode == SPOT_AWAY && boss)
            {
                float bd = std::sqrt((px - boss->GetPositionX()) * (px - boss->GetPositionX()) + (py - boss->GetPositionY()) * (py - boss->GetPositionY()));
                if (bd < limit)
                    continue;
            }
            if (boss && mode != SPOT_REAR && mode != SPOT_HIDE && mode != SPOT_AWAY)
            {
                float bd = std::sqrt((px - boss->GetPositionX()) * (px - boss->GetPositionX()) + (py - boss->GetPositionY()) * (py - boss->GetPositionY()));
                if (bd > limit)
                    continue;
            }
            if (mode == SPOT_NOFRONT && boss)
            {
                Position pp;
                pp.Relocate(px, py, pz);
                if (boss->HasInArc(FRONT_ARC, &pp, 0.0f))
                    continue;
            }
            if (mode == SPOT_RUNOUT || mode == SPOT_SPREAD)
            {
                float need = mode == SPOT_RUNOUT ? 11.0f : (m_ruleSpread > 0.0f ? m_ruleSpread + 1.0f : (ctx.tactic && ctx.tactic->spread > 0 ? ctx.tactic->spread + 1.0f : 6.0f));
                bool ok = true;
                for (size_t a = 0; a < ctx.allies.size() && ok; ++a)
                {
                    if (ctx.allies[a] == m_me)
                        continue;
                    float dx = px - ctx.allies[a]->GetPositionX(), dy = py - ctx.allies[a]->GetPositionY();
                    if (dx * dx + dy * dy < need * need)
                        ok = false;
                }
                if (!ok)
                    continue;
            }

            // Run the relatively expensive navmesh query only after cheap hazard / LOS / spacing tests pass.
            PathGenerator candidatePath(m_me);
            candidatePath.CalculatePath(px, py, pz, false);
            uint32 candidateType = uint32(candidatePath.GetPathType());
            if (candidateType & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH | PATHFIND_SHORTCUT))
                continue;
            if (candidatePath.GetPath().size() < 2)
                continue;

            float dx = px - m_me->GetPositionX(), dy = py - m_me->GetPositionY();
            float cost = std::sqrt(dx * dx + dy * dy);
            if (cost < bestCost)
            {
                bestCost = cost;
                ox = px; oy = py; oz = pz;
                found = true;
            }
        }
    }
    return found;
}

bool BotBoss::GoTo(float x, float y, float z, uint32 now)
{
    PathGenerator path(m_me);
    path.CalculatePath(x, y, z, false);
    uint32 type = uint32(path.GetPathType());
    std::vector<G3D::Vector3> const& points = path.GetPath();
    if ((type & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH | PATHFIND_SHORTCUT)) || points.size() < 2)
    {
        // Keep the bot in its current safe position; the mechanic will be evaluated again.
        if (m_me->isMoving())
        {
            m_me->GetMotionMaster()->Clear();
            m_me->StopMoving();
        }
        m_busyUntil = now + 350;
        return false;
    }
    m_me->GetMotionMaster()->Clear();
    Movement::MoveSplineInit init(m_me);
    init.MovebyPath(points);
    init.SetWalk(false);
    init.Launch();
    m_busyUntil = now + 1200;
    return true;
}

// ---------------------------------------------------------------------------------------------------------
// movement mechanics
// ---------------------------------------------------------------------------------------------------------

bool BotBoss::Move(BotCombatContext& ctx, BotRole role, bool melee, bool stay)
{
    uint32 now = ctx.now;
    if (!ctx.inCombat || m_me->IsBeingTeleported())
    {
        m_casts.clear();
        return false;
    }

    // currently running to a safe spot: let it finish
    if (now < m_busyUntil && m_me->isMoving())
        return true;

    ScanHazards(ctx);

    // persistent ground effects (dynamic objects) of enemies
    std::vector<Hazard> dyn;
    {
        std::list<WorldObject*> objs;
        Trinity::AllWorldObjectsInRange check(m_me, 45.0f);
        Trinity::WorldObjectListSearcher<Trinity::AllWorldObjectsInRange> searcher(m_me, objs, check, GRID_MAP_TYPE_MASK_DYNAMICOBJECT);
        m_me->VisitNearbyObject(45.0f, searcher);
        for (std::list<WorldObject*>::const_iterator itr = objs.begin(); itr != objs.end(); ++itr)
        {
            DynamicObject* d = (*itr)->ToDynObject();
            if (!d)
                continue;
            Unit* caster = d->GetCaster();
            if (!caster || !m_me->IsHostileTo(caster))
                continue;
            SpellInfo const* si = sSpellMgr->GetSpellInfo(d->GetSpellId());
            if (!si || si->IsPositive() || d->GetRadius() <= 0.0f)
                continue;
            Hazard h;
            h.caster = caster->GetGUID(); h.spell = si->Id; h.x = d->GetPositionX(); h.y = d->GetPositionY(); h.z = d->GetPositionZ();
            h.radius = d->GetRadius() + 0.4f; h.until = now + 1000; h.cone = false; h.arc = 0; h.range = 0;
            dyn.push_back(h);
        }
    }

    float limit = BossLimit(role, melee);
    float ox = 0, oy = 0, oz = 0;

    // 1. get out of whatever is on the ground / in front of a cone (the tank only for ground effects)
    bool hazardHere = InHazard(m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ(), 0.3f, dyn);
    if (hazardHere && !stay)
    {
        static float const radii[] = { 3.0f, 5.0f, 8.0f, 12.0f };
        if (FindSpot(ctx, m_me, radii, 4, SPOT_ESCAPE, limit + 12.0f, ox, oy, oz, dyn))
            return GoTo(ox, oy, oz, now);
    }

    // everything below only for encounters with a boss and only when not casting
    if (!ctx.boss || stay || now < m_nextCheck)
        return false;
    bool casting = m_me->IsNonMeleeSpellCasted(false);

    // 1b. phase rules of the encounter
    m_ruleSpread = ctx.rules.spread;
    if (ctx.rules.hide && !stay)
    {
        // out of the line of sight of the boss while it casts the dangerous spell
        if (ctx.boss->IsWithinLOS(m_me->GetPositionX(), m_me->GetPositionY(), m_me->GetPositionZ() + 1.5f))
        {
            static float const radii[] = { 4.0f, 8.0f, 12.0f, 18.0f, 25.0f };
            if (FindSpot(ctx, m_me, radii, 5, SPOT_HIDE, 0.0f, ox, oy, oz, dyn))
            {
                m_nextCheck = now + 300;
                return GoTo(ox, oy, oz, now);
            }
        }
        else
        {
            m_busyUntil = now + 500;                // hidden: stay where we are until the cast is over
            return true;
        }
    }
    if (ctx.rules.away > 0.0f && !stay && m_me->GetDistance(ctx.boss) < ctx.rules.away)
    {
        static float const radii[] = { 4.0f, 8.0f, 12.0f, 16.0f };
        if (FindSpot(ctx, m_me, radii, 4, SPOT_AWAY, ctx.rules.away + 1.0f, ox, oy, oz, dyn))
        {
            m_nextCheck = now + 600;
            return GoTo(ox, oy, oz, now);
        }
    }
    if (ctx.rules.stack && !stay && ctx.tank && ctx.tank != m_me)
    {
        if (m_me->GetDistance(ctx.tank) > 3.5f)
        {
            float x, y, z;
            ctx.tank->GetNearPoint(m_me, x, y, z, 1.0f, 2.5f, float(M_PI) * frand(0.0f, 2.0f));
            m_nextCheck = now + 500;
            return GoTo(x, y, z, now);
        }
        m_nextCheck = now + 300;
        return false;                               // stacked: no more repositioning (front arc / spread) this tick
    }

    
    // 1c. the tank turns the boss away from the group (cleaves, breaths, frontal cones)
    if (role == BOT_ROLE_TANK && ctx.boss == ctx.enemy && ctx.boss->GetVictim() == m_me && !m_me->isMoving() &&
        now >= m_faceCheck && !stay && !m_me->IsNonMeleeSpellCasted(false))
    {
        m_faceCheck = now + 3000;

        float gx = 0.0f;
        float gy = 0.0f;

        uint32 frontCount = 0;
        uint32 nearCount = 0;

        for (size_t a = 0; a < ctx.allies.size(); ++a)
        {
            Unit* al = ctx.allies[a];

            if (al == m_me || al->GetTypeId() != TYPEID_PLAYER)
                continue;

            float d = al->GetDistance(ctx.boss);

            if (d > 16.0f)
                continue;

            ++nearCount;

            gx += al->GetPositionX();
            gy += al->GetPositionY();

            if (ctx.boss->HasInArc(FRONT_ARC, al, 0.0f))
                ++frontCount;
        }

        if (frontCount >= 2 && nearCount > 0)
        {
            gx /= float(nearCount);
            gy /= float(nearCount);

            float bx = ctx.boss->GetPositionX();
            float by = ctx.boss->GetPositionY();

            float dx = gx - bx;
            float dy = gy - by;

            float len = std::sqrt(dx * dx + dy * dy);

            if (len > 1.0f)
            {
                float reach = std::max(3.0f, ctx.boss->GetObjectSize() + m_me->GetObjectSize() + 1.0f);

                float px = bx - dx / len * reach;
                float py = by - dy / len * reach;
                float pz = m_me->GetPositionZ();

                m_me->UpdateAllowedPositionZ(px, py, pz);

                if (std::fabs(pz - m_me->GetPositionZ()) < 4.0f &&
                    !InHazard(px, py, pz, 1.5f, dyn) &&
                    m_me->IsWithinLOS(px, py, pz + 1.5f))
                {
                    return GoTo(px, py, pz, now);
                }
            }
        }
    }

    // 2. bombs / debuffs that hurt the neighbours: leave the group
    if (ctx.tactic && !ctx.tactic->runout.empty())
        for (std::set<uint32>::const_iterator a = ctx.tactic->runout.begin(); a != ctx.tactic->runout.end(); ++a)
            if (m_me->HasAura(*a))
            {
                static float const radii[] = { 4.0f, 7.0f, 10.0f, 14.0f };
                if (FindSpot(ctx, m_me, radii, 4, SPOT_RUNOUT, limit + 15.0f, ox, oy, oz, dyn))
                {
                    m_nextCheck = now + 600;
                    return GoTo(ox, oy, oz, now);
                }
                break;
            }

    // 3. debuffs that have to be shared: stand with the tank
    if (ctx.tactic && !ctx.tactic->stack.empty() && ctx.tank && ctx.tank != m_me)
        for (std::set<uint32>::const_iterator a = ctx.tactic->stack.begin(); a != ctx.tactic->stack.end(); ++a)
            if (m_me->HasAura(*a))
            {
                if (m_me->GetDistance(ctx.tank) > 3.5f)
                {
                    float x, y, z;
                    ctx.tank->GetNearPoint(m_me, x, y, z, 1.0f, 2.0f, float(M_PI) * frand(0.0f, 2.0f));
                    m_nextCheck = now + 600;
                    return GoTo(x, y, z, now);
                }
                break;
            }

    if (casting)
        return false;

    Unit* victim = ctx.boss->GetVictim();
    bool bossOnMe = victim == m_me;

    // 4. do not stand in the front of the boss (cleave, breath, frontal cones)
    if (!bossOnMe && role != BOT_ROLE_TANK)
    {
        if (melee)
        {
            if (ctx.boss == ctx.enemy && ctx.boss->HasInArc(FRONT_ARC, m_me, 0.0f) && m_me->GetDistance(ctx.boss) < 15.0f)
            {
                float const r = std::max(2.5f, ctx.boss->GetObjectSize() + m_me->GetObjectSize() + 1.0f);
                float radii[1] = { r };
                if (FindSpot(ctx, ctx.boss, radii, 1, SPOT_REAR, limit, ox, oy, oz, dyn))
                {
                    m_nextCheck = now + 1500;
                    return GoTo(ox, oy, oz, now);
                }
            }
        }
        else if (ctx.boss->HasInArc(FRONT_ARC, m_me, 0.0f) && m_me->GetDistance(ctx.boss) < 35.0f)
        {
            static float const radii[] = { 3.0f, 6.0f, 9.0f };
            if (FindSpot(ctx, m_me, radii, 3, SPOT_NOFRONT, limit, ox, oy, oz, dyn))
            {
                m_nextCheck = now + 1500;
                return GoTo(ox, oy, oz, now);
            }
        }
    }

    // 5. spread out (ranged and healers) in raids or when the encounter says so
    bool ruleSpread = ctx.rules.spread > 0.0f;
    bool wantSpread = ruleSpread || (!melee && role != BOT_ROLE_TANK &&
        ((ctx.tactic && ctx.tactic->spread > 0.0f) || (m_me->GetMap() && m_me->GetMap()->IsRaid())));
    if (wantSpread)
    {
        float need = ruleSpread ? ctx.rules.spread : ((ctx.tactic && ctx.tactic->spread > 0.0f) ? ctx.tactic->spread : 5.0f);
        bool crowded = false;
        for (size_t a = 0; a < ctx.allies.size() && !crowded; ++a)
        {
            if (ctx.allies[a] == m_me)
                continue;
            if (m_me->GetDistance(ctx.allies[a]) < need)
                crowded = true;
        }
        if (crowded)
        {
            static float const radii[] = { 2.0f, 4.0f, 6.0f };
            if (FindSpot(ctx, m_me, radii, 3, SPOT_SPREAD, limit, ox, oy, oz, dyn))
            {
                m_nextCheck = now + 2500;
                return GoTo(ox, oy, oz, now);
            }
        }
    }

    m_nextCheck = now + 400;
    return false;
}

// ---------------------------------------------------------------------------------------------------------
// heroism
// ---------------------------------------------------------------------------------------------------------

bool BotBoss::Heroism(BotCombatContext& ctx, BotCombat& combat)
{
    if (!ctx.boss || !ctx.inCombat || m_lustBoss == ctx.boss->GetGUID())
        return false;
    uint32 spellId = 0;
    switch (m_me->getClass())
    {
        case CLASS_SHAMAN: spellId = m_me->GetTeam() == ALLIANCE ? 32182 : 2825; break;
        case CLASS_MAGE:   spellId = 80353; break;
        default: return false;
    }
    if (!m_me->HasSpell(spellId) || m_me->HasSpellCooldown(spellId))
        return false;
    // Sated / Exhaustion / Temporal Displacement
    if (m_me->HasAura(57724) || m_me->HasAura(57723) || m_me->HasAura(80354))
        return false;

    uint32 burn = ctx.tactic && ctx.tactic->burn ? ctx.tactic->burn : 30;
    // only worth it for real encounters
    if (!(ctx.tactic || ctx.boss->GetMaxHealth() > m_me->GetMaxHealth() * 12))
        return false;
    if (ctx.boss->GetHealthPct() > float(burn))
        return false;

    SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
    if (!info)
        return false;
    if (combat.CastOn(info, m_me, ctx.now))
    {
        m_lustBoss = ctx.boss->GetGUID();
        return true;
    }
    return false;
}
