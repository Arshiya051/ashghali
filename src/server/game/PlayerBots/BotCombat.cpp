/*
 * PlayerBots (Cataclysm 4.3.4) - generic rotation executor.
 * GPL v2+, see PlayerBotMgr.h
 */

#include "BotCombat.h"
#include "Player.h"
#include "ObjectAccessor.h"
#include "BossTactics.h"
#include "BotBoss.h"
#include "Pet.h"
#include "Group.h"
#include "PlayerBotMgr.h"
#include "Item.h"
#include "Creature.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "SpellAuras.h"
#include "Spell.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CellImpl.h"
#include "Timer.h"
#include <algorithm>
#include <list>

using namespace BotClassData;

namespace
{
    // Buffs that give the same effect and do not stack: having one of them means the others are pointless.
    static char const* const s_buffClasses[][8] =
    {
        { "mark of the wild", "blessing of kings", "drums of the wild", "embrace of the shale spider", NULL },      // +5% stats
        { "power word: fortitude", "blood pact", "commanding shout", "qiraji fortitude", "runescroll of fortitude", NULL },   // stamina
        { "battle shout", "trueshot aura", "unleashed rage", "abomination's might", NULL },                         // attack power
        { "blessing of might", "grace of air", "mana spring", "roar of courage", "spirit beast blessing", NULL }, // mastery
    };

    std::string LowerName(char const* n)
    {
        std::string r = n ? n : "";
        for (size_t i = 0; i < r.size(); ++i)
            r[i] = char(tolower((unsigned char)r[i]));
        return r;
    }

    int BuffClassOf(SpellInfo const* info)
    {
        if (!info || !info->SpellName)
            return -1;
        std::string n = LowerName(info->SpellName);
        for (int c = 0; c < int(sizeof(s_buffClasses) / sizeof(s_buffClasses[0])); ++c)
            for (int i = 0; s_buffClasses[c][i]; ++i)
                if (n == s_buffClasses[c][i])
                    return c;
        return -1;
    }

    bool HasEquivalentBuff(Unit* unit, int cls)
    {
        if (cls < 0)
            return false;
        Unit::AuraApplicationMap const& auras = unit->GetAppliedAuras();
        for (Unit::AuraApplicationMap::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
        {
            SpellInfo const* si = itr->second->GetBase()->GetSpellInfo();
            if (si && BuffClassOf(si) == cls)
                return true;
        }
        return false;
    }
}

bool BotCombatContext::IsTank(Unit const* u) const
{
    for (size_t i = 0; i < tanks.size(); ++i)
        if (tanks[i] == u)
            return true;
    return false;
}

float BotCombatContext::DamageRate(Unit const* u) const
{
    if (!u)
        return 0.0f;
    std::map<uint64, float>::const_iterator i = dtps.find(u->GetGUID());
    return i == dtps.end() ? 0.0f : i->second;
}

namespace
{
    // Heals that are being cast right now: target guid -> (healer guid, time the cast is over). One heal per target at a time, the
    // other healers take the next patient (no 3 Flash Heals on the same player, no mana wasted on overheal). Real clock.
    struct HealClaim { uint64 healer; uint32 until; };
    std::map<uint64, HealClaim> s_healClaims;

    bool ClaimedByOther(uint64 target, uint64 me)
    {
        std::map<uint64, HealClaim>::iterator c = s_healClaims.find(target);
        if (c == s_healClaims.end())
            return false;
        uint32 now = getMSTime();
        if (now >= c->second.until)
        {
            s_healClaims.erase(c);
            return false;
        }
        return c->second.healer != me;
    }

    void ClaimHeal(uint64 target, uint64 me, uint32 ms)
    {
        if (s_healClaims.size() > 128)
            s_healClaims.clear();
        HealClaim c;
        c.healer = me;
        c.until = getMSTime() + ms;
        s_healClaims[target] = c;
    }

    struct HpLess
    {
        bool operator()(std::pair<float, Unit*> const& a, std::pair<float, Unit*> const& b) const { return a.first < b.first; }
    };

