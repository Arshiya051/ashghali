/*
 * Baleroc, the Gatekeeper (Firelands) - full encounter script
 *
 * Mechanics implemented (Wowhead EJ / Icy Veins / Wowpedia, Cataclysm 4.3):
 *  - Blaze of Glory on the current target every 10s (+20% max health, +20% physical taken),
 *    every application gives Baleroc a stack of Incendiary Soul (+20% fire damage)
 *  - Blades: first Inferno, then Decimation, one blade every 30s, each one lasts 15s.
 *    While a blade is active Baleroc does not melee, he uses Inferno Strike / Decimating Strike.
 *    Decimation Blade: 25% longer time between attacks.
 *  - Shards of Torment: 1 shard (10 man) / 2 shards (25 man) every 30s on the closest non-tank,
 *    each shard lives 25s. It stacks Torment (1 stack/second) on the nearest player within 15 yards.
 *    When the soaker changes (or the shard ends) the old soaker gets Tormented.
 *    If nobody is within 15 yards the shard pulses Wave of Torment on the whole raid.
 *  - Heroic: Tormented spreads on contact, Countdown links two players for 8s.
 *  - Vital Spark / Vital Flame (healers), see unit_baloroc_vital below.
 *  - Berserk after 6 minutes.
 *
 * Build switches (set to 0 if your core does not provide the hook / you do not want it):
 */
#define BALOROC_VITAL_SYSTEM            1   // needs UnitScript::OnHeal in ScriptMgr
#define BALOROC_VITAL_SCRIPT_HEAL_BONUS 1   // 0 if the Vital Flame aura already boosts healing in your Spell.dbc

#include "ObjectMgr.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "MapManager.h"
#include "Spell.h"
#include "Vehicle.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CreatureTextMgr.h"
#include <algorithm>
#include <vector>

#include "firelands.h"

enum Yells
{
	SAY_AGGRO = 0,
	SAY_DEATH = 1,
	SAY_KILL = 2,

	SAY_DECIMATION = 3,
	SAY_INFERNO = 4,
	SAY_CRYSTAL = 5,
	SAY_COUNTDOWN = 6,

	SAY_DECI_ANN = 7,
	SAY_INFE_ANN = 8,
	SAY_CRY_ANN = 9,

	SAY_BERSERK = 10,
};

enum Spells
{
	// Baleroc
	SPELL_BLAZE_OF_GLORY = 99252,
	SPELL_INCENDIARY_SOUL = 99369,

	SPELL_SHARDS_OF_TORMENT = 99259,        // dummy (pillar of shadow telegraph)
	SPELL_SHARDS_OF_TORMENT_SUMMON = 99260, // summons the shard on the target

	SPELL_COUNTDOWN = 99516,                // aura, checked every 200 ms by 99517
	SPELL_COUNTDOWN_CHECK = 99517,
	SPELL_COUNTDOWN_DUMMY = 99515,          // player visual
	SPELL_COUNTDOWN_DUMMY1 = 99519,         // player visual (link beam)
	SPELL_COUNTDOWN_DAMAGE = 99518,         // explosion

	// Blades. Aura = visual/fallback, Strike = the actual hit (cast by the AI)
	SPELL_DECIMATION_BLADE_10 = 99352,
	SPELL_DECIMATION_BLADE_25 = 99405,
	SPELL_INFERNO_BLADE = 99350,
	SPELL_INFERNO_STRIKE = 99351,           // verify in your Spell.dbc
	SPELL_DECIMATING_STRIKE = 99353,        // verify in your Spell.dbc

	SPELL_BERSERK = 47008,
	SPELL_DUAL_BLADES = 674,

	// Shard of torment
	SPELL_VISUAL = 99254,
	SPELL_TORMENT_DUMMY = 99258,
	SPELL_TORMENT = 99255,                  // channel, not used for stacking any more

	SPELL_TORMENT_10N = 99256,              // the stacking debuff (10N / 25N / 10H / 25H)
	SPELL_TORMENT_25N = 100230,
	SPELL_TORMENT_10H = 100231,
	SPELL_TORMENT_25H = 100232,

