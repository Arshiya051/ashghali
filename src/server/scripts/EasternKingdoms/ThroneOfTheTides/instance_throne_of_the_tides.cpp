/*
 * Copyright (C) 2013-2015 DeathCore <http://www.noffearrdeathproject.net/>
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

#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "InstanceScript.h"
#include "throne_of_the_tides.h"

#define ENCOUNTERS 5

class instance_throne_of_the_tides : public InstanceMapScript
{
public:
    instance_throne_of_the_tides() : InstanceMapScript("instance_throne_of_the_tides", 643) { }

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_throne_of_the_tides_InstanceMapScript(map);
    }

    struct instance_throne_of_the_tides_InstanceMapScript: public InstanceScript
    {
        instance_throne_of_the_tides_InstanceMapScript(InstanceMap* map): InstanceScript(map) { }

        uint32 uiEncounter[ENCOUNTERS];

        uint64 uiLadyNazjar;
        uint64 uiCommanderUlthok;
        uint64 uiErunakStonespeaker;
        uint64 uiMindbenderGhrusha;
        uint64 uiNeptulon;
        uint64 uiOzumat;

        uint64 uiTeleporter;

        uint64 doorOzumat;
        uint64 doorErunak;
        uint64 doorNazjar;
        uint64 doorUlthok;

        uint8 uiUlthokDoorCounter;
        uint8 uiMindbenderDoorCounter;

        std::list<uint64> firstTunnelTrash;
        std::list<uint64> secondTunnelTrash;
        std::list<uint64> tunnelObjects;
        std::list<uint64> postUlthokNPCs;

        bool firstTunnel;
        uint32 gauntletState;

        void Initialize()
        {
            SetBossNumber(ENCOUNTERS);
            uiLadyNazjar = 0;
            uiCommanderUlthok = 0;
            uiErunakStonespeaker = 0;
            uiMindbenderGhrusha = 0;
            uiOzumat = 0;
            uiNeptulon = 0;

            postUlthokNPCs.clear();
            uiTeleporter = 0;

            uiUlthokDoorCounter = 0;
            uiMindbenderDoorCounter = 0;

            doorOzumat = 0;
            doorErunak = 0;
            doorNazjar = 0;
            doorUlthok = 0;

            firstTunnel = false;
            gauntletState = NOT_STARTED;

            for (uint8 i=0; i < ENCOUNTERS; ++i)
                uiEncounter[i] = NOT_STARTED;
        }

        bool IsEncounterInProgress() const
        {
            for (uint8 i=0; i < ENCOUNTERS; ++i)
            {
                if (uiEncounter[i] == IN_PROGRESS)
                    return true;
            }
            return false;
        }

        void OnCreatureCreate(Creature* creature)
        {
            // These two creatures are only present before Commander Ulthok is defeated.
            // Despawn them immediately if they are loaded after the encounter is already DONE.
            if (creature->GetEntry() == 44539 || creature->GetEntry() == 44434)
            {
                if (GetData(DATA_COMMANDER_ULTHOK_EVENT) == DONE)
                    creature->DespawnOrUnsummon();
                else
                    postUlthokNPCs.push_back(creature->GetGUID());
            }

            switch (creature->GetEntry())
            {
                case BOSS_LADY_NAZJAR:
                    uiLadyNazjar = creature->GetGUID();
                    break;
                case BOSS_COMMANDER_ULTHOK:
                    uiCommanderUlthok = creature->GetGUID();
                    if (GetData(DATA_LADY_NAZJAR_EVENT) == DONE)
                    {
                        creature->SetVisible(true);
                        creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE|UNIT_FLAG_NOT_SELECTABLE);
                        creature->SetReactState(REACT_AGGRESSIVE);
                    }
                    break;
                case BOSS_ERUNAK_STONESPEAKER:
                    uiErunakStonespeaker = creature->GetGUID();
                    break;
                case BOSS_MINDBENDER_GHURSHA:
                    uiMindbenderGhrusha = creature->GetGUID();
                    break;
                case BOSS_OZUMAT:
                    uiOzumat = creature->GetGUID();
                    break;
                case BOSS_NEPTULON:
                    uiNeptulon = creature->GetGUID();
                    break;
                case NPC_TELEPORTER:
                    uiTeleporter = creature->GetGUID();
                    if (GetData(DATA_COMMANDER_ULTHOK_EVENT) == DONE)
                    {
                        creature->SetVisible(true);
                    }
                    break;
                case NPC_NAZJAR_INVADER:
                case NPC_NAZJAR_SPIRITMENDER:
                    firstTunnelTrash.push_back(creature->GetGUID());
                    break;
                case NPC_NAZJAR_INVADER2:
                case NPC_NAZJAR_SPIRITMENDER2:
                    secondTunnelTrash.push_back(creature->GetGUID());
                    break;
                case NPC_TAINTED_SENTRY:
                    ++uiUlthokDoorCounter;
                    break;
                case NPC_GILGOBLIN_AQUAMAGE:
                case NPC_GILGOBLIN_HUNTER:
                case NPC_FACELESS_WATCHER:
                    ++uiMindbenderDoorCounter;
                    break;
                case NPC_CAPTAIN_TAYLOR:
                case NPC_LEGIONNAIRE_NAZGRIM:
                {
                    Map::PlayerList const &players = instance->GetPlayers();
                    uint32 TeamInInstance = 0;

                    if (!players.isEmpty())
                    {
                        if (Player* player = players.begin()->getSource())
                            TeamInInstance = player->GetTeam();
                    }
                    if ((creature->GetEntry() == NPC_LEGIONNAIRE_NAZGRIM && TeamInInstance == ALLIANCE) || (creature->GetEntry() == NPC_CAPTAIN_TAYLOR && TeamInInstance == HORDE))
                    {
                        creature->SetVisible(false);
                        creature->SetReactState(REACT_PASSIVE);
                    }
                    break;
                }
            }
        }

        void OnGameObjectCreate(GameObject * go)
        {
            switch(go->GetEntry())
            {
                case GO_OZUMAT_DOOR: doorOzumat = go->GetGUID();        break;
                case GO_LADY_NAZJAR_DOOR:
                    doorNazjar = go->GetGUID();
                    // Gauntlet already finished (server restart / instance reload) -> door stays open
                    if (gauntletState == DONE || uiEncounter[0] == DONE)
                        go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GO_ERUNAK_STONESPEAKER_DOOR: doorErunak = go->GetGUID(); break;
                case GO_COMMANDER_ULTHOK_DOOR:
                    doorUlthok = go->GetGUID();
                    if (gauntletState == DONE || uiEncounter[0] == DONE)
                        go->SetGoState(GO_STATE_ACTIVE);
                    break;
                case GO_OZUMAT_TENTACLE_1:
                case GO_OZUMAT_TENTACLE_2:
                case GO_INVISIBLE_DOOR:
                {
                    tunnelObjects.push_back(go->GetGUID());
                    go->setActive(true);
                    break;
                }
            }
        }

        void OnCreatureDeath(Creature * creature)
        {
            switch(creature->GetEntry())
            {
                case NPC_TAINTED_SENTRY:
                    if(GetData(DATA_LADY_NAZJAR_EVENT) == DONE)
                        if(--uiUlthokDoorCounter == 0)
                            HandleGameObject(GetData64(GO_OZUMAT_DOOR), true);
                    break;
                case NPC_GILGOBLIN_AQUAMAGE:
                case NPC_GILGOBLIN_HUNTER:
                case NPC_FACELESS_WATCHER:
                    if(GetData(DATA_LADY_NAZJAR_EVENT) == DONE)
                        if(--uiMindbenderDoorCounter == 0)
                            HandleGameObject(GetData64(GO_ERUNAK_STONESPEAKER_DOOR), true);
                    break;
            }
        }

        uint64 GetData64(uint32 identifier) const
        {
            switch (identifier)
            {
                case DATA_LADY_NAZJAR:
                    return uiLadyNazjar;
                case DATA_COMMANDER_ULTHOK:
                    return uiCommanderUlthok;
                case DATA_ERUNAK_STONESPEAKER:
                    return uiErunakStonespeaker;
                case DATA_MINDBENDER_GHURSHA:
                    return uiMindbenderGhrusha;
                case DATA_OZUMAT:
                    return uiOzumat;
                case DATA_NEPTULON:
                    return uiNeptulon;
                case GO_LADY_NAZJAR_DOOR:
                    return doorNazjar;
                case GO_ERUNAK_STONESPEAKER_DOOR:
                    return doorErunak;
                case GO_OZUMAT_DOOR:
                    return doorOzumat;
                case GO_COMMANDER_ULTHOK_DOOR:
                    return doorUlthok;
            }
            return 0;
        }

        void SetData(uint32 type, uint32 data)
        {
            switch (type)
            {
                case DATA_LADY_NAZJAR_EVENT:
                    uiEncounter[0] = data;
                    if (data <= SPECIAL) { if (GetBossState(0) == TO_BE_DECIDED) SetBossState(0, NOT_STARTED); SetBossState(0, EncounterState(data)); }
                    break;
                case DATA_COMMANDER_ULTHOK_EVENT:
                    uiEncounter[1] = data;
                    if (data <= SPECIAL) { if (GetBossState(1) == TO_BE_DECIDED) SetBossState(1, NOT_STARTED); SetBossState(1, EncounterState(data)); }
                    if (data == DONE)
                    {
                        for (std::list<uint64>::iterator itr = postUlthokNPCs.begin(); itr != postUlthokNPCs.end(); ++itr)
                            if (Creature* creature = instance->GetCreature(*itr))
                                creature->DespawnOrUnsummon();
                        postUlthokNPCs.clear();
                    }
                    break;
                case DATA_ERUNAK_STONESPEAKER_EVENT:
                    uiEncounter[2] = data;
                    if (data <= SPECIAL) { if (GetBossState(2) == TO_BE_DECIDED) SetBossState(2, NOT_STARTED); SetBossState(2, EncounterState(data)); }
                    break;
                case DATA_MINDBENDER_GHURSHA_EVENT:
                    uiEncounter[3] = data;
                    if (data <= SPECIAL) { if (GetBossState(3) == TO_BE_DECIDED) SetBossState(3, NOT_STARTED); SetBossState(3, EncounterState(data)); }
                    break;
                case DATA_OZUMAT_EVENT:
                    uiEncounter[4] = data;
                    if (data <= SPECIAL) { if (GetBossState(4) == TO_BE_DECIDED) SetBossState(4, NOT_STARTED); SetBossState(4, EncounterState(data)); }
                    if (data == DONE)
                        if (Creature* neptulon =  instance->GetCreature(uiNeptulon))
                        {
                            if (GameObject* Chest = neptulon->SummonGameObject(instance->IsHeroic() ? GO_OZUMAT_CHEST_HEROIC : GO_OZUMAT_CHEST_NORMAL, -145.697f, 985.088f, 230.406f, 6.137f, 0, 0, 0, 0, 90000000))
                                Chest->SetRespawnTime(Chest->GetRespawnDelay());
                        }
                    break;
                case DATA_FIRST_TUNNEL:
                    firstTunnel = true;
                    break;
                case DATA_GAUNTLET_EVENT:
                    gauntletState = data;
                    // Gauntlet finished: open the way to Lady Naz'jar
                    if (data == DONE)
                    {
                        HandleGameObject(doorNazjar, true);
                        HandleGameObject(doorUlthok, true);
                    }
                    break;
            }

           if (data == DONE)
               SaveToDB();
        }

        uint32 GetData(uint32 type) const
        {
            switch (type)
            {
                case DATA_LADY_NAZJAR_EVENT:
                    return uiEncounter[0];
                case DATA_COMMANDER_ULTHOK_EVENT:
                    return uiEncounter[1];
                case DATA_ERUNAK_STONESPEAKER_EVENT:
                    return uiEncounter[2];
                case DATA_MINDBENDER_GHURSHA_EVENT:
                    return uiEncounter[3];
                case DATA_OZUMAT_EVENT:
                    return uiEncounter[4];
                case DATA_FIRST_TUNNEL:
                    return firstTunnel;
                case DATA_GAUNTLET_EVENT:
                    return gauntletState;
            }
            return 0;
        }

        std::string GetSaveData()
        {
            OUT_SAVE_INST_DATA;

            std::string str_data;
            std::ostringstream saveStream;
            saveStream << "T H" << uiEncounter[0] << " " << uiEncounter[1]  << " " << uiEncounter[2]  << " " << uiEncounter[3] << " " << uiEncounter[4] << " " << gauntletState;
            str_data = saveStream.str();

            OUT_SAVE_INST_DATA_COMPLETE;
            return str_data;
        }

        void Load(char const* in)
        {
            if (!in)
            {
                OUT_LOAD_INST_DATA_FAIL;
                return;
            }

            OUT_LOAD_INST_DATA(in);

            char dataHead1, dataHead2;
            uint16 data0 = 0, data1 = 0, data2 = 0, data3 = 0, data4 = 0, data5 = 0;

            std::istringstream loadStream(in);
            loadStream >> dataHead1 >> dataHead2 >> data0 >> data1 >> data2 >> data3 >> data4 >> data5;

            if (dataHead1 == 'T' && dataHead2 == 'H')
            {
                uiEncounter[0] = data0;
                uiEncounter[1] = data1;
                uiEncounter[2] = data2;
                uiEncounter[3] = data3;
                uiEncounter[4] = data4;
                // old save strings have no 6th value -> data5 stays 0; if Naz'jar is dead the gauntlet is obviously done
                gauntletState = (data5 == DONE || data0 == DONE) ? uint32(DONE) : uint32(NOT_STARTED);

                for (uint8 i=0; i<ENCOUNTERS; ++i)
                {
                    if (uiEncounter[i] == IN_PROGRESS)
                        uiEncounter[i] = NOT_STARTED;
                    if (uiEncounter[i] <= SPECIAL)
                        SetBossState(i, EncounterState(uiEncounter[i]));
                }
            }
            else OUT_LOAD_INST_DATA_FAIL;

            OUT_LOAD_INST_DATA_COMPLETE;
        }
    };
};

// Shorten definition
typedef instance_throne_of_the_tides::instance_throne_of_the_tides_InstanceMapScript MapAI;

class GoHelloThroneDefenseSystem : public GameObjectScript
{
    public:

        GoHelloThroneDefenseSystem()
            : GameObjectScript("go_throne_of_tides_defence_system")
        {
        }

        bool OnGossipHello(Player* player, GameObject* /*go*/)
        {
            Map::PlayerList const &PlList = player->GetMap()->GetPlayers();

            if (PlList.isEmpty())
                return false;

            for (Map::PlayerList::const_iterator i = PlList.begin(); i != PlList.end(); ++i)
            {
                if (Player* player = i->getSource())
                {
                    if (player->isGameMaster())
                        continue;

                    if (player->isAlive())
                        player->SendCinematicStart(INSTANCE_CINEMATIC);
                }
            }

            InstanceScript* instance = player->GetInstanceScript();
            if (!instance)
                return false;

            if (instance->GetData(DATA_LADY_NAZJAR_EVENT) == DONE)
            {
                instance->HandleGameObject(instance->GetData64(GO_LADY_NAZJAR_DOOR), true);
                if(Creature * commander = Unit::GetCreature(*player, instance->GetData64(DATA_COMMANDER_ULTHOK)))
                {
                    commander->SetVisible(true);
                    commander->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE|UNIT_FLAG_NOT_SELECTABLE);
                    commander->SetReactState(REACT_AGGRESSIVE);
                }

                if (MapAI * pInstanceAI = CAST_AI(MapAI, instance))
                {
                    for(std::list<uint64>::iterator itr = pInstanceAI->tunnelObjects.begin(); itr != pInstanceAI->tunnelObjects.end(); ++itr)
                    {
                        //instance->HandleGameObject(*itr), true);
                        if(GameObject * gob = instance->instance->GetGameObject((*itr)))
                            gob->Delete();
                    }
                }
            }
            return true;
        }
};