    uint32 PowerPct(Player* me)
    {
        Powers pt = me->getPowerType();
        int32 maxP = me->GetMaxPower(pt);
        if (maxP <= 0)
            return 100;
        int32 cur = me->GetPower(pt);
        if (cur < 0)
            cur = 0;
        return uint32(uint64(cur) * 100 / uint64(maxP));
    }
}

bool BotCombat::IsStrongEnemy(Player* me, Unit* enemy)
{
    if (!enemy)
        return false;
    if (Creature* c = enemy->ToCreature())
    {
        CreatureTemplate const* ct = c->GetCreatureTemplate();
        if (ct && (ct->rank >= CREATURE_ELITE_ELITE || (ct->type_flags & CREATURE_TYPEFLAGS_BOSS)))
            return true;
    }
    return enemy->GetMaxHealth() > me->GetMaxHealth() * 3;
}

uint32 BotCombat::CountEnemiesAround(Player* me, Unit* center, float radius)
{
    if (!center)
        return 0;
    std::list<Unit*> list;
    Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(center, me, radius);
    Trinity::UnitListSearcher<Trinity::AnyUnfriendlyUnitInObjectRangeCheck> searcher(center, list, check);
    center->VisitNearbyObject(radius, searcher);

    uint32 n = 0;
    for (std::list<Unit*>::const_iterator itr = list.begin(); itr != list.end(); ++itr)
        if ((*itr)->isAlive() && (*itr)->isInCombat())
            ++n;
    return n;
}

bool BotCombat::HasOwnAura(Unit* unit, uint32 auraId) const
{
    return unit && unit->HasAura(auraId, m_me->GetGUID());
}

bool BotCombat::HasBuff(Unit* unit, SpellInfo const* info, uint32 auraId) const
{
    if (!unit)
        return false;
    if (unit->HasAura(auraId ? auraId : info->Id))
        return true;
    if (auraId && unit->HasAura(info->Id))
        return true;
    if (HasEquivalentBuff(unit, BuffClassOf(info)))
        return true;
    std::map<uint32, std::set<uint32> >::const_iterator l = m_learnedAuras.find(info->Id);
    if (l != m_learnedAuras.end())
        for (std::set<uint32>::const_iterator itr = l->second.begin(); itr != l->second.end(); ++itr)
            if (unit->HasAura(*itr))
                return true;
    return false;
}

// Mark of the Wild yields to Blessing of Kings when a living paladin bot of the group knows Kings (the paladin buffs everybody,
// so the druid must not waste mana / overwrite it). Same for Mighty / stamina duplicates is handled by HasEquivalentBuff.
bool BotCombat::BuffYieldsToOther(SpellInfo const* info) const
{
    if (!info || !info->SpellName || LowerName(info->SpellName) != "mark of the wild")
        return false;
    Group* group = m_me->GetGroup();
    if (!group)
        return false;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* p = ref->getSource();
        if (!p || p == m_me || p->getClass() != CLASS_PALADIN || !p->isAlive() || !p->IsInWorld())
            continue;
        if (!sPlayerBotMgr->IsBot(p))
            continue;
        if (p->HasSpell(20217) || p->HasSpell(79063))
            return true;
    }
    return false;
}

bool BotCombat::BuffAllowed(uint32 spell, uint64 guid, uint32 now) const
{
    std::map<std::pair<uint32, uint64>, uint32>::const_iterator b = m_buffBlock.find(std::make_pair(spell, guid));
    return b == m_buffBlock.end() || now >= b->second;
}

void BotCombat::NoteBuffCast(uint32 spell, uint64 guid, uint32 now)
{
    std::vector<uint32>& v = m_buffTries[std::make_pair(spell, guid)];
    v.push_back(now);
    // keep the last 2 minutes
    while (!v.empty() && now > v.front() + 120000)
        v.erase(v.begin());
    // cast twice and the aura still is not there: stop wasting mana on it for 5 minutes
    if (v.size() >= 2)
    {
        m_buffBlock[std::make_pair(spell, guid)] = now + 300000;
        v.clear();
    }
}

void BotCombat::ClearBuffTries(uint32 spell, uint64 guid)
{
    m_buffTries.erase(std::make_pair(spell, guid));
}

bool BotCombat::ManaOkForBuff(SpellInfo const* info) const
{
    if (info->PowerType != POWER_MANA)
        return true;
    return PowerPct(m_me) >= 30;
}