	SPELL_TORMENTED = 99257,
	SPELL_TORMENTED_ALT = 99403,            // older id of the same debuff, only used for cleanup
	SPELL_WAVE_OF_TORMENT_10N = 99261,
	SPELL_WAVE_OF_TORMENT_25N = 101636,
	SPELL_WAVE_OF_TORMENT_10H = 101637,
	SPELL_WAVE_OF_TORMENT_25H = 101638,

	SPELL_VITAL_SPARK = 99262,
	SPELL_VITAL_FLAME = 99263
};

enum Events
{
	// Baleroc
	EVENT_BLAZE_OF_GLORY = 1,
	EVENT_COUNTDOWN,
	EVENT_SHARDS_OF_TORMENT,
	EVENT_SUMMON_SHARDS,
	EVENT_BLADE_ROTATION,
	EVENT_BLADE_END,
	EVENT_BERSERK,
	EVENT_TORMENTED_SPREAD,

	// Shard of torment
	EVENT_CHECK_RANGE,
	EVENT_SHARD_END,
};

enum Timers
{
	TIMER_FIRST_BLAZE       = 5000,
	TIMER_BLAZE             = 10000,
	TIMER_FIRST_BLADE       = 30000,
	TIMER_BLADE_CYCLE       = 30000,   // a new blade every 30s (each blade type every 60s)
	TIMER_BLADE_DURATION    = 15000,
	TIMER_FIRST_TELEGRAPH   = 4000,    // shards appear 1s later = 5s into the fight
	TIMER_SHARD_CYCLE       = 30000,   // sources disagree (30s / 35s), tune here
	TIMER_SHARD_LIFETIME    = 25000,
	TIMER_FIRST_COUNTDOWN   = 15000,
	TIMER_COUNTDOWN         = 45000,
	TIMER_TORMENTED_SPREAD  = 1000,
};

enum Equipment
{
	EQUIPMENT_ID_SWORD_1H = 69757,  // Normal
	EQUIPMENT_ID_SWORD_2H = 71780,  // Blade phases
};

enum BladeType
{
	BLADE_NONE = 0,
	BLADE_INFERNO,
	BLADE_DECIMATION
};

static const float SHARD_SOAK_RANGE = 15.0f;
static const float TORMENTED_SPREAD_RADIUS = 5.0f;
static const float COUNTDOWN_SAFE_DISTANCE = 4.0f;

static const uint32 TormentSpells[4] = { SPELL_TORMENT_10N, SPELL_TORMENT_25N, SPELL_TORMENT_10H, SPELL_TORMENT_25H };

static uint32 GetTormentStacks(Unit* unit)
{
	uint32 stacks = 0;
	for (uint8 i = 0; i < 4; ++i)
		if (Aura* aura = unit->GetAura(TormentSpells[i]))
			stacks = std::max<uint32>(stacks, aura->GetStackAmount());
	return stacks;
}

static void RemoveTormentAuras(Unit* unit)
{
	for (uint8 i = 0; i < 4; ++i)
		unit->RemoveAurasDueToSpell(TormentSpells[i]);
	unit->RemoveAurasDueToSpell(SPELL_TORMENT);
}

struct ClosestToUnit
{
	explicit ClosestToUnit(Unit* ref) : _ref(ref) { }
	bool operator()(Unit* a, Unit* b) const { return _ref->GetExactDist(a) < _ref->GetExactDist(b); }
	Unit* _ref;
};

class boss_baloroc : public CreatureScript
{
public:
	boss_baloroc() : CreatureScript("boss_baloroc") { }

	CreatureAI* GetAI(Creature* creature) const
	{
		return new boss_balorocAI(creature);
	}

	struct boss_balorocAI : public BossAI
	{
		boss_balorocAI(Creature *c) : BossAI(c, DATA_BALOROC), nextBladeIsInferno(true), activeBlade(BLADE_NONE) { }

		bool nextBladeIsInferno;
		uint8 activeBlade;