class at_tott_first_tunnel : public AreaTriggerScript
{
    public:
        at_tott_first_tunnel() : AreaTriggerScript("at_tott_first_tunnel") { }

        bool OnTrigger(Player* player, AreaTriggerEntry const* /*areaTrigger*/)
        {
            InstanceScript* instance = player->GetInstanceScript();
            if (!instance)
                return true;

            if (!instance->GetData(DATA_FIRST_TUNNEL))
            {
                if (MapAI * pInstanceAI = CAST_AI(MapAI, instance))
                {
                    Position pos;
                    pos.Relocate(-388.789f, 808.853f, 248.018f, 3.230f);
                    for (std::list<uint64>::iterator itr = pInstanceAI->firstTunnelTrash.begin(); itr != pInstanceAI->firstTunnelTrash.end(); ++itr)
                    {
                        float x,y,z;
                        if (Creature* c = Unit::GetCreature(*player, (*itr)))
                        {
                            c->GetRandomPoint(pos, 8.0f, x,y,z);
                            c->GetMotionMaster()->MoveJump(x, y, z, 20, 20);
                            c->SetHomePosition(x,y,z, pos.GetOrientation());
                        }
                    }
                }

                instance->SetData(DATA_FIRST_TUNNEL, 1);
            }
            return true;
        }
};

