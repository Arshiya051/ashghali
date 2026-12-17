 /*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
 * Copyright (C) 2006-2009 ScriptDev2 <https://scriptdev2.svn.sourceforge.net/>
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


#include "ScriptPCH.h"
#include "throne_of_the_four_winds.h"

#define ENCOUNTERS 2

enum InstanceEnums
{
    // Spells
    SPELL_SLIPSTREAM_BUFF               = 87740,
    SPELL_SLIPSTREAM_PLAYER_VISUAL      = 85063,
    SPELL_RELENTLESS_STORM_VISUAL       = 89428,
    SPELL_STAY_CHILL_ACHIEVEMENT_CREDIT = 94119,
    SPELL_WIND_CHILL_10                 = 84645,
    SPELL_WIND_CHILL_25                 = 93123,
    SPELL_WIND_CHILL_10H                = 93124,
    SPELL_WIND_CHILL_25H                = 93125,
};

Position const GoBackPositions[8] =
{
    {-16, 1021, 205, 0},
    {-80, 1021, 205, 0},
    {-256, 850, 205, 0},
    {-256, 785, 205, 0},
    {-83, 610, 205, 0},
    {-18, 610, 205, 0},
    {156, 780, 205, 0},
    {156, 850, 205, 0},
};

Position const AlakirSlipstreamPositions[4] =
{
    {-51.0972f, 576.807f, 200.7063f, 1.553343f},
    {-287.604f, 816.51f, 200.7063f, 0.0f},
    {188.823f, 813.54f, 200.7063f, 3.124139f},
    {-47.9531f, 1053.3f, 200.7063f, 4.694936f},
};

class instance_throne_of_the_four_winds : public InstanceMapScript
{
public:
    instance_throne_of_the_four_winds() : InstanceMapScript("instance_throne_of_the_four_winds", 754) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_throne_of_the_four_winds_InstanceMapScript(map);
    }

    struct instance_throne_of_the_four_winds_InstanceMapScript: public InstanceScript
    {
        instance_throne_of_the_four_winds_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
            SetBossNumber(MAX_BOSSES);
        }

        uint32 Encounter[ENCOUNTERS];

        uint64 uiAnshal;
        uint64 uiNezir;
        uint64 uiRohash;

        uint64 uiAlakir;

        uint64 AnshalPlatform;
        uint64 NezirPlatform;
        uint64 RohashPlatform;
        uint64 SkyWallRaid;
        uint64 SkyWallWind;
        uint64 HeartOfWindGUID;

        uint8 GatheringStrength;
        uint32 GatherWindowTimer;       // shared 60 s window, started by the FIRST lord that reaches 1 HP
        uint8 WeatherData;
        uint8 AlakirFlightData;
        bool SlipstreamsSummoned;
        uint8 UltimateCount;            // Wind Lords that are channelling their ultimate right now
        bool SlipstreamsPending;        // the Al'Akir slipstreams are summoned from Update(), never while a grid is loading
        uint32 SlipstreamTimer;

        void Initialize()
        {
            for (uint8 i = 0; i < ENCOUNTERS; ++i)
                Encounter[i] = NOT_STARTED;

            uiAnshal = 0;
            uiNezir = 0;
            uiRohash = 0;
            uiAlakir = 0;
            GatheringStrength = 0;
            GatherWindowTimer = 0;
            WeatherData = 0;
            AlakirFlightData = 0;
            SlipstreamsSummoned = false;
            UltimateCount = 0;
            SlipstreamsPending = false;
            SlipstreamTimer = 0;

            AnshalPlatform = NezirPlatform = RohashPlatform = 0;
            SkyWallRaid = SkyWallWind = HeartOfWindGUID = 0;
        }

        void Update(uint32 diff)
        {
            // Conclave of Wind: the first Wind Lord that drops to 1 HP opens a 60 s window. The other two
            // lords have to reach 1 HP inside it. If they do, all three die together (SetData below).
            // If the window runs out, every lord that is gathering returns at full health.
            if (GatherWindowTimer)
            {
                if (GatherWindowTimer <= diff)
                {
                    GatherWindowTimer = 0;
                    if (Encounter[0] == IN_PROGRESS)
                    {
                        uint64 guids[3] = { uiAnshal, uiNezir, uiRohash };
                        for (uint8 i = 0; i < 3; ++i)
                            if (Creature* lord = instance->GetCreature(guids[i]))
                                if (lord->isAlive() && lord->AI())
                                    lord->AI()->DoAction(ACTION_END_GATHER_STRENGTH);
                    }
                }
                else
                    GatherWindowTimer -= diff;
            }

            // Summoning inside OnCreatureCreate() happens while the grid is still being loaded, which can
            // crash / corrupt the cell, so a reload after the Conclave kill only sets a flag.
            if (SlipstreamsPending)
            {
                if (SlipstreamTimer <= diff)
                {
                    SlipstreamsPending = false;
                    SummonSplistreamAlakir();
                }
                else
                    SlipstreamTimer -= diff;
            }
        }


        void OnPlayerEnter(Player* player)
        {
            if (GetData(DATA_ALAKIR_EVENT) == DONE)
            {
                // fly buff on kill Al'akir
                player->CastSpell(player, 89107, true);
            }
        }

        bool IsEncounterInProgress() const
        {
            for (uint8 i = 0; i < ENCOUNTERS; ++i)
            {
                if (Encounter[i] == IN_PROGRESS)
                    return true;
            }
            return false;
        }

        void OnGameObjectCreate(GameObject* go)
        {
            switch (go->GetEntry())
            {
                case GO_NAZIR_PLATFORM:
                    NezirPlatform = go->GetGUID();
                    go->setActive(true);
                    break;

                case GO_ANSHAL_PLATFORM:
                    AnshalPlatform = go->GetGUID();
                    go->setActive(true);
                    break;

                case GO_ROHASH_PLATFORM:
                    RohashPlatform = go->GetGUID();
                    go->setActive(true);
                    break;
                case GO_SKYWALL_RAID:
                    SkyWallRaid = go->GetGUID();
                    go->setActive(true);
                    break;
                case GO_SKYWALL_WIND:
                    SkyWallWind = go->GetGUID();
                    go->setActive(true);
                    break;
                // one chest template per difficulty (the DB spawnMask already limits the spawn to the
                // right difficulty, the check below is only a safety net)
                case GO_HEART_OF_WIND_10:
                    if (instance->GetDifficulty() == RAID_DIFFICULTY_10MAN_NORMAL)
                        HeartOfWindGUID = go->GetGUID();
                    break;
                case GO_HEART_OF_WIND_25:
                    if (instance->GetDifficulty() == RAID_DIFFICULTY_25MAN_NORMAL)
                        HeartOfWindGUID = go->GetGUID();
                    break;
                case GO_HEART_OF_WIND_10H:
                    if (instance->GetDifficulty() == RAID_DIFFICULTY_10MAN_HEROIC)
                        HeartOfWindGUID = go->GetGUID();
                    break;
                case GO_HEART_OF_WIND_25H:
                    if (instance->GetDifficulty() == RAID_DIFFICULTY_25MAN_HEROIC)
                        HeartOfWindGUID = go->GetGUID();
                    break;
            }
        }

        void OnCreatureCreate(Creature* creature)
        {
            switch (creature->GetEntry())
            {
                case BOSS_ANSHAL:
                    uiAnshal = creature->GetGUID();
                    break;
                case BOSS_NEZIR:
                    uiNezir = creature->GetGUID();
                    break;
                case BOSS_ROHASH:
                    uiRohash = creature->GetGUID();
                    break;
                case BOSS_ALAKIR:
                    uiAlakir = creature->GetGUID();
                    UpdateAlakirAccess(creature);
                    if (GetData(DATA_CONCLAVE_OF_WIND_EVENT) == DONE && !SlipstreamsSummoned)
                    {
                        SlipstreamsPending = true;
                        SlipstreamTimer = 2000;
                    }
                    break;
            }
        }

        uint64 GetData64(uint32 identifier) const
        {
            switch (identifier)
            {
                case DATA_ANSHAL:
                    return uiAnshal;
                case DATA_NEZIR:
                    return uiNezir;
                case DATA_ROHASH:
                    return uiRohash;
                case DATA_ALAKIR:
                    return uiAlakir;
            }
            return 0;
        }

        // Al'Akir cannot be attacked (or even targeted) until the Conclave of Wind is dead - this
        // stops people from skipping the first encounter by flying / being thrown onto his platform.
        void UpdateAlakirAccess(Creature* alakir)
        {
            if (!alakir)
                alakir = instance->GetCreature(uiAlakir);
            if (!alakir)
                return;

            if (Encounter[0] == DONE)
                alakir->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            else
                alakir->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
        }

        // Kills one Wind Lord that is "gathering strength" (called when all three are).
        void FinishWindLord(uint64 guid, bool giveStayChill, bool lootable)
        {
            Creature* lord = instance->GetCreature(guid);
            if (!lord)
                return;

            SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, lord);

            if (!lord->isAlive())
                return;

            lord->LowerPlayerDamageReq(lord->GetMaxHealth());

            if (giveStayChill)
                // 94119 targets TARGET_UNIT_SRC_AREA_ENTRY (needs a conditions row) -> give the credit directly
                DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_BE_SPELL_TARGET, SPELL_STAY_CHILL_ACHIEVEMENT_CREDIT);

            if (Player* player = lord->FindNearestPlayer(1000.0f, true))
                player->DealDamage(lord, lord->GetHealth());

            // kill credit / achievement credit were given by the kill above; now take the loot away
            if (!lootable)
            {
                lord->loot.clear();
                lord->RemoveFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
            }
        }

        void EngageWindLord(uint64 guid)
        {
            if (Creature* lord = instance->GetCreature(guid))
                if (lord->isAlive())
                {
                    lord->SetInCombatWithZone();
                    SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, lord);
                }
        }

        void ResetWindLord(uint64 guid)
        {
            if (Creature* lord = instance->GetCreature(guid))
            {
                SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, lord);
                lord->Respawn(true);
            }
        }

        void SetData(uint32 type, uint32 data)
        {
            switch (type)
            {
                case DATA_GATHERING_STRENGTH:
                {
                    uint8 previous = GatheringStrength;
                    GatheringStrength = data;

                    if (!previous && data)
                        GatherWindowTimer = 60000;          // first lord at 1 HP: the 60 s start now
                    else if (!data)
                        GatherWindowTimer = 0;

                    // all three lords are at 1 HP and casting inside the window -> the encounter is won
                    if (data >= 3 && Encounter[0] == IN_PROGRESS)
                    {
                        GatherWindowTimer = 0;
                        SetData(DATA_CONCLAVE_OF_WIND_EVENT, DONE);
                    }
                    return;                         // counter only - must NOT fall into the state handling below
                }
                case DATA_ULTIMATE_ACTIVE:
                    if (data == 1)
                        ++UltimateCount;
                    else if (data == 0)
                    {
                        if (UltimateCount)
                            --UltimateCount;
                    }
                    else
                        UltimateCount = 0;
                    return;                         // counter only - not an encounter state
                case DATA_CONCLAVE_OF_WIND_EVENT:
                    // a finished encounter can never be reset again (a respawning Wind Lord used to
                    // call Reset() -> NOT_STARTED and re-open the fight / close the way to Al'Akir)
                    if (Encounter[0] == DONE && data != DONE)
                        return;

                    // store first, so the Wind Lords' DamageTaken lets the final blow through
                    Encounter[0] = data;
                    switch (data)
                    {
                        case IN_PROGRESS:
                            EngageWindLord(uiAnshal);
                            EngageWindLord(uiNezir);
                            EngageWindLord(uiRohash);
                            break;

                        case FAIL:
                            GatheringStrength = 0;
                            UltimateCount = 0;
                            ResetWindLord(uiAnshal);
                            ResetWindLord(uiNezir);
                            ResetWindLord(uiRohash);
                            break;

                        case DONE:
                        {
                            UltimateCount = 0;
                            bool stayChill = CheckAchivementStayChill();
                            // only Nezir's corpse can be looted (Anshal and Rohash die without loot)
                            FinishWindLord(uiAnshal, stayChill, false);
                            FinishWindLord(uiRohash, stayChill, false);
                            FinishWindLord(uiNezir, stayChill, true);
                            SummonSplistreamAlakir();
                            UpdateAlakirAccess(NULL);       // Al'Akir can be fought now
                            break;
                        }
                    }
                    UpdateWindLordPreCombatAuras(data);
                    break;

                case DATA_ALAKIR_EVENT:
                    if (Encounter[1] == DONE && data != DONE)
                        return;                     // same protection as the Conclave

                    Encounter[1] = data;
                    if (data == DONE)
                    {
                        DoRespawnGameObject(HeartOfWindGUID, 7*DAY);

                        Map::PlayerList const& players = instance->GetPlayers();
                        for (Map::PlayerList::const_iterator i = players.begin(); i != players.end(); ++i)
                        {
                            if (Player* player = i->getSource())
                            {
                                player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_KILL_CREATURE, 46753, 1);
                                player->ModifyCurrency(396, 70 * CURRENCY_PRECISION, true);
                            }
                        }
                    }
                    break;

                case DATA_ALAKIR_FLIGHT_PHASE:
                    AlakirFlightData = data;

                    if (GameObject* skywall = instance->GetGameObject(SkyWallRaid))
                    {
                        if (data == NOT_STARTED)
                            skywall->SetGoState(GO_STATE_READY);
                        else if (data == IN_PROGRESS)
                            skywall->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED);
                        else if (data == FAIL)
                            skywall->SetDestructibleState(GO_DESTRUCTIBLE_REBUILDING);
                    }

                    if (data == DONE)
                        if (GameObject* wall = instance->GetGameObject(SkyWallWind))
                            wall->Delete();
                    return;                         // flight phase is not saved / not an encounter

                default:
                    return;
            }

            if (data == DONE)
                SaveToDB();
        }

        // The "pre combat" visual aura is only on while the Conclave is NOT engaged.
        void UpdateWindLordPreCombatAuras(uint32 state)
        {
            uint64 guids[3]  = { uiAnshal, uiNezir, uiRohash };
            uint32 spells[3] = { SPELL_PRE_COMBAT_EFFECT_ANSHAL, SPELL_PRE_COMBAT_EFFECT_NEZIR, SPELL_PRE_COMBAT_EFFECT_ROHASH };

            for (uint8 i = 0; i < 3; ++i)
            {
                Creature* lord = instance->GetCreature(guids[i]);
                if (!lord)
                    continue;

                // Only REMOVE here. The lords cast their own pre-fight aura from their first
                // UpdateAI tick; casting from SetData() ran inside Reset() while the creature was
                // still being added to the world.
                if (state == IN_PROGRESS)
                    lord->RemoveAurasDueToSpell(spells[i]);
            }
        }

        bool SetBossState(uint32 id, EncounterState state)
        {
            if (!InstanceScript::SetBossState(id, state))
                return false;

            return true;
        }

        uint32 GetData(uint32 type) const
        {
            switch (type)
            {
                case DATA_CONCLAVE_OF_WIND_EVENT:
                    return Encounter[0];
                case DATA_ALAKIR_EVENT:
                    return Encounter[1];
                case DATA_GATHERING_STRENGTH:
                    return GatheringStrength;
                case DATA_WEATHER_EVENT:
                    return UltimateCount ? IN_PROGRESS : NOT_STARTED;
                case DATA_ULTIMATE_ACTIVE:
                    return UltimateCount;
                case DATA_ALAKIR_FLIGHT_PHASE:
                    return AlakirFlightData;
            }
            return 0;
        }

        std::string GetSaveData()
        {
            OUT_SAVE_INST_DATA;

            std::string str_data;
            std::ostringstream saveStream;
            saveStream << "T W" << Encounter[0] << " " << Encounter[1];
            str_data = saveStream.str();

            OUT_SAVE_INST_DATA_COMPLETE;
            return str_data;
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
            uint16 data0, data1;

            std::istringstream loadStream(in);
            loadStream >> dataHead1 >> dataHead2 >> data0 >> data1;

            if (dataHead1 == 'T' && dataHead2 == 'W')
            {
                Encounter[0] = data0;
                Encounter[1] = data1;

                for (uint8 i = 0; i < ENCOUNTERS; ++i)
                    if (Encounter[i] == IN_PROGRESS || Encounter[i] == FAIL)
                        Encounter[i] = NOT_STARTED;
            }
            else OUT_LOAD_INST_DATA_FAIL;

            OUT_LOAD_INST_DATA_COMPLETE;
        }

        bool CheckAchivementStayChill()
        {
            uint32 spellid = GetSpellWindChill();
            Map::PlayerList const& players = instance->GetPlayers();
            if (!players.isEmpty())
            {
                for (Map::PlayerList::const_iterator i = players.begin(); i != players.end(); ++i)
                {
                    if (Player* player = i->getSource())
                    {
                        if (Aura *aur = player->GetAura(spellid))
                        {
                            if (aur->GetStackAmount() < 7)
                                return false;
                        }
                        else
                            return false;
                    }
                }
                return true;
            }
            return false;
        }

        uint32 GetSpellWindChill()
        {
            switch(instance->GetDifficulty())
            {
                case RAID_DIFFICULTY_10MAN_NORMAL:
                    return SPELL_WIND_CHILL_10;
                case RAID_DIFFICULTY_25MAN_NORMAL:
                    return SPELL_WIND_CHILL_25;
                case RAID_DIFFICULTY_10MAN_HEROIC:
                    return SPELL_WIND_CHILL_10H;
                case RAID_DIFFICULTY_25MAN_HEROIC:
                    return SPELL_WIND_CHILL_25H;
            }
            return 0;
        }

        void SummonSplistreamAlakir()
        {
            if (SlipstreamsSummoned)
                return;
            SlipstreamsSummoned = true;

            for (int i=0; i<4; ++i)
                instance->SummonCreature(NPC_SLIPSTREAM_ALAKIR, AlakirSlipstreamPositions[i]);
        }

    };
};

class AreaTrigger_at_return_wind : public AreaTriggerScript
{
    public:

        AreaTrigger_at_return_wind()
            : AreaTriggerScript("at_return_wind") {}

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*trigger*/)
        {
            InstanceScript* instance = player->GetInstanceScript();
            if (instance)
            {
                if (player->isAlive())
                {
                    if (instance->GetData(DATA_ALAKIR_EVENT) != IN_PROGRESS)
                    {
                        float smallestDist = player->GetDistance2d(GoBackPositions[0].GetPositionX(), GoBackPositions[0].GetPositionY());
                        int PointToGo = 0;
                        for (int i = 0; i < 8; i++)
                        {
                            float distance = player->GetDistance2d(GoBackPositions[i].GetPositionX(), GoBackPositions[i].GetPositionY());
                            if (distance < smallestDist)
                            {
                                smallestDist = distance;
                                PointToGo = i;
                            }
                        }
                        player->GetMotionMaster()->MoveJump(GoBackPositions[PointToGo], 50, 10);
                        player->AddAura(SPELL_SLIPSTREAM_BUFF, player);
                        player->AddAura(SPELL_SLIPSTREAM_PLAYER_VISUAL, player);
                    }
                    else if (instance->GetData(DATA_ALAKIR_EVENT) == IN_PROGRESS && (instance->GetData(DATA_ALAKIR_FLIGHT_PHASE) == NOT_STARTED || instance->GetData(DATA_ALAKIR_FLIGHT_PHASE) == FAIL))
                    {
                        if (player->HasAura(SPELL_RELENTLESS_STORM_VISUAL))
                            return false;

                        player->CastSpell(player, SPELL_RELENTLESS_STORM_VISUAL, true);
                        float speedFly = (210.0f - player->GetPositionZ()) / 15;
                        player->GetMotionMaster()->MoveJump(player->GetPositionX(), player->GetPositionY(), 220.0f, speedFly, speedFly);
                    }
                }
            }

        return true;
        }
};

void AddSC_instance_throne_of_the_four_winds()
{
    new instance_throne_of_the_four_winds();
    new AreaTrigger_at_return_wind();
}