		void EnterCombat(Unit* /*who*/)
		{
			Talk(SAY_AGGRO);

			nextBladeIsInferno = true;
			activeBlade = BLADE_NONE;

			events.ScheduleEvent(EVENT_BLAZE_OF_GLORY, TIMER_FIRST_BLAZE);
			events.ScheduleEvent(EVENT_BLADE_ROTATION, TIMER_FIRST_BLADE);
			events.ScheduleEvent(EVENT_SHARDS_OF_TORMENT, TIMER_FIRST_TELEGRAPH);
			events.ScheduleEvent(EVENT_BERSERK, 6 * MINUTE * IN_MILLISECONDS);

			if (IsHeroic())
			{
				events.ScheduleEvent(EVENT_COUNTDOWN, TIMER_FIRST_COUNTDOWN);
				events.ScheduleEvent(EVENT_TORMENTED_SPREAD, TIMER_TORMENTED_SPREAD);
			}

			if (instance)
			{
				instance->SetData(DATA_BALOROC, IN_PROGRESS);
				instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
			}

			_EnterCombat();
		}

		void JustDied(Unit * /*victim*/)
		{
			events.Reset();
			activeBlade = BLADE_NONE;
			Talk(SAY_DEATH);
			summons.DespawnAll();
			RemoveBladeAuras();
			me->RemoveAurasDueToSpell(SPELL_INCENDIARY_SOUL);
			CleanupPlayers();

			if (instance)
			{
				instance->SetData(DATA_BALOROC, DONE);
				instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
			}

			_JustDied();
		}

		void KilledUnit(Unit * victim)
		{
			if (victim->GetTypeId() == TYPEID_PLAYER)
			{
				Talk(SAY_KILL);
				victim->RemoveAurasDueToSpell(SPELL_BLAZE_OF_GLORY);
			}
		}

		void JustSummoned(Creature* summon)
		{
			summons.Summon(summon);
			summon->setActive(true);
			summon->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_DISABLE_MOVE | UNIT_FLAG_NOT_SELECTABLE);
		}

