/*
 * Firelands instance script (map 720)
 *
 * Fixes compared to the old version:
 *  - boss states are stored by a fixed index, so GetData()/SetData() can no longer read
 *    outside of the array (DATA_RAGNAROS = 8 used to index a 7 element array) and always
 *    return the state of the boss that was asked for
 *  - the save string now stores the real boss states (it used GetBossSaveData(), which was
 *    empty because no boss infrastructure was set up) and Load() no longer reads garbage
 *  - a boss that is DONE can no longer be reset or overwritten by an add (the Shannox dogs
 *    used to flip the whole encounter to DONE / NOT_STARTED)
 *  - the Eternal Ember / Seething Cinder hook for the legendary questline runs exactly once
 *    per boss kill
 *  - the Beth'tilac / Baleroc doors are driven from here and restored after a restart
 */

#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "InstanceScript.h"
#include "ScriptedCreature.h"
#include "Map.h"
#include "PoolMgr.h"
#include "AccountMgr.h"
#include "firelands.h"
#include "ScriptPCH.h"

#define ENCOUNTERS 7

class instance_firelands: public InstanceMapScript
{
    public:
        instance_firelands() :
                InstanceMapScript("instance_firelands", 720)
        {
        }

        InstanceScript* GetInstanceScript(InstanceMap* map) const
        {
            return new instance_firelands_InstanceMapScript(map);
        }

        struct instance_firelands_InstanceMapScript: public InstanceScript
        {
                instance_firelands_InstanceMapScript(InstanceMap* map) :
                        InstanceScript(map)
                {
                    Initialize();
                }

                uint32 uiEncounter[ENCOUNTERS];

                // Creatures
                uint64 uiShannox;
                uint64 uiRhyolith;
                uint64 uiBethtilac;
                uint64 uiAlysrazor;
                uint64 uiBaloroc;
                uint64 uiMajordomus;
                uint64 uiRagnarosCata;
                uint64 uiRageface;
                uint64 uiRiplimb;
                uint64 uiShannoxSpear;
                uint64 uiLeftLeg;
                uint64 uiRightLeg;

                // Gobs
                uint64 BethtilacDoorGUID;
                uint64 BalorocDoorGUID;
                uint64 AlysrazorVolcanoGUID;
                uint64 SulfuronWallGUID;
                uint64 RagnarosPlatformGUID;

                // Encounter order used for the uiEncounter[] array / the save string
                enum EncounterIndex
                {
                    IDX_BETHTILAC = 0,
                    IDX_RHYOLITH,
                    IDX_ALYSRAZOR,
                    IDX_SHANNOX,
                    IDX_BALOROC,
                    IDX_MAJORDOMUS,
                    IDX_RAGNAROS,
                    IDX_NONE = 0xFF
                };

                static uint8 GetIndex(uint32 type)
                {
                    switch (type)
                    {
                        case DATA_BETHTILAC:        return IDX_BETHTILAC;
                        case DATA_LORD_RHYOLITH:    return IDX_RHYOLITH;
                        case DATA_ALYSRAZAR:        return IDX_ALYSRAZOR;
                        case DATA_SHANNOX:          return IDX_SHANNOX;
                        case DATA_BALOROC:          return IDX_BALOROC;
                        case DATA_MAJORDOMUS:       return IDX_MAJORDOMUS;
                        case DATA_RAGNAROS:         return IDX_RAGNAROS;
                        default:                    return IDX_NONE;
                    }
                }

                void Initialize()
                {
                    for (uint8 i = 0; i < ENCOUNTERS; ++i)
                        uiEncounter[i] = NOT_STARTED;

                    uiShannox = 0;
                    uiRhyolith = 0;
                    uiBethtilac = 0;
                    uiAlysrazor = 0;
                    uiBaloroc = 0;
                    uiMajordomus = 0;
                    uiRagnarosCata = 0;
                    uiRageface = 0;
                    uiRiplimb = 0;
                    uiShannoxSpear = 0;
                    uiLeftLeg = 0;
                    uiRightLeg = 0;
                    BethtilacDoorGUID = 0;
                    BalorocDoorGUID = 0;
                    AlysrazorVolcanoGUID = 0;
                    SulfuronWallGUID = 0;
                    RagnarosPlatformGUID = 0;
                }

                bool IsEncounterInProgress() const
                {
                    for (uint8 i = 0; i < ENCOUNTERS; ++i)
                        if (uiEncounter[i] == IN_PROGRESS)
                            return true;

                    return false;
                }

                void OnGameObjectCreate(GameObject* go)
                {
                    switch (go->GetEntry())
                    {
                        case GOB_DOOR_BETHILAC:
                            BethtilacDoorGUID = go->GetGUID();
                            // closed only while the encounter is running
                            HandleGameObject(BethtilacDoorGUID, uiEncounter[IDX_BETHTILAC] != IN_PROGRESS, go);
                            break;

                        case GOB_DOOR_BALOROC:
                            BalorocDoorGUID = go->GetGUID();
                            // the way to Baleroc is open once Shannox is dead
                            HandleGameObject(BalorocDoorGUID, uiEncounter[IDX_SHANNOX] == DONE, go);
                            break;

                        case GOB_VOLCANO_ALYS:
                            AlysrazorVolcanoGUID = go->GetGUID();
                            break;

                        case GOB_WALL_SULFURON:
                            SulfuronWallGUID = go->GetGUID();
                            // the way to Ragnaros is open once Majordomo Staghelm is dead
                            HandleGameObject(SulfuronWallGUID, uiEncounter[IDX_MAJORDOMUS] == DONE, go);
                            break;

                        case GOB_PLATFORM_RAGN:
                            RagnarosPlatformGUID = go->GetGUID();
                            break;
                    }
                }

