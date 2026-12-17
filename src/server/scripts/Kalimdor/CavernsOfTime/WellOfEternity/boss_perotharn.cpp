#include "ScriptPCH.h"
#include "well_of_eternity.h"
#include "woe_debuglog.h"

enum ScriptTexts
{
    SAY_AGGRO   = 0,
    SAY_DEATH   = 1,
    SAY_RAGE    = 2,
    SAY_EVENT_1 = 3, // near entrance
    SAY_EVENT_2 = 4, // near entrance
    SAY_EVENT_3 = 5, // near entrance
    SAY_FOUND   = 6, // when eyes have found a player
    SAY_ACHIEVE = 7,
    SAY_HIDING  = 8,
    SAY_INTRO   = 9,
    SAY_KILL    = 10,
    SAY_SPELL_1 = 11,
    SAY_SPELL_2 = 12,
};

enum Spells
{
    SPELL_CORRUPTING_TOUCH          = 104939,
    SPELL_CORRUPTING_TOUCH_DMG      = 108101,
    SPELL_FEL_FLAMES                = 108141,
    SPELL_FEL_FLAMES_SUMMON         = 108193,
    SPELL_FEL_FLAMES_DMG            = 109824,
    SPELL_FEL_FLAMES_AURA           = 108214,
    SPELL_FEL_FLAMES_AURA_DMG       = 108217,
    SPELL_FEL_DECAY                 = 105544,
    SPELL_FEL_DECAY_AURA            = 108124,
    SPELL_FEL_SURGE_DMG             = 108128,
    SPELL_DRAIN_ESSENCE             = 104905,
    SPELL_FEL_ADLED                 = 105545,
    SPELL_CAMOUFLAGE                = 105341,
    SPELL_CAMOUFLAGE_REMOVE         = 105541,

    SPELL_HUNTING_CHANNEL           = 105353,

    SPELL_TRACKED_LOCK_ON_PLAYER    = 105496,
    SPELL_EASY_PREY                 = 105493,
    SPELL_ATTACK_ME_PEROTHARN       = 105509,
    SPELL_ENFEEBLED                 = 105442,
    SPELL_ENDLESS_RAGE              = 105521,
    SPELL_FEL_QUICKENING            = 105526,

    SPELL_PUNISHING_FLAMES          = 107532,
    SPELL_PUNISHING_FLAMES_DMG      = 107536, // 80m

    //illidan
    SPELL_ABSORB_FEL_ENERGY         = 105543,
    SPELL_RETURN_TO_THE_SHADOWS     = 105635,
    SPELL_CONSUME_ESSENCE           = 104738,
    SPELL_REGENERATION              = 105547,
};

enum Adds
{
    NPC_FEL_FLAMES              = 57329,
    NPC_HUNTING_SUMMON_STALKER  = 56248,
    NPC_HUNTING_SUMMON_CIRCLE   = 56182,
    NPC_HUNTING_STALKERS        = 56189,
    NPC_EYE_OF_PEROTHARN_1      = 55868,
    NPC_EYE_OF_PEROTHARN_2      = 55879,
    NPC_EASY_PREY_STALKER       = 56308,
};

enum Events
{
    EVENT_ILLIDAN_AGGRO     = 1,
    EVENT_CORRUPTING_TOUCH  = 2,
    EVENT_FEL_FLAMES        = 3,
    EVENT_FEL_DECAY         = 4,
    EVENT_ILLIDAN_BREAK     = 5,
    EVENT_CAMOUFLAGE        = 6,
    EVENT_ILLIDAN_HIDE      = 7,
    EVENT_HUNTING           = 8,
    EVENT_NEXT_MOVE         = 9,
    EVENT_EASY_PREY         = 10,
    EVENT_ILLIDAN_OUTRO_1   = 11,
    EVENT_ILLIDAN_OUTRO_2   = 12,
    EVENT_END_HUNT          = 13,

};

enum Actions
{
    ACTION_START        = 1,
    ACTION_EASY_PREY    = 2,
};

enum Points
{
    POINT_EYE       = 1,
};

const Position centerPos = {3335.07f, -4891.54f, 181.16f, 0.0f};