		// Everything the fight puts on players is removed on wipe / kill.
		void CleanupPlayers()
		{
			if (!instance)
				return;

			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLAZE_OF_GLORY);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_COUNTDOWN);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_COUNTDOWN_DUMMY);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_COUNTDOWN_DUMMY1);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TORMENT);
			for (uint8 i = 0; i < 4; ++i)
				instance->DoRemoveAurasDueToSpellOnPlayers(TormentSpells[i]);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TORMENTED);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TORMENTED_ALT);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_VITAL_SPARK);
			instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_VITAL_FLAME);
		}

		void RemoveBladeAuras()
		{
			me->RemoveAurasDueToSpell(SPELL_INFERNO_BLADE);
			me->RemoveAurasDueToSpell(SPELL_DECIMATION_BLADE_10);
			me->RemoveAurasDueToSpell(SPELL_DECIMATION_BLADE_25);
		}

		// The strike spells exist -> the AI does the blade hits itself (no dependency on proc rows).
		// Otherwise the blade auras are cast and the swing is converted by the aura.
		bool UseStrikeSpells() const
		{
			return sSpellMgr->GetSpellInfo(SPELL_INFERNO_STRIKE) && sSpellMgr->GetSpellInfo(SPELL_DECIMATING_STRIKE);
		}

		void StartBlade()
		{
			bool inferno = nextBladeIsInferno;
			nextBladeIsInferno = !nextBladeIsInferno;
			activeBlade = inferno ? BLADE_INFERNO : BLADE_DECIMATION;

			if (inferno)
			{
				Talk(SAY_INFERNO);
				Talk(SAY_INFE_ANN);
			}
			else
			{
				Talk(SAY_DECIMATION);
				Talk(SAY_DECI_ANN);
			}

			if (!UseStrikeSpells())
			{
				if (inferno)
					DoCast(me, SPELL_INFERNO_BLADE, true);
				else
					DoCast(me, Is25ManRaid() ? SPELL_DECIMATION_BLADE_25 : SPELL_DECIMATION_BLADE_10, true);
			}

			SetEquipmentSlots(false, EQUIPMENT_ID_SWORD_2H, 0, 0);
		}

		void EndBlade()
		{
			activeBlade = BLADE_NONE;
			RemoveBladeAuras();
			SetEquipmentSlots(false, EQUIPMENT_ID_SWORD_1H, EQUIPMENT_ID_SWORD_1H, 0);
		}

		// During a blade Baleroc does not auto attack: every swing is a Strike.
		void DoBladeAttack()
		{
			Unit* victim = me->GetVictim();
			if (!victim)
				return;

			if (!UseStrikeSpells())
			{
				DoMeleeAttackIfReady();
				return;
			}

			if (!me->isAttackReady() || !me->IsWithinMeleeRange(victim))
				return;

			DoCast(victim, activeBlade == BLADE_INFERNO ? SPELL_INFERNO_STRIKE : SPELL_DECIMATING_STRIKE, true);
			me->resetAttackTimer();

			// Decimation Blade: 25% longer time between attacks
			if (activeBlade == BLADE_DECIMATION)
				me->setAttackTimer(BASE_ATTACK, me->getAttackTimer(BASE_ATTACK) * 5 / 4);
		}

		// Countdown (heroic): two random players, linked for 8s. The aura / spell scripts below
		// dissolve the link when both players stand within 4 yards of each other.
		void CastCountDown()
		{
			std::list<Unit*> targets;
			SelectTargetList(targets, 12, SELECT_TARGET_RANDOM, 0.0f, true);
			targets.remove(me->GetVictim());

			uint8 count = 0;
			for (std::list<Unit*>::iterator itr = targets.begin(); itr != targets.end() && count < 2; ++itr)
			{
				if ((*itr)->HasAura(SPELL_COUNTDOWN))
					continue;

				DoCast(*itr, SPELL_COUNTDOWN, true); // triggered: both casts land in the same tick
				++count;
			}
		}

		// 10 man: 1 shard, 25 man: 2 shards. Shards spawn on the closest non-tank player;
		// in 25 man the second one goes to the other group (melee <-> ranged) when possible.
		void SummonShards()
		{
			std::list<Unit*> candidates;
			SelectTargetList(candidates, 40, SELECT_TARGET_RANDOM, 0.0f, true);
			candidates.remove(me->GetVictim());

			if (candidates.empty())
				return;

			std::vector<Unit*> sorted(candidates.begin(), candidates.end());
			std::sort(sorted.begin(), sorted.end(), ClosestToUnit(me));

			Unit* first = sorted.front();
			Unit* second = NULL;

			if (Is25ManRaid() && sorted.size() > 1)
			{
				bool firstIsMelee = me->GetExactDist(first) <= SHARD_SOAK_RANGE;
				for (std::vector<Unit*>::iterator itr = sorted.begin() + 1; itr != sorted.end(); ++itr)
				{
					bool isMelee = me->GetExactDist(*itr) <= SHARD_SOAK_RANGE;
					if (isMelee != firstIsMelee)
					{
						second = *itr;
						break;
					}
				}
				if (!second)
					second = sorted[1];
			}

			DoCast(first, SPELL_SHARDS_OF_TORMENT_SUMMON, true);
			if (second)
				DoCast(second, SPELL_SHARDS_OF_TORMENT_SUMMON, true);
		}

		// Heroic: every Tormented player passes a fresh Tormented to everyone close to them.
		void SpreadTormented()
		{
			Map::PlayerList const& players = me->GetMap()->GetPlayers();
			if (players.isEmpty())
				return;

			std::vector<Player*> carriers, others;
			for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
			{
				Player* player = itr->getSource();
				if (!player || !player->isAlive())
					continue;

				if (player->HasAura(SPELL_TORMENTED))
					carriers.push_back(player);
				else
					others.push_back(player);
			}

			if (carriers.empty() || others.empty())
				return;

			std::vector<Player*> infect;
			for (std::vector<Player*>::iterator c = carriers.begin(); c != carriers.end(); ++c)
				for (std::vector<Player*>::iterator o = others.begin(); o != others.end(); ++o)
					if ((*c)->IsWithinDist(*o, TORMENTED_SPREAD_RADIUS, false) && std::find(infect.begin(), infect.end(), *o) == infect.end())
						infect.push_back(*o);

			for (std::vector<Player*>::iterator itr = infect.begin(); itr != infect.end(); ++itr)
				DoCast(*itr, SPELL_TORMENTED, true);
		}

		void Reset()
		{
			FirelandsApplyBossHealth(me); // retail HP for 10N/25N/10H/25H (table in firelands.h)

			events.Reset();
			nextBladeIsInferno = true;
			activeBlade = BLADE_NONE;
			summons.DespawnAll();
			CleanupPlayers();

			if (instance)
			{
				instance->SetData(DATA_BALOROC, NOT_STARTED);
				instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
			}

			me->RemoveAurasDueToSpell(SPELL_INCENDIARY_SOUL);
			RemoveBladeAuras();
			SetEquipmentSlots(false, EQUIPMENT_ID_SWORD_1H, EQUIPMENT_ID_SWORD_1H, 0);
		}

		void EnterEvadeMode()
		{
			// FAIL first, Reset() then puts the encounter back to NOT_STARTED
			if (instance)
				instance->SetData(DATA_BALOROC, FAIL);

			Reset();
			_EnterEvadeMode();
			me->GetMotionMaster()->MoveTargetedHome();
		}

		void UpdateAI(const uint32 diff)
		{
			if (!UpdateVictim())
				return;

			// timers must run even while casting
			events.Update(diff);

			if (me->HasUnitState(UNIT_STATE_CASTING))
				return;

			while (uint32 eventId = events.ExecuteEvent())
			{
				switch (eventId)
				{
				case EVENT_BERSERK:
					Talk(SAY_BERSERK);
					DoCast(me, SPELL_BERSERK);
					break;

				case EVENT_BLAZE_OF_GLORY:
					if (Unit* victim = me->GetVictim())
					{
						if (victim->GetTypeId() == TYPEID_PLAYER)
						{
							DoCast(victim, SPELL_BLAZE_OF_GLORY, true);
							DoCast(me, SPELL_INCENDIARY_SOUL, true);
						}
					}
					events.ScheduleEvent(EVENT_BLAZE_OF_GLORY, TIMER_BLAZE);
					break;

				case EVENT_SHARDS_OF_TORMENT:
					Talk(SAY_CRY_ANN);
					DoCast(me, SPELL_SHARDS_OF_TORMENT, true);
					events.ScheduleEvent(EVENT_SUMMON_SHARDS, 1000);
					events.ScheduleEvent(EVENT_SHARDS_OF_TORMENT, TIMER_SHARD_CYCLE);
					break;

				case EVENT_SUMMON_SHARDS:
					SummonShards();
					break;

				case EVENT_BLADE_ROTATION:
					StartBlade();
					events.ScheduleEvent(EVENT_BLADE_END, TIMER_BLADE_DURATION);
					events.ScheduleEvent(EVENT_BLADE_ROTATION, TIMER_BLADE_CYCLE);
					break;

				case EVENT_BLADE_END:
					EndBlade();
					break;

				case EVENT_COUNTDOWN:
					Talk(SAY_COUNTDOWN);
					CastCountDown();
					events.ScheduleEvent(EVENT_COUNTDOWN, TIMER_COUNTDOWN);
					break;

				case EVENT_TORMENTED_SPREAD:
					SpreadTormented();
					events.ScheduleEvent(EVENT_TORMENTED_SPREAD, TIMER_TORMENTED_SPREAD);
					break;
				}
			}

			if (activeBlade != BLADE_NONE)
				DoBladeAttack();
			else
				DoMeleeAttackIfReady();
		}
	};
};

