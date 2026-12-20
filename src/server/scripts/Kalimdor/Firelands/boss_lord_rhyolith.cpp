/*
 * Copyright (C) 2013 WoW Source  <http://wowsource.info/>
 *
 *
 * Dont Share The SourceCode
 * and read our WoWSource Terms
 *
 */

#include "ScriptPCH.h"
#include "WorldPacket.h"
#include "firelands.h"
#include "SpellAuraEffects.h"
#include "MoveSplineInit.h"  
#include "Vehicle.h"
#include "Unit.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptedEscortAI.h"
#include "Cell.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "CombatAI.h"
#include "PassiveAI.h"
#include "ObjectMgr.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Vehicle.h"
#include "VehicleDefines.h"
#include "Spell.h"
#include "Player.h"
#include "Map.h"
#include "InstanceScript.h"

enum Yells
{
    /*
     Lord Rhyolith yells: Augh - smooshy little pests, look what you've done!
     Lord Rhyolith yells: Broken. Mnngghhh... broken...
     Lord Rhyolith yells: Buuurrrnn!
     Lord Rhyolith yells: Eons I have slept undisturbed... Now this... Creatures of flesh, now you will BURN!
     Lord Rhyolith yells: Finished.
     Lord Rhyolith yells: Graaahh!
     Lord Rhyolith yells: Hah? Hruumph? Soft little fleshy-things? Here? Nuisances, nuisances!
     Lord Rhyolith yells: I'll crush you underfoot!
     Lord Rhyolith yells: Oh you little beasts...
     Lord Rhyolith yells: Oww now hey.
     Lord Rhyolith yells: Sear the flesh from their tiny frames.
     Lord Rhyolith yells: So soft!
     Lord Rhyolith yells: Squeak, little pest.
     Lord Rhyolith yells: Stomp now.
     Lord Rhyolith yells: Succumb to living flame.
     Lord Rhyolith yells: Uurrghh now you... you infuriate me!
     */
   YELL_AGGRO = 0, 
   YELL_KILLED = 1, 
   YELL_DIED = 2, 
   YELL_PHASE2 = 3,

   
   SAY_EMOTE_SUPERHEATED  = 16,
   SAY_EMOTE_VOLCANO      = 17,
   SAY_EMOTE_MAGMA        = 18
};

enum Spells
{
    /*** Boss spells ***/
    SPELL_ORIENTATION_BAR = 98226, // On self at beginning.

    SPELL_OBSIDIAN_ARMOR = 98632,
    SPELL_CONCUSSIVE_STOMP = 97282,  //link w/ volcanic birth 98010 makes vulcanoes in 15y.
    SPELL_DRINK_MAGMA = 98034,
    SPELL_MOLTEN_SPEW = 98043,
    SPELL_SUPERHEATED = 101304, //enrage 8/10 min.
    SPELL_IMMOLATION = 99846,
    SPELL_TURNING_FLAME = 98837,
    SPELL_UNLEASHED_FLAME = 100974, //only hc.
    SPELL_HEATED_VOLCANO = 98493,  //kill volcanoes, makes lava line and they despawn.
    SPELL_LAVA_LINE = 100650, //'line' of lava from crater after stepping on volcano.
    SPELL_THERMAL_IGNITION = 98135,  //summ fragment of rhyolith
    SPELL_THERMAL_IGNITION2 = 98553,  //summ spark of rhyolith
    SPELL_VOLCANIC_BIRTH = 98045,  //summ volcanoes
    SPELL_LAVA_TUBE = 98265,

    /*** Minion spells ***/
    SPELL_FUSE = 99875, // liq obsidian
    SPELL_MELTDOWN = 98646, // fragm of rhyolith
    SPELL_IMOLATION = 98597, // spark of rhyolith
    SPELL_INFERNAL_RAGE = 98596, // spark
    SPELL_ERUPTION = 98264, // volcano before erupt
    SPELL_ERRUPTION = 80800, // volcano erupt
    SPELL_MAGMA = 98472, // periodic volcano cast on spawn
    SPELL_MAGMA_FLOW = 97225, // cosmetic lava
    SPELL_MOLTEN_ARMOR = 101157, // increase damage made by rhyolith, debuff on boss
    SPELL_LAVA_STRIKE = 98492,
    SPELL_SMOKE_VOLCAN = 97699,
    SPELL_VISUAL_VOLCAN = 98250,
    SPELL_VOLCAN_CHECK_ACTIVE = 98400,
    SPELL_LAVA_FLOW = 97230,
    SPELL_LAVA_FLOW_CHECK = 97225
};

enum Events
{
    /*** Rhyolith ***/
    EVENT_PHASE_1 = 1, EVENT_PHASE_2, EVENT_SUPERHEATED,

    // Phase 1
    EVENT_CONCUSSIVE_STOMP,
    EVENT_CONCUSSIVE_STOMP_VOLCAN,
    EVENT_THERMAL_IGNITION,
    EVENT_THERMAL_IGNITION2,

    // Phase 2
    EVENT_UNLEASHED_FLAME,
    EVENT_IMMOLATION,
    EVENT_CONCUSSIVE_STOMP2,

    /*** Volcano ***/
    EVENT_ERRUPTION_START,
    EVENT_ERRUPTION_END,
    EVENT_CRATER,
    EVENT_LAVA_STRIKE,

    /*** Crater ***/
    EVENT_ACTIVATE_CRATER,
    EVENT_LAVA_LINE,
    EVENT_LAVA_LINES_BLOW,
    EVENT_DESPAWN_CRATER,
    EVENT_CHECK_NEAR_PLAYER,
    EVENT_DESPAWN_LINE,

    /*** Spark of Rhyolith ***/
    EVENT_INFERNAL_RAGE,
    EVENT_IMOLATION,

    /*** Combat ***/
    EVENT_ZONE_COMBAT,
        EVENT_RHYOLITE_FRAGMENT, // legendary quest
    EVENT_HEATED_VOLCANO
};
enum RhyolithActions
{
    ACTION_ACTIVATE_VOLCANO = 1
};
enum RhyolithMisc
{
    OBSIDIAN_ARMOR_STACKS = 80,         // 80 stacks, 1% less damage taken per stack
    OBSIDIAN_ARMOR_ACTIVE_VOLCANO = 16  // stacks lost when he crushes an ACTIVE volcano
};

enum Phases
{
    PHASE_0 = 0, PHASE_1 = 1, PHASE_2 = 2
};

enum Misc
{
    MODEL_DEFAULT = 38414, MODEL_PHASE2 = 38594
};

const Position CenterPlatform[1] =
{
{ -368.220f, -322.986f, 100.281f, 0 } };

// Speed

const float speedRateLow = 0.2f;
const float speedRateNormal = 1.0f;

// Timers

// phase 1
const int timerConcussiveStomp = 30000;
const int timerSuperheated = 10000;       // Superheated stack interval
const int timerThermalIgnition = 23000;   // Fragment wave interval (retail: 20-25 sec between Thermal Ignitions)
const int timerThermalIgnition2 = 23000;  // Spark wave interval
const int timerSuperheatedInitial = 300000; // soft enrage: 5 minutes on heroic, 6 on normal (see EnterCombat)
const uint32 timerDrinkMagmaLock = 20000;   // after he has drunk, he cannot drink again for this long
const uint8 SPEW_TICKS = 4;                 // Drink Magma lasts 4 seconds

// Phase 2 timers are randomized per encounter, not at server startup.

// Spark of Rhyolith
const int timerInfernalRage = 5000;

#define EMOTE_SUPERHEATED       "Lord Rhyolith grows impatient and becomes Superheated!"
#define EMOTE_VOLCANO           "Lord Rhyolith extinguishes a nearby volcano!"
#define EMOTE_MAGMA             "Lord Rhyolith reaches towards the magma beyond his platform!"
#define EMOTE_PHASE2            "Lord Rhyolith loses his Obsidian Armor and is now exposed!"

