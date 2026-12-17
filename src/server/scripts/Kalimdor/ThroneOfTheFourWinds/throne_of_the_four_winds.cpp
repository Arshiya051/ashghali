/*
 * Throne of the Four Winds - platform slipstreams / wind bridges / Al'Akir slipstream
 *
 * Entry 47066 ("Slipstream") is used for BOTH kinds of slipstream, the script decides by how the
 * creature came into the world:
 *   - spawned from the database (8 of them, next to the platform edges)  -> platform <-> platform bridge
 *   - summoned by the instance after the Conclave is dead (4 of them)    -> click to go to Al'Akir
 *
 * Fixes compared to the old version:
 *   - the bridges were never switched off during the Wind Lords' ultimates (the activation test
 *     "!isUltimate != isActive" was always false). Now they follow DATA_WEATHER_EVENT of the instance.
 *   - the Al'Akir slipstream teleported ANYBODY, even before the Conclave was dead (boss skip).
 *     Now it needs the Conclave to be DONE and refuses while Al'Akir is in progress.
 *   - the bridge could re-trigger every time the player moved inside its radius (ping-pong).
 *   - wrong member initialisation order / bool initialised with NULL.
 */

#include "ScriptPCH.h"
#include "throne_of_the_four_winds.h"

enum SlipstreamEnums
{
    // Land Positions
    DIR_WEST_TO_SOUTH,
    DIR_SOUTH_TO_WEST,
    DIR_NORTH_TO_WEST,
    DIR_WEST_TO_NORTH,
    DIR_EAST_TO_NORTH,
    DIR_NORTH_TO_EAST,
    DIR_SOUTH_TO_EAST,
    DIR_EAST_TO_SOUTH,
    DIR_ERROR,

    // Spells
    SPELL_SLIPSTREAM_BUFF = 87740,
    SPELL_SLIPSTREAM_PLAYER_VISUAL = 85063,
};

Position const SlipstreamPositions[8] =
{
    {-245.141129f, 861.474060f, 197.386398f, 0},
    {-92.116440f, 1010.796448f, 197.475754f, 0},
    {-5.322055f, 1010.573608f, 197.520096f, 0},
    {144.480469f, 857.187927f, 197.594208f, 0},
    {144.221481f, 770.720154f, 197.629150f, 0},
    {-9.268366f, 620.736328f, 197.567032f, 0},
    {-96.089645f, 621.198730f, 197.499115f, 0},
    {-245.653870f, 774.446472f, 197.507156f, 0},
};

// ---------------------------------------------------------------------------
//  Platform <-> platform bridge (database spawned entry 47066)
// ---------------------------------------------------------------------------
struct npc_totfw_platform_slipstreamAI : public ScriptedAI
{
    npc_totfw_platform_slipstreamAI(Creature* creature) : ScriptedAI(creature), instance(creature->GetInstanceScript()),
        slipstreamPosition(DIR_ERROR)
    {
        creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE | UNIT_FLAG_NOT_SELECTABLE);

        // find the landing point this slipstream sits next to ...
        for (uint8 i = 0; i <= 7; ++i)
            if (me->GetDistance2d(SlipstreamPositions[i].GetPositionX(), SlipstreamPositions[i].GetPositionY()) < 10)
            {
                slipstreamPosition = i;
                break;
            }

        if (slipstreamPosition >= DIR_ERROR)
            return;

        // ... and send the player to the partner landing point on the other platform
        slipstreamPosition += (slipstreamPosition == DIR_WEST_TO_SOUTH || slipstreamPosition == DIR_NORTH_TO_WEST ||
            slipstreamPosition == DIR_EAST_TO_NORTH || slipstreamPosition == DIR_SOUTH_TO_EAST) ? 1 : -1;
    }

    InstanceScript* instance;
    uint8 slipstreamPosition;

    void Reset() { }

    void MoveInLineOfSight(Unit* who)
    {
        if (slipstreamPosition >= DIR_ERROR || !who)
            return;

        if (who->GetTypeId() != TYPEID_PLAYER && !who->isPet())
            return;

        if (!who->isAlive())
            return;

        // bridges are down while any Wind Lord channels his ultimate
        if (instance && instance->GetData(DATA_WEATHER_EVENT) == IN_PROGRESS)
            return;

        // already travelling - without this the player can be caught again on every movement tick
        if (who->HasAura(SPELL_SLIPSTREAM_BUFF))
            return;

        if (who->GetExactDist(me) > 5.3f)
            return;

        Position const& dest = SlipstreamPositions[slipstreamPosition];

        me->AddAura(SPELL_SLIPSTREAM_BUFF, who);
        me->AddAura(SPELL_SLIPSTREAM_PLAYER_VISUAL, who);

        // if we use the motion master only to relocate the player it will cause bugs
        if (who->GetOrientation() != dest.GetOrientation())
            who->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TURNING);

        if (who->GetTypeId() == TYPEID_PLAYER)
            me->GetMap()->PlayerRelocation(who->ToPlayer(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), dest.GetOrientation());
        else
            me->GetMap()->CreatureRelocation(who->ToCreature(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), dest.GetOrientation());

        who->GetMotionMaster()->MoveJump(dest.GetPositionX(), dest.GetPositionY(), 198.458481f, 1, 6);
    }

    void UpdateAI(uint32 const /*diff*/) { }
};