void BotCombat::TrackPending(SpellInfo const* info, Unit* target, uint32 now)
{
    if (!target || m_learnedAuras.find(info->Id) != m_learnedAuras.end() || m_pending.size() > 8)
        return;
    PendingBuff p;
    p.spell = info->Id;
    p.target = target->GetGUID();
    p.time = now;
    Unit::AuraApplicationMap const& apps = target->GetAppliedAuras();
    for (Unit::AuraApplicationMap::const_iterator itr = apps.begin(); itr != apps.end(); ++itr)
        p.before.insert(itr->second->GetBase()->GetId());
    m_pending.push_back(p);
}

void BotCombat::ResolvePending(uint32 now)
{
    if (m_pending.empty() || m_me->IsNonMeleeSpellCasted(false))
        return;
    for (size_t i = 0; i < m_pending.size(); )
    {
        PendingBuff& p = m_pending[i];
        if (now < p.time + 900)
        {
            ++i;
            continue;
        }
        Unit* t = ObjectAccessor::GetUnit(*m_me, p.target);
        if (t && now < p.time + 8000)
        {
            std::set<uint32> found;
            Unit::AuraApplicationMap const& apps = t->GetAppliedAuras();
            for (Unit::AuraApplicationMap::const_iterator itr = apps.begin(); itr != apps.end(); ++itr)
            {
                Aura const* aura = itr->second->GetBase();
                if (aura->GetCasterGUID() == m_me->GetGUID() && !p.before.count(aura->GetId()))
                    found.insert(aura->GetId());
            }
            if (!found.empty())
                m_learnedAuras[p.spell] = found;
        }
        m_pending.erase(m_pending.begin() + i);
    }
}

bool BotCombat::IntervalOk(uint32 spell, uint64 guid, uint32 interval, uint32 now) const
{
    if (!interval)
        return true;
    std::map<std::pair<uint32, uint64>, uint32>::const_iterator itr = m_lastCast.find(std::make_pair(spell, guid));
    return itr == m_lastCast.end() || now >= itr->second + interval;
}

// -------------------------------------------------------------------------------------------------------
// Casting
// -------------------------------------------------------------------------------------------------------

bool BotCombat::CastOn(SpellInfo const* info, Unit* target, uint32 now)
{
    if (!info || !target)
        return false;

    // resources
    int32 cost = info->CalcPowerCost(m_me, SpellSchoolMask(info->SchoolMask));
    if (cost > 0 && m_me->GetPower(Powers(info->PowerType)) < cost)
        return false;

    if (target != m_me)
    {
        float maxRange = info->GetMaxRange(info->IsPositive(), m_me);
        float minRange = info->GetMinRange(info->IsPositive());

        if (maxRange <= 6.0f)
        {
            if (!m_me->IsWithinMeleeRange(target))
                return false;
        }
        else if (!m_me->IsWithinDistInMap(target, maxRange))
            return false;

        if (minRange > 0.0f && m_me->GetDistance(target) < minRange)
            return false;

        if (!m_me->IsWithinLOSInMap(target))
            return false;

        if (!info->IsPositive())
            m_me->SetInFront(target);
    }

    m_me->CastSpell(target, info, TRIGGERED_NONE);

    bool started = m_me->IsNonMeleeSpellCasted(false, false, true)
                || m_me->GetGlobalCooldownMgr().HasGlobalCooldown(info)
                || m_me->HasSpellCooldown(info->Id)
                || m_me->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL) != NULL;
    if (!started)
    {
        m_failUntil[info->Id] = now + 2500;
        return false;
    }

    MarkCast(info->Id, target->GetGUID(), now);
    if (info->IsPositive())
        TrackPending(info, target, now);
    return true;
}

bool BotCombat::CastOnItem(SpellInfo const* info, Item* item, uint32 now)
{
    if (!info || !item)
        return false;

    int32 cost = info->CalcPowerCost(m_me, SpellSchoolMask(info->SchoolMask));
    if (cost > 0 && m_me->GetPower(Powers(info->PowerType)) < cost)
        return false;

    SpellCastTargets targets;
    targets.SetItemTarget(item);
    m_me->CastSpell(targets, info, NULL, TRIGGERED_NONE);

    bool started = m_me->IsNonMeleeSpellCasted(false, false, true) || m_me->GetGlobalCooldownMgr().HasGlobalCooldown(info);
    if (!started)
    {
        m_failUntil[info->Id] = now + 5000;
        return false;
    }
    MarkCast(info->Id, item->GetGUID(), now);
    return true;
}