// ---------------------------------------------------------------------------------------------
//  Lord Rhyolith (rewritten)
//
//  * The body (52558) is not attackable in phase 1. The two feet (Left Foot 52577 / Right Foot 53087)
//    are normal, separate creatures that are placed beside the body and follow it. They are targetable
//    and can be attacked with melee, ranged and spells. They are NOT vehicle passengers any more, so
//    no vehicle seat flag can hide them.
//  * All damage the feet take goes into ONE shared health pool (the body). Each foot always shows the
//    same health percentage. At 25% the armor shatters and phase 2 starts.
//  * Damage on the left foot turns him left, damage on the right foot turns him right. The turning is a
//    "balance" value (the Direction Gauge on the player's alternate power bar) that moves back to
//    the center by itself.
//  * Obsidian Armor: 80 stacks, -1% damage taken per stack, shared by the body and both feet.
//    Crushing an active volcano removes 16 stacks (see npc_rhyolith_volcano).
//
//  The constants below are the values to tune if the feet look wrong in-game.
// ---------------------------------------------------------------------------------------------
const float FOOT_SIDE_DISTANCE = 8.0f;        // distance of each foot from the body (sideways)
const float FOOT_BOUNDING_RADIUS = 3.5f;      // size of the feet "hitbox" (set by the script, no DBC needed)
const float FOOT_COMBAT_REACH = 9.0f;         // melee reach to the feet (they are at knee height now)
const float FOOT_KNEE_HEIGHT = 8.0f;          // the feet are raised from his feet to his knees by this height
const float STEER_FULL_DEFLECTION = 0.03f;    // part of his max health in damage that turns the gauge fully
const float STEER_MAX_TURN_RATE = 0.5f;       // radians per second at full deflection
const float STEER_DECAY_RATE = 0.25f;         // the gauge goes back to center by this part per second
const float PLATFORM_EDGE_DISTANCE = 49.0f;   // from the center of the platform: he drinks lava beyond this

enum FootData
{
    FOOT_DATA_LEFT_DAMAGE = 1,
    FOOT_DATA_RIGHT_DAMAGE = 2,
    FOOT_DATA_BOSS_PHASE = 3    // GetData(): the phase of the boss
};

const uint32 timerStompPhase1 = 30000;   // Concussive Stomp in phase 1: every 30 seconds (retail). It used to be 20.
const uint32 timerStompPhase2 = 10000;   // in phase 2 he slams every 10 seconds
const float PHASE2_DAMAGE_PCT = 30.0f;   // phase 2: he rages: +30% damage ...
const float PHASE2_HASTE_PCT = 25.0f;    // ... and attacks 25% faster

