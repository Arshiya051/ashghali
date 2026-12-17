/*
 * Old Hillsbrad Foothills - Erozion, Thrall (escort) and Taretha.
 *
 * Escort flow (waypoints come from script_waypoint, entry 17876 / 18887):
 *   Part 1: Thrall cell -> armory -> Durnholde gate -> Captain Skarloc          (WP 0 .. 30)
 *   Part 2: ride to Tarren Mill                                                  (WP 31 .. 60)
 *   Part 3: Tarren Mill streets/church -> inn, meet Taretha                      (WP 61 .. 95)
 *   Part 4: Epoch Hunter outside the inn, Taretha is freed, Thrall leaves        (WP 96 .. 108)
 */

#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "old_hillsbrad.h"
#include "Player.h"

/*######
## npc_erozion
######*/

#define GOSSIP_HELLO_EROZION1   "I need a pack of Incendiary Bombs."

enum Erozion
{
    GOSSIP_TEXT_EROZION_HELLO   = 9778,
    GOSSIP_TEXT_EROZION_BOMBS   = 9515
};

class npc_erozion : public CreatureScript
{
public:
    npc_erozion() : CreatureScript("npc_erozion") { }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_INFO_DEF + 1)
        {
            if (!player->HasItemCount(ITEM_INCENDIARY_BOMBS, 1, true))
            {
                ItemPosCountVec dest;
                uint8 msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, ITEM_INCENDIARY_BOMBS, 1);
                if (msg == EQUIP_ERR_OK)
                    player->StoreNewItem(dest, ITEM_INCENDIARY_BOMBS, true);
            }
            player->SEND_GOSSIP_MENU(GOSSIP_TEXT_EROZION_BOMBS, creature->GetGUID());
        }
        else
            player->CLOSE_GOSSIP_MENU();
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        // bombs are bind-on-pickup / unique: only offer them while the diversion is not finished
        InstanceScript* instance = creature->GetInstanceScript();
        if (instance && instance->GetData(TYPE_BARREL_DIVERSION) != DONE && !player->HasItemCount(ITEM_INCENDIARY_BOMBS, 1, true))
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_HELLO_EROZION1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);

        player->SEND_GOSSIP_MENU(GOSSIP_TEXT_EROZION_HELLO, creature->GetGUID());
        return true;
    }
};

/*######
## npc_thrall_old_hillsbrad
######*/

enum ThrallOldHillsbrad
{
    // creature_text groups
    SAY_TH_START_EVENT_PART1    = 0,
    SAY_TH_ARMORY               = 1,
    SAY_TH_SKARLOC_MEET         = 2,
    SAY_TH_SKARLOC_TAUNT        = 3,
    SAY_TH_START_EVENT_PART2    = 4,
    SAY_TH_MOUNTS_UP            = 5,
    SAY_TH_CHURCH_END           = 6,
    SAY_TH_MEET_TARETHA         = 7,
    SAY_TH_EPOCH_WONDER         = 8,
    SAY_TH_EPOCH_KILL_TARETHA   = 9,
    SAY_TH_EVENT_COMPLETE       = 10,
    SAY_TH_RANDOM_LOW_HP        = 11,
    SAY_TH_RANDOM_DIE           = 12,
    SAY_TH_RANDOM_AGGRO         = 13,
    SAY_TH_RANDOM_KILL          = 14,
    SAY_TH_LEAVE_COMBAT         = 15,

    SAY_TA_FREE                 = 0,
    SAY_TA_ESCAPED              = 1,

    SPELL_STRIKE                = 14516,
    SPELL_SHIELD_BLOCK          = 12169,

    SKARLOC_MOUNT_MODEL         = 18223,
    THRALL_MODEL_UNEQUIPPED     = 17292,
    THRALL_MODEL_EQUIPPED       = 18165,
    THRALL_WEAPON_ITEM          = 927,
    THRALL_SHIELD_ITEM          = 2129,

