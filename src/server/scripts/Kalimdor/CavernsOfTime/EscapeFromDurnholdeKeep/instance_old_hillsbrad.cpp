/*
 * Instance script - Old Hillsbrad Foothills (map 560)
 *
 * Responsibilities:
 *  - barrel diversion (5 of 15 barrels, each barrel counts once, flames are enabled per barrel)
 *  - Lieutenant Drake spawn (after the 5th barrel, also re-spawned after a server restart)
 *  - Thrall escort state machine (4 parts) with full reset on failure
 *  - Thrall cell door
 *  - persistence (barrels / Drake / escort completed)
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "InstanceScript.h"
#include "old_hillsbrad.h"
#include "Player.h"
#include <sstream>
#include <set>
#include <list>

#define MAX_ENCOUNTER      6
#define BARRELS_NEEDED     5

// Lieutenant Drake spawn point (top of the stairs, start of his patrol loop)
static const float DrakeSpawn[4] = { 2128.43f, 71.01f, 64.42f, 1.74f };

class instance_old_hillsbrad : public InstanceMapScript
{
public:
    instance_old_hillsbrad() : InstanceMapScript("instance_old_hillsbrad", 560) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_old_hillsbrad_InstanceMapScript(map);
    }

    struct instance_old_hillsbrad_InstanceMapScript : public InstanceScript
    {
        instance_old_hillsbrad_InstanceMapScript(Map* map) : InstanceScript(map) {}

        uint32 m_auiEncounter[MAX_ENCOUNTER];   // 0 barrels, 1 thrall event, 2..5 thrall parts
        uint32 mBarrelCount;
        uint32 mThrallEventCount;
        uint32 mDrakeState;
        bool   mPendingDrake;

        uint64 ThrallGUID;
        uint64 TarethaGUID;
        uint64 EpochGUID;
        uint64 DrakeGUID;
        uint64 SkarlocGUID;
        uint64 CellDoorGUID;

        std::list<uint64>  BarrelGUIDs;
        std::list<uint64>  FlameGUIDs;
        std::set<uint64>   UsedBarrels;

        void Initialize()
        {
            memset(&m_auiEncounter, 0, sizeof(m_auiEncounter));

            mBarrelCount      = 0;
            mThrallEventCount = 0;
            mDrakeState       = NOT_STARTED;
            mPendingDrake     = false;

            ThrallGUID   = 0;
            TarethaGUID  = 0;
            EpochGUID    = 0;
            DrakeGUID    = 0;
            SkarlocGUID  = 0;
            CellDoorGUID = 0;

            BarrelGUIDs.clear();
            FlameGUIDs.clear();
            UsedBarrels.clear();
        }

        Player* GetPlayerInMap()
        {
            Map::PlayerList const& players = instance->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    return player;
            return NULL;
        }

        void UpdateQuestCredit()
        {
            Map::PlayerList const& players = instance->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    player->KilledMonsterCredit(NPC_CREDIT_BARRELS, 0);
        }

        // ------------------------------------------------------------------ object tracking
        void OnCreatureCreate(Creature* creature)
        {
            switch (creature->GetEntry())
            {
                case NPC_THRALL:   ThrallGUID  = creature->GetGUID(); break;
                case NPC_TARETHA:  TarethaGUID = creature->GetGUID(); break;
                case NPC_EPOCH:    EpochGUID   = creature->GetGUID(); break;
                case NPC_DRAKE:    DrakeGUID   = creature->GetGUID(); break;
                case NPC_SKARLOC:  SkarlocGUID = creature->GetGUID(); break;
            }
        }

        void OnGameObjectCreate(GameObject* go)
        {
            switch (go->GetEntry())
            {
                case GO_BARREL:
                    BarrelGUIDs.push_back(go->GetGUID());
                    break;
                case GO_ROARING_FLAME:
                    FlameGUIDs.push_back(go->GetGUID());
                    break;
                case GO_THRALL_CELL_DOOR:
                    CellDoorGUID = go->GetGUID();
                    break;
            }
        }

        // ------------------------------------------------------------------ barrels
        void SpawnDrake(Player* player)
        {
            if (!player)
                return;

            if (DrakeGUID)
                if (Creature* drake = instance->GetCreature(DrakeGUID))
                    if (OH_IsAlive(drake))
                    {
                        mPendingDrake = false;
                        return;
                    }

            player->SummonCreature(NPC_DRAKE, DrakeSpawn[0], DrakeSpawn[1], DrakeSpawn[2], DrakeSpawn[3],
                TEMPSUMMON_MANUAL_DESPAWN, 0);
            mPendingDrake = false;
        }

        // enables the Roaring Flame objects that belong to this barrel (nearest barrel wins)
        void LightFlames(uint64 barrelGuid)
        {
            GameObject* barrel = instance->GetGameObject(barrelGuid);
            if (!barrel)
                return;

            for (std::list<uint64>::const_iterator f = FlameGUIDs.begin(); f != FlameGUIDs.end(); ++f)
            {
                GameObject* flame = instance->GetGameObject(*f);
                if (!flame)
                    continue;

                uint64 nearest = 0;
                float best = 9999.0f;
                for (std::list<uint64>::const_iterator b = BarrelGUIDs.begin(); b != BarrelGUIDs.end(); ++b)
                {
                    if (GameObject* other = instance->GetGameObject(*b))
                    {
                        float d = flame->GetDistance(other);
                        if (d < best)
                        {
                            best = d;
                            nearest = *b;
                        }
                    }
                }

                if (nearest == barrelGuid && best <= 25.0f)
                    DoRespawnGameObject(*f, HOUR);
            }
        }

        void BurnBarrel(uint64 barrelGuid)
        {
            if (m_auiEncounter[0] == DONE)
                return;

            if (barrelGuid)
            {
                if (UsedBarrels.find(barrelGuid) != UsedBarrels.end())
                    return;                         // this barrel already counted
                UsedBarrels.insert(barrelGuid);
                LightFlames(barrelGuid);
            }

            if (mBarrelCount >= BARRELS_NEEDED)
                return;

            ++mBarrelCount;
            m_auiEncounter[0] = IN_PROGRESS;
            DoUpdateWorldState(WORLD_STATE_OH, mBarrelCount);

            if (mBarrelCount >= BARRELS_NEEDED)
            {
                m_auiEncounter[0] = DONE;
                UpdateQuestCredit();
                SpawnDrake(GetPlayerInMap());
                if (!DrakeGUID)
                    mPendingDrake = true;
                SaveToDB();
            }
        }

        // ------------------------------------------------------------------ thrall event
        void ResetThrallEvent()
        {
            m_auiEncounter[1] = NOT_STARTED;
            m_auiEncounter[2] = NOT_STARTED;
            m_auiEncounter[3] = NOT_STARTED;
            m_auiEncounter[4] = NOT_STARTED;
            m_auiEncounter[5] = NOT_STARTED;

            if (CellDoorGUID)
                HandleGameObject(CellDoorGUID, false);

            // creatures that only exist for the escort
            if (EpochGUID)
                if (Creature* epoch = instance->GetCreature(EpochGUID))
                    if (OH_IsAlive(epoch))
                        epoch->DespawnOrUnsummon();
            EpochGUID = 0;

            if (SkarlocGUID)
                if (Creature* skarloc = instance->GetCreature(SkarlocGUID))
                    if (OH_IsAlive(skarloc))
                        skarloc->DespawnOrUnsummon();
            SkarlocGUID = 0;
        }

        void SetData(uint32 type, uint32 data)
        {
            switch (type)
            {
                case TYPE_BARREL_DIVERSION:
                    // legacy path (no barrel guid) - kept so old scripts still work
                    if (data == IN_PROGRESS)
                        BurnBarrel(0);
                    break;
                case TYPE_DRAKE:
                    mDrakeState = data;
                    if (data == DONE)
                        SaveToDB();
                    break;
                case TYPE_THRALL_EVENT:
                    if (data == FAIL)
                    {
                        ++mThrallEventCount;
                        ResetThrallEvent();
                    }
                    else
                    {
                        m_auiEncounter[1] = data;
                        if (data == IN_PROGRESS && CellDoorGUID)
                            HandleGameObject(CellDoorGUID, true);
                        if (data == DONE)
                            SaveToDB();
                    }
                    break;
                case TYPE_THRALL_PART1:
                    m_auiEncounter[2] = data;
                    break;
                case TYPE_THRALL_PART2:
                    m_auiEncounter[3] = data;
                    break;
                case TYPE_THRALL_PART3:
                    m_auiEncounter[4] = data;
                    break;
                case TYPE_THRALL_PART4:
                    m_auiEncounter[5] = data;
                    break;
            }
        }

        void SetData64(uint32 type, uint64 data)
        {
            if (type == DATA_BARREL_BURN)
                BurnBarrel(data);
        }

        uint32 GetData(uint32 type) const
        {
            switch (type)
            {
                case TYPE_BARREL_DIVERSION: return m_auiEncounter[0];
                case TYPE_THRALL_EVENT:     return m_auiEncounter[1];
                case TYPE_THRALL_PART1:     return m_auiEncounter[2];
                case TYPE_THRALL_PART2:     return m_auiEncounter[3];
                case TYPE_THRALL_PART3:     return m_auiEncounter[4];
                case TYPE_THRALL_PART4:     return m_auiEncounter[5];
                case TYPE_DRAKE:            return mDrakeState;
            }
            return 0;
        }

        uint64 GetData64(uint32 type) const
        {
            switch (type)
            {
                case DATA_THRALL:  return ThrallGUID;
                case DATA_TARETHA: return TarethaGUID;
                case DATA_EPOCH:   return EpochGUID;
                case DATA_DRAKE:   return DrakeGUID;
                case DATA_SKARLOC: return SkarlocGUID;
            }
            return 0;
        }

        void Update(uint32 /*diff*/)
        {
            if (mPendingDrake)
                if (Player* player = GetPlayerInMap())
                    SpawnDrake(player);
        }

        // ------------------------------------------------------------------ persistence
        std::string GetSaveData()
        {
            OUT_SAVE_INST_DATA;

            std::ostringstream saveStream;
            saveStream << "O H "
                       << (m_auiEncounter[0] == DONE ? 1 : 0) << ' '
                       << (mDrakeState == DONE ? 1 : 0) << ' '
                       << (m_auiEncounter[1] == DONE ? 1 : 0);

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

            char head1, head2;
            uint32 barrels, drake, thrall;
            std::istringstream loadStream(in);
            loadStream >> head1 >> head2 >> barrels >> drake >> thrall;

            if (head1 == 'O' && head2 == 'H')
            {
                if (barrels)
                {
                    m_auiEncounter[0] = DONE;
                    mBarrelCount = BARRELS_NEEDED;
                }
                if (drake)
                    mDrakeState = DONE;
                else if (barrels)
                    mPendingDrake = true;           // barrels done, Drake still alive -> respawn him

                if (thrall)
                {
                    m_auiEncounter[1] = DONE;
                    m_auiEncounter[2] = DONE;
                    m_auiEncounter[3] = DONE;
                    m_auiEncounter[4] = DONE;
                    m_auiEncounter[5] = DONE;
                }
            }
            else
                OUT_LOAD_INST_DATA_FAIL;

            OUT_LOAD_INST_DATA_COMPLETE;
        }
    };
};

void AddSC_instance_old_hillsbrad()
{
    new instance_old_hillsbrad();
}