class boss_lord_rhyolith: public CreatureScript
{
    public:
        boss_lord_rhyolith() :
                CreatureScript("boss_lord_rhyolith")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new boss_lord_rhyolithAI(creature);
        }

        struct boss_lord_rhyolithAI: public BossAI
        {
                boss_lord_rhyolithAI(Creature* c) :
                        BossAI(c, DATA_LORD_RHYOLITH)
                {
                    leftFootGuid = 0;
                    rightFootGuid = 0;
                    Phase = PHASE_0;
                    phaseTwo = false;
                    armorApplied = false;
                    armorGone = false;
                    feetHidden = false;
                    kneeSet[0] = kneeSet[1] = false;
                    lastMoveCommand = 0;
                    lastMoveHeading = 0.0f;
                    raged = false;
                    lavaFlow = false;
                    balance = 0.0f;
                    heading = 0.0f;
                    steerAccum = 0;
                    moveTimer = 0;
                    footTimer = 0;
                    barTimer = 0;
                    spewTimer = 0;
                    spewTicks = 0;
                    edgeLock = 0;
                    Reset();
                }

                Phases Phase;
                uint64 leftFootGuid;
                uint64 rightFootGuid;
                bool phaseTwo;
                bool armorApplied;
                bool armorGone; // all Obsidian Armor was crushed away before the 25% shatter
                bool feetHidden;
                bool kneeSet[2];   // the foot was already raised to the knee for the current boarding
                uint32 lastMoveCommand;
                float lastMoveHeading;

                bool raged;     // phase 2 rage is applied

                bool lavaFlow;
                float balance;  // -100 (full right) .. +100 (full left)
                float heading;  // where he walks to (radians)
                uint32 steerAccum;
                uint32 moveTimer;
                uint32 footTimer;
                uint32 barTimer;
                uint32 spewTimer;
                uint8 spewTicks;      // Molten Spew ticks left of the current Drink Magma
                uint32 edgeLock;      // cooldown before he may drink magma again

                // ----------------------------------------------------------------- feet
                // The feet (Left Foot 52577 / Right Foot 53087) are placed in the vehicle seats of the body
                // (seat 0 = left, seat 1 = right): this is what puts them exactly on his feet and makes them walk
                // exactly like him. A passenger of a vehicle gets UNIT_STATE_ONVEHICLE, which is part of
                // UNIT_STATE_UNATTACKABLE (nobody can target or hit it), so that state is removed again and again.
                Creature* GetFoot(bool left)
                {
                    uint64 guid = left ? leftFootGuid : rightFootGuid;
                    return guid ? ObjectAccessor::GetCreature(*me, guid) : NULL;
                }

                // the feet are spawned in the database; they are found (alive or dead), a missing one is summoned
                Creature* FindFoot(bool left)
                {
                    if (Creature* foot = GetFoot(left))
                        return foot;

                    uint32 entry = left ? NPC_LEFT_LEG : NPC_RIGHT_LEG;
                    Creature* foot = me->FindNearestCreature(entry, 5000.0f, true);
                    if (!foot)
                        foot = me->FindNearestCreature(entry, 5000.0f, false);
                    if (!foot)
                        foot = me->SummonCreature(entry, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
                                me->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN);

                    if (foot)
                        (left ? leftFootGuid : rightFootGuid) = foot->GetGUID();
                    return foot;
                }

                void GetFootPosition(bool left, float& x, float& y, float& z)
                {
                    float angle = me->GetOrientation() + (left ? float(M_PI) / 2.0f : -float(M_PI) / 2.0f);
                    x = me->GetPositionX() + cos(angle) * FOOT_SIDE_DISTANCE;
                    y = me->GetPositionY() + sin(angle) * FOOT_SIDE_DISTANCE;
                    z = me->GetPositionZ();
                }

                // The seat of a foot is at his feet. The offset of the passenger is raised, so the foot sits at the knee.
                // (the server position follows t_pos, the client gets the new offset with a transport spline,
                // exactly like Vehicle::AddPassenger sends the seat offset)
                void RaiseFootToKnee(Creature* foot)
                {
                    foot->m_movementInfo.t_pos.m_positionZ += FOOT_KNEE_HEIGHT;

                    Movement::MoveSplineInit init(foot);
                    init.DisableTransportPathTransformations();
                    init.MoveTo(foot->m_movementInfo.t_pos.GetPositionX(), foot->m_movementInfo.t_pos.GetPositionY(),
                            foot->m_movementInfo.t_pos.GetPositionZ(), false, true);
                    init.SetFacing(0.0f);
                    init.SetTransportEnter();
                    init.Launch();
                }

                // both feet exist, are alive, sit in their seats and can be attacked
                void UpdateFeet()
                {
                    if (Phase == PHASE_2)
                        return;

                    for (uint8 i = 0; i < 2; ++i)
                    {
                        bool left = (i == 0);
                        Creature* foot = FindFoot(left);
                        if (!foot)
                            continue;

                        if (!foot->isAlive())
                        {
                            foot->Respawn(true);
                            continue; // boards on the next update
                        }

                        if (feetHidden)
                            foot->SetVisible(true);

                        // the feet share the body's health pool: each one is half of it
                        uint32 footMaxHealth = std::max<uint32>(2, me->GetMaxHealth() / 2);
                        if (foot->GetMaxHealth() != footMaxHealth)
                        {
                            foot->SetMaxHealth(footMaxHealth);
                            SyncFeetHealth();
                        }

                        if (Vehicle* kit = me->GetVehicleKit())
                        {
                            if (kit->GetPassenger(left ? 0 : 1) != foot)
                            {
                                foot->EnterVehicle(me, left ? 0 : 1);
                                kneeSet[i] = false;
                            }
                            else
                            {
                                if (!kneeSet[i])
                                {
                                    kneeSet[i] = true;
                                    RaiseFootToKnee(foot);
                                }

                                // A foot that fell behind (it should be a few yards from the body): board it again
                                float offX = foot->m_movementInfo.t_pos.GetPositionX();
                                float offY = foot->m_movementInfo.t_pos.GetPositionY();
                                if (foot->GetExactDist2d(me->GetPositionX(), me->GetPositionY()) > sqrt(offX * offX + offY * offY) + 4.0f)
                                {
                                    foot->ExitVehicle();
                                    kneeSet[i] = false;
                                }
                            }
                            foot->ClearUnitState(UNIT_STATE_ONVEHICLE); // makes the foot targetable and attackable
                        }
                        else
                        {
                            // no vehicle kit on this boss entry (VehicleId 0 in creature_template): stand beside him
                            float x, y, z;
                            GetFootPosition(left, x, y, z);
                            if (foot->GetExactDist2d(x, y) > 2.5f)
                                foot->NearTeleportTo(x, y, z, me->GetOrientation());
                        }
                    }

                    feetHidden = false;
                }

                // phase 2 / death: the feet are gone (they are database spawns, so they are only hidden)
                void HideFeet()
                {
                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* foot = GetFoot(i == 0))
                        {
                            foot->CombatStop();
                            foot->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                            foot->SetVisible(false);
                        }

                    feetHidden = true;
                }

                void SyncFeetHealth()
                {
                    if (!me->GetMaxHealth())
                        return;

                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* foot = GetFoot(i == 0))
                        {
                            uint32 health = uint32(uint64(foot->GetMaxHealth()) * me->GetHealth() / me->GetMaxHealth());
                            foot->SetHealth(std::max<uint32>(1, health));
                        }
                }

                // Obsidian Armor: the feet carry the same stacks as the body (they are what the raid hits)
                void SyncFeetArmor()
                {
                    Aura* bossArmor = me->GetAura(SPELL_OBSIDIAN_ARMOR);
                    for (uint8 i = 0; i < 2; ++i)
                    {
                        Creature* foot = GetFoot(i == 0);
                        if (!foot || !foot->isAlive())
                            continue;

                        if (!bossArmor)
                        {
                            foot->RemoveAurasDueToSpell(SPELL_OBSIDIAN_ARMOR);
                            continue;
                        }

                        Aura* footArmor = foot->GetAura(SPELL_OBSIDIAN_ARMOR);
                        if (!footArmor)
                            footArmor = foot->AddAura(SPELL_OBSIDIAN_ARMOR, foot);
                        if (footArmor && footArmor->GetStackAmount() != bossArmor->GetStackAmount())
                            footArmor->SetStackAmount(bossArmor->GetStackAmount());
                    }
                }

                uint32 GetData(uint32 type) const
                {
                    return type == FOOT_DATA_BOSS_PHASE ? uint32(Phase) : 0;
                }

                // Called by the feet: they took 'damage' (already reduced by the armor)
                void SetData(uint32 type, uint32 damage)
                {
                    if ((type != FOOT_DATA_LEFT_DAMAGE && type != FOOT_DATA_RIGHT_DAMAGE) || !damage)
                        return;

                    if (Phase != PHASE_1 || !me->GetMaxHealth())
                        return;

                    // 1) shared health pool (never kills him in phase 1)
                    uint32 health = me->GetHealth();
                    uint32 applied = damage;
                    if (applied >= health)
                        applied = health > 1 ? health - 1 : 0;
                    me->SetHealth(health - applied);
                    SyncFeetHealth();

                    // 2) steering. The gauge reacts to the damage WITHOUT the armor reduction, so steering does
                    // not become impossible while he still has most of his armor.
                    float mitigation = 1.0f;
                    if (Aura* armor = me->GetAura(SPELL_OBSIDIAN_ARMOR))
                        mitigation = 1.0f - 0.01f * armor->GetStackAmount();
                    if (mitigation < 0.2f)
                        mitigation = 0.2f;
                    float step = 100.0f * (float(damage) / mitigation) / (STEER_FULL_DEFLECTION * me->GetMaxHealth());
                    balance += (type == FOOT_DATA_LEFT_DAMAGE) ? step : -step;
                    if (balance > 100.0f)
                        balance = 100.0f;
                    else if (balance < -100.0f)
                        balance = -100.0f;
                }

                // The Direction Gauge (alternate power bar) of the players: 50 = straight ahead
                void UpdateDirectionGauge()
                {
                    int32 power = 50 + int32(balance * 0.5f);
                    if (power < 0)
                        power = 0;
                    else if (power > 100)
                        power = 100;

                    Map::PlayerList const &players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator i = players.begin(); i != players.end(); ++i)
                        if (Player* player = i->getSource())
                            if (player->isAlive() && player->GetDistance(me) <= 150.0f)
                                player->SetPower(POWER_ALTERNATE_POWER, power);
                }

                // ----------------------------------------------------------------- lifecycle
                void Reset()
                {
                    FirelandsApplyBossHealth(me); // retail HP for 10N/25N/10H/25H (table in firelands.h)

                    events.Reset();
                    Phase = PHASE_0;
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    phaseTwo = false;
                    lavaFlow = false;
                    armorApplied = false;
                    armorGone = false;
                    balance = 0.0f;
                    heading = me->GetOrientation();
                    steerAccum = 0;
                    moveTimer = 0;
                    footTimer = 0;
                    barTimer = 0;
                    spewTimer = 0;
                    spewTicks = 0;
                    edgeLock = 0;
                    if (raged)
                    {
                        me->HandleStatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, PHASE2_DAMAGE_PCT, false);
                        me->ApplyAttackTimePercentMod(BASE_ATTACK, PHASE2_HASTE_PCT, false);
                        raged = false;
                    }
                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* foot = GetFoot(i == 0))
                            foot->SetVisible(true);
                    feetHidden = false;
                    kneeSet[0] = kneeSet[1] = false;
                    lastMoveCommand = 0;
                    me->RemoveAurasDueToSpell(SPELL_OBSIDIAN_ARMOR);
                    me->RemoveAurasDueToSpell(SPELL_MOLTEN_ARMOR);
                    me->SetReactState(REACT_PASSIVE);
                    me->SetDisplayId(MODEL_DEFAULT);
                    if (instance)
                        instance->SetData(DATA_LORD_RHYOLITH, NOT_STARTED);
                    _Reset(); // despawns the old summons (feet included); UpdateFeet() creates new ones
                }

                void RemoveEncounterAuras()
                {
                    Map::PlayerList const &PlayerList = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator i = PlayerList.begin(); i != PlayerList.end(); ++i)
                        if (Player* player = i->getSource())
                            if (player->HasAura(SPELL_ORIENTATION_BAR))
                                player->RemoveAura(SPELL_ORIENTATION_BAR);
                }

                void EnterCombat(Unit* /*who*/)
                {
                    if (instance)
                        instance->NormaliseAltPower();
                    events.ScheduleEvent(EVENT_RHYOLITE_FRAGMENT, 20000);
                    Phase = PHASE_0;
                    events.SetPhase(PHASE_0);
                    me->ApplySpellImmune(0, IMMUNITY_ID, SPELL_CONCUSSIVE_STOMP, true);
                    me->SendMovementWalkMode();
                    me->SetSpeed(MOVE_WALK, 0.5f, true);
                    me->SetSpeed(MOVE_RUN, 0.5f, true);
                    me->SetWalk(true);

                    heading = me->GetOrientation();
                    balance = 0.0f;
                    UpdateFeet();
                    for (uint8 i = 0; i < 2; ++i)
                        if (Creature* foot = GetFoot(i == 0))
                            foot->AI()->DoZoneInCombat();

                    DoCast(me, SPELL_ORIENTATION_BAR);
                    // 80 stacks of Obsidian Armor (1% damage reduction each), applied once.
                    // Stepping on active volcanoes removes stacks; nothing may re-apply it afterwards.
                    DoCast(me, SPELL_OBSIDIAN_ARMOR, true);
                    if (Aura* armor = me->GetAura(SPELL_OBSIDIAN_ARMOR))
                        armor->SetStackAmount(OBSIDIAN_ARMOR_STACKS);
                    armorApplied = true;

                    Talk(YELL_AGGRO);
                    if (instance)
                        instance->SetData(DATA_LORD_RHYOLITH, IN_PROGRESS);
                    Phase = PHASE_1;
                    events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP, 10000);
                    events.ScheduleEvent(EVENT_THERMAL_IGNITION, 15000);
                    events.ScheduleEvent(EVENT_HEATED_VOLCANO, 28000);
                    events.ScheduleEvent(EVENT_SUPERHEATED, me->GetMap()->IsHeroic() ? timerSuperheatedInitial : timerSuperheatedInitial + 60000); // 5 min heroic / 6 min normal
                    events.ScheduleEvent(EVENT_ZONE_COMBAT, 1000);
                    _EnterCombat();
                }

                void KilledUnit(Unit* victim)
                {
                    if (victim && victim->GetTypeId() == TYPEID_PLAYER)
                        Talk(YELL_KILLED);
                }

                void JustDied(Unit* /*killer*/)
                {
                    if (instance)
                        instance->SetData(DATA_LORD_RHYOLITH, DONE);
                    Talk(YELL_DIED);
                    summons.DespawnAll();
                    HideFeet();
                    DespawnCreatures(NPC_RHYOLITH_VOLCANO);
                    DespawnCreatures(NPC_RHYOLITH_CRATER);
                    DespawnCreatures(53585);
                    RemoveEncounterAuras();
                    _JustDied();
                }

                void EnterEvadeMode()
                {
                    Reset();
                    DespawnCreatures(53585);
                    DespawnCreatures(NPC_RHYOLITH_VOLCANO);
                    DespawnCreatures(NPC_RHYOLITH_CRATER);
                    RemoveEncounterAuras();
                    me->SetSpeed(MOVE_RUN, speedRateNormal);
                    me->SetHealth(me->GetMaxHealth());
                    if (instance)
                        instance->SetData(DATA_LORD_RHYOLITH, FAIL);
                    _EnterEvadeMode();
                    me->GetMotionMaster()->MoveTargetedHome();
                }

                void JustSummoned(Creature *summon)
                {
                    summons.Summon(summon);
                    switch (summon->GetEntry())
                    {
                        case NPC_RHYOLITH_VOLCANO:
                            summon->SetInCombatWithZone();
                            break;
                        case NPC_LIQUID_OBSIDIAN:
                            summon->SetReactState(REACT_PASSIVE);
                            summon->AI()->DoZoneInCombat();
                            break;
                        case NPC_RHYOLITH_CRATER:
                            summon->SetInCombatWithZone();
                            break;
                        case NPC_FRAGMENT_OF_RHYOLITH:
                            summon->AI()->DoZoneInCombat();
                            summon->AI()->DoCast(summon, SPELL_MELTDOWN);
                            break;
                        case NPC_SPARK_OF_RHYOLITH:
                            summon->SetReactState(REACT_AGGRESSIVE);
                            summon->AI()->DoZoneInCombat();
                            break;
                        default:
                            break;
                    }
                }

                void DespawnCreatures(uint32 entry)
                {
                    std::list<Creature*> creatures;
                    GetCreatureListWithEntryInGrid(creatures, me, entry, 1000.0f);
                    for (std::list<Creature*>::iterator iter = creatures.begin(); iter != creatures.end(); ++iter)
                        (*iter)->DespawnOrUnsummon();
                }

                void SetPlayersInCombat(bool evade)
                {
                    uint8 players = 0;
                    Map::PlayerList const &PlayerList = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator i = PlayerList.begin(); i != PlayerList.end(); ++i)
                        if (Player *player = i->getSource())
                            if (player->isAlive() && player->GetDistance(me) <= 150.0f)
                            {
                                ++players;
                                player->SetInCombatWith(me->ToUnit());
                            }
                    if (players == 0 && evade == true)
                        EnterEvadeMode();
                }

                void UpdateAI(const uint32 diff)
                {
                    // both feet exist, stand beside the body and carry the same armor
                    if (footTimer <= diff)
                    {
                        footTimer = 250;
                        if (Phase != PHASE_2)
                        {
                            UpdateFeet();
                            if (armorApplied)
                                SyncFeetArmor();
                        }
                    }
                    else
                        footTimer -= diff;

                    // Armor completely gone (and still in phase 1): he is exposed and gets much more dangerous.
                    // His spells come twice as fast, Fragments AND Sparks are summoned together and Superheated
                    // starts stacking right away (+10% damage every 10 sec) until the 25% phase change.
                    if (armorApplied && !armorGone && Phase == PHASE_1 && !me->HasAura(SPELL_OBSIDIAN_ARMOR))
                    {
                        armorGone = true;
                        me->MonsterTextEmote(EMOTE_PHASE2, 0, true);
                        events.CancelEvent(EVENT_SUPERHEATED);
                        events.ScheduleEvent(EVENT_SUPERHEATED, 1000);
                        // (his normal spell cycle is NOT changed any more: he only gets the stacking Superheated)
                        if (me->GetMap()->IsHeroic())
                            events.ScheduleEvent(EVENT_UNLEASHED_FLAME, urand(12000, 16000));
                    }

                    // The fight starts when a player gets close (the body cannot be attacked in phase 1)
                    if (!UpdateVictim())
                        if (me->SelectNearestPlayer(70.0f))
                        {
                            for (uint8 i = 0; i < 2; ++i)
                                if (Creature* foot = GetFoot(i == 0))
                                    foot->AI()->DoZoneInCombat();
                            me->AI()->DoZoneInCombat();
                        }

                    if (!UpdateVictim())
                        return;

                    events.Update(diff);

                    if (Phase == PHASE_1 && !phaseTwo)
                    {
                        // ---- phase 2 at 25%: the armor shatters
                        if (HealthBelowPct(25))
                        {
                            Phase = PHASE_2;
                            phaseTwo = true;
                            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                            events.CancelEvent(EVENT_CONCUSSIVE_STOMP);
                            events.CancelEvent(EVENT_THERMAL_IGNITION);
                            events.CancelEvent(EVENT_THERMAL_IGNITION2);
                            events.CancelEvent(EVENT_CONCUSSIVE_STOMP_VOLCAN);
                            events.CancelEvent(EVENT_HEATED_VOLCANO);
                            Talk(YELL_PHASE2);
                            me->SetDisplayId(MODEL_PHASE2);
                            me->SetWalk(false);
                            me->SetSpeed(MOVE_RUN, speedRateNormal);
                            me->StopMoving();
                            me->GetMotionMaster()->Clear();
                            me->SetReactState(REACT_AGGRESSIVE);
                            DoZoneInCombat();
                            me->RemoveAurasDueToSpell(SPELL_OBSIDIAN_ARMOR);
                            RemoveEncounterAuras();
                            DespawnCreatures(53585);
                            DespawnCreatures(NPC_RHYOLITH_VOLCANO);
                            DespawnCreatures(NPC_RHYOLITH_CRATER);
                            summons.DespawnAll();
                            HideFeet(); // the feet go away with the armor
                            // phase 2: he rages
                            if (!raged)
                            {
                                raged = true;
                                me->HandleStatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, PHASE2_DAMAGE_PCT, true);
                                me->ApplyAttackTimePercentMod(BASE_ATTACK, PHASE2_HASTE_PCT, true);
                            }
                            events.CancelEvent(EVENT_UNLEASHED_FLAME);
                            if (me->GetMap()->IsHeroic())
                                events.ScheduleEvent(EVENT_UNLEASHED_FLAME, urand(15000, 20000));
                            events.ScheduleEvent(EVENT_IMMOLATION, 100);
                            events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP2, 6000);

                            // LOOT: in phase 1 all damage went through the feet into the shared pool, so the core never
                            // counted it as player damage (the 60% rule) and no player was loot recipient: the kill gave
                            // no loot and no credit. Make the kill count now.
                            me->LowerPlayerDamageReq(me->GetMaxHealth());
                            if (!me->GetLootRecipient())
                                if (Player* looter = me->SelectNearestPlayer(200.0f))
                                    me->SetLootRecipient(looter);
                            return;
                        }

                        // ---- steering: the gauge goes back to the center by itself, the heading follows the gauge
                        steerAccum += diff;
                        if (steerAccum >= 100)
                        {
                            float dt = steerAccum / 1000.0f;
                            steerAccum = 0;

                            balance -= balance * STEER_DECAY_RATE * dt;
                            if (balance > 0.0f)
                                balance = std::max(0.0f, balance - 2.0f * dt);
                            else if (balance < 0.0f)
                                balance = std::min(0.0f, balance + 2.0f * dt);

                            // positive = turn left (counter clockwise)
                            heading += (balance / 100.0f) * STEER_MAX_TURN_RATE * dt;
                            if (heading >= 2.0f * float(M_PI))
                                heading -= 2.0f * float(M_PI);
                            else if (heading < 0.0f)
                                heading += 2.0f * float(M_PI);
                        }

                        if (barTimer <= diff)
                        {
                            barTimer = 500;
                            UpdateDirectionGauge();
                        }
                        else
                            barTimer -= diff;

                        // ---- he keeps walking; at the edge of the platform he drinks the magma (4 seconds, once)
                        if (edgeLock)
                            edgeLock = edgeLock > diff ? edgeLock - diff : 0;

                        if (!lavaFlow && !edgeLock && CenterPlatform[0].GetExactDist(me->GetPositionX(), me->GetPositionY(),
                                me->GetPositionZ()) >= PLATFORM_EDGE_DISTANCE)
                        {
                            lavaFlow = true;
                            spewTicks = SPEW_TICKS;
                            me->MonsterTextEmote(EMOTE_MAGMA, 0, true);
                            me->StopMoving();
                            me->GetMotionMaster()->Clear();
                            DoCast(me, SPELL_DRINK_MAGMA);
                            spewTimer = 1000;
                        }

                        if (lavaFlow)
                        {
                            if (spewTimer <= diff)
                            {
                                spewTimer = 1000;
                                if (spewTicks)
                                {
                                    --spewTicks;
                                    DoCast(me, SPELL_MOLTEN_SPEW);
                                }
                                else
                                {
                                    // done drinking (it used to spew every second for the rest of the fight): he
                                    // turns around, walks back to the middle and cannot drink again for a while
                                    lavaFlow = false;
                                    edgeLock = timerDrinkMagmaLock;
                                    heading = me->GetAngle(CenterPlatform[0].GetPositionX(), CenterPlatform[0].GetPositionY());
                                    balance = 0.0f;
                                    lastMoveCommand = 10000; // issue a new movement command right away
                                    lastMoveHeading = heading + 3.0f;
                                }
                            }
                            else
                                spewTimer -= diff;
                        }
                        else
                        {
                            // a new movement command only when the direction changed noticeably (or from time to time):
                            // restarting the spline every few ticks made the feet lag behind the body
                            lastMoveCommand += diff;
                            float turned = fabs(heading - lastMoveHeading);
                            if (turned > float(M_PI))
                                turned = 2.0f * float(M_PI) - turned;
                            if ((turned > 0.12f && lastMoveCommand >= 700) || lastMoveCommand >= 4000 || !me->HasUnitState(UNIT_STATE_MOVE))
                            {
                                lastMoveCommand = 0;
                                lastMoveHeading = heading;
                                me->GetMotionMaster()->MovePoint(0, me->GetPositionX() + cos(heading) * 30.0f,
                                        me->GetPositionY() + sin(heading) * 30.0f, me->GetPositionZ());
                            }
                        }
                    }

                    if (me->HasUnitState(UNIT_STATE_CASTING))
                        return;

                    while (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {
                            case EVENT_ZONE_COMBAT:
                                SetPlayersInCombat(true);
                                events.ScheduleEvent(EVENT_ZONE_COMBAT, 1000);
                                break;

                            // Legendary quest: a Rhyolite Fragment shows up on the edge of the platform
                            // (the "Ridge of Ancient Flame") every ~25s; 3 are needed per Dull Rhyolite Focus.
                            case EVENT_RHYOLITE_FRAGMENT:
                            {
                                float angle = frand(0.0f, 2.0f * float(M_PI));
                                FirelandsSpawnFragmentAt(me, GO_RHYOLITE_FRAGMENT,
                                        CenterPlatform[0].GetPositionX() + cos(angle) * 42.0f,
                                        CenterPlatform[0].GetPositionY() + sin(angle) * 42.0f,
                                        CenterPlatform[0].GetPositionZ() + 0.5f);
                                events.ScheduleEvent(EVENT_RHYOLITE_FRAGMENT, 25000);
                                break;
                            }

                            case EVENT_SUPERHEATED:
                                me->MonsterTextEmote(EMOTE_SUPERHEATED, 0, true);
                                DoCast(me, SPELL_SUPERHEATED);

                                events.ScheduleEvent(EVENT_SUPERHEATED, timerSuperheated);
                                break;

                            case EVENT_HEATED_VOLCANO:
                                ActivateClosestVolcano();
                                events.ScheduleEvent(EVENT_HEATED_VOLCANO, urand(23000, 28000));
                                break;
                            case EVENT_CONCUSSIVE_STOMP:
                                me->RemoveAuraFromStack(SPELL_MOLTEN_ARMOR); // each stomp removes one Molten Armor stack
                                DoCast(me, SPELL_CONCUSSIVE_STOMP);
                                FirelandsChargeFocus(me, ITEM_DULL_RHYOLITE_FOCUS, 35.0f); // legendary quest
                                events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP_VOLCAN, 1000);
                                break;

                            case EVENT_CONCUSSIVE_STOMP_VOLCAN:
                                for (int32 i = 0; i < RAID_MODE(2, 3, 2, 3); ++i)
                                {
                                    Position pos;
                                    bool validPosition = false;
                                    for (uint8 attempt = 0; attempt < 30; ++attempt)
                                    {
                                        me->GetRandomNearPosition(pos, urand(15, 45));
                                        if (pos.GetPositionZ() >= 100.0f && pos.GetPositionZ() <= 101.0f
                                                && me->GetDistance(pos) >= 15.0f
                                                && CenterPlatform[0].GetExactDist(pos.GetPositionX(), pos.GetPositionY(),
                                                        pos.GetPositionZ()) <= 48.0f)
                                        {
                                            validPosition = true;
                                            break;
                                        }
                                    }
                                    if (!validPosition)
                                    {
                                        float angle = frand(0.0f, 2.0f * float(M_PI));
                                        pos.Relocate(CenterPlatform[0].GetPositionX() + cos(angle) * 30.0f,
                                                CenterPlatform[0].GetPositionY() + sin(angle) * 30.0f,
                                                CenterPlatform[0].GetPositionZ());
                                    }
                                    me->CastSpell(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(),
                                            SPELL_VOLCANIC_BIRTH, true);
                                }
                                events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP, timerStompPhase1);
                                break;

                            case EVENT_THERMAL_IGNITION:
                                // 5 Fragments of Rhyolith on normal, 10 on heroic (retail)
                                for (int32 i = 0; i < RAID_MODE(5, 5, 10, 10); ++i)
                                    me->CastSpell(me, SPELL_THERMAL_IGNITION, true);
                                events.ScheduleEvent(EVENT_THERMAL_IGNITION2, timerThermalIgnition2);
                                break;

                            case EVENT_THERMAL_IGNITION2:
                                DoCast(me, SPELL_THERMAL_IGNITION2);
                                events.ScheduleEvent(EVENT_THERMAL_IGNITION, timerThermalIgnition);
                                break;

                            case EVENT_UNLEASHED_FLAME:
                                DoCast(me, SPELL_UNLEASHED_FLAME);
                                events.ScheduleEvent(EVENT_UNLEASHED_FLAME, urand(15000, 20000));
                                break;

                            case EVENT_IMMOLATION:
                                DoCast(me, SPELL_IMMOLATION);
                                break;

                            case EVENT_CONCUSSIVE_STOMP2:
                                DoCast(me, SPELL_CONCUSSIVE_STOMP);
                                FirelandsChargeFocus(me, ITEM_DULL_RHYOLITE_FOCUS, 35.0f); // legendary quest
                                events.ScheduleEvent(EVENT_CONCUSSIVE_STOMP2, timerStompPhase2);
                                break;
                        }
                    }
                    if (Phase == PHASE_2)
                        DoMeleeAttackIfReady();
                }

                // Heated Volcano: the dormant volcano closest to Rhyolith erupts until he crushes it.
                void ActivateClosestVolcano()
                {
                    std::list<Creature*> volcanoes;
                    GetCreatureListWithEntryInGrid(volcanoes, me, NPC_RHYOLITH_VOLCANO, 500.0f);

                    Creature* closest = NULL;
                    float closestDist = 0.0f;
                    for (std::list<Creature*>::iterator itr = volcanoes.begin(); itr != volcanoes.end(); ++itr)
                    {
                        Creature* volcano = *itr;
                        if (!volcano->isAlive() || volcano->HasAura(SPELL_VOLCAN_CHECK_ACTIVE))
                            continue;

                        float dist = me->GetDistance(volcano);
                        if (!closest || dist < closestDist)
                        {
                            closest = volcano;
                            closestDist = dist;
                        }
                    }

                    if (closest && closest->AI())
                        closest->AI()->DoAction(ACTION_ACTIVATE_VOLCANO);
                }
        };
};