class npc_shard_of_torment : public CreatureScript
{
public:
	npc_shard_of_torment() : CreatureScript("npc_shard_of_torment") { }

	CreatureAI* GetAI(Creature* creature) const
	{
		return new npc_shard_of_tormentAI(creature);
	}

	struct npc_shard_of_tormentAI : public ScriptedAI
	{
		npc_shard_of_tormentAI(Creature* creature) : ScriptedAI(creature), instance(creature->GetInstanceScript()), _targetGuid(0)
		{
			creature->SetReactState(REACT_PASSIVE);
		}

		InstanceScript* instance;
		EventMap events;
		uint64 _targetGuid;

		void IsSummonedBy(Unit* /*summoner*/)
		{
			_targetGuid = 0;
			DoCast(me, SPELL_VISUAL, true);
			me->AddAura(SPELL_TORMENT_DUMMY, me);

			// one Torment stack per second for the whole life of the shard
			events.ScheduleEvent(EVENT_CHECK_RANGE, 1000);
			events.ScheduleEvent(EVENT_SHARD_END, TIMER_SHARD_LIFETIME);
		}

		// The old soaker loses Torment and gets Tormented instead.
		void ReleaseTarget()
		{
			if (!_targetGuid)
				return;

			if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid))
			{
				RemoveTormentAuras(target);
				if (target->isAlive())
					DoCast(target, SPELL_TORMENTED, true);
			}

