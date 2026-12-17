/* ScriptData
SDName: dragon_soul_teleport_and_transport
SD%Complete: Direct Dragon Soul teleports and progression portals
SDComment: Direct teleports + boss start chain: Ultraxion -> Skyfire -> Blackhorn -> Spine -> Maelstrom.
SDCategory: Teleport and Transport
EndScriptData
*/

#include "ScriptPCH.h"
#include "InstanceScript.h"
#include "Group.h"
#include "dragon_soul.h"

namespace
{
    static uint32 const DRAGON_SOUL_MAP_ID = 967;

    struct DragonSoulDestination
    {
        uint32 entry;
        float x;
        float y;
        float z;
        float o;
    };

    // Keep the coordinates supplied for the existing Dragon Soul routes.
    static DragonSoulDestination const DragonSoulDestinations[] =
    {
        { 572890, -1772.720947f, -1814.794800f, -211.874985f, 4.470847f }, // Valeera -> Zon'ozz area
        { 572880, -1872.994995f, -3074.357666f, -169.748528f, 0.112231f }, // Eiendormi -> Yor'sahj area
        { 572870, -1800.462646f, -2393.509766f,  352.016876f, 0.494803f }  // Nethestrasz -> Wyrmrest Summit
    };

    bool IsValidDragonSoulPlayer(Player* player, Creature* creature, InstanceScript*& instance)
    {
        instance = NULL;
        if (!player || !creature || !player->IsInWorld() || !creature->IsInWorld())
            return false;

        if (player->IsBeingTeleported() || player->GetMapId() != DRAGON_SOUL_MAP_ID ||
            creature->GetMapId() != DRAGON_SOUL_MAP_ID || player->GetMap() != creature->GetMap())
            return false;

        // Both gossip NPC and player must belong to the same live raid instance.
        instance = creature->GetInstanceScript();
        if (!instance || player->GetInstanceId() != creature->GetInstanceId())
            return false;

        return true;
    }

    bool IsSafeDestination(DragonSoulDestination const& destination)
    {
        // Reject NaN/inf and clearly out-of-world coordinates before calling core teleport.
        return destination.x == destination.x && destination.y == destination.y &&
            destination.z == destination.z && destination.o == destination.o &&
            destination.x > -20000.0f && destination.x < 20000.0f &&
            destination.y > -20000.0f && destination.y < 20000.0f &&
            destination.z > -20000.0f && destination.z < 20000.0f;
    }

    bool TeleportDragonSoulPlayer(Player* player, Creature* creature, uint32 requiredBoss, uint32 destinationEntry)
    {
        InstanceScript* instance = NULL;
        if (!IsValidDragonSoulPlayer(player, creature, instance))
            return false;

        if (instance->GetBossState(requiredBoss) != DONE)
            return false;

        for (uint32 i = 0; i < sizeof(DragonSoulDestinations) / sizeof(DragonSoulDestinations[0]); ++i)
        {
            DragonSoulDestination const& destination = DragonSoulDestinations[i];
            if (destination.entry != destinationEntry)
                continue;

            if (!IsSafeDestination(destination))
                return false;

            player->CLOSE_GOSSIP_MENU();
            // TeleportTo performs the map/instance transfer atomically; no vehicle,
            // movement spline, landing timer, or passenger ejection is involved.
            return player->TeleportTo(DRAGON_SOUL_MAP_ID, destination.x, destination.y,
                destination.z, destination.o);
        }

        return false;
    }
}


// ---------------------------------------------------------------------------------------------
// Fixed progression locations (map 967)
// ---------------------------------------------------------------------------------------------
namespace
{
    // deck of The Skyfire (landing spot of the portal after Ultraxion)
    static float const SKYFIRE_X = 13397.298f, SKYFIRE_Y = -12131.405f, SKYFIRE_Z = 153.8732f, SKYFIRE_O = 3.152f;
    // landing spot on Deathwing's back (Spine of Deathwing)
    static float const SPINE_X = -13855.28f, SPINE_Y = -13667.97f, SPINE_Z = 268.03f, SPINE_O = 1.64f;
    // The Maelstrom (Madness of Deathwing)
    // NOTE: Y is POSITIVE. The old value (-12175) was the mirrored Y: that point is outside the map's
    // terrain and everybody fell into the void. Real positions from the map 967 spawn dump:
    // Maelstrom Thrall (-12074.3, 12159.5, -2.65), portal (-12099.9, 12141.1, -2.73).
    // Maelstrom landing point = the .gps position of the user's screenshot (map 967, area 5893 The Maelstrom)
    static float const MAELSTROM_X = -12116.755859f, MAELSTROM_Y = 12175.964841f, MAELSTROM_Z = -0.589637f, MAELSTROM_O = 5.545528f;   // v3: your corrected spot (map 967)
}

