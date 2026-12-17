/* Hour of Twilight - Thrall + trash scripts (rewrite 2)

   WHY THE FIRST VERSION FAILED
    - the first waypoint was Thrall's own spawn position, so the movement never started and the escort died after
      his first line;
    - his support code only ran from EnterCombat(), but a friendly Thrall never enters combat -> no help at all;
    - gossip depended on a saved "stage" that could be stuck on a walking stage after a restart.

   HOW IT WORKS NOW
    - One Thrall (54548). Every stop of the route is a position taken from the sniffed Thrall / trash spawns in the DB.
    - Gossip option depends on the stage; walking stages are never saved (see instance Load()).
    - Legs longer than HOT_MAX_WALK are done with a short teleport (route between those points is not in the sniff),
      shorter legs are walked with MovePoint plus a watchdog that teleports if he gets stuck.
    - During a boss fight Thrall supports from a timer driven by the encounter state (no combat needed):
        Arcurion   : Lava Burst kills a Frozen Servitor every few seconds (paused while he is in the Icy Tomb)
        Asira      : Lava Burst on the boss, Rising Fire Totem, self heal
        Benedictus : Water Shell on request, Chain Lightning on orbs, Cleanse Spirit
*/

#include "ScriptPCH.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "hour_of_twilight.h"

enum ThrallTexts
{
    SAY_THRALL_START         = 0,
    SAY_THRALL_ARCURION_DONE = 1,
    SAY_THRALL_ASIRA_DONE    = 2,
    SAY_THRALL_BENEDICTUS    = 3
};

enum ThrallEvents
{
    EVENT_T_SERVITOR = 1,
    EVENT_T_LAVA_BURST,
    EVENT_T_HEALING_WAVE,
    EVENT_T_TOTEM,
    EVENT_T_CHAIN_LIGHTNING,
    EVENT_T_CLEANSE
};

enum ThrallMisc
{
    FIGHT_NONE       = 0,
    FIGHT_ARCURION   = 1,
    FIGHT_ASIRA      = 2,
    FIGHT_BENEDICTUS = 3,

    HOT_MAX_WALK     = 170,     // yards; longer legs are teleported
    HOT_STEP_TIME    = 4000     // ms of grace per yard-free check
};

struct HotPoint { float x, y, z, o; };

// ---------------------------------------------------------------------------
//  Route anchors (all sniffed positions from the DB dump, see README)
// ---------------------------------------------------------------------------
// start -> ice wall (Thrall 55779 spawn) -> Arcurion arena (22y in front of the boss, z of the boss platform)
static HotPoint const PathToArcurion[] =
{
    { 4864.29f, 159.245f, 97.5313f, 3.8f },
    { 4782.00f,  79.000f, 66.5000f, 3.9f }
};
// Arcurion arena -> Asira gauntlet (assassin / thug / bruiser packs) -> Thrall 54972 spawn next to Asira's arena
static HotPoint const PathToAsira[] =
{
    { 4393.00f, 427.000f, 19.0000f, 4.0f },
    { 4366.00f, 473.000f, -5.0000f, 4.0f },
    { 4309.00f, 482.000f, -8.0000f, 3.2f },
    { 4342.00f, 568.000f,  0.0000f, 3.1f },
    { 4268.00f, 566.000f, -6.5000f, 3.1f }
};
// next to the last Time Transit Device (Hargoth / Tawn / Earthcaller group)
static HotPoint const BenedictusStart = { 3926.00f, 288.000f, 10.0000f, 3.1f };
// down the ramp (tentacles / borers / faceless) to Thrall 54971 spawn next to Benedictus
static HotPoint const PathToBenedictus[] =
{
    { 3850.00f, 279.000f, -14.0000f, 3.1f },
    { 3816.00f, 319.000f, -34.0000f, 3.1f },
    { 3749.00f, 291.000f, -76.0000f, 3.1f },
    { 3718.00f, 281.000f, -98.0000f, 3.1f },
    { 3563.01f, 274.590f, -115.882f, 3.1f }
};

class npc_thrall_hot : public CreatureScript
{
public:
    npc_thrall_hot() : CreatureScript("npc_thrall_hot") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        player->PrepareQuestMenu(creature->GetGUID());