			_targetGuid = 0;
		}

		void UpdateAI(const uint32 diff)
		{
			// Shards are created by a spell and are not necessarily in the boss SummonList.
			// Explicitly stop them when Baleroc dies or the encounter is reset.
			if (!instance || instance->GetData(DATA_BALOROC) != IN_PROGRESS)
			{
				if (_targetGuid)
					if (Unit* target = ObjectAccessor::GetUnit(*me, _targetGuid))
						RemoveTormentAuras(target);

				_targetGuid = 0;
				events.Reset();
					me->DespawnOrUnsummon();
					return;
			}

			events.Update(diff);

			while (uint32 eventId = events.ExecuteEvent())
			{
				switch (eventId)
				{
				case EVENT_CHECK_RANGE:
				{
					me->RemoveAurasDueToSpell(SPELL_TORMENT_DUMMY);

					// Torment goes on the nearest player within 15 yards, otherwise Wave of Torment hits the raid
					if (Unit* nearPlayer = me->FindNearestPlayer(SHARD_SOAK_RANGE, true))
					{
						if (_targetGuid && _targetGuid != nearPlayer->GetGUID())
							ReleaseTarget();

						_targetGuid = nearPlayer->GetGUID();
						DoCast(nearPlayer, RAID_MODE(SPELL_TORMENT_10N, SPELL_TORMENT_25N, SPELL_TORMENT_10H, SPELL_TORMENT_25H), true);
					}
					else
					{
						ReleaseTarget();
						DoCast(me, RAID_MODE(SPELL_WAVE_OF_TORMENT_10N, SPELL_WAVE_OF_TORMENT_25N, SPELL_WAVE_OF_TORMENT_10H, SPELL_WAVE_OF_TORMENT_25H), true);
					}

					events.ScheduleEvent(EVENT_CHECK_RANGE, 1000);
					break;
				}

				case EVENT_SHARD_END:
					events.CancelEvent(EVENT_CHECK_RANGE);
					ReleaseTarget();
					me->DespawnOrUnsummon(1000);
					break;
				}
			}
		}
	};
};

// Countdown check (every 200 ms from the aura): dissolve the link if both linked players are within 4 yards.
class spell_baloroc_countdown : public SpellScriptLoader
{
public:
	spell_baloroc_countdown() : SpellScriptLoader("spell_baloroc_countdown") { }

	class spell_baloroc_countdown_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_baloroc_countdown_SpellScript);

		void FilterTargets(std::list<WorldObject*>& targets)
		{
			// only the linked players are interesting
			targets.remove_if(Trinity::UnitAuraCheck(false, SPELL_COUNTDOWN));

			// both of them must be inside the effect area, otherwise they are too far apart.
			// (the old code removed the aura when only one of them was found)
			if (targets.size() < 2)
				return;

			bool allClose = true;
			for (std::list<WorldObject*>::const_iterator itr = targets.begin(); itr != targets.end() && allClose; ++itr)
			{
				std::list<WorldObject*>::const_iterator itr2 = itr;
				for (++itr2; itr2 != targets.end(); ++itr2)
				{
					if (!(*itr)->IsWithinDist(*itr2, COUNTDOWN_SAFE_DISTANCE, false))
					{
						allClose = false;
						break;
					}
				}
			}

			if (allClose)
			{
				if (InstanceScript* instance = GetCaster()->GetInstanceScript())
				{
					instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_COUNTDOWN);
					targets.clear();
				}
			}
		}

		void Register()
		{
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_baloroc_countdown_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
		}
	};

	SpellScript* GetSpellScript() const
	{
		return new spell_baloroc_countdown_SpellScript();
	}
};

