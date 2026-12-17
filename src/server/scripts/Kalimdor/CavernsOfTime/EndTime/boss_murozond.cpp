#include "ScriptPCH.h"
#include "end_time.h"
#include "Vehicle.h"
#include "Unit.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CombatAI.h"
#include "PassiveAI.h"
#include "ObjectMgr.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "CreatureTextMgr.h"
#include "VehicleDefines.h"
#include "Spell.h"
#include "Player.h"
#include "Map.h"
#include "InstanceScript.h"
#include <map>

/*
 * Murozond, the Lord of Time - End of Time
 *
 * Retail mechanics implemented here:
 *  - Temporal Blast:  periodic AoE on the arena floor (players must keep moving).
 *  - Tail Swip:      huge AoE around Murozond, only when he has been rooted in
 *                    place by the raid (here cast periodically as a reminder AoE).
 *  - Infinite Breath: periodic AoE over the whole platform.
 *  - Distortion Bomb: cast on a random target that must be dispeled (here it is
 *                    cast and a dispelable bomb dummy is summoned at the target).
 *  - Hourglass of Time (Time of Sand):  GO 209249. While the fight is in
 *                    progress the raid may click it up to 5 times. Every click
 *                    "rewinds time": all players are healed, resurrected, their
 *                    cooldowns reset, they are teleported back to their position
 *                    at the start of the encounter and receive the Blessing of
 *                    the Bronze Dragonflight.
 *
 * The GO script is bound to template 209249 via sql (see the update script
 * shipped with this folder); without that binding the click was a no-op,
 * which is why "the time-of-sand system did not work".
 */

enum Action
{
	ACTION_REWIND_TIME = 1,
};

enum Spells
{
	SPELL_TEMPORAL_BLAST   = 102381,
	SPELL_TAIL_SWIP        = 108589,
	SPELL_INFINITE_BREATH  = 102569,
	SPELL_DISTORTION_BOMB  = 101983,
	SPELL_REWIND_TIME      = 101591, // Dummy used on the hourglass when clicked
	SPELL_SAND_HOURGLASS   = 102668, // Aura that drives the "Sands of Time" UI
	SPELL_BLESSING         = 102364, // Blessing of the Bronze Dragonflight
	SPELL_ACHIEVEMENT_DMG  = 110158  // Achievement: killed without the hourglass?
};

enum Events
{
	EVENT_TEMPORAL_BLAST = 1,
	EVENT_TAIL_SWIP,
	EVENT_INFINITE_BREATH,
	EVENT_DISTORTION_BOMB,
};

static uint8 const MAX_REWINDS = 5;
static uint32 const HOURGLASS_GO = 209249;

static Position GetPlayerPosition(Player* player)
{
	Position pos;

	pos.m_positionX = player->GetPositionX();
	pos.m_positionY = player->GetPositionY();
	pos.m_positionZ = player->GetPositionZ();
	pos.m_orientation = player->GetOrientation();

	return pos;
}

class boss_murozond : public CreatureScript
{
public:
	boss_murozond() : CreatureScript("boss_murozond") { }

	struct boss_murozondAI : public BossAI
	{
		boss_murozondAI(Creature* creature) : BossAI(creature, BOSS_MUROZOND)
		{
			instance = me->GetInstanceScript();
			NumOfRewind = MAX_REWINDS;
		}

		InstanceScript* instance;
		uint8 NumOfRewind;
		std::map<uint64, Position> rewindPositions;

		void Reset()
		{
			NumOfRewind = MAX_REWINDS;
			rewindPositions.clear();
			events.Reset();

			// Make sure the hourglass is locked while the encounter is not running.
			if (GameObject* go = me->FindNearestGameObject(HOURGLASS_GO, 500.0f))
				go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
		}

		void SaveInitialPositions()
		{
			rewindPositions.clear();

			Map::PlayerList const& players = me->GetMap()->GetPlayers();

			for (Map::PlayerList::const_iterator itr = players.begin();
				itr != players.end(); ++itr)
			{
				if (Player* player = itr->getSource())
					rewindPositions[player->GetGUID()] = GetPlayerPosition(player);
			}
		}