// ---------------------------------------------------------------------------------------------
//  The two feet. Separate creatures (see the comment above the boss).
// ---------------------------------------------------------------------------------------------
struct npc_rhyolith_footAI: public ScriptedAI
{
        npc_rhyolith_footAI(Creature* c, bool left) :
                ScriptedAI(c), isLeft(left), flagTimer(0)
        {
            Setup();
        }

        bool isLeft;
        uint32 flagTimer;

        bool CanBeAttacked()
        {
            // only while the boss is alive and still in phase 1 (or not engaged): later the feet are hidden
            Creature* rhyolith = me->FindNearestCreature(NPC_RHYOLITH, 500.0f, true);
            return rhyolith && rhyolith->AI() && rhyolith->AI()->GetData(FOOT_DATA_BOSS_PHASE) != PHASE_2;
        }

        void Setup()
        {
            if (!CanBeAttacked())
                return;

            me->SetReactState(REACT_PASSIVE);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE
                    | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
            // size of the hitbox is set here, so it does not depend on the client model data
            me->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, FOOT_BOUNDING_RADIUS);
            me->SetFloatValue(UNIT_FIELD_COMBATREACH, FOOT_COMBAT_REACH);
        }

        void Reset()
        {
            Setup();
        }

        void EnterCombat(Unit* /*who*/)
        {
            // an attack on a foot starts the encounter
            if (Creature* rhyolith = me->FindNearestCreature(NPC_RHYOLITH, 500.0f, true))
                if (rhyolith->AI())
                    rhyolith->AI()->DoZoneInCombat();
        }

        void UpdateAI(const uint32 diff)
        {
            // both feet have to stay targetable and attackable
            if (flagTimer <= diff)
            {
                flagTimer = 1000;
                Setup();
            }
            else
                flagTimer -= diff;
        }

        // The damage does not hurt the foot itself: it goes into the shared pool of Lord Rhyolith,
        // which also turns him (left foot = left, right foot = right).
        void DamageTaken(Unit* who, uint32& damage)
        {
            if (!damage)
                return;

            if (Creature* rhyolith = me->FindNearestCreature(NPC_RHYOLITH, 500.0f, true))
            {
                // the body must know that PLAYERS did this damage (loot recipient + 60% player damage rule)
                if (who)
                    if (Player* attacker = who->GetCharmerOrOwnerPlayerOrPlayerItself())
                        if (!rhyolith->GetLootRecipient())
                            rhyolith->SetLootRecipient(attacker);
                rhyolith->LowerPlayerDamageReq(damage);

                if (rhyolith->AI())
                    rhyolith->AI()->SetData(isLeft ? FOOT_DATA_LEFT_DAMAGE : FOOT_DATA_RIGHT_DAMAGE, damage);
            }

            damage = 0;
        }
};