        InstanceScript* instance = creature->GetInstanceScript();
        uint32 stage = instance ? instance->GetData(DATA_ESCORT_STAGE) : ESCORT_NONE;

        switch (stage)
        {
            case ESCORT_INTRO:
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "We are ready, Thrall. Lead the way.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                break;
            case ESCORT_ARCURION_DONE:
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Arcurion is dead. Lead on, Thrall.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                break;
            case ESCORT_ASIRA_DONE:
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Asira is dead. Where to now?", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                break;
            case ESCORT_AT_BENEDICTUS_START:
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "We are ready for the Archbishop.", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
                break;
            default:
                break;
        }

        player->SEND_GOSSIP_MENU(player->GetGossipTextId(creature), creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == GOSSIP_ACTION_INFO_DEF + 1 && creature->AI())
            creature->AI()->DoAction(ACTION_THRALL_ESCORT_START);
        player->CLOSE_GOSSIP_MENU();
        return true;
    }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_thrall_hotAI(creature);
    }

    struct npc_thrall_hotAI : public ScriptedAI
    {
        npc_thrall_hotAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
            placed = false;
            walking = false;
            tombed = false;
            path = NULL;
            pathLen = 0;
            pathIdx = 0;
            hopTimer = 0;
            lastFight = FIGHT_NONE;
            lastStage = 0;
            stageAfterPath = 0;
        }

        InstanceScript* instance;
        EventMap events;
        HotPoint const* path;
        uint8 pathLen;
        uint8 pathIdx;
        uint32 hopTimer;
        uint32 lastFight;
        uint32 lastStage;
        uint32 stageAfterPath;
        bool placed;
        bool walking;
        bool tombed;

        void Reset()
        {
            events.Reset();
            lastFight = FIGHT_NONE;
            me->SetReactState(REACT_PASSIVE);
        }

        // ------------------------------------------------------------ helpers
        uint32 Stage() const { return instance ? instance->GetData(DATA_ESCORT_STAGE) : ESCORT_NONE; }
        void SetStage(uint32 s) { if (instance) instance->SetData(DATA_ESCORT_STAGE, s); }

        void SetTalkable(bool on)
        {
            if (on)
                me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
            else
                me->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }

        void Teleport(HotPoint const& p)
        {
            me->NearTeleportTo(p.x, p.y, p.z, p.o);
            me->SetHomePosition(p.x, p.y, p.z, p.o);
        }

        // after a restart Thrall respawns at the start: put him where the stage says he should be
        void RestoreToStage()
        {
            switch (Stage())
            {
                case ESCORT_AT_ARCURION:
                case ESCORT_ARCURION_DONE:
                    Teleport(PathToArcurion[1]);
                    break;
                case ESCORT_AT_ASIRA:
                case ESCORT_ASIRA_DONE:
                    Teleport(PathToAsira[4]);
                    break;
                case ESCORT_AT_BENEDICTUS_START:
                    Teleport(BenedictusStart);
                    break;
                case ESCORT_AT_BENEDICTUS:
                case ESCORT_BENEDICTUS_DONE:
                    Teleport(PathToBenedictus[4]);
                    break;
                default:
                    break;
            }
            lastStage = 0;
        }

        // gossip is only offered in stages that have an option; quests can always be handed in
        void RefreshFlags()
        {
            uint32 st = Stage();
            lastStage = st;
            bool talk = (st == ESCORT_INTRO || st == ESCORT_ARCURION_DONE || st == ESCORT_ASIRA_DONE ||
                         st == ESCORT_AT_BENEDICTUS_START || st == ESCORT_BENEDICTUS_DONE);
            SetTalkable(talk);
            if (!talk)
                me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_QUESTGIVER);
        }

        // ------------------------------------------------------------ walking
        void StartPath(HotPoint const* p, uint8 len, uint32 walkingStage, uint32 arrivedStage)
        {
            path = p;
            pathLen = len;
            pathIdx = 0;
            stageAfterPath = arrivedStage;
            walking = true;
            SetStage(walkingStage);
            SetTalkable(false);
            me->SetWalk(false);
            GoToHop();
        }

        void GoToHop()
        {
            HotPoint const& p = path[pathIdx];
            float dist = me->GetDistance(p.x, p.y, p.z);

            if (dist > HOT_MAX_WALK)
            {
                // the route between these two sniffed points is not in the DB: short hop instead of a blind walk
                Teleport(p);
                hopTimer = 500;
                return;
            }

            me->GetMotionMaster()->MovePoint(pathIdx, p.x, p.y, p.z);
            // watchdog: yards / run speed (~7 y/s) + margin
            hopTimer = uint32(dist / 7.0f * 1000.0f) + 6000;
        }

        void NextHop()
        {
            ++pathIdx;
            if (pathIdx < pathLen)
                GoToHop();
            else
                FinishPath();
        }

        void FinishPath()
        {
            walking = false;
            hopTimer = 0;
            HotPoint const& last = path[pathLen - 1];
            me->SetHomePosition(last.x, last.y, last.z, last.o);
            me->SetFacingTo(last.o);
            SetStage(stageAfterPath);
            lastStage = 0;          // forces the flag refresh in UpdateAI
        }

        void MovementInform(uint32 type, uint32 id)
        {
            if (type != POINT_MOTION_TYPE || !walking || id != pathIdx)
                return;
            NextHop();
        }

        void DoAction(const int32 action)
        {
            switch (action)
            {
                case ACTION_THRALL_ESCORT_START:
                    if (walking)
                        return;
                    switch (Stage())
                    {
                        case ESCORT_INTRO:
                            Talk(SAY_THRALL_START);
                            StartPath(PathToArcurion, 2, ESCORT_TO_ARCURION, ESCORT_AT_ARCURION);
                            break;
                        case ESCORT_ARCURION_DONE:
                            Talk(SAY_THRALL_ARCURION_DONE);
                            StartPath(PathToAsira, 5, ESCORT_TO_ASIRA, ESCORT_AT_ASIRA);
                            break;
                        case ESCORT_ASIRA_DONE:
                            // the way to the Archbishop is a drake flight in retail: Thrall goes ahead to the last
                            // Time Transit Device, the group follows through the device that is now unlocked
                            Talk(SAY_THRALL_ASIRA_DONE);
                            Teleport(BenedictusStart);
                            SetStage(ESCORT_AT_BENEDICTUS_START);
                            lastStage = 0;
                            break;
                        case ESCORT_AT_BENEDICTUS_START:
                            Talk(SAY_THRALL_BENEDICTUS);
                            StartPath(PathToBenedictus, 5, ESCORT_TO_BENEDICTUS, ESCORT_AT_BENEDICTUS);
                            break;
                        default:
                            break;
                    }
                    break;

                case ACTION_THRALL_WATER_SHELL:
                    if (!tombed)
                    {
                        me->InterruptNonMeleeSpells(false);
                        DoCast(me, SPELL_THRALL_WATER_SHELL);
                    }
                    break;

                case ACTION_THRALL_PHASE2:
                    events.CancelEvent(EVENT_T_CHAIN_LIGHTNING);
                    break;

                case ACTION_THRALL_TOMB:
                    tombed = true;
                    break;

                case ACTION_THRALL_FREE:
                    tombed = false;
                    break;
            }
        }

        // ------------------------------------------------------------ fight support
        uint32 CurrentFight() const
        {
            if (!instance)
                return FIGHT_NONE;
            if (instance->GetData(DATA_ARCURION_EVENT) == IN_PROGRESS)   return FIGHT_ARCURION;
            if (instance->GetData(DATA_ASIRA_EVENT) == IN_PROGRESS)      return FIGHT_ASIRA;
            if (instance->GetData(DATA_ARCHBISHOP_EVENT) == IN_PROGRESS) return FIGHT_BENEDICTUS;
            return FIGHT_NONE;
        }

        void ScheduleFight(uint32 fight)
        {
            events.Reset();
            tombed = false;
            switch (fight)
            {
                case FIGHT_ARCURION:
                    events.ScheduleEvent(EVENT_T_SERVITOR, 9000);
                    break;
                case FIGHT_ASIRA:
                    events.ScheduleEvent(EVENT_T_LAVA_BURST, 4000);
                    events.ScheduleEvent(EVENT_T_TOTEM, 8000);
                    events.ScheduleEvent(EVENT_T_HEALING_WAVE, 6000);
                    break;
                case FIGHT_BENEDICTUS:
                    events.ScheduleEvent(EVENT_T_CHAIN_LIGHTNING, 9000);
                    events.ScheduleEvent(EVENT_T_CLEANSE, 10000);
                    break;
                default:
                    break;
            }
        }

        Creature* FindOrb()
        {
            if (Creature* c = me->FindNearestCreature(NPC_PURIFYING_LIGHT, 80.0f, true))
                return c;
            return me->FindNearestCreature(NPC_CORRUPTING_TWILIGHT, 80.0f, true);
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            // Thrall must never die
            if (damage >= me->GetHealth())
                damage = me->GetHealth() - 1;
        }

        void UpdateAI(const uint32 diff)
        {
            if (!placed)
            {
                placed = true;
                RestoreToStage();
            }

            if (!walking && Stage() != lastStage)
                RefreshFlags();

            // ---- walking watchdog
            if (walking && hopTimer)
            {
                if (hopTimer <= diff)
                {
                    // stuck (no mmaps / blocked): jump to the hop point and carry on
                    Teleport(path[pathIdx]);
                    NextHop();
                }
                else
                    hopTimer -= diff;
            }

            // ---- encounter support
            uint32 fight = CurrentFight();
            if (fight != lastFight)
            {
                lastFight = fight;
                ScheduleFight(fight);
            }

            if (!fight || walking)
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_T_SERVITOR:
                        if (!tombed)
                            if (Creature* servitor = me->FindNearestCreature(NPC_FROZEN_SERVITOR, 150.0f, true))
                            {
                                DoCast(servitor, SPELL_THRALL_LAVA_BURST, true);
                                servitor->DespawnOrUnsummon(1200);
                            }
                        events.ScheduleEvent(EVENT_T_SERVITOR, 7000);
                        break;

                    case EVENT_T_LAVA_BURST:
                        if (!tombed)
                            if (Creature* boss = ObjectAccessor::GetCreature(*me, instance->GetData64(DATA_ASIRA)))
                                DoCast(boss, SPELL_THRALL_LAVA_BURST, true);
                        events.ScheduleEvent(EVENT_T_LAVA_BURST, 8000);
                        break;

                    case EVENT_T_TOTEM:
                        DoCast(me, SPELL_THRALL_RISING_FIRE_TOTEM, true);
                        events.ScheduleEvent(EVENT_T_TOTEM, 25000);
                        break;

                    case EVENT_T_HEALING_WAVE:
                        if (me->HealthBelowPct(70))
                            DoCast(me, SPELL_THRALL_HEALING_WAVE, true);
                        events.ScheduleEvent(EVENT_T_HEALING_WAVE, 6000);
                        break;

                    case EVENT_T_CHAIN_LIGHTNING:
                        if (!tombed)
                            if (Creature* orb = FindOrb())
                            {
                                DoCast(orb, SPELL_THRALL_CHAIN_LIGHTNING, true);
                                if (orb->AI())
                                    orb->AI()->DoAction(ACTION_BLAST_ORB_RELEASE);
                            }
                        events.ScheduleEvent(EVENT_T_CHAIN_LIGHTNING, 4000);
                        break;

                    case EVENT_T_CLEANSE:
                        DoCast(me, SPELL_THRALL_CLEANSE_SPIRIT, true);
                        events.ScheduleEvent(EVENT_T_CLEANSE, 8000);
                        break;
                }
            }
        }
    };
};

/* ---------------------------------------------------------------------------
   Crystalline Elemental (guards the first ice-wall area)
   --------------------------------------------------------------------------- */
enum TrashSpells
{
    SPELL_IMPALE = 104019
};

class npc_hot_crystalline_elemental : public CreatureScript
{
public:
    npc_hot_crystalline_elemental() : CreatureScript("npc_hot_crystalline_elemental") { }

    struct npc_hot_crystalline_elementalAI : public ScriptedAI
    {
        npc_hot_crystalline_elementalAI(Creature* c) : ScriptedAI(c) { }

        uint32 impaleTimer;

        void Reset()
        {
            impaleTimer = 5000;
        }

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            if (impaleTimer <= diff)
            {
                if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 40.0f, true))
                    DoCast(target, SPELL_IMPALE);
                impaleTimer = 10000;
            }
            else
                impaleTimer -= diff;

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_hot_crystalline_elementalAI(creature);
    }
};

void AddSC_trash_mobs_hot()
{
    new npc_thrall_hot();
    new npc_hot_crystalline_elemental();
}