// -------------------------------------------------------------------------------------------------------
// Conditions shared by all kinds
// -------------------------------------------------------------------------------------------------------

bool BotCombat::CheckCommon(Action const& a, SpellInfo const* info, BotCombatContext const& ctx) const
{
    std::map<uint32, uint32>::const_iterator f = m_failUntil.find(a.spell);
    if (f != m_failUntil.end() && ctx.now < f->second)
        return false;

    if ((a.flags & AF_COMBAT) && !ctx.inCombat)
        return false;
    if ((a.flags & AF_OOC) && ctx.inCombat)
        return false;
    if ((a.flags & AF_NOT_MOVING) && ctx.moving)
        return false;

    if (m_me->HasSpellCooldown(a.spell))
        return false;
    if (!(a.flags & AF_IGNORE_GCD) && m_me->GetGlobalCooldownMgr().HasGlobalCooldown(info))
        return false;

    // own health window
    if (a.sHpMin > 0 || a.sHpMax < 100)
    {
        float hp = m_me->GetHealthPct();
        if (hp < float(a.sHpMin) || hp > float(a.sHpMax))
            return false;
    }

    // own power window
    if (a.pMin > 0 || a.pMax < 100)
    {
        uint32 pct = PowerPct(m_me);
        if (int32(pct) < a.pMin || int32(pct) > a.pMax)
            return false;
    }

    if (a.reqSelfAura && !m_me->HasAura(a.reqSelfAura))
        return false;

    // secondary resources
    if (a.comboMin > 0 || a.comboMax < 255)
    {
        int32 cur;
        if (a.flags & AF_HOLY_POWER)
            cur = m_me->GetPower(POWER_HOLY_POWER);
        else
            cur = int32(m_me->GetComboPoints());
        if (cur < a.comboMin || cur > a.comboMax)
            return false;
    }

    // Lunar Eclipse (48518) empowers Starfire, Solar Eclipse (48517) empowers Wrath: stay with the empowered spell
    if ((a.flags & AF_ECLIPSE_SOLAR) && m_me->HasAura(48517))      // Starfire: not during Solar Eclipse
        return false;
    if ((a.flags & AF_ECLIPSE_LUNAR) && m_me->HasAura(48518))      // Wrath: not during Lunar Eclipse
        return false;

    return true;
}

// -------------------------------------------------------------------------------------------------------
// The executor
// -------------------------------------------------------------------------------------------------------

