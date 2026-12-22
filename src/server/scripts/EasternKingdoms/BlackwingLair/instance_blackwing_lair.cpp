/*
 * Blackwing Lair instance state and persistence.
 */

#include "ScriptPCH.h"
#include "blackwing_lair.h"
#include "GameObject.h"
#include <set>
#include <vector>

// Door entries and encounter links verified against the BWL gameobject templates.
static DoorData const doorData[] =
{
    { 176964, DATA_RAZORGORE,   DOOR_TYPE_ROOM, 0 },
    { 176965, DATA_RAZORGORE,   DOOR_TYPE_PASSAGE, 0 },
    { 175946, DATA_RAZORGORE,   DOOR_TYPE_PASSAGE, 0 },
    { 179364, DATA_VAELASTRASZ, DOOR_TYPE_PASSAGE, 0 },
    { 175185, DATA_VAELASTRASZ, DOOR_TYPE_PASSAGE, 0 },
    { 179365, DATA_BROODLORD,   DOOR_TYPE_PASSAGE, 0 },
    { 179115, DATA_FIREMAW,     DOOR_TYPE_ROOM, 0 },
    { 179115, DATA_EBONROC,     DOOR_TYPE_ROOM, 0 },
    { 179115, DATA_FLAMEGOR,    DOOR_TYPE_ROOM, 0 },
    { 179117, DATA_CHROMAGGUS,  DOOR_TYPE_PASSAGE, 0 },
    { 176966, DATA_NEFARIAN,    DOOR_TYPE_ROOM, 0 },
    { 0, 0, DOOR_TYPE_ROOM, 0 }
};

class instance_blackwing_lair : public InstanceMapScript
{
public:
    instance_blackwing_lair() : InstanceMapScript("instance_blackwing_lair", 469) { }

    struct instance_blackwing_lair_InstanceMapScript : public InstanceScript
    {
        instance_blackwing_lair_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetBossNumber(MAX_BWL_ENCOUNTERS);
            LoadDoorData(doorData);
            EggGuids.clear();
            DestroyedEggGuids.clear();
            SuppressionDeviceGuids.clear();
        }


        void OnGameObjectCreate(GameObject* go)
        {
            if (!go)
                return;

            InstanceScript::OnGameObjectCreate(go);
            AddDoor(go, true);

            if (go->GetEntry() == 177807)
                EggGuids.insert(go->GetGUID());

            if (go->GetEntry() == 179784)
            {
                SuppressionDeviceGuids.push_back(go->GetGUID());
                if (GetBossState(DATA_BROODLORD) == DONE)
                    go->SetPhaseMask(2, true);
            }
        }

        void OnGameObjectRemove(GameObject* go)
        {
            if (!go)
                return;

            InstanceScript::OnGameObjectRemove(go);
            AddDoor(go, false);

            if (go->GetEntry() == 179784)
                for (std::vector<uint64>::iterator itr = SuppressionDeviceGuids.begin(); itr != SuppressionDeviceGuids.end(); ++itr)
                    if (*itr == go->GetGUID())
                    {
                        SuppressionDeviceGuids.erase(itr);
                        break;
                    }
        }

        bool CheckRequiredBosses(uint32 bossId, Player const* /*player*/ = NULL) const
        {
            switch (bossId)
            {
                case DATA_VAELASTRASZ:
                    return GetBossState(DATA_RAZORGORE) == DONE;

                case DATA_BROODLORD:
                    return GetBossState(DATA_VAELASTRASZ) == DONE;

                case DATA_FIREMAW:
                case DATA_EBONROC:
                case DATA_FLAMEGOR:
                    return GetBossState(DATA_BROODLORD) == DONE;

                case DATA_CHROMAGGUS:
                    return GetBossState(DATA_FIREMAW) == DONE &&
                           GetBossState(DATA_EBONROC) == DONE &&
                           GetBossState(DATA_FLAMEGOR) == DONE;

                case DATA_NEFARIAN:
                    return GetBossState(DATA_CHROMAGGUS) == DONE;

                default:
                    return true;
            }
        }

        uint32 GetData(uint32 type) const
        {
            if (type == DATA_EGGS_TOTAL)
                return uint32(EggGuids.size());
            if (type == DATA_EGGS_DESTROYED)
                return uint32(DestroyedEggGuids.size());
            return 0;
        }

        void SetData64(uint32 type, uint64 value)
        {
            if (type == DATA_EGG_DESTROYED && EggGuids.find(value) != EggGuids.end())
                DestroyedEggGuids.insert(value);
        }

        bool SetBossState(uint32 bossId, EncounterState state)
        {
            if (!InstanceScript::SetBossState(bossId, state))
                return false;

            if (bossId == DATA_RAZORGORE && (state == FAIL || state == NOT_STARTED))
                DestroyedEggGuids.clear();

            // Disable all Broodlord gauntlet suppression traps after the
            // encounter is completed; also handled in OnGameObjectCreate
            // for a completed instance loaded from the database.
            if (bossId == DATA_BROODLORD && state == DONE)
                for (std::vector<uint64>::const_iterator itr = SuppressionDeviceGuids.begin(); itr != SuppressionDeviceGuids.end(); ++itr)
                    if (GameObject* device = instance->GetGameObject(*itr))
                        device->SetPhaseMask(2, true);

            return true;
        }

        std::string GetSaveData()
        {
            std::ostringstream saveStream;
            saveStream << "B W" << GetBossSaveData();
            return saveStream.str();
        }

        void Load(const char* data)
        {
            if (!data)
                return;

            char dataHead1, dataHead2;
            std::istringstream loadStream(data);
            loadStream >> dataHead1 >> dataHead2;

            if (dataHead1 != 'B' || dataHead2 != 'W')
                return;

            for (uint32 i = 0; i < MAX_BWL_ENCOUNTERS; ++i)
            {
                uint32 state;
                if (!(loadStream >> state))
                    return;

                if (state == IN_PROGRESS || state > SPECIAL)
                    state = NOT_STARTED;

                SetBossState(i, EncounterState(state));
            }
        }
        private:
            std::set<uint64> EggGuids;
            std::set<uint64> DestroyedEggGuids;
            std::vector<uint64> SuppressionDeviceGuids;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_blackwing_lair_InstanceMapScript(map);
    }
};

void AddSC_instance_blackwing_lair()
{
    new instance_blackwing_lair();
}
