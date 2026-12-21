#include "ScriptPCH.h"
#include "hour_of_twilight.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "InstanceScript.h"
#include "Spell.h"
#include "GameObjectAI.h"
#include "Chat.h"
#include "Group.h"

/* Hour of Twilight - instance script (rewrite)
   Bosses: Arcurion -> Asira Dawnslayer -> Archbishop Benedictus
   Fixes vs old version:
   - unique data ids (old Data/Data64 enums collided, Arcurion wrote into Asira's slot)
   - Thrall escort stage saved/loaded
   - Eclipse achievement counter (10 Twilight Sparks)
   - encounter reset on wipe is handled by the bosses (state returns to NOT_STARTED)
   - ice wall / doors are driven by encounter state
*/

enum InstanceTeleporter
{
    START_TELEPORT      = 1,
    ARCURION_TELEPORT   = 2,
    ASIRA_TELEPORT      = 3,
    ARCHBISHOP_TELEPORT = 4
};

class instance_hour_of_twilight : public InstanceMapScript
{
public:
    instance_hour_of_twilight() : InstanceMapScript("instance_hour_of_twilight", HOT_MAP_ID) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_hour_of_twilight_InstanceMapScript(map);
    }

    struct instance_hour_of_twilight_InstanceMapScript : public InstanceScript
    {
        instance_hour_of_twilight_InstanceMapScript(InstanceMap* map) : InstanceScript(map) { }

        uint32 uiEncounter[MAX_ENCOUNTER];
        uint32 uiEscortStage;
        uint32 uiSparks;
        uint32 uiTeam;

        uint64 uiAsira;
        uint64 uiArcurion;
        uint64 uiArchbishop;
        uint64 uiThrall;
        uint64 uiIceWall;

        void Initialize()
        {
            SetBossNumber(MAX_ENCOUNTER);
            uiAsira = 0;
            uiArcurion = 0;
            uiArchbishop = 0;
            uiThrall = 0;
            uiIceWall = 0;
            uiTeam = 0;
            uiSparks = 0;
            uiEscortStage = ESCORT_INTRO;

            for (uint8 i = 0; i < MAX_ENCOUNTER; ++i)
                uiEncounter[i] = NOT_STARTED;
        }

        bool IsEncounterInProgress() const
        {
            for (uint8 i = 0; i < MAX_ENCOUNTER; ++i)
                if (uiEncounter[i] == IN_PROGRESS)
                    return true;
            return false;
        }

        void OnPlayerEnter(Player* player)
        {
            if (!uiTeam)
                uiTeam = player->GetTeam();
        }

        void OnCreatureCreate(Creature* creature)
        {
            switch (creature->GetEntry())
            {
                case BOSS_ARCURION:   uiArcurion   = creature->GetGUID(); break;
                case BOSS_ASIRA:      uiAsira      = creature->GetGUID(); break;
                case BOSS_ARCHBISHOP: uiArchbishop = creature->GetGUID(); break;
                case NPC_THRALL_ENTRY:
                case NPC_THRALL_ARCURION:
                case NPC_THRALL_ASIRA:
                case NPC_THRALL:
                case NPC_THRALL_END:
                    // Only the variant belonging to the current stage is kept as "the" Thrall.
                    // The SQL spawns exactly one variant per stage (phased by script), so last one wins.
                    uiThrall = creature->GetGUID();
                    break;
                default:
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* go)
        {
            switch (go->GetEntry())
            {
                case GO_ICEWALL_DOOR:
                    // The DB spawn of this wall is at the dungeon start. Arcurion's exit wall is summoned by
                    // the boss script itself, so the instance only remembers the guid and never locks it.
                    uiIceWall = go->GetGUID();
                    break;
                default:
                    break;
            }
        }

        // must be const: the base is ZoneScript::GetData64(uint32) const (the old lowercase getData64 never overrode it)
        uint64 GetData64(uint32 identifier) const
        {
            switch (identifier)
            {
                case DATA_ARCURION:   return uiArcurion;
                case DATA_ASIRA:      return uiAsira;
                case DATA_ARCHBISHOP: return uiArchbishop;
                case DATA_THRALL:     return uiThrall;
                case DATA_ICE_WALL:   return uiIceWall;
                default:              return 0;
            }
        }

        void SetData(uint32 type, uint32 data)
        {
            switch (type)
            {
                case DATA_ARCURION_EVENT:
                case DATA_ASIRA_EVENT:
                case DATA_ARCHBISHOP_EVENT:
                    uiEncounter[type] = data;
                    if (data <= SPECIAL)
                    {
                        if (GetBossState(type) == TO_BE_DECIDED)
                            SetBossState(type, NOT_STARTED);
                        SetBossState(type, EncounterState(data));
                    }
                    if (data == DONE)
                    {
                        // advance the escort stage (never backwards) so Thrall offers the next leg
                        uint32 newStage = (type == DATA_ARCURION_EVENT) ? ESCORT_ARCURION_DONE
                                        : (type == DATA_ASIRA_EVENT)    ? ESCORT_ASIRA_DONE
                                                                        : ESCORT_BENEDICTUS_DONE;
                        if (uiEscortStage < newStage)
                            uiEscortStage = newStage;
                    }
                    break;
                case DATA_ESCORT_STAGE:
                    uiEscortStage = data;
                    break;
                case DATA_TWILIGHT_SPARKS:
                    uiSparks = data;
                    break;
                case DATA_TEAM_IN_INSTANCE:
                    uiTeam = data;
                    break;
                default:
                    return;
            }

            if (data == DONE || type == DATA_ESCORT_STAGE)
                SaveToDB();
        }

        uint32 GetData(uint32 type) const
        {
            switch (type)
            {
                case DATA_ARCURION_EVENT:
                case DATA_ASIRA_EVENT:
                case DATA_ARCHBISHOP_EVENT: return uiEncounter[type];
                case DATA_ESCORT_STAGE:     return uiEscortStage;
                case DATA_TWILIGHT_SPARKS:  return uiSparks;
                case DATA_TEAM_IN_INSTANCE: return uiTeam;
                default:                    return 0;
            }
        }

        std::string GetSaveData()
        {
            OUT_SAVE_INST_DATA;

            std::ostringstream saveStream;
            saveStream << "H T " << uiEncounter[0] << " " << uiEncounter[1] << " " << uiEncounter[2]
                       << " " << uiEscortStage;

            OUT_SAVE_INST_DATA_COMPLETE;
            return saveStream.str();
        }

        void Load(const char* in)
        {
            if (!in)
            {
                OUT_LOAD_INST_DATA_FAIL;
                return;
            }

            OUT_LOAD_INST_DATA(in);

            char dataHead1, dataHead2;
            uint32 data0, data1, data2, stage;

            std::istringstream loadStream(in);
            loadStream >> dataHead1 >> dataHead2 >> data0 >> data1 >> data2 >> stage;

            if (dataHead1 == 'H' && dataHead2 == 'T')
            {
                uiEncounter[0] = data0;
                uiEncounter[1] = data1;
                uiEncounter[2] = data2;
                uiEscortStage  = stage ? stage : ESCORT_INTRO;

                // transient "walking" stages fall back to the previous waiting stage
                if (uiEscortStage == ESCORT_TO_ARCURION)        uiEscortStage = ESCORT_INTRO;
                else if (uiEscortStage == ESCORT_TO_ASIRA)      uiEscortStage = ESCORT_ARCURION_DONE;
                else if (uiEscortStage == ESCORT_TO_BENEDICTUS) uiEscortStage = ESCORT_AT_BENEDICTUS_START;

                // boss state always wins over the stored stage
                if (uiEncounter[DATA_ARCHBISHOP_EVENT] == DONE)      uiEscortStage = ESCORT_BENEDICTUS_DONE;
                else if (uiEncounter[DATA_ASIRA_EVENT] == DONE && uiEscortStage < ESCORT_ASIRA_DONE)     uiEscortStage = ESCORT_ASIRA_DONE;
                else if (uiEncounter[DATA_ARCURION_EVENT] == DONE && uiEscortStage < ESCORT_ARCURION_DONE) uiEscortStage = ESCORT_ARCURION_DONE;

                for (uint8 i = 0; i < MAX_ENCOUNTER; ++i)
                {
                    if (uiEncounter[i] == IN_PROGRESS)
                        uiEncounter[i] = NOT_STARTED;
                    if (uiEncounter[i] <= SPECIAL)
                        SetBossState(i, EncounterState(uiEncounter[i]));
                }
            }
            else
                OUT_LOAD_INST_DATA_FAIL;

            OUT_LOAD_INST_DATA_COMPLETE;
        }
    };
};