    MOB_ENTRY_RIFLE             = 17820,
    MOB_ENTRY_WARDEN            = 17833,
    MOB_ENTRY_VETERAN           = 17860,
    MOB_ENTRY_WATCHMAN          = 17814,
    MOB_ENTRY_SENTRY            = 17815,
    MOB_ENTRY_BARN_GUARDSMAN    = 18092,
    MOB_ENTRY_BARN_PROTECTOR    = 18093,
    MOB_ENTRY_BARN_LOOKOUT      = 18094,
    MOB_ENTRY_CHURCH_GUARDSMAN  = 23175,
    MOB_ENTRY_CHURCH_PROTECTOR  = 23179,
    MOB_ENTRY_CHURCH_LOOKOUT    = 23177,
    MOB_ENTRY_INN_GUARDSMAN     = 23176,
    MOB_ENTRY_INN_PROTECTOR     = 23180,
    MOB_ENTRY_INN_LOOKOUT       = 23178,

    GOSSIP_ID_START             = 9568,
    GOSSIP_ID_SKARLOC1          = 9614,
    GOSSIP_ID_SKARLOC2          = 9579,
    GOSSIP_ID_SKARLOC3          = 9580,
    GOSSIP_ID_TARREN            = 9597,
    GOSSIP_ID_BUSY              = 9578,

    EVENT_STRIKE                = 1,
    EVENT_SHIELD_BLOCK          = 2
};

#define SPEED_RUN               (1.0f)
#define SPEED_MOUNT             (1.6f)

#define GOSSIP_ITEM_START       "We're ready, Thrall."
#define GOSSIP_ITEM_SKARLOC1    "Taretha cannot see you, Thrall."
#define GOSSIP_ITEM_SKARLOC2    "The situation is rather complicated, Thrall. It would be best for you to head into the mountains now, before more of Blackmoore's men show up. We'll make sure Taretha is safe."
#define GOSSIP_ITEM_TARREN      "We're ready, Thrall."

class npc_thrall_old_hillsbrad : public CreatureScript
{
public:
    npc_thrall_old_hillsbrad() : CreatureScript("npc_thrall_old_hillsbrad") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_thrall_old_hillsbradAI(creature);
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        InstanceScript* instance = creature->GetInstanceScript();
        npc_thrall_old_hillsbradAI* ai = CAST_AI(npc_thrall_old_hillsbrad::npc_thrall_old_hillsbradAI, creature->AI());
        if (!instance || !ai)
        {
            player->CLOSE_GOSSIP_MENU();
            return true;
        }

        switch (action)
        {
            case GOSSIP_ACTION_INFO_DEF + 1:        // start the escort
                player->CLOSE_GOSSIP_MENU();
                if (instance->GetData(TYPE_THRALL_EVENT) != NOT_STARTED)
                    break;
                instance->SetData(TYPE_THRALL_EVENT, IN_PROGRESS);
                instance->SetData(TYPE_THRALL_PART1, IN_PROGRESS);
                ai->Talk(SAY_TH_START_EVENT_PART1);
                ai->SetMaxPlayerDistance(200.0f);
                ai->SetDespawnAtEnd(false);
                ai->SetDespawnAtFar(false);
                ai->Start(true, true, player->GetGUID());
                break;

            case GOSSIP_ACTION_INFO_DEF + 2:
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_ITEM_SKARLOC2, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 20);
                player->SEND_GOSSIP_MENU(GOSSIP_ID_SKARLOC2, creature->GetGUID());
                break;

            case GOSSIP_ACTION_INFO_DEF + 20:
                player->SEND_GOSSIP_MENU(GOSSIP_ID_SKARLOC3, creature->GetGUID());
                if (instance->GetData(TYPE_THRALL_PART2) == NOT_STARTED)
                {
                    creature->SummonCreature(NPC_SKARLOC_MOUNT, 2038.81f, 270.26f, 63.20f, 5.41f, TEMPSUMMON_TIMED_DESPAWN, 12000);
                    instance->SetData(TYPE_THRALL_PART2, IN_PROGRESS);
                    ai->Talk(SAY_TH_START_EVENT_PART2);
                    ai->StartWP();
                }
                break;