// Countdown explosion: the other linked player is spared, everyone else (and the exploding player) is hit.
class spell_baloroc_countdown_dmg_target : public SpellScriptLoader
{
public:
	spell_baloroc_countdown_dmg_target() : SpellScriptLoader("spell_baloroc_countdown_dmg_target") { }

	class spell_baloroc_countdown_dmg_SpellScript : public SpellScript
	{
		PrepareSpellScript(spell_baloroc_countdown_dmg_SpellScript);

		void FilterTargets(std::list<WorldObject*>& unitList)
		{
			unitList.remove_if(Trinity::UnitAuraCheck(true, SPELL_COUNTDOWN));
			if (std::find(unitList.begin(), unitList.end(), GetCaster()) == unitList.end())
				unitList.push_back(GetCaster());
		}

		void Register()
		{
			OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_baloroc_countdown_dmg_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
		}
	};

	SpellScript* GetSpellScript() const
	{
		return new spell_baloroc_countdown_dmg_SpellScript();
	}
};

#if BALOROC_VITAL_SYSTEM
// Vital Spark / Vital Flame
//  - Healing a player who has Torment gives the healer 1 Vital Spark per 3 Torment stacks
//    (25 man heroic: per 5 stacks). No new Sparks while the healer has Vital Flame.
//  - A heal on a target with Blaze of Glory converts the Sparks into Vital Flame (15s, lasts via the aura duration):
//    +5% healing on Blaze targets per Spark. The triggering heal itself gets no bonus.
//    The Sparks are not removed, so they are "restored" automatically when the Flame expires.
class unit_baloroc_vital : public UnitScript
{
public:
	unit_baloroc_vital() : UnitScript("unit_baloroc_vital") { }

	void OnHeal(Unit* healer, Unit* receiver, uint32& gain)
	{
		if (!healer || !receiver || !gain)
			return;

		if (healer->GetTypeId() != TYPEID_PLAYER || receiver == healer)
			return;

		if (healer->GetMapId() != 720)
			return;

		InstanceMap* map = healer->GetMap()->ToInstanceMap();
		if (!map)
			return;

		InstanceScript* script = map->GetInstanceScript();
		if (!script || script->GetData(DATA_BALOROC) != IN_PROGRESS)
			return;

		Aura* flame = healer->GetAura(SPELL_VITAL_FLAME);

		if (flame)
		{
#if BALOROC_VITAL_SCRIPT_HEAL_BONUS
			if (receiver->HasAura(SPELL_BLAZE_OF_GLORY))
				gain += uint32(float(gain) * 0.05f * float(flame->GetStackAmount()));
#endif
			return;
		}

		if (receiver->HasAura(SPELL_BLAZE_OF_GLORY))
		{
			if (Aura* spark = healer->GetAura(SPELL_VITAL_SPARK))
			{
				uint32 stacks = spark->GetStackAmount();
				healer->CastSpell(healer, SPELL_VITAL_FLAME, true);
				if (Aura* newFlame = healer->GetAura(SPELL_VITAL_FLAME))
					newFlame->SetStackAmount(uint8(std::min<uint32>(stacks, 255)));
			}
			return;
		}

		uint32 tormentStacks = GetTormentStacks(receiver);
		if (!tormentStacks)
			return;

		uint8 mode = healer->GetMap()->GetSpawnMode(); // 0 10N, 1 25N, 2 10H, 3 25H
		uint32 perSpark = (mode == 3) ? 5 : 3;
		uint32 sparks = tormentStacks / perSpark;

		for (uint32 i = 0; i < sparks && i < 25; ++i)
			healer->CastSpell(healer, SPELL_VITAL_SPARK, true);
	}
};
#endif

void AddSC_boss_baloroc()
{
	new boss_baloroc();
	new npc_shard_of_torment();
	new spell_baloroc_countdown();
	new spell_baloroc_countdown_dmg_target();
#if BALOROC_VITAL_SYSTEM
	new unit_baloroc_vital();
#endif
}