// ---- tuning: how often Peroth'arn casts and how hard he hits (was far too busy) ----
#define PEROTHARN_TOUCH_FIRST   urand(11000, 13000)
#define PEROTHARN_TOUCH_REPEAT  urand(24000, 30000)
#define PEROTHARN_FLAMES_FIRST  urand(18000, 22000)
#define PEROTHARN_FLAMES_REPEAT urand(38000, 48000)
#define PEROTHARN_DECAY_FIRST   urand(24000, 28000)
#define PEROTHARN_DECAY_REPEAT  urand(38000, 48000)
#define PEROTHARN_MELEE_MOD     0.7f    // 70% of the normal melee damage

class boss_perotharn : public CreatureScript
{
public:
    boss_perotharn() : CreatureScript("boss_perotharn") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new boss_perotharnAI(pCreature);
    }

    struct boss_perotharnAI : public BossAI
    {
        boss_perotharnAI(Creature* pCreature) : BossAI(pCreature, DATA_PEROTHARN)
        {
            me->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_KNOCK_BACK, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_GRIP, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FEAR, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_FREEZE, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_POLYMORPH, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_HORROR, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SAPPED, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_CHARM, true);
            me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_DISORIENTED, true);
            me->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_CONFUSE, true);
            me->setActive(true);
            phase = 0;
            WOE_LOG(me, "PHASE -> %u", (uint32)phase);
            bAchieve = false;
            bRaged = false;
            wipeCheckTimer = 2000;
            leashTimer = 2000;

            me->SetReactState(REACT_PASSIVE);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
            WOE_DOCAST(me, SPELL_CAMOUFLAGE, true);
        }

        void InitializeAI()
        {
            if (!instance || static_cast<InstanceMap*>(me->GetMap())->GetScriptId() != sObjectMgr->GetScriptId(WoEScriptName))
                me->IsAIEnabled = false;
            else if (!me->isDead())
                Reset();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            _Reset();

            phase = 0;

            WOE_LOG(me, "PHASE -> %u", (uint32)phase);
            targetGUID = 0;
            bAchieve = false;
            bRaged = false;
            wipeCheckTimer = 2000;
            leashTimer = 2000;

            // after a wipe Illidan drops his cloak, stops fighting and waits for the next pull
            if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                pIllidan->AI()->DoAction(23); // ACTION_ILLIDAN_1_RESET

            // SPECIAL = the courtyard event is finished and the boss is awake (IN_PROGRESS only means the escort runs)
            if (instance->GetData(DATA_EVENT_ILLIDAN_1) == SPECIAL)
            {
                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                me->RemoveAura(SPELL_CAMOUFLAGE);
            }
        }

        void DoAction(const int32 action)
        {
            WOE_LOG(me, "DOACTION %d", (int)action);
            if (action == ACTION_START)
            {
                me->SetReactState(REACT_AGGRESSIVE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                WOE_DOCAST(me, SPELL_CAMOUFLAGE_REMOVE, true);
            } else if (action == ACTION_EASY_PREY)
            {
                summons.DespawnEntry(NPC_EYE_OF_PEROTHARN_1);
                summons.DespawnEntry(NPC_HUNTING_SUMMON_CIRCLE);
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                WOE_TALK(SAY_FOUND);
                me->RemoveAura(SPELL_HUNTING_CHANNEL);
                WOE_DOCAST(me, SPELL_FEL_QUICKENING, true);
                events.ScheduleEvent(EVENT_EASY_PREY, 2000);
            }
        }

        void EnterCombat(Unit* attacker)
        {
            WOE_LOG(me, "ENTER COMBAT, pulled by %s", attacker ? WoeStr(attacker->GetName()) : "?");
            WOE_TALK(SAY_AGGRO);

            events.ScheduleEvent(EVENT_ILLIDAN_AGGRO, 6000);
            events.ScheduleEvent(EVENT_CORRUPTING_TOUCH, PEROTHARN_TOUCH_FIRST);
            events.ScheduleEvent(EVENT_FEL_FLAMES, PEROTHARN_FLAMES_FIRST);
            events.ScheduleEvent(EVENT_FEL_DECAY, PEROTHARN_DECAY_FIRST);

            me->SetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, BASE_PCT, PEROTHARN_MELEE_MOD);
            me->UpdateDamagePhysical(BASE_ATTACK);

            DoZoneInCombat();
            instance->SetBossState(DATA_PEROTHARN, IN_PROGRESS);
        }

        void JustDied(Unit* /*killer*/)
        {
            WOE_LOG(me, "JUST DIED");
            _JustDied();
            WOE_TALK(SAY_DEATH);
            instance->SetData(DATA_EVENT_ILLIDAN_1, DONE);
            if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                pIllidan->AI()->DoAction(1); // ACTION_PEROTHARN_DEAD

            if (me->GetMap()->IsHeroic())
                {
                   if (!me->GetMap()->GetPlayers().isEmpty())
                   {
                       for (Map::PlayerList::const_iterator i = me->GetMap()->GetPlayers().begin(); i != me->GetMap()->GetPlayers().end(); ++i)
                       {
                            if (!i->getSource())
                                continue;

                            i->getSource()->KilledMonsterCredit(58239);
                            i->getSource()->KilledMonsterCredit(58240);
                            i->getSource()->KilledMonsterCredit(58241);
                       }
                   }
                }
        }

        void KilledUnit(Unit* who)
        {
            WOE_LOG(me, "KILLED UNIT %s", who ? WoeStr(who->GetName()) : "?");
            if (who && who->GetTypeId() == TYPEID_PLAYER)
                WOE_TALK(SAY_KILL);
        }

        void SetGUID(uint64 guid, int32 type)
        {
            targetGUID = guid;
        }

        bool AllowAchieve()
        {
            return bAchieve;
        }

        void EnterEvadeMode()
        {
            WOE_LOG(me, "EVADE");
            // hidden phases (drain / camouflage / hunt) never evade: the cloaked party is no valid victim,
            // a real wipe is handled in UpdateAI
            if (phase >= 1 && phase <= 3)
                return;

            BossAI::EnterEvadeMode();
        }

        void UpdateAI(const uint32 diff)
        {
            // phases 1-3 (drain essence / camouflage / hunt) are scripted: the boss is passive,
            // has no victim, so UpdateVictim() would return false and freeze the whole event chain.
            // leash: players that run more than 80 yards away from the courtyard are burned
            // (replaces the Punishing Flames aura, whose damage spell hit the whole party)
            if (leashTimer <= diff)
            {
                leashTimer = 2000;
                if (instance->GetBossState(DATA_PEROTHARN) == IN_PROGRESS)
                {
                    Map::PlayerList const& leashPlayers = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = leashPlayers.begin(); itr != leashPlayers.end(); ++itr)
                        if (Player* player = itr->getSource())
                            if (player->isAlive() && !player->isGameMaster() &&
                                player->GetDistance(centerPos.GetPositionX(), centerPos.GetPositionY(), centerPos.GetPositionZ()) > 80.0f)
                                me->DealDamage(player, player->CountPctFromMaxHealth(20), NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, NULL, false);
                }
            }
            else
                leashTimer -= diff;

            bool scriptedPhase = (phase >= 1 && phase <= 3);
            if (!scriptedPhase && !UpdateVictim())
                return;

            if (scriptedPhase)
            {
                if (!me->isInCombat())
                    DoZoneInCombat();

                if (wipeCheckTimer <= diff)
                {
                    wipeCheckTimer = 2000;
                    bool anyAlive = false;
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                        if (Player* player = itr->getSource())
                            if (player->isAlive() && !player->isGameMaster())
                            {
                                anyAlive = true;
                                break;
                            }

                    if (!anyAlive)
                    {
                        summons.DespawnAll();
                        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                        me->SetReactState(REACT_AGGRESSIVE);
                        instance->SetBossState(DATA_PEROTHARN, FAIL);
                        phase = 0;
                        WOE_LOG(me, "PHASE -> %u", (uint32)phase);
                        EnterEvadeMode();
                        return;
                    }
                }
                else
                    wipeCheckTimer -= diff;
            }

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING) && phase != 3)
                return;

            if (me->HealthBelowPct(70) && phase == 0)
            {
                phase = 1;
                WOE_LOG(me, "PHASE -> %u", (uint32)phase);
                me->SetReactState(REACT_PASSIVE);
                events.CancelEvent(EVENT_FEL_FLAMES);
                events.CancelEvent(EVENT_FEL_DECAY);
                events.CancelEvent(EVENT_CORRUPTING_TOUCH);
                me->AttackStop();
                me->RemoveAllAuras();
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                WOE_TALK(SAY_SPELL_1);
                WOE_DOCASTAOE(SPELL_DRAIN_ESSENCE);
                events.ScheduleEvent(EVENT_ILLIDAN_BREAK, 4000);
                return;
            }

            if (!bRaged && me->HealthBelowPct(20) && phase != 1 && phase != 2 && phase != 3)
            {
                bRaged = true;
                WOE_TALK(SAY_RAGE);
                WOE_DOCAST(me, SPELL_ENDLESS_RAGE, true);
            }

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_ILLIDAN_AGGRO:
                    if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                    {
                        WOE_TALK_TO(pIllidan, 1); // SAY_ILLIDAN_1_AGGRO
                        pIllidan->AI()->DoAction(20); // ACTION_ILLIDAN_1_ENGAGE
                    }
                    break;
                case EVENT_CORRUPTING_TOUCH:
                    WOE_DOCASTVICTIM(SPELL_CORRUPTING_TOUCH_DMG);
                    events.ScheduleEvent(EVENT_CORRUPTING_TOUCH, PEROTHARN_TOUCH_REPEAT);
                    break;
                case EVENT_FEL_FLAMES:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_FEL_FLAMES);
                    events.ScheduleEvent(EVENT_FEL_FLAMES, PEROTHARN_FLAMES_REPEAT);
                    break;
                case EVENT_FEL_DECAY:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 1, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_FEL_DECAY);
                    events.ScheduleEvent(EVENT_FEL_DECAY, PEROTHARN_DECAY_REPEAT);
                    break;
                case EVENT_ILLIDAN_BREAK:
                    WOE_DOCASTAOE(SPELL_FEL_ADLED, true);
                    if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                    {
                        WOE_TALK_TO(pIllidan, 5); // SAY_ILLIDAN_1_SPELL
                        pIllidan->CastSpell(pIllidan, SPELL_CONSUME_ESSENCE);
                        pIllidan->ClearUnitState(UNIT_STATE_CASTING);
                        pIllidan->CastSpell(me, SPELL_ABSORB_FEL_ENERGY);
                    }
                    events.ScheduleEvent(EVENT_CAMOUFLAGE, 6000);
                    break;
                case EVENT_CAMOUFLAGE:
                    phase = 3;
                    WOE_LOG(me, "PHASE -> %u", (uint32)phase);
                    WOE_TALK(SAY_SPELL_2);
                    WOE_DOCAST(me, SPELL_CAMOUFLAGE);
                    events.ScheduleEvent(EVENT_ILLIDAN_HIDE, 5000);
                    break;
                case EVENT_ILLIDAN_HIDE:
                    if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                        pIllidan->AI()->DoAction(21); // ACTION_ILLIDAN_1_HIDE (says the line, cloaks the party, stops attacking)
                    events.ScheduleEvent(EVENT_HUNTING, 2000);
                    break;
                case EVENT_HUNTING:
                    events.ScheduleEvent(EVENT_END_HUNT, 20000);
                    for (float i = 0.0f; i < 2 * M_PI; i += (M_PI / 4))
                    {
                        Position pos;
                        me->GetNearPosition(pos, 5.0f, i);
                        me->SummonCreature(NPC_HUNTING_SUMMON_CIRCLE, pos);
                        me->SummonCreature(NPC_EYE_OF_PEROTHARN_1, pos);
                    }
                    WOE_TALK(SAY_HIDING);
                    WOE_DOCAST(me, SPELL_HUNTING_CHANNEL);
                    break;
                case EVENT_EASY_PREY:
                    phase = 4;
                    WOE_LOG(me, "PHASE -> %u", (uint32)phase);
                    if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                        pIllidan->AI()->DoAction(22); // ACTION_ILLIDAN_1_RETURN
                    events.CancelEvent(EVENT_END_HUNT);
                    me->SetReactState(REACT_AGGRESSIVE);
                    WOE_DOCAST(me, SPELL_CAMOUFLAGE_REMOVE, true);
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                    if (targetGUID)
                    {
                        if (Player* pPlayer = ObjectAccessor::GetPlayer(*me, targetGUID))
                        {
                            pPlayer->CastSpell(pPlayer, SPELL_ATTACK_ME_PEROTHARN, true);
                            WOE_DOCAST(pPlayer, SPELL_TRACKED_LOCK_ON_PLAYER);
                        }
                    }
                    events.ScheduleEvent(EVENT_CORRUPTING_TOUCH, PEROTHARN_TOUCH_FIRST);
                    events.ScheduleEvent(EVENT_FEL_FLAMES, PEROTHARN_FLAMES_FIRST);
                    events.ScheduleEvent(EVENT_FEL_DECAY, PEROTHARN_DECAY_FIRST);
                    break;
                case EVENT_END_HUNT:
                    events.CancelEvent(EVENT_EASY_PREY);
                    phase = 4;
                    WOE_LOG(me, "PHASE -> %u", (uint32)phase);
                    if (Creature* pIllidan = me->FindNearestCreature(NPC_ILLIDAN_1, 100.0f))
                        pIllidan->AI()->DoAction(22); // ACTION_ILLIDAN_1_RETURN
                    summons.DespawnEntry(NPC_EYE_OF_PEROTHARN_1);
                    summons.DespawnEntry(NPC_HUNTING_SUMMON_CIRCLE);
                    me->SetReactState(REACT_AGGRESSIVE);
                    WOE_DOCAST(me, SPELL_CAMOUFLAGE_REMOVE, true);
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                    WOE_TALK(SAY_ACHIEVE);
                    bAchieve = true;
                    WOE_DOCAST(me, SPELL_ENFEEBLED, true);
                    events.ScheduleEvent(EVENT_CORRUPTING_TOUCH, 28000);
                    events.ScheduleEvent(EVENT_FEL_FLAMES, urand(35000, 38000));
                    events.ScheduleEvent(EVENT_FEL_DECAY, urand(38000, 42000));
                    break;
                default:
                    break;
                }
            }
            DoMeleeAttackIfReady();
        }

    private:
        uint8 phase;
        uint64 targetGUID;
        bool bAchieve;
        bool bRaged;
        uint32 wipeCheckTimer;
        uint32 leashTimer;
    };
};