/* Time Transit Device (teleporter) */
class Hourtwilight_teleport : public GameObjectScript
{
public:
    Hourtwilight_teleport() : GameObjectScript("Hourtwilight_teleport") { }

    struct Hourtwilight_teleportAI : public GameObjectAI
    {
        Hourtwilight_teleportAI(GameObject* go) : GameObjectAI(go) { }

        bool GossipHello(Player* player)
        {
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Teleport to Start", GOSSIP_SENDER_MAIN, START_TELEPORT);

            if (InstanceScript* instance = go->GetInstanceScript())
            {
                if (instance->GetData(DATA_ARCURION_EVENT) == DONE)
                    player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Teleport to Asira Dawnslayer", GOSSIP_SENDER_MAIN, ASIRA_TELEPORT);
                if (instance->GetData(DATA_ASIRA_EVENT) == DONE)
                    player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Teleport to Archbishop Benedictus", GOSSIP_SENDER_MAIN, ARCHBISHOP_TELEPORT);
            }
            player->SEND_GOSSIP_MENU(player->GetGossipTextId(go), go->GetGUID());
            return true;
        }

        void UpdateAI(uint32 /*diff*/) { }
    };

    bool OnGossipSelect(Player* player, GameObject* /*go*/, uint32 /*sender*/, uint32 action)
    {
        if (!player->getAttackers().empty())
            return false;

        switch (action)
        {
            case START_TELEPORT:
                player->TeleportTo(HOT_MAP_ID, 4927.211f, 320.534f, 102.37f, 4.79f);
                break;
            case ASIRA_TELEPORT:
                player->TeleportTo(HOT_MAP_ID, 4318.0f, 572.2f, -6.5f, 3.14f);   // next to the device at 4325.47 572.21 -6.69
                break;
            case ARCHBISHOP_TELEPORT:
                player->TeleportTo(HOT_MAP_ID, 3932.045f, 303.857f, 12.63f, 3.16f);
                break;
            default:
                return false;
        }
        player->CLOSE_GOSSIP_MENU();
        return true;
    }

