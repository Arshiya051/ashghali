/*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
 * Copyright (C) 2005-2009 MaNGOS <http://getmangos.com/>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef DEF_FIRELANDS_H
#define DEF_FIRELANDS_H

#include "Map.h"
#include "Creature.h"

#define FirelandsScriptName "instance_firelands"

enum CreatureIds
{
	//bosses
	NPC_BETHTILAC = 52498,
	NPC_RHYOLITH = 52558,
	NPC_ALYSRAZOR = 52530,
	NPC_SHANNOX = 53691,
	NPC_BALOROC = 53494,
	NPC_MAJORDOMUS = 52571,
	NPC_RAGNAROS_CATA = 52409,

	// alysrazor
	NPC_BLAZING_MONSTROSITY_LEFT = 53786,
	NPC_BLAZING_MONSTROSITY_RIGHT = 53791,
	NPC_BLAZING_MONSTROSITY_VEHICLE_L = 53789,
	NPC_BLAZING_MONSTROSITY_VEHICLE_R = 53792,
	NPC_EGG_PILE = 53795,
	NPC_HARBINGER_OF_FLAME = 53793,
	NPC_MOLTEN_EGG_TRASH = 53914,
	NPC_SMOULDERING_HATCHLING = 53794,
	NPC_MOLTEN_FEATHER = 53089,
	NPC_MAJORDOMUS_GAUNTLET = 54015,
	NPC_ALY_STALKER = 20004,
	NPC_TALON_DRUID = 54019,
	NPC_VOLCANO_FIRE_BUNNY = 53158,
	NPC_MOLTEN_EGG = 53681,
	NPC_BLAZING_BROODMOTHER = 53680,
	NPC_VORACIOUS_HATCHLING = 53509,
	NPC_FIERY_VORTEX = 53693,
	NPC_FIERY_TORNADO = 53698,

	// Shannox
	NPC_RIPLIMB = 53694, // Shannox Dogs
	NPC_RAGEFACE = 53695,
	NPC_SHANNOX_SPEAR = 53752, // Shannox Spear
	NPC_FAKE_SHANNOX_SPEAR = 53910,
	NPC_CRYSTAL_TRAP = 53713,
	NPC_IMMOLATION_TRAP = 53724,
	NPC_CRYSTAL_PRISON = 53819,

	// Bethilac
	NPC_CINDERWEB_SPINNER = 53642,
	NPC_CINDERWEB_DRONE = 53635,
	NPC_CINDERWEB_SPIDERLING = 53631,
	NPC_ENGORGED_BROODLING = 53745,
	NPC_SPIDERWEB_FILAMENT = 53082, // This is the Elevator
	NPC_WEB_RIP = 53450,
	NPC_LIFT_CONTROLLER = 52528,

	// Rhyolith
	NPC_LEFT_LEG = 52577,
	NPC_RIGHT_LEG = 53087,
	NPC_RHYOLITH_VOLCANO = 52582,
	NPC_RHYOLITH_CRATER = 52866,
	NPC_LIQUID_OBSIDIAN = 52619,
	NPC_FRAGMENT_OF_RHYOLITH = 52620,
	NPC_SPARK_OF_RHYOLITH = 53211,
	NPC_KAR_EVERBURNING = 53616,

	//Ragnaros
	NPC_SULFURAS_SMASH = 53268,
	NPC_MAGMA_TRAP = 53086,
	NPC_SPLITTING_BLOW = 53393,
	NPC_ENGULFING_FLAMES = 53485,
	NPC_MOLTEN_SEED = 53186,
	NPC_LAVA_WAVE = 53363,
	NPC_LAVA_SCION = 53231,
	NPC_SON_OF_FLAME = 53140,
	NPC_LIVING_METEOR = 53500,
	NPC_MOLTEN_ELEMENTAL = 53189,
	NPC_SULFURAS = 53420,
	NPC_ENTRAPPING_ROOTS = 54074,
	NPC_DREADFLAME = 54127,
	NPC_CLOUDBURST = 54147,
	NPC_DREADFLAME_SPAWN = 54203,
	NPC_BREATH_OF_FROST = 53953,
	NPC_HAMUUL = 54109,
	NPC_MALFURION = 54110,
	NPC_CENARIUS = 53872,
	NPC_HEART_OF_RAGNAROS = 54293,

	// Legendary Questline
	NPC_BRANCH_OF_NORDRASSIL = 53796,
	NPC_TORMENTED_PROTECTOR = 53825,
	NPC_BURNING_TREANTS = 53832,
	NPC_VOLCANUS = 53833,
};

enum GameObjectIds
{
	GOB_DOOR_BETHILAC = 208877,
	GOB_DOOR_BALOROC = 209066,
	GOB_VOLCANO_ALYS = 209253, // destructable
	GOB_WALL_SULFURON = 208873,
	GOB_DOOR_RAGNAROS = 209073,
	GOB_PLATFORM_RAGN = 208835, // destructable - heroic.

	//Ragnaros Chests
	GO_CACHE_OF_THE_FIRELORD_10N = 208967,
	GO_CACHE_OF_THE_FIRELORD_10HC = 208936,
	GO_CACHE_OF_THE_FIRELORD_25N = 209261,
	GO_CACHE_OF_THE_FIRELORD_25HC = 208937
};

enum Data
{
	// Encounter States
	DATA_BALOROC_EVENT,
	DATA_SHANNOX_EVENT,
	DATA_ALYSRAZAR_EVENT,
	DATA_BETHTILAC_EVENT,
	DATA_LORD_RHYOLITH_EVENT,
	DATA_MAJORDOMUS_EVENT,
	DATA_RAGNAROS_EVENT,
};
enum Data64
{
	// Encounter States
	DATA_BALOROC,
	DATA_SHANNOX,
	DATA_ALYSRAZAR,
	DATA_BETHTILAC,
	DATA_LORD_RHYOLITH,
	DATA_LEFT_LEG,
	DATA_RIGHT_LEG,
	DATA_MAJORDOMUS,
	DATA_RAGNAROS,

	DATA_RIPLIMB,
	DATA_RAGEFACE,
	DATA_SHANNOX_SPEAR,

	DATA_BETHTILAC_DOOR,
	DATA_BALOROC_DOOR,
	DATA_ALYSRAZOR_VOLCANO,
	DATA_SULFURON_DOOR,
	DATA_RAGNAROS_PLATFORM
};

enum MovePoints
{
	POINT_RAGNAROS_DOWN, //end of each phase
	POINT_RAGNAROS_UP, //start of each next phase
	POINT_RAGNAROS_STANDUP, //only on heroic mode
	POINT_SULFURAS_SMASH //target for smashes
};

enum SharedActions
{
	ACTION_RAGNAROS_DOWN, //end of each phase
	ACTION_RAGNAROS_UP, //start of each next phase
	ACTION_RAGNAROS_STANDUP, //only on heroic mode
	ACTION_SULFURAS_SMASH, //target for smashes
};

enum PathIDs
{
	PATH_SHANNOX = 4004290,
};

enum DataVar
{
	DATA_PHASE,
};


// ---------------------------------------------------------------------------
// Legendary questline (Dragonwrath, Tarecgosa's Rest) - shared definitions.
// Implemented in firelands_delegation_quest.cpp
// NOTE: verify these IDs against your item_template / gameobject_template
//       (see firelands_legendary_checks.sql shipped with the fix).
// ---------------------------------------------------------------------------
enum LegendaryFocusItems
{
	ITEM_DULL_RHYOLITE_FOCUS       = 70996,
	ITEM_CHARGED_RHYOLITE_FOCUS    = 71008,
	ITEM_DULL_CHITINOUS_FOCUS      = 70998,
	ITEM_CHARGED_CHITINOUS_FOCUS   = 71017,
	ITEM_DULL_EMBERSTONE_FOCUS     = 71001,
	ITEM_CHARGED_EMBERSTONE_FOCUS  = 71015,
	ITEM_DULL_PYRESHELL_FOCUS      = 70995,
	ITEM_CHARGED_PYRESHELL_FOCUS   = 71016,
};

enum LegendaryFragmentObjects
{
	GO_RHYOLITE_FRAGMENT   = 209033,
	GO_EMBERSTONE_FRAGMENT = 209035,
	GO_PYRESHELL_FRAGMENT  = 209036,
	GO_CHITIN_FRAGMENT     = 209037,
};

// Charges every placed "Dull ... Focus" object near 'source': the placer receives the
// matching "Charged ... Focus" and the dull object disappears. Returns true if anything was charged.
bool FirelandsChargeFocus(WorldObject* source, uint32 dullItemId, float radius);

// Legendary questline hooks (firelands_delegation_quest.cpp)
void FirelandsLegendaryBossKilled(Map* map);          // Eternal Ember / Seething Cinder for quest holders
void FirelandsLegendaryRagnarosStart(Creature* boss); // Rage of Ragnaros for staff wielders with 250 essences
void FirelandsLegendaryRagnarosKilled(Creature* boss);// Heart of Flame for the survivors

// Drops 'count' lootable fragment objects around 'source'.
void FirelandsSpawnFragments(WorldObject* source, uint32 goEntry, uint8 count, float spread);

// Same, but one fragment at an exact position (used by Rhyolith for the edge of the platform).
void FirelandsSpawnFragmentAt(WorldObject* source, uint32 goEntry, float x, float y, float z);

// ---------------------------------------------------------------------------
// Retail boss health (Wowhead / Icy Veins, patch 4.3) - one table for the whole raid.
// Order of every row: 10 Normal, 25 Normal, 10 Heroic, 25 Heroic.
// The scripts call FirelandsApplyBossHealth(me) from Reset(), so the values below win
// over whatever creature_template / difficulty_entry_X currently hold.
// To rebalance a boss only this table has to be edited.
// ---------------------------------------------------------------------------
struct FirelandsBossHealthRow
{
	uint32 entry;
	uint32 hp[4];
};

inline uint32 FirelandsGetBossHealth(uint32 entry, Map* map)
{
	static FirelandsBossHealthRow const table[] =
	{
		{ NPC_BETHTILAC,      {  17800000,  53100000,  27900000,  83700000 } },
		{ NPC_RHYOLITH,       {  12700000,  39100000,  19500000,  59500000 } },
		{ NPC_ALYSRAZOR,      {  38600000, 132000000,  65000000, 197000000 } },
		{ NPC_SHANNOX,        {  20400000,  69400000,  28600000,  96900000 } },
		{ NPC_BALOROC,        {  31500000, 113000000,  52500000, 165750000 } },
		{ NPC_MAJORDOMUS,     {  38200000, 133000000, 105000000, 367000000 } },
		{ NPC_RAGNAROS_CATA,  {  50000000, 151000000,  74000000, 246000000 } },
	};

	if (!map)
		return 0;

	uint8 idx = (map->IsHeroic() ? 2 : 0) + (map->Is25ManRaid() ? 1 : 0);
	for (uint8 i = 0; i < sizeof(table) / sizeof(table[0]); ++i)
		if (table[i].entry == entry)
			return table[i].hp[idx];

	return 0;
}

// Sets max and current health of a Firelands boss to the retail value for the current mode.
inline void FirelandsApplyBossHealth(Creature* boss)
{
	if (!boss)
		return;

	uint32 hp = FirelandsGetBossHealth(boss->GetEntry(), boss->GetMap());
	if (!hp)
		return;

	boss->SetMaxHealth(hp);
	boss->SetHealth(hp);
}

class DelayedAttackStartEvent : public BasicEvent
{
public:
	DelayedAttackStartEvent(Creature* owner) : _owner(owner) { }

	bool Execute(uint64 /*e_time*/, uint32 /*p_time*/)
	{
		_owner->AI()->DoZoneInCombat(_owner, 200.0f);
		return true;
	}

private:
	Creature* _owner;
};

template<class AI>
CreatureAI* GetFirelandsAI(Creature* creature)
{
	if (InstanceMap* instance = creature->GetMap()->ToInstanceMap())
	if (instance->GetInstanceScript())
	if (instance->GetScriptId() == sObjectMgr->GetScriptId(FirelandsScriptName))
		return new AI(creature);
	return NULL;
}

#endif