bool BotCombat::RunList(ActionList const& list, BotCombatContext& ctx, bool buffPhase)
{
    if (!m_me->isAlive() || m_me->IsNonMeleeSpellCasted(false))
        return false;
    if (m_me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT) && false)
        return false;
    if (m_me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
        return false;
    if (m_me->IsMounted())
        return false;

    ResolvePending(ctx.now);

    for (size_t i = 0; i < list.size(); ++i)
    {
        Action const& a = list[i];

        if (!m_me->HasSpell(a.spell))
            continue;
        if ((a.flags & AF_FALLBACK) && i > 0 && m_me->HasSpell(list[i - 1].spell))
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(a.spell);
        if (!info)
            continue;

        // in combat only stances and explicitly "combat" flagged buffs are interesting in the buff list
        if (buffPhase && ctx.inCombat && a.kind != AK_STANCE && !(a.flags & AF_COMBAT))
            continue;

        if (!CheckCommon(a, info, ctx))
            continue;
        if ((a.flags & AF_ELITE) && !IsStrongEnemy(m_me, ctx.enemy))
            continue;
        if ((a.flags & AF_RAID_CD) && !ctx.raidDamage)
            continue;

        bool offGcd = (a.flags & AF_IGNORE_GCD) != 0;
        bool done = false;

        switch (a.kind)
        {
            // ----- enemy targeted -----
            case AK_DAMAGE:
            case AK_DEBUFF:
            case AK_AOE_DAMAGE:
            {
                Unit* enemy = ctx.enemy;
                if (!enemy || !enemy->isAlive())
                    break;
                float hp = enemy->GetHealthPct();
                if (hp < float(a.tHpMin) || hp > float(a.tHpMax))
                    break;
                if (a.minDist > 0 && m_me->GetDistance(enemy) < float(a.minDist))
                    break;
                if ((a.flags & AF_MELEE) && !m_me->IsWithinMeleeRange(enemy))
                    break;
                if ((a.flags & AF_BEHIND) && enemy->HasInArc(M_PI, m_me))
                    break;
                if (a.kind == AK_AOE_DAMAGE && int32(ctx.enemiesNearTarget) < a.minTargets)
                    break;
                if (a.kind == AK_DEBUFF)
                {
                    if (HasOwnAura(enemy, a.aura ? a.aura : a.spell))
                        break;
                    if (!IntervalOk(a.spell, enemy->GetGUID(), std::max<uint32>(a.minInterval, 2500), ctx.now))
                        break;
                }
                else if (a.minInterval && !IntervalOk(a.spell, enemy->GetGUID(), a.minInterval, ctx.now))
                    break;
                if (a.noTargetAura && enemy->HasAura(a.noTargetAura))
                    break;
                done = CastOn(info, enemy, ctx.now);
                break;
            }
            case AK_PBAOE:
            {
                if (!ctx.inCombat || !ctx.enemy)
                    break;
                if (int32(ctx.enemiesNearMe) < std::max<int32>(a.minTargets, 1))
                    break;
                if ((a.flags & AF_MELEE) && !m_me->IsWithinMeleeRange(ctx.enemy))
                    break;
                if (a.aura)
                {
                    if (HasOwnAura(ctx.enemy, a.aura) && !(a.minTargets > 1))
                        break;
                    if (!IntervalOk(a.spell, m_me->GetGUID(), std::max<uint32>(a.minInterval, 2500), ctx.now))
                        break;
                }
                else if (a.minInterval && !IntervalOk(a.spell, m_me->GetGUID(), a.minInterval, ctx.now))
                    break;
                done = CastOn(info, m_me, ctx.now);
                break;
            }
            case AK_INTERRUPT:
            {
                Unit* enemy = ctx.enemy;
                if (!enemy || !enemy->IsNonMeleeSpellCasted(false, false, true))
                    break;
                if ((a.flags & AF_MELEE) && !m_me->IsWithinMeleeRange(enemy))
                    break;
                // only the casts worth an interrupt, and only one bot per cast
                if (!BossActions::InterruptWanted(m_me, ctx, enemy, ctx.now))
                    break;
                done = CastOn(info, enemy, ctx.now);
                if (done)
                    BossActions::NoteInterrupt(m_me, enemy, ctx.now);
                break;
            }
            case AK_TAUNT:
            {
                Unit* t = ctx.tauntTarget;
                if (!t || !t->isAlive())
                    break;
                if (a.minDist > 0 && m_me->GetDistance(t) < float(a.minDist))
                    break;
                if (!IntervalOk(a.spell, t->GetGUID(), 4000, ctx.now))
                    break;
                done = CastOn(info, t, ctx.now);
                break;
            }
            case AK_AUTOSHOT:
            {
                Unit* enemy = ctx.enemy;
                if (!enemy || !enemy->isAlive())
                    break;
                if (m_me->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL))
                    break;
                if (!m_me->GetWeaponForAttack(RANGED_ATTACK, true))
                    break;
                done = CastOn(info, enemy, ctx.now);
                offGcd = true;      // does not take the GCD for the following abilities
                break;
            }

            // ----- self targeted -----
            case AK_SELF_BUFF:
            case AK_STANCE:
            {
                if (HasBuff(m_me, info, a.aura))
                {
                    ClearBuffTries(a.spell, m_me->GetGUID());
                    break;
                }
                if (!BuffAllowed(a.spell, m_me->GetGUID(), ctx.now))
                    break;
                if (a.kind == AK_SELF_BUFF && !ctx.inCombat && !ManaOkForBuff(info))
                    break;
                if (!IntervalOk(a.spell, m_me->GetGUID(), std::max<uint32>(a.minInterval, 4000), ctx.now))
                    break;
                done = CastOn(info, m_me, ctx.now);
                if (done)
                    NoteBuffCast(a.spell, m_me->GetGUID(), ctx.now);
                break;
            }
            case AK_COOLDOWN:
            case AK_SELF_HEAL:
            case AK_MANA_RESTORE:
            case AK_PET_COMMAND:
            {
                if (a.kind == AK_COOLDOWN || a.kind == AK_SELF_HEAL)
                    if (!ctx.inCombat && (a.flags & AF_COMBAT))
                        break;
                if (a.kind == AK_COOLDOWN && !ctx.enemy)
                    break;
                if (a.aura && m_me->HasAura(a.aura))
                    break;
                if (a.minTargets > 0 && int32(ctx.enemiesNearMe) < a.minTargets)
                    break;
                if (!IntervalOk(a.spell, m_me->GetGUID(), std::max<uint32>(a.minInterval, 1500), ctx.now))
                    break;
                // hostile spells (Drain Life, Death Coil of the warlock ...) need the enemy as target
                Unit* target = m_me;
                if (!info->IsPositive() && ctx.enemy && a.kind != AK_COOLDOWN)
                    target = ctx.enemy;
                if ((a.flags & AF_MELEE) && target != m_me && !m_me->IsWithinMeleeRange(target))
                    break;
                if ((a.flags & AF_MELEE) && target == m_me && (!ctx.enemy || !m_me->IsWithinMeleeRange(ctx.enemy)))
                    break;
                done = CastOn(info, target, ctx.now);
                break;
            }
            case AK_PET_SUMMON:
            {
                if (m_me->GetPet() || m_me->GetCharmGUID() || m_me->IsMounted())
                    break;
                if (a.param == 1)
                    break;
                if (!IntervalOk(a.spell, m_me->GetGUID(), std::max<uint32>(a.minInterval, 15000), ctx.now))
                    break;
                done = CastOn(info, m_me, ctx.now);
                break;
            }
            case AK_PET_HEAL:
            {
                Pet* pet = m_me->GetPet();
                if (!pet || !pet->isAlive())
                    break;
                float hp = pet->GetHealthPct();
                if (hp < float(a.tHpMin) || hp > float(a.tHpMax))
                    break;
                if (pet->HasAura(a.aura ? a.aura : a.spell, m_me->GetGUID()))
                    break;
                done = CastOn(info, pet, ctx.now);
                break;
            }
            case AK_TOTEM:
            {
                if (a.param < 1 || a.param >= MAX_SUMMON_SLOT)
                    break;
                if (m_me->m_SummonSlot[a.param])
                    break;
                if (!IntervalOk(a.spell, m_me->GetGUID(), 6000, ctx.now))
                    break;
                done = CastOn(info, m_me, ctx.now);
                break;
            }
            case AK_WEAPON_IMBUE:
            {
                Item* weapon = m_me->GetItemByPos(INVENTORY_SLOT_BAG_0, a.param == 0 ? EQUIPMENT_SLOT_MAINHAND : EQUIPMENT_SLOT_OFFHAND);
                if (!weapon || weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT))
                    break;
                if (!IntervalOk(a.spell, weapon->GetGUID(), 8000, ctx.now))
                    break;
                done = CastOnItem(info, weapon, ctx.now);
                break;
            }

            // ----- ally targeted -----
            case AK_GROUP_BUFF:
            {
                if (!ctx.inCombat && !ManaOkForBuff(info))
                    break;
                if (BuffYieldsToOther(info))
                    break;
                for (size_t k = 0; k < ctx.allies.size() && !done; ++k)
                {
                    Unit* ally = ctx.allies[k];
                    if (!ally->isAlive())
                        continue;
                    if (HasBuff(ally, info, a.aura))
                    {
                        ClearBuffTries(a.spell, ally->GetGUID());
                        continue;
                    }
                    if (!BuffAllowed(a.spell, ally->GetGUID(), ctx.now))
                        continue;
                    if (!IntervalOk(a.spell, ally->GetGUID(), std::max<uint32>(a.minInterval, 10000), ctx.now))
                        continue;
                    done = CastOn(info, ally, ctx.now);
                    if (done)
                        NoteBuffCast(a.spell, ally->GetGUID(), ctx.now);
                }
                break;
            }
            case AK_HEAL:
            case AK_HOT:
            case AK_AOE_HEAL:
            {
                // Group analysis: the patient is chosen by the hp the player will have when the heal lands (damage rate), tanks are
                // healed earlier, several healers share the group (each looks after its own tank first), a patient that another
                // healer is already healing is skipped, and a healer low on mana stops wasting big heals on healthy targets.
                uint32 myPower = PowerPct(m_me);
                bool lowMana = m_me->getPowerType() == POWER_MANA && myPower < 25;
                int32 castMs = int32(info->CalcCastTime(m_me));
                float look = (a.kind == AK_HOT) ? 0.0f : std::min(2.5f, 0.4f + float(std::max<int32>(castMs, 0)) / 1000.0f);
                bool bigHeal = false;
                if (m_me->getPowerType() == POWER_MANA && m_me->GetMaxPower(POWER_MANA) > 0)
                {
                    int32 c = info->CalcPowerCost(m_me, SpellSchoolMask(info->SchoolMask));
                    bigHeal = c * 100 > int32(m_me->GetMaxPower(POWER_MANA)) * 9;
                }
                bool shareTanks = ctx.healerCount > 1;

                std::vector<std::pair<float, Unit*> > cands;
                uint32 hurt = 0;
                for (size_t k = 0; k < ctx.allies.size(); ++k)
                {
                    Unit* ally = ctx.allies[k];
                    if (!ally->isAlive())
                        continue;
                    float hp = ally->GetHealthPct();
                    float eff = std::max(0.0f, hp - ctx.DamageRate(ally) * look);      // hp when the heal lands
                    bool isTank = ctx.IsTank(ally);
                    float win = isTank ? eff - 4.0f : eff;                              // tanks are healed a little earlier
                    if (win > float(a.tHpMax) || hp < float(a.tHpMin))
                        continue;
                    ++hurt;
                    if (a.kind == AK_HOT)
                    {
                        if (ally->HasAura(a.aura ? a.aura : a.spell, m_me->GetGUID()))
                            continue;
                        if (a.noTargetAura && ally->HasAura(a.noTargetAura))
                            continue;
                    }
                    if (a.flags & AF_TANK_ONLY)
                    {
                        // one tank per healer: the main tank for the first healer, the next tank for the next healer ...
                        Unit* mine = ctx.myTank ? ctx.myTank : ctx.tank;
                        if (ally != mine)
                            continue;
                    }
                    if (a.kind != AK_AOE_HEAL)
                    {
                        // somebody else is healing this one right now and he is not about to die: pick another patient
                        if (a.kind == AK_HEAL && hp > 35.0f && ClaimedByOther(ally->GetGUID(), m_me->GetGUID()))
                            continue;
                        // low on mana: no big heals on players that are only slightly hurt
                        if (lowMana && bigHeal && hp > 55.0f && !isTank)
                            continue;
                        if (lowMana && bigHeal && hp > 40.0f)
                            continue;
                    }
                    float key = eff;
                    if (shareTanks)
                    {
                        Unit* mine = ctx.myTank ? ctx.myTank : ctx.tank;
                        if (ally == mine)
                            key -= 10.0f;
                        else if (isTank && eff > 50.0f)
                            key += 10.0f;
                    }
                    else if (isTank)
                        key -= 8.0f;
                    cands.push_back(std::make_pair(key, ally));
                }
                if (cands.empty())
                    break;
                if (a.kind == AK_AOE_HEAL && int32(hurt) < a.minTargets)
                    break;
                std::sort(cands.begin(), cands.end(), HpLess());
                for (size_t k = 0; k < cands.size() && k < 3 && !done; ++k)
                {
                    if (a.minInterval && !IntervalOk(a.spell, cands[k].second->GetGUID(), a.minInterval, ctx.now))
                        continue;
                    done = CastOn(info, cands[k].second, ctx.now);
                    if (done && a.kind == AK_HEAL)
                    {
                        ClaimHeal(cands[k].second->GetGUID(), m_me->GetGUID(), uint32(std::max<int32>(castMs, 0)) + 400);
                    }
                }
                break;
            }
            case AK_DISPEL:
            {
                // somebody is about to die: healing comes first, a dispel only when the encounter says it is urgent
                bool emergency = ctx.lowestHp < 35.0f;
                for (size_t k = 0; k < ctx.allies.size() && !done; ++k)
                {
                    Unit* ally = ctx.allies[k];
                    if (!ally->isAlive())
                        continue;
                    bool found = false;
                    Unit::AuraApplicationMap const& apps = ally->GetAppliedAuras();
                    for (Unit::AuraApplicationMap::const_iterator itr = apps.begin(); itr != apps.end() && !found; ++itr)
                    {
                        AuraApplication const* app = itr->second;
                        if (app->IsPositive())
                            continue;
                        Aura const* aura = app->GetBase();
                        SpellInfo const* si = aura->GetSpellInfo();
                        if (!si->Dispel || si->Dispel > DISPEL_ALL)
                            continue;
                        if (!(uint32(a.param) & (1u << si->Dispel)))
                            continue;
                        if (ctx.tactic && ctx.tactic->nodispel.count(aura->GetId()))
                            continue;
                        bool urgent = ctx.tactic && ctx.tactic->dispel.count(aura->GetId());
                        if (!urgent && aura->GetDuration() >= 0 && aura->GetDuration() < 3000)
                            continue;
                        if (emergency && !urgent)
                            continue;
                        found = true;
                    }
                    if (!found)
                        continue;
                    if (!IntervalOk(a.spell, ally->GetGUID(), std::max<uint32>(a.minInterval, 3000), ctx.now))
                        continue;
                    done = CastOn(info, ally, ctx.now);
                }
                break;
            }
            case AK_RESURRECT:
            {
                // in combat only one resurrection at a time and only for a healer / tank (battle resurrection)
                for (size_t k = 0; k < ctx.deadAllies.size() && !done; ++k)
                {
                    Unit* dead = ctx.deadAllies[k];
                    if (dead->isAlive())
                        continue;
                    if (ctx.inCombat)
                    {
                        std::map<uint64, BotRole>::const_iterator rr = ctx.roles.find(dead->GetGUID());
                        if (rr == ctx.roles.end() || (rr->second != BOT_ROLE_HEALER && rr->second != BOT_ROLE_TANK))
                            continue;
                    }
                    if (!IntervalOk(a.spell, dead->GetGUID(), 12000, ctx.now))
                        continue;
                    done = CastOn(info, dead, ctx.now);
                }
                break;
            }
            default:
                break;
        }

        if (done)
        {
            if (!offGcd)
                return true;
            // an off-GCD ability does not stop us from also using a GCD ability this tick, unless it started a real cast
            if (m_me->IsNonMeleeSpellCasted(false))
                return true;
        }
    }
    return false;
}