class npc_perotharn_eye_of_perotharn : public CreatureScript
{
public:
    npc_perotharn_eye_of_perotharn() : CreatureScript("npc_perotharn_eye_of_perotharn") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_perotharn_eye_of_perotharnAI(pCreature);
    }

    struct npc_perotharn_eye_of_perotharnAI : public ScriptedAI
    {
        npc_perotharn_eye_of_perotharnAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            me->SetReactState(REACT_PASSIVE);
            bDespawn = false;
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
            bDespawn = false;
            me->SetSpeed(MOVE_RUN, 0.5f, true);
            me->SetSpeed(MOVE_WALK, 0.5f, true);
            events.ScheduleEvent(EVENT_NEXT_MOVE, urand(500, 2000));
        }

        void MovementInform(uint32 type, uint32 data)
        {
            if (me->GetEntry() != 54927) // not the 14 marching demons (too chatty)
                WOE_LOG(me, "MOVEINFORM type=%u point=%u", type, data);
            if (type == POINT_MOTION_TYPE && data == POINT_EYE)
                events.ScheduleEvent(EVENT_NEXT_MOVE, 500);
        }

        // eyes never enter combat (passive, no threat list), so UpdateVictim() must not gate the AI
        void UpdateAI(const uint32 diff)
        {
            if (!bDespawn)
            {
                // an eye sees a (cloaked) player only when it is close AND has line of sight:
                // hiding behind trees / walls keeps the party safe
                Player* pTarget = NULL;
                Map::PlayerList const& eyePlayers = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = eyePlayers.begin(); itr != eyePlayers.end(); ++itr)
                    if (Player* player = itr->getSource())
                        if (player->isAlive() && !player->isGameMaster() &&
                            me->GetDistance(player) <= 7.0f && me->IsWithinLOSInMap(player))
                        {
                            pTarget = player;
                            break;
                        }

                if (pTarget)
                {
                    bDespawn = true;
                    if (Creature* pPerotharn = me->FindNearestCreature(NPC_PEROTHARN, 300.0f))
                    {
                        pTarget->CastSpell(pTarget, SPELL_EASY_PREY, true);
                        pPerotharn->AI()->SetGUID(pTarget->GetGUID());
                        pPerotharn->AI()->DoAction(ACTION_EASY_PREY);
                    }
                    return;
                }
            }

            events.Update(diff);

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_NEXT_MOVE:
                    me->GetMotionMaster()->Clear();
                    if (urand(0, 1))
                    {
                        if (Creature* pStalker = me->FindNearestCreature(NPC_HUNTING_STALKERS, 100.0f))
                            me->GetMotionMaster()->MovePoint(POINT_EYE, pStalker->GetPositionX(), pStalker->GetPositionY(), pStalker->GetPositionZ());
                    }
                    else
                    {
                        // pick a random living player from the instance (eyes have no threat list)
                        std::vector<Player*> candidates;
                        Map::PlayerList const& players = me->GetMap()->GetPlayers();
                        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                            if (Player* player = itr->getSource())
                                if (player->isAlive() && !player->isGameMaster())
                                    candidates.push_back(player);

                        if (!candidates.empty())
                            me->GetMotionMaster()->MoveFollow(candidates[urand(0, candidates.size() - 1)], 0.0f, 0.0f);
                    }
                    events.ScheduleEvent(EVENT_NEXT_MOVE, urand(7000, 10000));
                    break;
                default:
                    break;
                }
            }
        }

    private:
        EventMap events;
        bool bDespawn;
    };
};