static Position MoveLoc[3]=
{
    {-133.32f, 802.56f, 796.81f, 3.164f},
    {-101.49f, 802.29f, 796.19f, 3.164f},
    {-71.26f, 802.43f, 797.79f, 3.164f},
};

enum eNazjarTexts
{
    SAY_EVENT_END    = 0,
    SAY_EVENT_START  = 1,
};

/*
 * Entrance gauntlet (Lady Naz'jar in the first corridor), modelled on the retail event:
 *   1. a player gets close  -> she speaks, TURNS AWAY from the group and runs back towards her chamber,
 *      the second-tunnel trash jumps down to the corridor;
 *   2. while she retreats, Deep Murloc Drudges are released in waves of 5 and attack the group;
 *   3. after the last wave she (standing at her place) speaks again, the chamber door(s) OPEN,
 *      the state is saved (DATA_GAUNTLET_EVENT = DONE) and she leaves.
 */
class lady_nazjar_gauntlet : public CreatureScript
{
public:
    lady_nazjar_gauntlet() : CreatureScript("lady_nazjar_gauntlet") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new lady_nazjar_gauntletAI (creature);
    }

    struct lady_nazjar_gauntletAI : public ScriptedAI
    {
        enum State
        {
            STATE_IDLE      = 0,
            STATE_RUNNING   = 1,
            STATE_FINISHED  = 2,
        };

        enum Misc
        {
            POINT_RETREAT       = 1,

            TRIGGER_DISTANCE    = 115,      // same range the original script used
            WAVES_TOTAL         = 6,
            PACK_SIZE           = 5,

            TIMER_CHECK         = 2000,
            TIMER_FIRST_WAVE    = 6000,
            TIMER_WAVE          = 15000,
            TIMER_TURN          = 1500,     // time she spends turning around before she runs
            TIMER_RETREAT_MAX   = 20000,    // fail-safe: teleport to the retreat point if pathing failed
            TIMER_LEAVE         = 5000,
        };

        lady_nazjar_gauntletAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;
        State state;
        uint8 wavesReleased;
        uint32 waveTimer;
        uint32 checkTimer;
        uint32 turnTimer;
        uint32 retreatTimer;
        uint32 finishTimer;
        bool retreatStarted;
        bool retreatDone;
        Position retreatPos;
        std::list<uint64> packGuids;

        void Reset()
        {
            state = STATE_IDLE;
            wavesReleased = 0;
            waveTimer = TIMER_FIRST_WAVE;
            checkTimer = TIMER_CHECK;
            turnTimer = 0;
            retreatTimer = 0;
            finishTimer = 0;
            retreatStarted = false;
            retreatDone = false;
            packGuids.clear();

            // she is an event NPC: nobody should be able to pull / kill her
            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        }

        void StartEvent(Player* starter)
        {
            state = STATE_RUNNING;
            if (instance)
                instance->SetData(DATA_GAUNTLET_EVENT, IN_PROGRESS);

            Talk(SAY_EVENT_START);

            // remember the pack NOW, while it is still standing around her original position
            packGuids.clear();
            std::list<Creature*> clist;
            GetCreatureListWithEntryInGrid(clist, me, NPC_DEEP_MURLOC_DRUDGE, 60.0f);
            for (std::list<Creature*>::iterator itr = clist.begin(); itr != clist.end(); ++itr)
                if ((*itr)->isAlive())
                    packGuids.push_back((*itr)->GetGUID());

            ReleaseNPCs();
            ComputeRetreatPosition(starter);

            // turn away from the group first, then run back to her place
            me->SetFacingTo(me->GetAngle(retreatPos.GetPositionX(), retreatPos.GetPositionY()));
            turnTimer = TIMER_TURN;
            retreatTimer = TIMER_RETREAT_MAX;
        }

        // "Her place": beyond the Lady Naz'jar door, further away from the group. Falls back to a point straight
        // away from the group if the door is not found or lies on the wrong side.
        void ComputeRetreatPosition(Player* starter)
        {
            float mx = me->GetPositionX(), my = me->GetPositionY(), mz = me->GetPositionZ();

            float awayX = 1.0f, awayY = 0.0f;       // direction "away from the players"
            if (starter)
            {
                float dx = mx - starter->GetPositionX();
                float dy = my - starter->GetPositionY();
                float len = sqrtf(dx * dx + dy * dy);
                if (len > 0.1f)
                {
                    awayX = dx / len;
                    awayY = dy / len;
                }
            }

            float tx = mx + awayX * 25.0f;
            float ty = my + awayY * 25.0f;
            float tz = mz;

            if (instance)
            {
                if (GameObject* door = instance->instance->GetGameObject(instance->GetData64(GO_LADY_NAZJAR_DOOR)))
                {
                    float vx = door->GetPositionX() - mx;
                    float vy = door->GetPositionY() - my;
                    float vlen = sqrtf(vx * vx + vy * vy);
                    // door must be in front of her when she turns away from the players
                    if (vlen > 1.0f && (vx * awayX + vy * awayY) > 0.0f)
                    {
                        tx = mx + (vx / vlen) * (vlen + 8.0f);
                        ty = my + (vy / vlen) * (vlen + 8.0f);
                        tz = fabs(door->GetPositionZ() - mz) < 6.0f ? door->GetPositionZ() : mz;
                    }
                }
            }

            retreatPos.Relocate(tx, ty, tz, me->GetAngle(mx, my) + float(M_PI));
        }

        void StartRetreat()
        {
            retreatStarted = true;
            me->SetWalk(false);
            me->GetMotionMaster()->MovePoint(POINT_RETREAT, retreatPos.GetPositionX(), retreatPos.GetPositionY(), retreatPos.GetPositionZ());
        }

        void MovementInform(uint32 type, uint32 id)
        {
            if (type == POINT_MOTION_TYPE && id == POINT_RETREAT)
                ArrivedAtPlace();
        }

        void ArrivedAtPlace()
        {
            if (retreatDone)
                return;

            retreatDone = true;
            // she stands at her place and watches the corridor (towards the players)
            me->SetFacingTo(Position::NormalizeOrientation(me->GetOrientation() + float(M_PI)));
        }

        // Send the next 5 drudges (ONE pack per wave, no matter how many players are inside)
        void ReleasePack()
        {
            Player* target = NULL;
            Map::PlayerList const &players = instance->instance->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* plr = itr->getSource();
                if (plr && plr->isAlive() && !plr->isGameMaster())
                {
                    target = plr;
                    break;
                }
            }

            uint8 counter = 0;
            for (std::list<uint64>::iterator itr = packGuids.begin(); itr != packGuids.end() && counter < PACK_SIZE; )
            {
                Creature* c = Unit::GetCreature(*me, *itr);
                itr = packGuids.erase(itr);          // each drudge is released only once

                if (!c || !c->isAlive())
                    continue;

                c->RemoveUnitMovementFlag(MOVEMENTFLAG_WALKING);
                c->SetReactState(REACT_AGGRESSIVE);
                c->GetMotionMaster()->MovePoint(0, -144.25f, 802.33f, 796.51f);
                if (target && c->AI())
                    c->AI()->AttackStart(target);
                ++counter;
            }
        }

        void ReleaseNPCs()
        {
            if (MapAI * pInstanceAI = CAST_AI(MapAI, instance))
                for (std::list<uint64>::iterator itr = pInstanceAI->secondTunnelTrash.begin(); itr != pInstanceAI->secondTunnelTrash.end(); ++itr)
                {
                    if (Creature * c = Unit::GetCreature(*me, (*itr)))
                    {
                        Position pos;
                        bool positioned = false;
                        for (int i = 0; i < 3; ++i)
                        {
                            if (c->GetDistance(MoveLoc[i]) < 30)
                            {
                                pos.Relocate(MoveLoc[i]);
                                positioned = true;
                            }
                        }

                        // Mob does not belong to Gauntlet Event
                        if (!positioned)
                            continue;

                        float x,y,z;
                        c->GetRandomPoint(pos, 6.0f, x,y,z);
                        c->GetMotionMaster()->MoveJump(x, y, z, 20, 20);
                        c->SetHomePosition(x,y,z, pos.GetOrientation());
                    }
                }
        }

        void FinishEvent()
        {
            state = STATE_FINISHED;
            Talk(SAY_EVENT_END);

            // saves the state and opens the chamber door(s), also after a restart
            if (instance)
                instance->SetData(DATA_GAUNTLET_EVENT, DONE);

            finishTimer = TIMER_LEAVE;
        }

        void UpdateAI(uint32 const Diff)
        {
            if (!instance)
                return;

            switch (state)
            {
                case STATE_IDLE:
                {
                    if (checkTimer > Diff)
                    {
                        checkTimer -= Diff;
                        return;
                    }
                    checkTimer = TIMER_CHECK;

                    // Event already done (or boss dead) -> make sure the way is open and disappear
                    if (instance->GetData(DATA_GAUNTLET_EVENT) == DONE || instance->GetData(DATA_LADY_NAZJAR_EVENT) == DONE)
                    {
                        instance->SetData(DATA_GAUNTLET_EVENT, DONE);
                        me->DespawnOrUnsummon();
                        return;
                    }

                    Map::PlayerList const &players = instance->instance->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    {
                        Player* plr = itr->getSource();
                        if (!plr || !plr->isAlive() || plr->isGameMaster())
                            continue;

                        // Someone moved into the gauntlet
                        if (plr->GetDistance(me) < TRIGGER_DISTANCE)
                        {
                            StartEvent(plr);
                            break;
                        }
                    }
                    break;
                }
                case STATE_RUNNING:
                {
                    // 1) turn, then run to her place
                    if (!retreatStarted)
                    {
                        if (turnTimer <= Diff)
                            StartRetreat();
                        else
                            turnTimer -= Diff;
                    }
                    else if (!retreatDone)
                    {
                        if (retreatTimer <= Diff)
                        {
                            // pathing failed / got stuck: put her at her place
                            me->NearTeleportTo(retreatPos.GetPositionX(), retreatPos.GetPositionY(), retreatPos.GetPositionZ(), retreatPos.GetOrientation());
                            ArrivedAtPlace();
                        }
                        else
                            retreatTimer -= Diff;
                    }

                    // 2) waves of drudges
                    if (wavesReleased < WAVES_TOTAL)
                    {
                        if (waveTimer <= Diff)
                        {
                            ReleasePack();
                            ++wavesReleased;
                            waveTimer = TIMER_WAVE;
                        }
                        else
                            waveTimer -= Diff;
                    }
                    // 3) last wave sent and she is at her place -> speak, open the door
                    else if (retreatDone)
                    {
                        if (waveTimer <= Diff)
                            FinishEvent();
                        else
                            waveTimer -= Diff;
                    }
                    break;
                }
                case STATE_FINISHED:
                {
                    if (finishTimer <= Diff)
                    {
                        finishTimer = 0xFFFFFFFF;
                        me->DespawnOrUnsummon();
                    }
                    else
                        finishTimer -= Diff;
                    break;
                }
            }
        }
    };
};

class npc_tot_teleporter : public CreatureScript
{
public:
    npc_tot_teleporter() : CreatureScript("npc_tot_teleporter") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 Sender, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();

        if (Sender != GOSSIP_SENDER_MAIN)
            return true;
        if (!player->getAttackers().empty())
            return true;

        switch (action)
        {
            case GOSSIP_ACTION_INFO_DEF+1:
                player->TeleportTo(643, -566.13f, 813.483f, 244.924f, 6.18f);
                player->CLOSE_GOSSIP_MENU();
            break;
        }
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        InstanceScript* instance = creature->GetInstanceScript();

        if (instance && instance->GetData(DATA_COMMANDER_ULTHOK_EVENT)==DONE)
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Teleport me to on top", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF+1);

        player->SEND_GOSSIP_MENU(2475, creature->GetGUID());
        return true;
    }
};

void AddSC_instance_throne_of_the_tides()
{
    new instance_throne_of_the_tides();
    new at_tott_first_tunnel();
    new lady_nazjar_gauntlet();
    new GoHelloThroneDefenseSystem();
    new npc_tot_teleporter();
}