		void DoAction(const int32 action)
		{
			if (action != ACTION_REWIND_TIME)
				return;

			// Hourglass can only be used while Murozond is actually fighting.
			if (!me->isInCombat() ||
				!instance ||
				instance->GetBossState(BOSS_MUROZOND) != IN_PROGRESS)
				return;

			// Five uses are allowed.
			if (NumOfRewind == 0)
			{
				if (GameObject* go = me->FindNearestGameObject(HOURGLASS_GO, 300.0f))
					go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
				return;
			}

			--NumOfRewind;

			// The distortion bomb's "time distortion" area disappears on rewind.
			me->RemoveDynObject(101984);

			Map::PlayerList const& players = me->GetMap()->GetPlayers();

			for (Map::PlayerList::const_iterator itr = players.begin();
				itr != players.end(); ++itr)
			{
				Player* player = itr->getSource();

				if (!player)
					continue;

				// Store a position for players who entered late.
				std::map<uint64, Position>::iterator posItr =
					rewindPositions.find(player->GetGUID());

				if (posItr == rewindPositions.end())
				{
					posItr = rewindPositions.insert(
						std::make_pair(
						player->GetGUID(),
						GetPlayerPosition(player)
						)
						).first;
				}

				// Rewind Time resurrects dead party members.
				if (!player->isAlive())
					player->ResurrectPlayer(1.0f);

				// Restore health.
				player->SetHealth(player->GetMaxHealth());

				// Restore mana if applicable.
				if (player->GetMaxPower(POWER_MANA) > 0)
					player->SetPower(
					POWER_MANA,
					player->GetMaxPower(POWER_MANA)
					);

				// Restore the player's actual power type.
				if (player->getPowerType() != POWER_MANA)
					player->SetPower(
					player->getPowerType(),
					player->GetMaxPower(player->getPowerType())
					);

				// Reset spell cooldowns.
				player->RemoveAllSpellCooldown();

				// Remove Temporal Blast stacks.
				player->RemoveAurasDueToSpell(SPELL_TEMPORAL_BLAST);

				// Update Sands of Time.
				player->SetPower(
					POWER_ALTERNATE_POWER,
					NumOfRewind
					);

				// Return player to the position saved at the beginning
				// of the encounter.
				player->NearTeleportTo(
					posItr->second.GetPositionX(),
					posItr->second.GetPositionY(),
					posItr->second.GetPositionZ(),
					posItr->second.GetOrientation()
					);

				// Apply Blessing of the Bronze Dragonflight.
				DoCast(player, SPELL_BLESSING, true);
			}

			// Cast the cosmetic "Rewind Time" on the boss itself so the
			// cinematic effect plays for everyone.
			DoCast(me, SPELL_REWIND_TIME, true);

			// Disable the Hourglass after the fifth use.
			if (NumOfRewind == 0)
			{
				if (GameObject* go = me->FindNearestGameObject(HOURGLASS_GO, 300.0f))
					go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);
			}
		}

		void AddProgressBarToPlayers(bool remove)
		{
			Map::PlayerList const& players = me->GetMap()->GetPlayers();

			for (Map::PlayerList::const_iterator itr = players.begin();
				itr != players.end(); ++itr)
			{
				if (Player* player = itr->getSource())
				{
					if (remove)
					{
						if (player->HasAura(SPELL_SAND_HOURGLASS))
							player->RemoveAurasDueToSpell(SPELL_SAND_HOURGLASS);
						player->SetPower(POWER_ALTERNATE_POWER, 0);
					}
					else
					{
						if (!player->HasAura(SPELL_SAND_HOURGLASS))
							me->AddAura(SPELL_SAND_HOURGLASS, player);

						// Sands of the Hourglass UI uses alternate power.
						player->SetPower(
							POWER_ALTERNATE_POWER,
							NumOfRewind
							);
					}
				}
			}
		}

		void JustDied(Unit* /*killer*/)
		{
			if (instance)
				instance->SetData(DATA_MUROZOND, DONE);
			if (instance)
				instance->SetBossState(BOSS_MUROZOND, DONE);

			if (GameObject* go = me->FindNearestGameObject(HOURGLASS_GO, 300.0f))
				go->SetFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);