// Single player jump. The destination grid is loaded BEFORE the teleport: these jumps are 10 000+ yd
// inside the same map, and a client that arrives on a grid the server has not loaded yet falls
// through the world.
bool DragonSoul_TeleportPlayer(Player* player, float x, float y, float z, float o)
{
    if (!player || !player->IsInWorld() || player->GetMapId() != 967 || player->IsBeingTeleported())
        return false;

    player->GetMap()->LoadGrid(x, y);
    player->SetPhaseMask(1, true);
    return player->TeleportTo(967, x, y, z, o);
}

// Teleports the player and every living group member (same instance, within 150 yd) to one place.
// Uses TeleportTo (not NearTeleportTo): these are 10 000+ yd jumps inside the same map and a near
// teleport at that distance leaves clients without terrain (falling through the world).
bool DragonSoul_TeleportGroup(Player* player, float x, float y, float z, float o)
{
    if (!player || !player->IsInWorld() || player->GetMapId() != 967)
        return false;

    std::list<Player*> targets;
    targets.push_back(player);

    if (Group* group = player->GetGroup())
    {
        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
        {
            Player* member = ref->getSource();
            if (!member || member == player || !member->IsInWorld() || member->IsBeingTeleported())
                continue;
            if (member->GetMapId() != 967 || member->GetInstanceId() != player->GetInstanceId())
                continue;
            if (!member->isAlive() || member->GetDistance(player) > 150.0f)
                continue;
            targets.push_back(member);
        }
    }

    bool ok = true;
    for (std::list<Player*>::iterator itr = targets.begin(); itr != targets.end(); ++itr)
    {
        if (!DragonSoul_TeleportPlayer(*itr, x, y, z, o))
            ok = false;
    }
    return ok;
}

// ---------------------------------------------------------------------------------------------
// Sky Captain Swayze / Ka'anu Reevs: drives the whole Ultraxion -> Spine chain
//   Wyrmrest Summit : Ultraxion dead            -> "board the Skyfire"
//   Skyfire deck    : Blackhorn not dead        -> "begin the assault" (starts Blackhorn)
//   Skyfire deck    : Blackhorn dead            -> "jump" (lands on Deathwing's back, Spine starts)
// ---------------------------------------------------------------------------------------------
#define SWAYZE_MENU_BOARD   "We're ready. Take us to the Skyfire."
#define SWAYZE_MENU_START   "Begin the assault."
#define SWAYZE_MENU_JUMP    "Jump! Land on Deathwing's back."

class npc_ds_sky_captain_swayze : public CreatureScript
{
public:
    npc_ds_sky_captain_swayze() : CreatureScript("npc_ds_sky_captain_swayze") { }

    // a Swayze row without the gossip npcflag in the DB is unusable: force it
    struct swayzeAI : public ScriptedAI
    {
        swayzeAI(Creature* creature) : ScriptedAI(creature) { }

        void Reset()
        {
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new swayzeAI(creature);
    }

    static bool OnSkyfire(Creature* creature)
    {
        return creature->GetDistance(SKYFIRE_X, SKYFIRE_Y, SKYFIRE_Z) < 150.0f;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        InstanceScript* instance = creature->GetInstanceScript();
        if (instance && player->GetMapId() == DRAGON_SOUL_MAP_ID)
        {
            if (!OnSkyfire(creature))
            {
                if (instance->GetBossState(BOSS_ULTRAXION) == DONE)
                    player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, SWAYZE_MENU_BOARD, GOSSIP_SENDER_MAIN, 1);
            }
            else
            {
                uint32 blackhorn = instance->GetBossState(BOSS_WARMASTER);
                if (blackhorn == DONE)
                {
                    if (instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
                        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, SWAYZE_MENU_JUMP, GOSSIP_SENDER_MAIN, 3);
                }
                else if (blackhorn != IN_PROGRESS && instance->GetBossState(BOSS_ULTRAXION) == DONE)
                    player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, SWAYZE_MENU_START, GOSSIP_SENDER_MAIN, 2);
            }
        }

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        InstanceScript* instance = creature->GetInstanceScript();
        if (sender != GOSSIP_SENDER_MAIN || !instance || player->GetMapId() != DRAGON_SOUL_MAP_ID)
            return true;