    GameObjectAI* GetAI(GameObject* go) const
    {
        return new Hourtwilight_teleportAI(go);
    }
};

/* ---------------------------------------------------------------------------
   Entrance check (areatrigger 7154, "Hour of Twilight (Entrance)").
   Heroic needs ENTRY_ACHIEVEMENT (the value that used to live in access_requirement.completed_achievement).
   - A player who lacks it is told BEFORE being teleported, with an achievement link + on-screen message.
   - Staff accounts (GM level 1 and up) always pass, with or without '.gm on'.
   The SQL sets access_requirement.completed_achievement = 0 so the core no longer blocks staff silently.
   --------------------------------------------------------------------------- */
enum HoTEntry
{
    ENTRY_ACHIEVEMENT = 6118
};

class at_hot_entrance : public AreaTriggerScript
{
public:
    at_hot_entrance() : AreaTriggerScript("at_hot_entrance") { }

    bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/)
    {
        if (!player || !player->GetSession())
            return false;

        // staff bypass
        if (player->GetSession()->GetSecurity() > SEC_PLAYER)
            return false;

        Difficulty diff = player->GetDungeonDifficulty();
        if (Group* group = player->GetGroup())
            diff = group->GetDungeonDifficulty();

        if (diff != DUNGEON_DIFFICULTY_HEROIC)
            return false;                       // Normal: nothing extra required

        if (player->HasAchieved(ENTRY_ACHIEVEMENT))
            return false;                       // allowed

        player->GetSession()->SendAreaTriggerMessage("Hour of Twilight (Heroic): required achievement %u is missing.", uint32(ENTRY_ACHIEVEMENT));
        ChatHandler(player->GetSession()).PSendSysMessage(
            "|cffff0000[Hour of Twilight]|r Heroic entry requires the achievement "
            "|cffffd000|Hachievement:%u:0:0:0:0:0:0:0:0:0|h[Achievement %u]|h|r. "
            "Complete the preceding Caverns of Time dungeon on Heroic first (hover the link for its name).",
            uint32(ENTRY_ACHIEVEMENT), uint32(ENTRY_ACHIEVEMENT));
        return true;                            // handled: no teleport
    }
};

void AddSC_instance_hour_of_twilight()
{
    new instance_hour_of_twilight();
    new Hourtwilight_teleport();
    new at_hot_entrance();
}