class spell_perotharn_drain_essence : public SpellScriptLoader
{
public:
    spell_perotharn_drain_essence() : SpellScriptLoader("spell_perotharn_drain_essence") { }

    class spell_perotharn_drain_essence_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_perotharn_drain_essence_AuraScript);

        void OnApply(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
        {
            if (GetUnitOwner())
                GetUnitOwner()->SetControlled(true, UNIT_STATE_STUNNED);
        }

        void OnRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
        {
            if (GetUnitOwner())
                GetUnitOwner()->SetControlled(false, UNIT_STATE_STUNNED);
        }

        void Register()
        {
            OnEffectApply += AuraEffectApplyFn(spell_perotharn_drain_essence_AuraScript::OnApply, EFFECT_0, SPELL_AURA_MOD_PACIFY_SILENCE, AURA_EFFECT_HANDLE_REAL);
            OnEffectRemove += AuraEffectRemoveFn(spell_perotharn_drain_essence_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_MOD_PACIFY_SILENCE, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_perotharn_drain_essence_AuraScript();
    }
};

class spell_perotharn_drain_essence_dmg : public SpellScriptLoader
{
public:
    spell_perotharn_drain_essence_dmg() : SpellScriptLoader("spell_perotharn_drain_essence_dmg") { }

    class spell_perotharn_drain_essence_dmg_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_perotharn_drain_essence_dmg_SpellScript);

        void RecalculateDamage()
        {
            SetHitDamage(int32(GetHitUnit()->CountPctFromCurHealth(10)));
        }

        void Register()
        {
            OnHit += SpellHitFn(spell_perotharn_drain_essence_dmg_SpellScript::RecalculateDamage);
        }
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_perotharn_drain_essence_dmg_SpellScript();
    }
};