class npc_left_leg: public CreatureScript
{
    public:
        npc_left_leg() :
                CreatureScript("npc_left_leg")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_rhyolith_footAI(creature, true);
        }
};

class npc_right_leg: public CreatureScript
{
    public:
        npc_right_leg() :
                CreatureScript("npc_right_leg")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_rhyolith_footAI(creature, false);
        }
};

enum KarEvents
{
    EVENT_SUMMON_ADDS = 1,
    EVENT_NEAR_PLAYER,
    EVENT_BEAM,
    EVENT_SUM_LAVA
};

enum KarSpells
{
    SUMMON_ELEMENTALS = 99601,
    SPELL_SOUL_BEAM = 99567,
    SPELL_SUM_LAVA_SPAWN = 99575
};

// ToDo - FIXME: Spell summon lava spawn, is currently a heavy spam

class kar_the_everburning: public CreatureScript
{
    public:
        kar_the_everburning() :
                CreatureScript("kar_the_everburning")
        {
        }

        struct kar_the_everburningAI: public ScriptedAI
        {
                kar_the_everburningAI(Creature* creature) :
                        ScriptedAI(creature), Summons(me)
                {
                    SetCombatMovement(false);
                    me->SetSpeed(MOVE_RUN, 2.0f);
                }

                void Reset()
                {
                    events.Reset();
                    Summons.DespawnAll();
                }