class npc_slipstream_raid : public CreatureScript
{
public:
    npc_slipstream_raid() : CreatureScript("npc_slipstream_raid") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_totfw_platform_slipstreamAI(creature);
    }
};

// ---------------------------------------------------------------------------
//  Optional: one NPC per bridge with a fixed destination (entries 470660 - 470667)
// ---------------------------------------------------------------------------
class npc_wind_bridge : public CreatureScript
{
public:
    npc_wind_bridge() : CreatureScript("npc_wind_bridge") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_wind_bridgeAI (creature);
    }

    struct npc_wind_bridgeAI : public ScriptedAI
    {
        npc_wind_bridgeAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
            creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE | UNIT_FLAG_NOT_SELECTABLE);
        }

        InstanceScript* instance;

        void Reset()
        {
        }

        void Launch(Unit* who, float x, float y, float z)
        {
            me->AddAura(SPELL_SLIPSTREAM_BUFF, who);
            me->AddAura(SPELL_SLIPSTREAM_PLAYER_VISUAL, who);
            who->GetMotionMaster()->MoveJump(x, y, z, 75.0f, 25.0f);
        }

        void MoveInLineOfSight(Unit* who)
        {
            ScriptedAI::MoveInLineOfSight(who);

            if (!who || !who->isAlive())
                return;

            if (instance && instance->GetData(DATA_WEATHER_EVENT) == IN_PROGRESS)
                return;

            if (who->GetTypeId() != TYPEID_PLAYER && !who->isPet())
                return;

            if (!who->IsWithinDistInMap(me, 10.0f) || who->HasAura(SPELL_SLIPSTREAM_BUFF))
                return;

            switch (me->GetEntry())
            {
                case NPC_WIND_BRIDGE_1: Launch(who,  -82.05f, 1019.41f, 199.49f); break;
                case NPC_WIND_BRIDGE_2: Launch(who, -263.82f,  840.92f, 199.49f); break;
                case NPC_WIND_BRIDGE_3: Launch(who,  -81.59f,  607.18f, 199.49f); break;
                case NPC_WIND_BRIDGE_4: Launch(who, -261.84f,  790.64f, 199.49f); break;
                case NPC_WIND_BRIDGE_5: Launch(who,  158.55f,  783.50f, 199.49f); break;
                case NPC_WIND_BRIDGE_6: Launch(who,  -20.90f,  606.96f, 199.49f); break;
                case NPC_WIND_BRIDGE_7: Launch(who,  -16.75f, 1022.54f, 199.49f); break;
                case NPC_WIND_BRIDGE_8: Launch(who,  157.76f,  844.96f, 199.49f); break;
            }
        }
    };
};

// ---------------------------------------------------------------------------
//  Entry 47066: bridge (DB spawn) or Al'Akir slipstream (summoned by the instance)
// ---------------------------------------------------------------------------
struct npc_totfw_idleAI : public ScriptedAI
{
    npc_totfw_idleAI(Creature* creature) : ScriptedAI(creature)
    {
        creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);   // stays selectable: the player clicks it
    }

    void Reset() { }
    void UpdateAI(uint32 const /*diff*/) { }
};

class npc_slipstream_alakir : public CreatureScript
{
public:
    npc_slipstream_alakir() : CreatureScript("npc_slipstream_alakir") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        if (creature->isSummon())
            return new npc_totfw_idleAI(creature);

        return new npc_totfw_platform_slipstreamAI(creature);
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        // the database-spawned bridges are not clickable
        if (!creature->isSummon())
            return true;

        InstanceScript* instance = creature->GetInstanceScript();
        if (!instance)
            return true;

        // the way to Al'Akir only opens once the Conclave is dead (no boss skip) ...
        if (instance->GetData(DATA_CONCLAVE_OF_WIND_EVENT) != DONE)
            return true;

        // ... and closes again while the encounter is running
        if (instance->GetData(DATA_ALAKIR_EVENT) == IN_PROGRESS)
            return true;

        player->TeleportTo(754, -111.186859f, 815.128662f, 221.018799f, 0.02332f);
        return true;
    }
};

void AddSC_throne_of_the_four_winds()
{
    new npc_slipstream_raid();
    new npc_wind_bridge();
    new npc_slipstream_alakir();
}