        switch (action)
        {
            case 1: // board the Skyfire
                if (!OnSkyfire(creature) && instance->GetBossState(BOSS_ULTRAXION) == DONE)
                    DragonSoul_TeleportGroup(player, SKYFIRE_X, SKYFIRE_Y, SKYFIRE_Z, SKYFIRE_O);
                break;
            case 2: // start Blackhorn
                if (OnSkyfire(creature) && instance->GetBossState(BOSS_ULTRAXION) == DONE &&
                    instance->GetBossState(BOSS_WARMASTER) != IN_PROGRESS &&
                    instance->GetBossState(BOSS_WARMASTER) != DONE)
                {
                    Creature* blackhorn = creature->FindNearestCreature(NPC_WARMASTER, 300.0f, true);
                    if (!blackhorn)
                    {
                        // safety net when the spawn row is missing in the DB
                        blackhorn = creature->SummonCreature(NPC_WARMASTER, 13438.0f, -12131.0f, 151.2f, 3.15f,
                            TEMPSUMMON_MANUAL_DESPAWN);
                    }
                    if (blackhorn && blackhorn->AI())
                        blackhorn->AI()->DoAction(DS_ACTION_START_BLACKHORN);
                }
                break;
            case 3: // jump onto the Spine
                if (OnSkyfire(creature) && instance->GetBossState(BOSS_WARMASTER) == DONE &&
                    instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
                    DragonSoul_TeleportGroup(player, SPINE_X, SPINE_Y, SPINE_Z, SPINE_O);
                break;
            default:
                break;
        }
        return true;
    }
};

class npc_eiendormi : public CreatureScript
{
public:
    npc_eiendormi() : CreatureScript("npc_eiendormi") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        TeleportDragonSoulPlayer(player, creature, BOSS_WARLORD, 572880);
        return true;
    }
};

class npc_valeera_tele : public CreatureScript
{
public:
    npc_valeera_tele() : CreatureScript("npc_valeera_tele") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        TeleportDragonSoulPlayer(player, creature, BOSS_MORCHOK, 572890);
        return true;
    }
};

class npc_nethestrasz : public CreatureScript
{
public:
    npc_nethestrasz() : CreatureScript("npc_nethestrasz") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        InstanceScript* instance = NULL;
        if (IsValidDragonSoulPlayer(player, creature, instance) &&
            instance->GetBossState(BOSS_MORCHOK) == DONE &&
            instance->GetBossState(BOSS_WARLORD) == DONE &&
            instance->GetBossState(BOSS_UNSLEEPING) == DONE)
        {
            for (uint32 i = 0; i < sizeof(DragonSoulDestinations) / sizeof(DragonSoulDestinations[0]); ++i)
            {
                DragonSoulDestination const& destination = DragonSoulDestinations[i];
                if (destination.entry == 572870 && IsSafeDestination(destination))
                {
                    player->CLOSE_GOSSIP_MENU();
                    if (player->TeleportTo(DRAGON_SOUL_MAP_ID, destination.x, destination.y,
                        destination.z, destination.o))
                    {
                        // Keep the existing Eye of Eternity portal progression behavior.
                        if (!creature->FindNearestCreature(NPC_PORTAL_ETERNITY, 500.0f, true))
                            creature->SummonCreature(NPC_PORTAL_ETERNITY, destination.x,
                                destination.y, destination.z + 2.0f, destination.o,
                                DS_PORTAL_SUMMON_TYPE);
                    }
                    break;
                }
            }
        }

        return true;
    }
};

class travel_to_wyrmrest_base : public CreatureScript
{
public:
    travel_to_wyrmrest_base() : CreatureScript("travel_to_wyrmrest_base") { }
    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            if (instance->GetBossState(DATA_PORTALS_ON_OFF) == DONE)
            {
                DragonSoul_TeleportPlayer(player, -1793.22f, -2391.78f, 45.604f, 5.871f);
                player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
            }
        }
        player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