                void EnterCombat(Unit* /*who*/)
                {
                    events.ScheduleEvent(EVENT_SUMMON_ADDS, 3000);
                }

                void JustSummoned(Creature* summon)
                {
                    Summons.Summon(summon);
                }

                void UpdateAI(const uint32 diff)
                {
                    if (!UpdateVictim())
                        return;

                    if (Unit* NearPlayer = me->FindNearestPlayer(5.0, true))
                    {
                        events.ScheduleEvent(EVENT_NEAR_PLAYER, 1000);
                        SetCombatMovement(true);
                    }

                    events.Update(diff);

                    if (me->HasUnitState(UNIT_STATE_CASTING))
                        return;

                    if (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {
                            case EVENT_SUMMON_ADDS:
                                me->CastSpell(me->GetPositionX() + urand(0, 10) + urand(-10, 0), me->GetPositionY(),
                                me->GetPositionZ(), SUMMON_ELEMENTALS, true);
                                events.ScheduleEvent(EVENT_SUMMON_ADDS, 1200);
                                break;
                            case EVENT_NEAR_PLAYER:
                                me->SetDisableGravity(true);
                                me->GetMotionMaster()->MovePoint(0, -316.1f, -435.1f, 102.969f);
                                events.CancelEvent(EVENT_SUMMON_ADDS);
                                events.ScheduleEvent(EVENT_BEAM, 3000);
                                events.ScheduleEvent(EVENT_SUM_LAVA, 5000);
                                break;
                            case EVENT_BEAM:
                                DoCastRandom(SPELL_SOUL_BEAM, 40.0f);
                                events.ScheduleEvent(EVENT_BEAM, 10000);
                                break;
                            case EVENT_SUM_LAVA:
                                DoCast(me, SPELL_SUM_LAVA_SPAWN, false);
                                events.ScheduleEvent(EVENT_SUM_LAVA, 15000);
                                break;
                        }
                    }
                    DoMeleeAttackIfReady();
                }
            private:
                EventMap events;
                SummonList Summons;
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new kar_the_everburningAI(creature);
        }
};

class mob_kar_combat_stalker: public CreatureScript
{
    public:
        mob_kar_combat_stalker() :
                CreatureScript("mob_kar_combat_stalker")
        {
        }

        struct mob_kar_combat_stalkerAI: public ScriptedAI
        {
                mob_kar_combat_stalkerAI(Creature* creature) :
                        ScriptedAI(creature)
                {
                }

                void Reset()
                {
                }

                void MoveInLineOfSight(Unit* who)
                {
                    if (who && who->GetTypeId() == TYPEID_PLAYER && me->IsValidAttackTarget(who))

                        if (!detect && me->IsWithinDistInMap(who, 10.0f))
                        {
                            detect = true;
                            ScriptedAI::MoveInLineOfSight(who);
                            if (Creature* kar = me->FindNearestCreature(NPC_KAR_EVERBURNING, 5000.0f, true))
                                kar->AI()->AttackStart(who);
                        }
                }

                void EnterCombat(Unit* /*who*/)
                {
                }
            private:
                bool detect;
        };

        CreatureAI* GetAI(Creature* creature) const
        {
            return new mob_kar_combat_stalkerAI(creature);
        }
};