                void OnCreatureCreate(Creature* creature)
                {
                    switch (creature->GetEntry())
                    {
                        case NPC_SHANNOX:
                            uiShannox = creature->GetGUID();
                            break;
                        case NPC_RHYOLITH:
                            uiRhyolith = creature->GetGUID();
                            break;
                        case NPC_BETHTILAC:
                            uiBethtilac = creature->GetGUID();
                            break;
                        case NPC_ALYSRAZOR:
                            uiAlysrazor = creature->GetGUID();
                            break;
                        case NPC_BALOROC:
                            uiBaloroc = creature->GetGUID();
                            break;
                        case NPC_MAJORDOMUS:
                            uiMajordomus = creature->GetGUID();
                            break;
                        case NPC_RAGNAROS_CATA:
                            uiRagnarosCata = creature->GetGUID();
                            break;
                        case NPC_RAGEFACE:
                            uiRageface = creature->GetGUID();
                            break;
                        case NPC_RIPLIMB:
                            uiRiplimb = creature->GetGUID();
                            break;
                        case NPC_SHANNOX_SPEAR:
                            uiShannoxSpear = creature->GetGUID();
                            break;
                        case NPC_LEFT_LEG:
                            uiLeftLeg = creature->GetGUID();
                            break;
                        case NPC_RIGHT_LEG:
                            uiRightLeg = creature->GetGUID();
                            break;
                        case NPC_SMOULDERING_HATCHLING:
                            creature->m_Events.AddEvent(new DelayedAttackStartEvent(creature),
                                    creature->m_Events.CalculateTime(500));
                            break;
                    }
                }

                uint64 GetData64(uint32 identifier) const
                {
                    switch (identifier)
                    {
                        case DATA_SHANNOX:
                            return uiShannox;
                        case DATA_LORD_RHYOLITH:
                            return uiRhyolith;
                        case DATA_BETHTILAC:
                            return uiBethtilac;
                        case DATA_ALYSRAZAR:
                            return uiAlysrazor;
                        case DATA_BALOROC:
                            return uiBaloroc;
                        case DATA_MAJORDOMUS:
                            return uiMajordomus;
                        case DATA_RAGNAROS:
                            return uiRagnarosCata;
                        case DATA_LEFT_LEG:
                            return uiLeftLeg;
                        case DATA_RIGHT_LEG:
                            return uiRightLeg;

                        // Npc's
                        case DATA_RAGEFACE:
                            return uiRageface;
                        case DATA_RIPLIMB:
                            return uiRiplimb;
                        case DATA_SHANNOX_SPEAR:
                            return uiShannoxSpear;

                        // Go's
                        case DATA_BETHTILAC_DOOR:
                            return BethtilacDoorGUID;
                        case DATA_BALOROC_DOOR:
                            return BalorocDoorGUID;
                        case DATA_ALYSRAZOR_VOLCANO:
                            return AlysrazorVolcanoGUID;
                        case DATA_SULFURON_DOOR:
                            return SulfuronWallGUID;
                        case DATA_RAGNAROS_PLATFORM:
                            return RagnarosPlatformGUID;

                        default:
                            break;
                    }

                    return 0;
                }

                void SetData(uint32 type, uint32 data)
                {
                    uint8 idx = GetIndex(type);
                    if (idx == IDX_NONE)
                        return;

                    uint32 old = uiEncounter[idx];

                    // A finished boss stays finished (adds and late resets must not reopen the encounter)
                    if (old == DONE)
                        return;

                    if (old == data)
                        return;

                    uiEncounter[idx] = data;

                    switch (idx)
                    {
                        case IDX_BETHTILAC:
                            HandleGameObject(BethtilacDoorGUID, data != IN_PROGRESS);
                            break;
                        case IDX_SHANNOX:
                            if (data == DONE)
                                HandleGameObject(BalorocDoorGUID, true);
                            break;
                        case IDX_MAJORDOMUS:
                            if (data == DONE)
                                HandleGameObject(SulfuronWallGUID, true);
                            break;
                        default:
                            break;
                    }

                    if (data == DONE)
                    {
                        // Legendary questline: Eternal Embers / Seething Cinders (all bosses except Ragnaros)
                        if (idx != IDX_RAGNAROS)
                            FirelandsLegendaryBossKilled(instance);

                        SaveToDB();
                    }
                }

                uint32 GetData(uint32 type) const
                {
                    uint8 idx = GetIndex(type);
                    if (idx == IDX_NONE)
                        return 0;

                    return uiEncounter[idx];
                }

                std::string GetSaveData()
                {
                    OUT_SAVE_INST_DATA;

                    std::ostringstream saveStream;
                    saveStream << "F L";
                    for (uint8 i = 0; i < ENCOUNTERS; ++i)
                        saveStream << " " << uiEncounter[i];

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

                    std::istringstream loadStream(in);
                    loadStream >> dataHead1 >> dataHead2;

                    if (dataHead1 == 'F' && dataHead2 == 'L')
                    {
                        for (uint8 i = 0; i < ENCOUNTERS; ++i)
                        {
                            uint32 tmpState = NOT_STARTED;
                            if (!(loadStream >> tmpState))
                                tmpState = NOT_STARTED;

                            // only a finished boss survives a restart
                            if (tmpState != DONE)
                                tmpState = NOT_STARTED;

                            uiEncounter[i] = tmpState;
                        }
                    }
                    else
                        OUT_LOAD_INST_DATA_FAIL;

                    OUT_LOAD_INST_DATA_COMPLETE;
                }
        };
};

void AddSC_instance_firelands()
{
    new instance_firelands();
}