// Portal entry 57379. Same entry, two places:
//   * on the deck of The Skyfire  -> behaves like Sky Captain Swayze's jump: after Blackhorn the whole
//                                    group lands on Deathwing's back (Spine of Deathwing)
//   * anywhere else (Hagara's platform portal) -> Wyrmrest Summit (Thrall)
class travel_to_wyrmrest_summit : public CreatureScript
{
public:
    travel_to_wyrmrest_summit() : CreatureScript("travel_to_wyrmrest_summit") { }

    static bool OnSkyfireDeck(Creature* creature)
    {
        return creature->GetDistance(SKYFIRE_X, SKYFIRE_Y, SKYFIRE_Z) < 150.0f;
    }

    // the deck portal only exists once Blackhorn is dead (and until the Spine is done)
    struct deck_portalAI : public ScriptedAI
    {
        deck_portalAI(Creature* creature) : ScriptedAI(creature), timer(0), state(-1) { }

        uint32 timer;
        int8 state;

        void Reset() { timer = 0; state = -1; }

        void UpdateAI(const uint32 diff)
        {
            if (!travel_to_wyrmrest_summit::OnSkyfireDeck(me))
                return;
            if (timer > diff)
            {
                timer -= diff;
                return;
            }
            timer = 5000;   // state is re-applied every 5 s, so the portal can never stay hidden by accident

            InstanceScript* instance = me->GetInstanceScript();
            int8 open = (instance && instance->GetBossState(BOSS_WARMASTER) == DONE &&
                instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE) ? 1 : 0;
            state = open;
            me->SetVisible(open != 0);
            if (open)
                me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            else
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new deck_portalAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        player->CLOSE_GOSSIP_MENU();

        if (OnSkyfireDeck(creature))
        {
            InstanceScript* instance = creature->GetInstanceScript();
            if (instance && player->GetMapId() == DRAGON_SOUL_MAP_ID &&
                (instance->GetBossState(BOSS_WARMASTER) == DONE || player->isGameMaster()) &&
                instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
                DragonSoul_TeleportGroup(player, SPINE_X, SPINE_Y, SPINE_Z, SPINE_O);
            return true;
        }

        if (player->GetMapId() == 967)
            DragonSoul_TeleportPlayer(player, -1791.498657f, -2381.522705f, 344.819550f, 5.112960f);
        return true;
    }
};

class travel_to_the_eye_of_eternity : public CreatureScript
{
public:
    travel_to_the_eye_of_eternity() : CreatureScript("travel_to_the_eye_of_eternity") { }
    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            if (instance->GetBossState(BOSS_UNSLEEPING) == DONE && instance->GetBossState(BOSS_WARLORD) == DONE)
            {
                DragonSoul_TeleportPlayer(player, 13629.7f, 13611.9f, 123.482f, 3.468f);
                player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
            }
        }
        player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

class travel_to_the_deck_of_the_skyfire : public CreatureScript
{
public:
    travel_to_the_deck_of_the_skyfire() : CreatureScript("travel_to_the_deck_of_the_skyfire") { }

    // The portal is invisible and has no gossip until Ultraxion is dead; it appears the
    // moment BOSS_ULTRAXION becomes DONE (also after a server restart).
    struct portal_skyfireAI : public ScriptedAI
    {
        portal_skyfireAI(Creature* creature) : ScriptedAI(creature), timer(0), open(false), applied(false) { }

        uint32 timer;
        bool open;
        bool applied;

        void Reset()
        {
            timer = 0;
            applied = false;   // re-evaluate on the next update
        }