class spell_perotharn_punishing_flames_dmg : public SpellScriptLoader
{
public:
    spell_perotharn_punishing_flames_dmg() : SpellScriptLoader("spell_perotharn_punishing_flames_dmg") { }

    class spell_perotharn_punishing_flames_dmg_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_perotharn_punishing_flames_dmg_SpellScript);

        void FilterTargets(std::list<WorldObject*>& targets)
        {
            if (!GetCaster())
                return;

            if (!targets.empty())
                targets.remove_if(DistanceCheck(GetCaster()));
        }

        void Register()
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_perotharn_punishing_flames_dmg_SpellScript::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        }

    private:
        class DistanceCheck
        {
        public:
            DistanceCheck(Unit* searcher) : _searcher(searcher) { }

            bool operator()(WorldObject* unit)
            {
                return (!unit->ToUnit() || _searcher->GetDistance(unit) < 80.0f);
            }

        private:
            Unit* _searcher;
        };
    };

    SpellScript* GetSpellScript() const
    {
        return new spell_perotharn_punishing_flames_dmg_SpellScript();
    }
};

typedef boss_perotharn::boss_perotharnAI PerotharnAI;

class achievement_lazy_eye : public AchievementCriteriaScript
{
public:
    achievement_lazy_eye() : AchievementCriteriaScript("achievement_lazy_eye") { }

    bool OnCheck(Player* source, Unit* target)
    {
        if (!target)
            return false;

        if (PerotharnAI* perotharnAI = CAST_AI(PerotharnAI, target->GetAI()))
            return perotharnAI->AllowAchieve();

        return false;
    }
};

void AddSC_boss_perotharn()
{
    new boss_perotharn();
    new npc_perotharn_eye_of_perotharn();
    new spell_perotharn_drain_essence();
    new spell_perotharn_drain_essence_dmg();
    new spell_perotharn_punishing_flames_dmg();
    new achievement_lazy_eye();
}