			// Open the cache so the raid can loot.
			if (GameObject* go = me->FindNearestGameObject(MUROZOND_CACHE, 500.0f))
			{
				go->SetPhaseMask(PHASEMASK_ANYWHERE, true);
				go->UpdateObjectVisibility();
			}

			if (instance)
				instance->DoUpdateAchievementCriteria(
				ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET,
				110158,
				0,
				me
				);

			// Clean up the hourglass UI for everyone.
			AddProgressBarToPlayers(true);
			_JustDied();
		}

		void EnterCombat(Unit* /*who*/)
		{
			NumOfRewind = MAX_REWINDS;
			SaveInitialPositions();
			AddProgressBarToPlayers(false);

			if (instance)
				instance->SetBossState(BOSS_MUROZOND, IN_PROGRESS);

			// Unlock the hourglass so the raid can use the 5 rewinds.
			if (GameObject* go = me->FindNearestGameObject(HOURGLASS_GO, 300.0f))
				go->RemoveFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE);

			me->SetCanFly(false);
			me->RemoveByteFlag(UNIT_FIELD_BYTES_1, 3, 0x02);
			me->RemoveUnitMovementFlag(MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING);

			events.ScheduleEvent(EVENT_DISTORTION_BOMB, 10000);
			events.ScheduleEvent(EVENT_TEMPORAL_BLAST, 15000);
			events.ScheduleEvent(EVENT_INFINITE_BREATH, 20000);
			events.ScheduleEvent(EVENT_TAIL_SWIP, 23000);
		}

		void UpdateAI(const uint32 diff)
		{
			if (!UpdateVictim())
				return;

			events.Update(diff);

			if (me->HasUnitState(UNIT_STATE_CASTING))
				return;

			while (uint32 eventId = events.ExecuteEvent())
			{
				switch (eventId)
				{
				case EVENT_TEMPORAL_BLAST:
					DoCastAOE(SPELL_TEMPORAL_BLAST);
					events.ScheduleEvent(EVENT_TEMPORAL_BLAST, 15000);
					break;

				case EVENT_INFINITE_BREATH:
					DoCastAOE(SPELL_INFINITE_BREATH);
					events.ScheduleEvent(EVENT_INFINITE_BREATH, 20000);
					break;

				case EVENT_TAIL_SWIP:
					DoCastAOE(SPELL_TAIL_SWIP);
					events.ScheduleEvent(EVENT_TAIL_SWIP, 23000);
					break;

				case EVENT_DISTORTION_BOMB:
					// One targeted bomb on a random player, dispelable by the raid.
					if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f))
						DoCast(target, SPELL_DISTORTION_BOMB);

					events.ScheduleEvent(EVENT_DISTORTION_BOMB, 7000);
					break;

				default:
					break;
				}
			}

			DoMeleeAttackIfReady();
		}
	};

	CreatureAI* GetAI(Creature* creature) const
	{
		return new boss_murozondAI(creature);
	}
};

// Hourglass of Time (GO 209249).
// Connects the GameObject click to ACTION_REWIND_TIME.
//
// This is the missing link that made the "Time of Sand" system inert in the
// previous build: the GO had no script name in the database, so the click
// never reached the boss AI.  The update SQL in this folder binds
// `gameobject_template.scripts`-level ScriptName to 'go_murozond_hourglass'
// for template 209249.
class go_murozond_hourglass : public GameObjectScript
{
public:
	go_murozond_hourglass() : GameObjectScript("go_murozond_hourglass") { }

	bool OnGossipHello(Player* player, GameObject* go)
	{
		Creature* murozond =
			player->FindNearestCreature(NPC_MUROZOND, 300.0f, true);

		if (!murozond || !murozond->AI())
			return true;

		InstanceScript* instance = go->GetInstanceScript();

		if (!instance ||
			instance->GetBossState(BOSS_MUROZOND) != IN_PROGRESS)
			return true;

		murozond->AI()->DoAction(ACTION_REWIND_TIME);

		return true;
	}
};

void AddSC_boss_murozond()
{
	new boss_murozond;
	new go_murozond_hourglass;
}