class Unstable_Pyrelord: public CreatureScript
{
    public:
        Unstable_Pyrelord() :
                CreatureScript("Unstable_Pyrelord")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new Unstable_PyrelordAI(creature);
        }

        struct Unstable_PyrelordAI: public ScriptedAI
        {
                Unstable_PyrelordAI(Creature* creature) :
                        ScriptedAI(creature)
                {
                    instance = creature->GetInstanceScript();
                    start = false;
                    falltimer = 5000;
                }

                bool start;
                uint32 falltimer;
                InstanceScript* instance;

                void Reset()
                {
                }

                void EnterCombat(Unit* /*who*/)
                {
                }

                void IsSummonedBy(Unit* summoner)
                {
                    me->SetReactState(REACT_AGGRESSIVE);
                    start = true;
                }

                void UpdateAI(const uint32 diff)
                {
                    if (!start)
                        return;

                    if (falltimer <= diff)
                    {
                        me->GetMotionMaster()->MoveFall();
                        falltimer = 5000;
                    }
                    else
                        falltimer -= diff;

                    if (!UpdateVictim())
                        me->GetMotionMaster()->MovePoint(1, -167.431f, -307.385f, me->GetPositionZMinusOffset());

                    if (!GetKar())
                        me->DespawnOrUnsummon();

                    if (UpdateVictim())
                        DoMeleeAttackIfReady();
                }

                Creature* GetKar()
                {
                    return me->FindNearestCreature(53616, 125.0f, true);
                }
        };
};

/*######
 ##volcano
 ######*/

class npc_rhyolith_volcano: public CreatureScript
{
    public:
        npc_rhyolith_volcano() :
                CreatureScript("npc_rhyolith_volcano")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_rhyolith_volcanoAI(creature);
        }

        struct npc_rhyolith_volcanoAI: public ScriptedAI
        {
                npc_rhyolith_volcanoAI(Creature *c) :
                        ScriptedAI(c)
                {
                    instance = me->GetInstanceScript();
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    me->SetReactState(REACT_PASSIVE);
                    crushed = false;
                    checkTimer = 500;
                }

                InstanceScript* instance;
                EventMap events;
                bool crushed;
                uint32 checkTimer;

                void IsSummonedBy(Unit* /*summoner*/)
                {
                    // A new volcano is dormant (smoking). Rhyolith activates them one at a time (Heated Volcano).
                    me->AddAura(SPELL_VISUAL_VOLCAN, me);
                    me->AddAura(SPELL_SMOKE_VOLCAN, me);
                }

                void Reset()
                {
                    events.Reset();
                }

                // Called by the boss: Heated Volcano. The volcano erupts until Rhyolith crushes it.
                void DoAction(const int32 action)
                {
                    if (action != ACTION_ACTIVATE_VOLCANO || me->HasAura(SPELL_VOLCAN_CHECK_ACTIVE))
                        return;

                    me->AddAura(SPELL_VOLCAN_CHECK_ACTIVE, me);
                    events.ScheduleEvent(EVENT_ERRUPTION_START, 500);
                }

                // Lava Strike hits 3 (10 man) / 6 (25 man) random players
                void LavaStrike()
                {
                    std::list<Player*> candidates;
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                        if (Player* player = itr->getSource())
                            if (player->isAlive() && !player->isGameMaster())
                                candidates.push_back(player);

                    uint32 targets = RAID_MODE(3, 6, 3, 6);
                    while (targets-- && !candidates.empty())
                    {
                        std::list<Player*>::iterator itr = candidates.begin();
                        std::advance(itr, urand(0, candidates.size() - 1));
                        DoCast(*itr, SPELL_LAVA_STRIKE, true);
                        candidates.erase(itr);
                    }
                }

                void UpdateAI(const uint32 diff)
                {
                    // Has Rhyolith walked over the volcano?
                    if (!crushed)
                    {
                        if (checkTimer <= diff)
                        {
                            checkTimer = 250;
                            if (Creature* rhyolith = GetRhyo())
                            {
                                crushed = true;

                                if (me->HasAura(SPELL_VOLCAN_CHECK_ACTIVE))
                                {
                                    // Active volcano: he loses 16 Obsidian Armor stacks, the eruption ends, and
                                    // (heroic) five Liquid Obsidian come out of the crater.
                                    if (Aura* armor = rhyolith->GetAura(SPELL_OBSIDIAN_ARMOR))
                                    {
                                        uint32 current = armor->GetStackAmount();
                                        if (current > OBSIDIAN_ARMOR_ACTIVE_VOLCANO)
                                            armor->SetStackAmount(current - OBSIDIAN_ARMOR_ACTIVE_VOLCANO);
                                        else
                                            rhyolith->RemoveAurasDueToSpell(SPELL_OBSIDIAN_ARMOR); // SetStackAmount(0) would do nothing
                                    }

                                    if (rhyolith->GetMap()->IsHeroic())
                                        for (uint8 add = 0; add < 5; ++add)
                                        {
                                            Position spawnPos;
                                            rhyolith->GetRandomNearPosition(spawnPos, 8.0f);
                                            rhyolith->SummonCreature(NPC_LIQUID_OBSIDIAN, spawnPos.GetPositionX(),
                                                    spawnPos.GetPositionY(), spawnPos.GetPositionZ(), 0.0f,
                                                    TEMPSUMMON_CORPSE_DESPAWN);
                                        }
                                }
                                else
                                {
                                    // Dormant volcano: no armor loss, he gains a stack of Molten Armor (+5% damage)
                                    rhyolith->AddAura(SPELL_MOLTEN_ARMOR, rhyolith);
                                }

                                rhyolith->MonsterTextEmote(EMOTE_VOLCANO, 0, true);
                                rhyolith->SummonCreature(NPC_RHYOLITH_CRATER, me->GetPositionX(), me->GetPositionY(),
                                        me->GetPositionZ(), 0, TEMPSUMMON_CORPSE_DESPAWN);
                                me->DespawnOrUnsummon();
                                return;
                            }
                        }
                        else
                            checkTimer -= diff;
                    }

                    events.Update(diff);

                    while (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {
                            case EVENT_ERRUPTION_START:
                                me->AddAura(SPELL_ERUPTION, me);
                                me->RemoveAurasDueToSpell(SPELL_SMOKE_VOLCAN);
                                events.ScheduleEvent(EVENT_LAVA_STRIKE, 2000);
                                break;
                            case EVENT_LAVA_STRIKE:
                                LavaStrike();
                                events.ScheduleEvent(EVENT_LAVA_STRIKE, 2000); // every 2 sec until crushed
                                break;
                            default:
                                break;
                        }
                    }
                }

                // Rhyolith is huge: the volcano counts as crushed when either foot (or the body) is on top of it.
                Creature* GetRhyo()
                {
                    if (me->FindNearestCreature(52577, 6.0f, true) || me->FindNearestCreature(53087, 6.0f, true))
                        return me->FindNearestCreature(52558, 5000.0f, true);

                    return me->FindNearestCreature(52558, 8.0f, true);
                }
        };
};

/*######
 ##crater
 ######*/

