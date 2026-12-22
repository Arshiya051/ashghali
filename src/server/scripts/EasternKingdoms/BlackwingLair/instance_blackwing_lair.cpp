/*
 * Blackwing Lair instance state and persistence.
 */

#include "ScriptPCH.h"
#include "blackwing_lair.h"

class instance_blackwing_lair : public InstanceMapScript
{
public:
    instance_blackwing_lair() : InstanceMapScript("instance_blackwing_lair", 469) { }

    struct instance_blackwing_lair_InstanceMapScript : public InstanceScript
    {
        instance_blackwing_lair_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetBossNumber(MAX_BWL_ENCOUNTERS);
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