// Interrupt: the most dangerous cast of every enemy around is looked at, not only the cast of the current target. Several bots
// share the work (BossActions::InterruptWanted keeps one interrupter per cast).
bool BotCombat::InterruptAny(std::vector<Unit*> const& enemies, BotCombatContext& ctx)
{
    if (!m_rotation || !m_me->isAlive() || m_me->IsMounted())
        return false;
    if (m_me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING))
        return false;
    if (m_me->IsNonMeleeSpellCasted(false))
        return false;

    ActionList const& list = m_rotation->support;
    for (size_t i = 0; i < list.size(); ++i)
    {
        Action const& a = list[i];
        if (a.kind != AK_INTERRUPT || !m_me->HasSpell(a.spell) || m_me->HasSpellCooldown(a.spell))
            continue;
        std::map<uint32, uint32>::const_iterator f = m_failUntil.find(a.spell);
        if (f != m_failUntil.end() && ctx.now < f->second)
            continue;
        SpellInfo const* info = sSpellMgr->GetSpellInfo(a.spell);
        if (!info)
            continue;

        Unit* best = NULL;
        float bestScore = 1e9f;
        for (size_t k = 0; k < enemies.size(); ++k)
        {
            Unit* e = enemies[k];
            if (!e || !e->isAlive() || !e->IsNonMeleeSpellCasted(false, false, true))
                continue;
            if ((a.flags & AF_MELEE) && !m_me->IsWithinMeleeRange(e))
                continue;
            float maxRange = info->GetMaxRange(false, m_me);
            if (maxRange > 6.0f && !m_me->IsWithinDistInMap(e, maxRange))
                continue;
            if (!BossActions::InterruptWanted(m_me, ctx, e, ctx.now))
                continue;
            // the boss' casts first, then whoever is closest
            float score = m_me->GetDistance(e) - (BossTactics::IsBossLike(e) ? 100.0f : 0.0f);
            if (score < bestScore)
            {
                bestScore = score;
                best = e;
            }
        }
        if (best && CastOn(info, best, ctx.now))
        {
            BossActions::NoteInterrupt(m_me, best, ctx.now);
            return true;
        }
    }
    return false;
}