            case GOSSIP_ACTION_INFO_DEF + 3:
                player->CLOSE_GOSSIP_MENU();
                if (instance->GetData(TYPE_THRALL_PART3) == NOT_STARTED)
                {
                    instance->SetData(TYPE_THRALL_PART3, IN_PROGRESS);
                    ai->StartWP();
                }
                break;
        }
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());

        uint32 textId = GOSSIP_ID_BUSY;

        if (InstanceScript* instance = creature->GetInstanceScript())
        {
            if (instance->GetData(TYPE_BARREL_DIVERSION) == DONE && instance->GetData(TYPE_THRALL_EVENT) == NOT_STARTED)
            {
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_ITEM_START, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                textId = GOSSIP_ID_START;
            }
            else if (instance->GetData(TYPE_THRALL_PART1) == DONE && instance->GetData(TYPE_THRALL_PART2) == NOT_STARTED)
            {
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_ITEM_SKARLOC1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
                textId = GOSSIP_ID_SKARLOC1;
            }
            else if (instance->GetData(TYPE_THRALL_PART2) == DONE && instance->GetData(TYPE_THRALL_PART3) == NOT_STARTED)
            {
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_ITEM_TARREN, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 3);
                textId = GOSSIP_ID_TARREN;
            }
        }

        player->SEND_GOSSIP_MENU(textId, creature->GetGUID());
        return true;
    }

    struct npc_thrall_old_hillsbradAI : public npc_escortAI
    {
        npc_thrall_old_hillsbradAI(Creature* creature) : npc_escortAI(creature), Summons(creature)
        {
            instance = creature->GetInstanceScript();
            HadMount = false;
            WaitingForEpoch = false;
            WipeTimer = 5000;
            WipeCounter = 0;
            me->setActive(true);
        }

        InstanceScript* instance;
        SummonList Summons;
        EventMap events;

        bool LowHp;
        bool HadMount;
        bool WaitingForEpoch;
        uint32 WipeTimer;
        uint32 WipeCounter;

        void Summon(uint32 entry, float x, float y, float z, float o, uint32 despawnType = TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT, uint32 despawnTime = 10000)
        {
            me->SummonCreature(entry, x, y, z, o, (TempSummonType)despawnType, despawnTime);
        }

        void WaypointReached(uint32 waypointId)
        {
            if (!instance)
                return;

            switch (waypointId)
            {
                case 8:
                    SetRun(false);
                    Summon(NPC_ARMORER, 2181.87f, 112.46f, 89.45f, 0.26f);
                    break;
                case 9:
                    Talk(SAY_TH_ARMORY);
                    me->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, THRALL_WEAPON_ITEM);
                    me->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 1, THRALL_SHIELD_ITEM);
                    break;
                case 10:
                    me->SetDisplayId(THRALL_MODEL_EQUIPPED);
                    break;
                case 11:
                    SetRun();
                    break;
                case 15:
                    Summon(MOB_ENTRY_RIFLE,   2200.28f, 137.37f, 87.93f, 5.07f);
                    Summon(MOB_ENTRY_WARDEN,  2197.44f, 131.83f, 87.93f, 0.78f);
                    Summon(MOB_ENTRY_VETERAN, 2203.62f, 135.40f, 87.93f, 3.70f);
                    Summon(MOB_ENTRY_VETERAN, 2200.75f, 130.13f, 87.93f, 1.48f);
                    break;
                case 21:
                    Summon(MOB_ENTRY_RIFLE,   2135.80f, 154.01f, 67.45f, 4.98f);
                    Summon(MOB_ENTRY_WARDEN,  2144.36f, 151.87f, 67.74f, 4.46f);
                    Summon(MOB_ENTRY_VETERAN, 2142.12f, 154.41f, 67.12f, 4.56f);
                    Summon(MOB_ENTRY_VETERAN, 2138.08f, 155.38f, 67.24f, 4.60f);
                    break;
                case 25:
                    Summon(MOB_ENTRY_RIFLE,   2102.98f, 192.17f, 65.24f, 6.02f);
                    Summon(MOB_ENTRY_WARDEN,  2108.48f, 198.75f, 65.18f, 5.15f);
                    Summon(MOB_ENTRY_VETERAN, 2106.11f, 197.29f, 65.18f, 5.63f);
                    Summon(MOB_ENTRY_VETERAN, 2104.18f, 194.82f, 65.18f, 5.75f);
                    break;
                case 29:
                    // Skarloc rides in with a warden and a veteran as bodyguards
                    Talk(SAY_TH_SKARLOC_MEET);
                    Summon(NPC_SKARLOC, 2036.48f, 271.22f, 63.43f, 5.27f, TEMPSUMMON_MANUAL_DESPAWN, 0);
                    break;
                case 30:
                    SetEscortPaused(true);
                    me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    SetRun(false);
                    break;
                case 31:
                    Talk(SAY_TH_MOUNTS_UP);
                    DoMount();
                    SetRun();
                    break;
                case 37:
                    Summon(MOB_ENTRY_WATCHMAN, 2124.26f, 522.16f, 56.87f, 3.99f);
                    Summon(MOB_ENTRY_WATCHMAN, 2121.69f, 525.37f, 57.11f, 4.01f);
                    Summon(MOB_ENTRY_SENTRY,   2124.65f, 524.55f, 56.63f, 3.98f);
                    break;
                case 59:
                    Summon(NPC_SKARLOC_MOUNT, 2488.64f, 625.77f, 58.26f, 4.71f, TEMPSUMMON_TIMED_DESPAWN, 10000);
                    DoUnmount();
                    HadMount = false;
                    SetRun(false);
                    break;
                case 60:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);
                    SetEscortPaused(true);
                    me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                    instance->SetData(TYPE_THRALL_PART2, DONE);
                    SetRun();
                    break;
                case 64:
                    SetRun(false);
                    break;
                case 68:
                    Summon(MOB_ENTRY_BARN_PROTECTOR, 2500.22f, 692.60f, 55.50f, 2.84f);
                    Summon(MOB_ENTRY_BARN_LOOKOUT,   2500.13f, 696.55f, 55.51f, 3.38f);
                    Summon(MOB_ENTRY_BARN_GUARDSMAN, 2500.55f, 693.64f, 55.50f, 3.14f);
                    Summon(MOB_ENTRY_BARN_GUARDSMAN, 2500.94f, 695.81f, 55.50f, 3.14f);
                    break;
                case 71:
                    SetRun();
                    break;
                case 81:
                    SetRun(false);
                    break;
                case 83:
                    Summon(MOB_ENTRY_CHURCH_PROTECTOR, 2627.33f, 646.82f, 56.03f, 4.28f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 5000);
                    Summon(MOB_ENTRY_CHURCH_LOOKOUT,   2624.14f, 648.03f, 56.03f, 4.50f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 5000);
                    Summon(MOB_ENTRY_CHURCH_GUARDSMAN, 2625.32f, 649.60f, 56.03f, 4.38f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 5000);
                    Summon(MOB_ENTRY_CHURCH_GUARDSMAN, 2627.22f, 649.00f, 56.03f, 4.34f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 5000);
                    break;
                case 84:
                    Talk(SAY_TH_CHURCH_END);
                    SetRun();
                    break;
                case 91:
                    me->SetWalk(true);
                    SetRun(false);
                    break;
                case 93:
                    Summon(MOB_ENTRY_INN_PROTECTOR, 2652.71f, 660.31f, 61.93f, 1.67f);
                    Summon(MOB_ENTRY_INN_LOOKOUT,   2648.96f, 662.59f, 61.93f, 0.79f);
                    Summon(MOB_ENTRY_INN_GUARDSMAN, 2657.36f, 662.34f, 61.93f, 2.68f);
                    Summon(MOB_ENTRY_INN_GUARDSMAN, 2656.39f, 659.77f, 61.93f, 2.61f);
                    break;
                case 94:
                    if (uint64 guid = instance->GetData64(DATA_TARETHA))
                        if (Creature* taretha = instance->instance->GetCreature(guid))
                            taretha->AI()->Talk(SAY_TA_ESCAPED, me->GetGUID());
                    break;
                case 95:
                    Talk(SAY_TH_MEET_TARETHA);
                    instance->SetData(TYPE_THRALL_PART3, DONE);
                    SetEscortPaused(true);      // resumes when the players talk to Taretha
                    break;
                case 96:
                    Talk(SAY_TH_EPOCH_WONDER);
                    break;
                case 97:
                    Talk(SAY_TH_EPOCH_KILL_TARETHA);
                    SetRun();
                    break;
                case 105:
                    // do not walk on to the end until Epoch Hunter is dead
                    if (instance->GetData(TYPE_THRALL_PART4) != DONE)
                    {
                        WaitingForEpoch = true;
                        SetEscortPaused(true);
                    }
                    break;
                case 106:
                    FinishEvent();
                    break;
                case 107:
                    Talk(SAY_TH_EVENT_COMPLETE);
                    break;
                case 108:
                    // last waypoint: event is over, Thrall leaves and must not respawn
                    instance->SetData(TYPE_THRALL_EVENT, DONE);
                    me->DespawnOrUnsummon(2000);
                    me->SetRespawnDelay(7 * DAY);
                    break;
            }
        }

        void FinishEvent()
        {
            // Taretha runs down and thanks everybody
            if (Creature* taretha = instance->instance->GetCreature(instance->GetData64(DATA_TARETHA)))
                if (Player* player = GetPlayerForEscort())
                    if (npc_escortAI* tarethaAI = CAST_AI(npc_escortAI, taretha->AI()))
                        tarethaAI->Start(false, true, player->GetGUID());

            // quest credit for "Escape from Durnholde"
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    player->KilledMonsterCredit(NPC_CREDIT_ESCAPE, 0);

            // Erozion appears to explain / complete the quest
            me->SummonCreature(NPC_EROZION, 2646.47f, 680.416f, 55.38f, 4.16f, TEMPSUMMON_TIMED_DESPAWN, 120000);
        }

        void Reset()
        {
            LowHp = false;
            events.Reset();

            if (HadMount)
                DoMount();

            if (!HasEscortState(STATE_ESCORT_ESCORTING))
            {
                DoUnmount();
                HadMount = false;
                me->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID, 0);
                me->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 1, 0);
                me->SetDisplayId(THRALL_MODEL_UNEQUIPPED);
                Summons.DespawnAll();
            }
            else
                Talk(SAY_TH_LEAVE_COMBAT);
        }

        void StartWP()
        {
            me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            SetEscortPaused(false);
        }

        void DoMount()
        {
            me->Mount(SKARLOC_MOUNT_MODEL);
            me->SetSpeed(MOVE_RUN, SPEED_MOUNT);
        }

        void DoUnmount()
        {
            me->Dismount();
            me->SetSpeed(MOVE_RUN, SPEED_RUN);
        }

        void EnterCombat(Unit* /*who*/)
        {
            Talk(SAY_TH_RANDOM_AGGRO);
            if (me->IsMounted())
            {
                DoUnmount();
                HadMount = true;
            }

            events.ScheduleEvent(EVENT_STRIKE, urand(2000, 4000));
            events.ScheduleEvent(EVENT_SHIELD_BLOCK, urand(8000, 14000));
        }

        void JustSummoned(Creature* summoned)
        {
            Summons.Summon(summoned);

            switch (summoned->GetEntry())
            {
                // these must not attack on their own: they are scripted / decorative
                case NPC_SKARLOC:
                case NPC_SKARLOC_MOUNT:
                case NPC_EROZION:
                case NPC_EPOCH:
                    break;
                // patrols that are only supposed to engage when they notice somebody
                case MOB_ENTRY_BARN_GUARDSMAN:
                case MOB_ENTRY_BARN_PROTECTOR:
                case MOB_ENTRY_BARN_LOOKOUT:
                    break;
                default:
                    summoned->AI()->AttackStart(me);
                    break;
            }
        }

        void SummonedCreatureDespawn(Creature* summoned)
        {
            Summons.Despawn(summoned);
        }

        void KilledUnit(Unit* /*victim*/)
        {
            Talk(SAY_TH_RANDOM_KILL);
        }

        void JustDied(Unit* slayer)
        {
            Summons.DespawnAll();

            if (instance)
                instance->SetData(TYPE_THRALL_EVENT, FAIL);

            // no yell if he was killed on purpose (everybody dead / end of the event)
            if (slayer == me)
                return;

            Talk(SAY_TH_RANDOM_DIE);
        }

        // true when at least one player is alive inside the instance
        bool AnyPlayerAlive()
        {
            Map::PlayerList const& players = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (OH_IsAlive(player))
                        return true;
            return false;
        }

        void UpdateAI(const uint32 diff)
        {
            npc_escortAI::UpdateAI(diff);

            // resume after Epoch Hunter has died
            if (WaitingForEpoch && instance && instance->GetData(TYPE_THRALL_PART4) == DONE)
            {
                WaitingForEpoch = false;
                SetEscortPaused(false);
            }

            // group wipe -> the escort is over, Thrall resets to his cell
            if (HasEscortState(STATE_ESCORT_ESCORTING) && OH_IsAlive(me))
            {
                if (WipeTimer <= diff)
                {
                    WipeTimer = 5000;
                    if (!AnyPlayerAlive())
                    {
                        if (++WipeCounter >= 6)         // 30 seconds without a living player
                        {
                            me->Kill(me);
                            return;
                        }
                    }
                    else
                        WipeCounter = 0;
                }
                else
                    WipeTimer -= diff;
            }

            if (!UpdateVictim())
                return;

            if (!LowHp && HealthBelowPct(20))
            {
                Talk(SAY_TH_RANDOM_LOW_HP);
                LowHp = true;
            }

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_STRIKE:
                        DoCastVictim(SPELL_STRIKE);
                        events.ScheduleEvent(EVENT_STRIKE, urand(5000, 8000));
                        break;
                    case EVENT_SHIELD_BLOCK:
                        DoCast(me, SPELL_SHIELD_BLOCK);
                        events.ScheduleEvent(EVENT_SHIELD_BLOCK, urand(20000, 30000));
                        break;
                }
            }

            DoMeleeAttackIfReady();
        }
    };
};