        void UpdateAI(const uint32 diff)
        {
            if (applied)
            {
                if (timer > diff)
                {
                    timer -= diff;
                    return;
                }
            }

            timer = 1000;

            InstanceScript* instance = me->GetInstanceScript();
            bool shouldOpen = instance && instance->GetBossState(BOSS_ULTRAXION) == DONE;

            if (applied && shouldOpen == open)
                return;

            applied = true;
            open = shouldOpen;

            me->SetVisible(open);

            if (open)
                me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            else
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new portal_skyfireAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            if (instance->GetBossState(BOSS_ULTRAXION) == DONE)
            {
                DragonSoul_TeleportPlayer(player, SKYFIRE_X, SKYFIRE_Y, SKYFIRE_Z, SKYFIRE_O);
                player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
            }
        }
        player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

// Sky Captain Swayze (Alliance) / Ka'anu Reevs (Horde) on the Skyfire deck:
//   before the fight  -> "We are ready" starts the Blackhorn encounter
//   after the kill    -> jump to the Spine of Deathwing
class npc_sky_captain_swayze : public CreatureScript
{
public:
    npc_sky_captain_swayze() : CreatureScript("npc_sky_captain_swayze") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        InstanceScript* instance = creature->GetInstanceScript();
        if (!instance)
            return true;

        EncounterState state = instance->GetBossState(BOSS_WARMASTER);

        if (state == DONE)
        {
            if (instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Take us to the Spine of Deathwing.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
        }
        else if (state != IN_PROGRESS && instance->GetBossState(BOSS_ULTRAXION) == DONE)
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "We are ready, Captain. Take us into battle!", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();

        InstanceScript* instance = creature->GetInstanceScript();
        if (!instance)
            return true;

        if (action == GOSSIP_ACTION_INFO_DEF + 1)
        {
            if (instance->GetBossState(BOSS_ULTRAXION) == DONE && instance->GetBossState(BOSS_WARMASTER) != DONE)
                if (Creature* blackhorn = creature->FindNearestCreature(NPC_WARMASTER, 300.0f, true))
                    if (blackhorn->AI())
                        blackhorn->AI()->DoAction(DS_ACTION_START_BLACKHORN);
        }
        else if (action == GOSSIP_ACTION_INFO_DEF + 2)
        {
            if (instance->GetBossState(BOSS_WARMASTER) == DONE &&
                instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE)
                DragonSoul_TeleportGroup(player, SPINE_X, SPINE_Y, SPINE_Z, SPINE_O);
        }

        return true;
    }
};

class travel_to_Spine : public CreatureScript
{
public:
    travel_to_Spine() : CreatureScript("travel_to_Spine") { }
    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            if (instance->GetBossState(BOSS_WARMASTER) == DONE || player->isGameMaster())
            {
                DragonSoul_TeleportPlayer(player, SPINE_X, SPINE_Y, SPINE_Z, SPINE_O);
                player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
            }
        }
        player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

class travel_to_Maelstrom : public CreatureScript
{
public:
    travel_to_Maelstrom() : CreatureScript("travel_to_Maelstrom") { }

    // hidden until the Spine of Deathwing is dead
    struct maelstrom_portalAI : public ScriptedAI
    {
        maelstrom_portalAI(Creature* creature) : ScriptedAI(creature), timer(0), state(-1) { }

        uint32 timer;
        int8 state;

        void Reset() { timer = 0; state = -1; }

        void UpdateAI(const uint32 diff)
        {
            if (timer > diff)
            {
                timer -= diff;
                return;
            }
            timer = 1000;
            InstanceScript* instance = me->GetInstanceScript();
            int8 open = (instance && instance->GetBossState(BOSS_SPINE_OF_DEATHWING) == DONE) ? 1 : 0;
            if (open == state)
                return;
            state = open;
            me->SetVisible(open != 0);
            if (open)
                me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            else
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new maelstrom_portalAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            if (instance->GetBossState(BOSS_SPINE_OF_DEATHWING) == DONE || player->isGameMaster())
                DragonSoul_TeleportGroup(player, MAELSTROM_X, MAELSTROM_Y, MAELSTROM_Z, MAELSTROM_O);
        }
        player->CLOSE_GOSSIP_MENU();
        return true;
    }
};

void AddSC_dragon_soul_teleport_and_transport()
{
    new npc_eiendormi();
    new npc_valeera_tele();
    new npc_nethestrasz();
    new travel_to_wyrmrest_base();
    new travel_to_wyrmrest_summit();
    new travel_to_Spine();
    new travel_to_the_eye_of_eternity();
    new travel_to_the_deck_of_the_skyfire();
    new npc_sky_captain_swayze();
    new travel_to_Maelstrom();
    new npc_ds_sky_captain_swayze();
}