class npc_rhyolith_crater: public CreatureScript
{
    public:
        npc_rhyolith_crater() :
                CreatureScript("npc_rhyolith_crater")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_rhyolith_craterAI(creature);
        }

        struct npc_rhyolith_craterAI: public ScriptedAI
        {
                npc_rhyolith_craterAI(Creature *c) :
                        ScriptedAI(c), summons(me)
                {
                    instance = me->GetInstanceScript();
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    me->SetReactState(REACT_PASSIVE);
                }

                InstanceScript* instance;
                EventMap events;
                uint32 number;
                SummonList summons;

                void JustDied(Unit* /*killer*/)
                {
                }

                void Reset()
                {
                    events.Reset();
                }

                void JustSummoned(Creature *summon)
                {
                    summons.Summon(summon);

                    switch (summon->GetEntry())
                    {
                        case 53585: // this hack for lava tube, because if add it to crater nothing changed(dont know why)
                            if (me->GetDistance(summon) < 0.5f)
                            {
                                summon->SetObjectScale(2.0f);
                                summon->CastSpell(summon, SPELL_LAVA_TUBE, true);
                            }
                            else
                                summon->CastSpell(summon, SPELL_LAVA_FLOW, true);
                            break;
                        default:
                            break;
                    }
                }

                void IsSummonedBy(Unit* summoner)
                {
                    number = 10;
                    events.ScheduleEvent(EVENT_ACTIVATE_CRATER, urand(5000, 20000));
                    DoCast(me, SPELL_MAGMA);
                }

                void UpdateAI(const uint32 diff)
                {
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                        return;

                    events.Update(diff);

                    while (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {

                            case EVENT_ACTIVATE_CRATER:
                                me->SummonCreature(53585, me->GetPositionX(), me->GetPositionY(),
                                        me->GetPositionZMinusOffset());
                                events.ScheduleEvent(EVENT_LAVA_LINE, 5000);
                                events.ScheduleEvent(EVENT_LAVA_LINES_BLOW, 17000);
                                events.ScheduleEvent(EVENT_DESPAWN_CRATER, 45000);
                                break;

                            case EVENT_LAVA_LINE:
                                if (number <= 45)
                                {
                                    me->SummonCreature(53585, me->GetPositionX(), me->GetPositionY() - float(number),
                                            me->GetPositionZMinusOffset());
                                    me->SummonCreature(53585, me->GetPositionX() + float(number), me->GetPositionY(),
                                            me->GetPositionZMinusOffset());
                                    me->SummonCreature(53585, me->GetPositionX(), me->GetPositionY() + float(number),
                                            me->GetPositionZMinusOffset());
                                    me->SummonCreature(53585, me->GetPositionX() - float(number), me->GetPositionY(),
                                            me->GetPositionZMinusOffset());
                                    me->SummonCreature(53585, me->GetPositionX() + float(number),
                                            me->GetPositionY() - float(number), me->GetPositionZMinusOffset());
                                    me->SummonCreature(53585, me->GetPositionX() - float(number),
                                            me->GetPositionY() + float(number), me->GetPositionZMinusOffset());
                                    number += 1;
                                    events.ScheduleEvent(EVENT_LAVA_LINE, 100);
                                }
                                break;

                            case EVENT_DESPAWN_CRATER:
                                summons.DespawnAll();
                                me->DespawnOrUnsummon();
                                break;

                            case EVENT_LAVA_LINES_BLOW:
                                std::list<Creature*> creatures;
                                GetCreatureListWithEntryInGrid(creatures, me, 53585, 1000.0f);

                                if (creatures.empty())
                                    return;

                                for (std::list<Creature*>::iterator iter = creatures.begin(); iter != creatures.end();
                                        ++iter)
                                    if ((*iter)->isSummon()
                                            && (*iter)->ToTempSummon()->GetSummonerGUID() == me->GetGUID())
                                    {
                                        (*iter)->CastSpell((*iter), 97234, true);
                                        (*iter)->DespawnOrUnsummon(1000);
                                    }
                                break;
                        }
                    }
                }

                Creature* GetRhyo()
                {
                    return (me->FindNearestCreature(52558, 5000.0f, true) == NULL) ?
                            me->FindNearestCreature(52558, 5000.0f, false) :
                            me->FindNearestCreature(52558, 5000.0f, true);
                }

        };
};

/*######
 ##lava_line
 ######*/

class npc_lava_line: public CreatureScript
{
    public:
        npc_lava_line() :
                CreatureScript("npc_lava_line")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_lava_lineAI(creature);
        }

        struct npc_lava_lineAI: public ScriptedAI
        {
                npc_lava_lineAI(Creature *c) :
                        ScriptedAI(c)
                {
                    instance = me->GetInstanceScript();
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                    me->SetReactState(REACT_PASSIVE);
                }

                InstanceScript* instance;
                EventMap events;

                void JustDied(Unit* /*killer*/)
                {
                }

                void Reset()
                {
                    events.Reset();
                }

                void IsSummonedBy(Unit* summoner)
                {
                    events.ScheduleEvent(EVENT_CHECK_NEAR_PLAYER, 4000);
                    events.ScheduleEvent(EVENT_DESPAWN_LINE, 30000);
                }

                void UpdateAI(const uint32 diff)
                {
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                        return;

                    events.Update(diff);

                    while (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {
                            case EVENT_CHECK_NEAR_PLAYER:
                                if (!me->HasAura(SPELL_LAVA_TUBE))
                                {
                                    if (Player* target = me->SelectNearestPlayer(0))
                                    {
                                        me->CastSpell(me, 97234, true);
                                        events.ScheduleEvent(EVENT_CHECK_NEAR_PLAYER, 2500);
                                    }
                                    else
                                        events.ScheduleEvent(EVENT_CHECK_NEAR_PLAYER, 300);
                                }
                                break;

                            case EVENT_DESPAWN_LINE:
                                me->DespawnOrUnsummon();
                                break;

                            default:
                                break;
                        }
                    }
                }

                Creature* GetRhyo()
                {
                    return (me->FindNearestCreature(52558, 5000.0f, true) == NULL) ?
                            me->FindNearestCreature(52558, 5000.0f, false) :
                            me->FindNearestCreature(52558, 5000.0f, true);
                }
        };
};

/*######
 ##liquid obsidian
 ######*/

class npc_liquid_obsidian: public CreatureScript
{
    public:
        npc_liquid_obsidian() :
                CreatureScript("npc_liquid_obsidian")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_liquid_obsidianAI(creature);
        }

        struct npc_liquid_obsidianAI: public ScriptedAI
        {
                npc_liquid_obsidianAI(Creature *c) :
                        ScriptedAI(c)
                {
                    instance = me->GetInstanceScript();
                }

                InstanceScript* instance;

                void Reset()
                {
                }
                void JustDied(Unit* /*killer*/)
                {
                }

                void EnterCombat(Unit* /*who*/)
                {
                    me->SetInCombatWithZone();
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);

                    if (Creature* rhyolith = GetClosestCreatureWithEntry(me, NPC_RHYOLITH, 100.0f))
                        me->GetMotionMaster()->MoveChase(rhyolith);
                }

                void UpdateAI(const uint32 diff)
                {
                    if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                        return;

                    // Rhyolith is huge: the add has reached him when it touches either foot (or the body)
                    Creature* rhyolith = GetClosestCreatureWithEntry(me, NPC_RHYOLITH, 8.0f);
                    if (!rhyolith && (GetClosestCreatureWithEntry(me, 52577, 4.0f) || GetClosestCreatureWithEntry(me, 53087, 4.0f)))
                        rhyolith = GetClosestCreatureWithEntry(me, NPC_RHYOLITH, 100.0f);

                    if (rhyolith)
                    {
                        // Fuse: restores one stack of Obsidian Armor (up to 80), even if all of it was gone
                        DoCast(me, SPELL_FUSE, true);
                        Aura* aura = rhyolith->GetAura(SPELL_OBSIDIAN_ARMOR);
                        if (!aura)
                            aura = rhyolith->AddAura(SPELL_OBSIDIAN_ARMOR, rhyolith);
                        if (aura)
                        {
                            uint32 stack = aura->GetStackAmount();
                            if (stack < OBSIDIAN_ARMOR_STACKS)
                                aura->SetStackAmount(stack + 1);
                        }
                        me->DespawnOrUnsummon();
                    }
                }
        };
};

/*######
 ##spark
 ######*/

class npc_spark_of_rhyolith: public CreatureScript
{
    public:
        npc_spark_of_rhyolith() :
                CreatureScript("npc_spark_of_rhyolith")
        {
        }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_spark_of_rhyolithAI(creature);
        }

        struct npc_spark_of_rhyolithAI: public ScriptedAI
        {
                npc_spark_of_rhyolithAI(Creature *c) :
                        ScriptedAI(c)
                {
                    instance = me->GetInstanceScript();
                }

                InstanceScript* instance;
                EventMap events;

                void JustDied(Unit* /*killer*/)
                {
                }

                void Reset()
                {
                    events.Reset();
                }

                void EnterCombat(Unit* /*who*/)
                {
                    DoCast(me, SPELL_IMOLATION);

                    events.ScheduleEvent(EVENT_INFERNAL_RAGE, 10000);
                }

                void UpdateAI(const uint32 diff)
                {
                    if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                        return;

                    events.Update(diff);

                    while (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {
                            case EVENT_INFERNAL_RAGE:
                                DoCast(me, SPELL_INFERNAL_RAGE);
                                events.ScheduleEvent(EVENT_INFERNAL_RAGE, timerInfernalRage);
                                break;

                            default:
                                break;
                        }
                    }

                    DoMeleeAttackIfReady();
                }
        };
};

void AddSC_boss_lord_rhyolith()
{
    new kar_the_everburning();
    new mob_kar_combat_stalker();
    new Unstable_Pyrelord();
    new boss_lord_rhyolith();
    new npc_left_leg();
    new npc_right_leg();
    new npc_liquid_obsidian();
    new npc_rhyolith_volcano();
    new npc_rhyolith_crater();
    new npc_spark_of_rhyolith();
    new npc_lava_line();
}