/*######
## npc_taretha
######*/

enum Taretha
{
    GOSSIP_ID_EPOCH1        = 9610,
    GOSSIP_ID_EPOCH2        = 9613,
    GOSSIP_ID_TARETHA_IDLE  = 9610
};

#define GOSSIP_ITEM_EPOCH1      "Strange wizard?"
#define GOSSIP_ITEM_EPOCH2      "We'll get you out. Taretha. Don't worry. I doubt the wizard would wander too far away."

class npc_taretha : public CreatureScript
{
public:
    npc_taretha() : CreatureScript("npc_taretha") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_tarethaAI(creature);
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        InstanceScript* instance = creature->GetInstanceScript();

        if (action == GOSSIP_ACTION_INFO_DEF + 1)
        {
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_ITEM_EPOCH2, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 2);
            player->SEND_GOSSIP_MENU(GOSSIP_ID_EPOCH2, creature->GetGUID());
        }
        else if (action == GOSSIP_ACTION_INFO_DEF + 2)
        {
            player->CLOSE_GOSSIP_MENU();

            if (instance && instance->GetData(TYPE_THRALL_EVENT) == IN_PROGRESS
                && instance->GetData(TYPE_THRALL_PART3) == DONE
                && instance->GetData(TYPE_THRALL_PART4) == NOT_STARTED)
            {
                instance->SetData(TYPE_THRALL_PART4, IN_PROGRESS);

                if (instance->GetData64(DATA_EPOCH) == 0)
                    creature->SummonCreature(NPC_EPOCH, 2639.13f, 698.55f, 65.43f, 4.59f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 600000);

                if (uint64 thrallGuid = instance->GetData64(DATA_THRALL))
                    if (Creature* thrall = instance->instance->GetCreature(thrallGuid))
                        if (npc_thrall_old_hillsbrad::npc_thrall_old_hillsbradAI* ai =
                            CAST_AI(npc_thrall_old_hillsbrad::npc_thrall_old_hillsbradAI, thrall->AI()))
                            ai->StartWP();
            }
        }
        else
            player->CLOSE_GOSSIP_MENU();

        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        uint32 textId = GOSSIP_ID_TARETHA_IDLE;

        InstanceScript* instance = creature->GetInstanceScript();
        if (instance && instance->GetData(TYPE_THRALL_PART3) == DONE && instance->GetData(TYPE_THRALL_PART4) == NOT_STARTED)
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_ITEM_EPOCH1, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);

        player->SEND_GOSSIP_MENU(textId, creature->GetGUID());
        return true;
    }

    struct npc_tarethaAI : public npc_escortAI
    {
        npc_tarethaAI(Creature* creature) : npc_escortAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        InstanceScript* instance;

        void WaypointReached(uint32 waypointId)
        {
            switch (waypointId)
            {
                case 6:
                    Talk(SAY_TA_FREE);
                    break;
                case 7:
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
                    me->DespawnOrUnsummon(30000);
                    break;
            }
        }

        void Reset() {}
        void EnterCombat(Unit* /*who*/) {}

        void UpdateAI(const uint32 diff)
        {
            npc_escortAI::UpdateAI(diff);
        }
    };
};

void AddSC_old_hillsbrad()
{
    new npc_erozion();
    new npc_thrall_old_hillsbrad();
    new npc_taretha();
}
