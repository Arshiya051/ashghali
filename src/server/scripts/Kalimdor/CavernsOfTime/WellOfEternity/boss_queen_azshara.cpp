#include "ScriptPCH.h"
#include "well_of_eternity.h"
#include "woe_debuglog.h"

enum ScriptedTexts
{
    SAY_AGGRO       = 0,
    SAY_INTERRUPT   = 1,
    SAY_END_1       = 2,
    SAY_END_2       = 3,
    SAY_END_3       = 4,
    SAY_WIPE        = 5,
    SAY_KILL        = 6,
    SAY_PUPPET      = 7,
    SAY_ALL         = 8,
    SAY_ADDS_1      = 9,
    SAY_ADDS_2      = 10,
    SAY_ADDS_3      = 11,
};

enum Spells
{
    SPELL_SERVANT_OF_THE_QUEEN      = 102334,
    SPELL_TOTAL_OBEDIENCE           = 103241,
    SPELL_TOTAL_OBEDIENCE_1         = 110096, // ?

    // Enchanted Magus
    SPELL_ARCANE_SHOCK              = 102463,
    SPELL_HAMMER_OF_DIVINITY_1      = 102454,
    SPELL_HAMMER_OF_DIVINITY_2      = 102454,
    SPELL_HAMMER_OF_DIVINITY_DUMMY  = 102460,
    SPELL_ARCANE_BOMB               = 102455,
    SPELL_ARCANE_BOMB_DUMMY         = 109122,
    SPELL_FIREBALL                  = 102265,
    SPELL_FIREBOMB                  = 102482,
    SPELL_BLASTWAVE                 = 102483,
    SPELL_BLADES_OF_ICE             = 102467,
    SPELL_BLADES_OF_ICE_DMG         = 102468,
    SPELL_ICE_FLING                 = 102478,
    SPELL_COLDFLAME                 = 102465,
    SPELL_COLDFLAME_DMG             = 102466,

    SPELL_PUPPET_CROSS              = 102310,
    SPELL_PUPPET_STRING_HOVER       = 102312,
    SPELL_PUPPET_STRING_DUMMY_1     = 102315,
    SPELL_PUPPET_STRING_DUMMY_2     = 102318,
    SPELL_PUPPET_STRING_DUMMY_3     = 102319,
    SPELL_PUPPET_STRING_SCRIPT_1    = 102333,
    SPELL_PUPPET_STRING_SCRIPT_2    = 102345,
};

enum Adds
{
    NPC_HAND_OF_QUEEN           = 54728,
    NPC_ENCHANTED_MAGUS_ARCANE  = 54884,
    NPC_ENCHANTED_MAGUS_FIRE    = 54882,
    NPC_ENCHANTED_MAGUS_FROST   = 54883,
    NPC_HAMMER_OF_DIVINITY_1    = 54864,
    NPC_HAMMER_OF_DIVINITY_2    = 54865,
};

enum Events
{
    EVENT_ADDS_1                = 1,
    EVENT_ADDS_2                = 2,
    EVENT_ADDS_3                = 3,
    EVENT_SERVANT_OF_THE_QUEEN  = 4,
    EVENT_TOTAL_OBEDIENCE       = 5,
    EVENT_END                   = 6,
    EVENT_ARCANE_SHOCK          = 7,
    EVENT_ARCANE_BOMB           = 8,
    EVENT_FIREBALL              = 9,
    EVENT_FIREBOMB              = 10,
    EVENT_BLASTWAVE             = 11,
    EVENT_BLADES_OF_ICE         = 12,
    EVENT_COLDFLAME             = 13,
    EVENT_ICE_FLING             = 14,
    EVENT_END_2                 = 15,
    EVENT_END_3                 = 16,
    EVENT_RELEASE_ALL           = 17,
};

enum Actions
{
    ACTION_ATTACK   = 1,
};

const Position addsPos[6] =
{
    {3453.030029f, -5282.740234f, 230.04f, 4.45f}, // fire 1
    {3443.540039f, -5280.370117f, 230.04f, 4.66f}, // frost 1
    {3461.139893f, -5283.169922f, 230.04f, 4.31f}, // arcane 1
    {3435.590088f, -5278.350098f, 230.04f, 4.50f}, // fire 2
    {3469.729980f, -5282.430176f, 230.04f, 4.53f}, // frost 2
    {3428.43f,     -5274.59f,     230.04f, 4.20f}  // arcane 2
};

const uint32 addsEntry[6] =
{
    NPC_ENCHANTED_MAGUS_FIRE,
    NPC_ENCHANTED_MAGUS_FROST,
    NPC_ENCHANTED_MAGUS_ARCANE,
    NPC_ENCHANTED_MAGUS_FIRE,
    NPC_ENCHANTED_MAGUS_FROST,
    NPC_ENCHANTED_MAGUS_ARCANE
};

class boss_queen_azshara : public CreatureScript
{
public:
    boss_queen_azshara() : CreatureScript("boss_queen_azshara") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new boss_queen_azsharaAI(pCreature);
    }

    struct boss_queen_azsharaAI : public BossAI
    {
        boss_queen_azsharaAI(Creature* pCreature) : BossAI(pCreature, DATA_AZSHARA)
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
            bStarted = false;
            bCasting = false;
            bEnding = false;
            puppetGUID = 0;
            handGUID = 0;
            puppetTimer = 0;
            addsCount = 0;
            waveIdx = 0;
            waveActive = false;
            waveTimer = 500;
            stuckTimer = 0;
        }

        void InitializeAI()
        {
            if (!instance || static_cast<InstanceMap*>(me->GetMap())->GetScriptId() != sObjectMgr->GetScriptId(WoEScriptName))
                me->IsAIEnabled = false;
            else if (instance->GetBossState(DATA_AZSHARA) == DONE)
                me->DespawnOrUnsummon(); // she left after the encounter; she must not stand there again after a restart
            else if (!me->isDead())
                Reset();
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            _Reset();

            memset(addsGUIDs, 0, sizeof(addsGUIDs));

            for (uint8 i = 0; i < 6; ++i)
                if (Creature* pAdd = me->SummonCreature(addsEntry[i], addsPos[i], TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000))
                    addsGUIDs[i] = pAdd->GetGUID();

            addsCount = 0;
            waveIdx = 0;
            waveActive = false;
            waveTimer = 500;
            stuckTimer = 0;
            puppetGUID = 0;
            handGUID = 0;
            puppetTimer = 0;
            bEnding = false;
            bStarted = false;
            bCasting = false;
            ReleaseAllPlayers();

            // Azshara can never be targeted (and takes no damage); she is only selectable while she
            // casts Total Obedience so the party can interrupt it
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        }

        void EnterCombat(Unit* /*attacker*/)
        {
            WOE_LOG(me, "ENTER COMBAT");
            // charmed players leave and re-enter her combat: only the first pull starts the encounter
            if (bStarted)
                return;
            bStarted = true;

            WOE_TALK(SAY_AGGRO);

            addsCount = 0;
            waveIdx = 0;
            waveActive = false;
            stuckTimer = 0;
            events.RescheduleEvent(EVENT_ADDS_1, 11000);

            DoZoneInCombat();
            instance->SetBossState(DATA_AZSHARA, IN_PROGRESS);
        }

        void JustReachedHome()
        {
            WOE_TALK(SAY_WIPE);
            addsCount = 0;
        }

        void AttackStart(Unit* who)
        {
            if (who)
                me->Attack(who, false);
        }

        // the fight starts when the party walks up to the queen
        void MoveInLineOfSight(Unit* who)
        {
            if (!who || bStarted || bEnding || me->isInCombat() || me->IsInEvadeMode() ||
                instance->GetBossState(DATA_AZSHARA) != NOT_STARTED)
                return;

            if (who->GetTypeId() != TYPEID_PLAYER || !who->isAlive() || who->ToPlayer()->isGameMaster())
                return;

            if (me->GetDistance(who) > 40.0f || !me->IsWithinLOSInMap(who))
                return;

            AttackStart(who);
            DoZoneInCombat();
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            // immune for the entire encounter: the fight ends when all six magi are dead
            damage = 0;
        }

        void KilledUnit(Unit* who)
        {
            WOE_LOG(me, "KILLED UNIT %s", who ? WoeStr(who->GetName()) : "?");
            if (who && who->GetTypeId() == TYPEID_PLAYER)
                WOE_TALK(SAY_KILL);
        }

        // an interrupt on Total Obedience stops the cast cleanly
        void SpellHit(Unit* /*who*/, const SpellInfo* spellInfo)
        {
            if (!bCasting)
                return;

            if (Spell* spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                if (spell->GetSpellInfo()->Id == SPELL_TOTAL_OBEDIENCE && spellInfo->HasEffect(SPELL_EFFECT_INTERRUPT_CAST))
                {
                    me->InterruptSpell(CURRENT_GENERIC_SPELL);
                    WOE_TALK(SAY_INTERRUPT);
                }
        }

        // lets one charmed player go (the Hand of the Queen died, or the failsafe ran out)
        void FreePuppet()
        {
            if (puppetGUID)
                if (Player* pPlayer = ObjectAccessor::GetPlayer(*me, puppetGUID))
                {
                    pPlayer->RemoveAurasDueToSpell(SPELL_SERVANT_OF_THE_QUEEN);
                    pPlayer->RemoveAurasDueToSpell(SPELL_PUPPET_STRING_HOVER);
                    pPlayer->RemoveAurasByType(SPELL_AURA_MOD_CHARM);
                    pPlayer->RemoveAurasByType(SPELL_AURA_MOD_POSSESS);
                }
            puppetGUID = 0;
            handGUID = 0;
            puppetTimer = 0;
        }

        // nobody stays a puppet: used 20 seconds after Total Obedience, on wipes and when she leaves
        void ReleaseAllPlayers()
        {
            Map* pMap = me->GetMap();
            if (!pMap)
                return;
            Map::PlayerList const& players = pMap->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                {
                    player->RemoveAurasDueToSpell(SPELL_TOTAL_OBEDIENCE);
                    player->RemoveAurasDueToSpell(SPELL_SERVANT_OF_THE_QUEEN);
                    player->RemoveAurasDueToSpell(SPELL_PUPPET_STRING_HOVER);
                    player->RemoveAurasByType(SPELL_AURA_MOD_CHARM);
                    player->RemoveAurasByType(SPELL_AURA_MOD_POSSESS);
                }
        }

        void SummonedCreatureDies(Creature* summon, Unit* /*killer*/)
        {
            // only a log: the waves are driven by PollWave() (it does not depend on this hook being called)
            WOE_LOG(me, "SUMMON DIED %s [%u]", WoeStr(summon->GetName()), summon->GetEntry());
            ++addsCount;
        }

        // are both magi of pair w dead (or gone)?
        bool WaveDead(uint8 w)
        {
            for (uint8 i = w * 2; i < w * 2 + 2 && i < 6; ++i)
                if (Creature* pAdd = ObjectAccessor::GetCreature(*me, addsGUIDs[i]))
                    if (pAdd->isAlive())
                        return false;
            return true;
        }

        // release the pair waveIdx: exactly two magi enter the fight at a time
        void ReleaseWave()
        {
            WOE_LOG(me, "WAVE %u released", (uint32)waveIdx);
            for (uint8 i = waveIdx * 2; i < waveIdx * 2 + 2 && i < 6; ++i)
                if (Creature* pAdd = ObjectAccessor::GetCreature(*me, addsGUIDs[i]))
                    if (pAdd->isAlive())
                    {
                        pAdd->SetReactState(REACT_AGGRESSIVE);
                        pAdd->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                        DoZoneInCombat(pAdd);
                        pAdd->AI()->DoAction(ACTION_ATTACK);
                    }
            waveActive = true;
            waveTimer = 1000;
            stuckTimer = 0;
        }

        // the active pair is dead: Azshara answers with Total Obedience (after pair 1 and 2), then the next pair comes
        void PollWave(const uint32 diff)
        {
            if (!waveActive || bEnding)
                return;

            if (waveTimer > diff)
            {
                waveTimer -= diff;
                return;
            }
            waveTimer = 500;

            if (!WaveDead(waveIdx))
                return;

            WOE_LOG(me, "WAVE %u is dead", (uint32)waveIdx);
            waveActive = false;
            stuckTimer = 0;
            ++waveIdx;
            FreePuppet();
            summons.DespawnEntry(NPC_HAND_OF_QUEEN);

            if (waveIdx >= 3)
            {
                events.Reset();
                bEnding = true;
                me->InterruptNonMeleeSpells(false);
                ReleaseAllPlayers();
                WOE_TALK(SAY_END_1);
                events.ScheduleEvent(EVENT_END_2, 6000);
            }
            else
                events.ScheduleEvent(EVENT_ADDS_1, 1500); // no Total Obedience any more: the next two come at once
        }

        void UpdateAI(const uint32 diff)
        {
            if (!bStarted)
                return;

            // She never fights herself, so UpdateVictim() is not used: when the whole party is charmed
            // (Total Obedience / Servant of the Queen) there is no valid victim for a moment and the
            // core would evade-reset the encounter every second. She only resets when nobody is alive.
            bool anyAlive = false;
            Map::PlayerList const& azPlayers = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = azPlayers.begin(); itr != azPlayers.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && !player->isGameMaster())
                    {
                        anyAlive = true;
                        break;
                    }

            if (!anyAlive)
            {
                EnterEvadeMode();
                return;
            }

            if (!me->isInCombat())
                DoZoneInCombat();

            events.Update(diff);

            // one charmed player: freed when his Hand of the Queen is dead / gone, or after the failsafe time
            if (puppetGUID)
            {
                bool freeHim = false;
                if (puppetTimer <= diff)
                    freeHim = true;
                else
                    puppetTimer -= diff;

                if (handGUID)
                {
                    Creature* pHand = ObjectAccessor::GetCreature(*me, handGUID);
                    if (!pHand || !pHand->isAlive())
                        freeHim = true;
                }

                if (freeHim)
                {
                    WOE_LOG(me, "PUPPET released");
                    FreePuppet();
                }
            }

            // Total Obedience ended (interrupted or finished): untargetable again, next pair follows
            if (bCasting && !me->HasUnitState(UNIT_STATE_CASTING))
            {
                bCasting = false;
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                events.ScheduleEvent(EVENT_RELEASE_ALL, 20000);
                if (!bEnding)
                    events.ScheduleEvent(EVENT_ADDS_1, 2000);
            }

            PollWave(diff);

            // failsafe: no pair is active, she is not casting and nothing is scheduled for a long time -> send the next pair
            if (!waveActive && !bEnding && !bCasting && waveIdx < 3)
            {
                stuckTimer += diff;
                if (stuckTimer > 45000)
                {
                    WOE_LOG(me, "FAILSAFE: nothing happened for 45 s -> releasing wave %u", (uint32)waveIdx);
                    stuckTimer = 0;
                    events.CancelEvent(EVENT_ADDS_1);
                    events.CancelEvent(EVENT_ADDS_2);
                    events.CancelEvent(EVENT_ADDS_3);
                    ReleaseWave();
                }
            }
            else
                stuckTimer = 0;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_TOTAL_OBEDIENCE:
                    // 8 sec cast: must be interrupted or the whole party becomes puppets
                    // removed: Azshara no longer casts Total Obedience
                    events.ScheduleEvent(EVENT_ADDS_1, 1500);
                    break;
                case EVENT_RELEASE_ALL:
                    WOE_LOG(me, "RELEASE ALL players (Total Obedience over)");
                    ReleaseAllPlayers();
                    break;
                case EVENT_END_2:
                    WOE_TALK(SAY_END_2);
                    events.ScheduleEvent(EVENT_END_3, 4000);
                    break;
                case EVENT_END_3:
                    WOE_TALK(SAY_END_3);
                    events.ScheduleEvent(EVENT_END, 4000);
                    break;
                case EVENT_ADDS_1:
                    // speech for the next pair of magi
                    WOE_TALK(waveIdx + 9);
                    events.RescheduleEvent(EVENT_ADDS_2, waveIdx ? 4000 : 7000);
                    break;
                case EVENT_ADDS_2:
                    if (Creature* pAdd = ObjectAccessor::GetCreature(*me, addsGUIDs[waveIdx * 2]))
                        WOE_TALK_TO(pAdd, waveIdx);
                    events.RescheduleEvent(EVENT_ADDS_3, waveIdx ? 3000 : 6000);
                    break;
                case EVENT_ADDS_3:
                    ReleaseWave();
                    break;
                case EVENT_END:
                    {
                        me->SummonGameObject(GO_ROYAL_CACHE, 3465.447f, -5238.09f, 230.575f, 4.54f, 0.0f, 0.0f, sin(4.54f / 2.0f), cos(4.54f / 2.0f), 200000);
                        if (me->GetMap()->IsHeroic())
                        {
                            for (Map::PlayerList::const_iterator i = me->GetMap()->GetPlayers().begin(); i != me->GetMap()->GetPlayers().end(); ++i)
                            {
                                if (!i->getSource())
                                    continue;

                                i->getSource()->KilledMonsterCredit(NPC_AZSHARA);
                                i->getSource()->ModifyCurrency(CURRENCY_TYPE_JUSTICE_POINTS, 7000);
                            }
                        }
                        instance->SetBossState(DATA_AZSHARA, DONE);
                        // Azshara never dies: grant the dungeon-encounter credit by hand (lockout / LFG / achievements)
                        instance->UpdateEncounterState(ENCOUNTER_CREDIT_KILL_CREATURE, me->GetEntry(), me);
                        me->DespawnOrUnsummon();
                        break;
                    }
                default:
                    break;
                }
            }
        }

    private:
        uint64 addsGUIDs[6];
        uint8 addsCount;      // kept for the logs only
        uint8 waveIdx;        // 0,1,2: which pair of magi is (or comes next)
        bool waveActive;      // the current pair is released and alive
        uint32 waveTimer;     // poll timer
        uint32 stuckTimer;    // failsafe: nothing happens although no pair is active
        uint64 puppetGUID;
        uint64 handGUID;
        bool bEnding;
        bool bStarted;
        bool bCasting;
        uint32 puppetTimer;
    };
};

class npc_queen_azshara_enchanted_magus : public CreatureScript
{
public:
    npc_queen_azshara_enchanted_magus() : CreatureScript("npc_queen_azshara_enchanted_magus") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_queen_azshara_enchanted_magusAI(pCreature);
    }

    struct npc_queen_azshara_enchanted_magusAI : public ScriptedAI
    {
        npc_queen_azshara_enchanted_magusAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            bEngaged = false;
        }

        void Reset()
        {
            WOE_LOG(me, "RESET");
            events.Reset();
            if (bEngaged)
            {
                // evaded while the party was charmed: go straight back into the fight
                me->SetReactState(REACT_AGGRESSIVE);
                DoAction(ACTION_ATTACK);
            }
            else
            {
                // waits for its turn: only two magi fight at a time, the others cannot be attacked yet
                me->SetReactState(REACT_PASSIVE);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
            }
        }

        void DoAction(const int32 action)
        {
            WOE_LOG(me, "DOACTION %d", (int)action);
            if (action == ACTION_ATTACK)
            {
                bEngaged = true;
                if (me->GetEntry() == NPC_ENCHANTED_MAGUS_FIRE)
                {
                    events.ScheduleEvent(EVENT_FIREBALL, 1000);
                    events.ScheduleEvent(EVENT_FIREBOMB, urand(10000, 15000));
                    events.ScheduleEvent(EVENT_BLASTWAVE, urand(10000, 20000));
                } else if (me->GetEntry() == NPC_ENCHANTED_MAGUS_FROST)
                {
                    events.ScheduleEvent(EVENT_BLADES_OF_ICE, urand(5000, 10000));
                    events.ScheduleEvent(EVENT_COLDFLAME, urand(12000, 20000));
                    events.ScheduleEvent(EVENT_ICE_FLING, urand(2000, 15000));
                } else if (me->GetEntry() == NPC_ENCHANTED_MAGUS_ARCANE)
                {
                    events.ScheduleEvent(EVENT_ARCANE_SHOCK, urand(10000, 15000));
                    events.ScheduleEvent(EVENT_ARCANE_BOMB, urand(5000, 10000));
                }
            }
        }

        /*void MovementInform(uint32 type, uint32 data)
        {
        if (me->GetEntry() == NPC_ENCHANTED_MAGUS_FROST && data == EVENT_CHARGE)
        if (Player* pPlayer = me->SelectNearestPlayer(5.0f))
        WOE_DOCAST(pPlayer, SPELL_BLADES_OF_ICE_DMG, true);
        }*/

        void UpdateAI(const uint32 diff)
        {
            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            if (uint32 eventId = events.ExecuteEvent())
            {
                WOE_LOG(me, "EVENT %u", eventId);
                switch (eventId)
                {
                case EVENT_FIREBALL:
                    WOE_DOCASTVICTIM(SPELL_FIREBALL);
                    events.ScheduleEvent(EVENT_FIREBALL, 3000);
                    break;
                case EVENT_FIREBOMB:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_FIREBOMB);
                    events.ScheduleEvent(EVENT_FIREBOMB, urand(15000, 20000));
                    break;
                case EVENT_BLASTWAVE:
                    WOE_DOCASTAOE(SPELL_BLASTWAVE);
                    events.ScheduleEvent(EVENT_BLASTWAVE, urand(15000, 20000));
                    break;
                case EVENT_ICE_FLING:
                    WOE_DOCASTAOE(SPELL_ICE_FLING);
                    events.ScheduleEvent(EVENT_ICE_FLING, urand(10000, 20000));
                    break;
                case EVENT_BLADES_OF_ICE:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        WOE_DOCAST(pTarget, SPELL_BLADES_OF_ICE);
                    events.ScheduleEvent(EVENT_BLADES_OF_ICE, urand(12000, 20000));
                    break;
                case EVENT_COLDFLAME:
                    if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                    {
                        me->SetInFront(pTarget);
                        WOE_DOCAST(pTarget, SPELL_COLDFLAME);
                    }
                    events.ScheduleEvent(EVENT_COLDFLAME, urand(16000, 25000));
                    break;
                case EVENT_ARCANE_SHOCK:
                    me->StopMoving();
                    WOE_DOCAST(me, SPELL_ARCANE_SHOCK);
                    events.ScheduleEvent(EVENT_ARCANE_SHOCK, urand(12000, 20000));
                    break;
                case EVENT_ARCANE_BOMB:
                    {
                        if (Unit* pTarget = SelectTarget(SELECT_TARGET_RANDOM, 0, 0.0f, true))
                        {
                            Creature* pStalker1 = me->SummonCreature(NPC_HAMMER_OF_DIVINITY_2, pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ(), pTarget->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 20000);
                            Creature* pStalker2 = me->SummonCreature(NPC_HAMMER_OF_DIVINITY_1, pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ() + 30.0f, pTarget->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, 20000);

                            if (pStalker1 && pStalker2)
                                pStalker2->GetMotionMaster()->MovePoint(0, pStalker1->GetPositionX(), pStalker1->GetPositionY(), pStalker1->GetPositionZ());
                        }
                        events.ScheduleEvent(EVENT_ARCANE_BOMB, urand(18000, 25000));
                        break;
                    }
                default:
                    break;
                }
            }
            DoMeleeAttackIfReady();
        }

    private:
        bool bEngaged;
        EventMap events;
    };
};

class npc_queen_azshara_hammer_of_divinity : public CreatureScript
{
public:
    npc_queen_azshara_hammer_of_divinity() : CreatureScript("npc_queen_azshara_hammer_of_divinity") { }

    CreatureAI* GetAI(Creature* pCreature) const
    {
        return new npc_queen_azshara_hammer_of_divinityAI(pCreature);
    }

    struct npc_queen_azshara_hammer_of_divinityAI : public Scripted_NoMovementAI
    {
        npc_queen_azshara_hammer_of_divinityAI(Creature* pCreature) : Scripted_NoMovementAI(pCreature)
        {
            bDespawn = false;
            me->SetSpeed(MOVE_RUN, 1.5f, true);
            me->SetCanFly(true);
            me->SetDisableGravity(true);
        }

        void UpdateAI(const uint32 diff)
        {
            if (bDespawn)
                return;

            if (Creature* pStalker = me->FindNearestCreature(NPC_HAMMER_OF_DIVINITY_2, 1.0f))
            {
                bDespawn = true;
                WOE_DOCASTAOE(SPELL_ARCANE_BOMB);
                pStalker->DespawnOrUnsummon(500);
                me->DespawnOrUnsummon(500);
            }
        }
    private:
        bool bDespawn;
    };
};

class spell_queen_azshara_coldflame : public SpellScriptLoader
{
public:
    spell_queen_azshara_coldflame() : SpellScriptLoader("spell_queen_azshara_coldflame") { }

    class spell_queen_azshara_coldflame_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_queen_azshara_coldflame_AuraScript);

        bool Load()
        {
            count = 0;
            return true;
        }

        void PeriodicTick(AuraEffect const* aurEff)
        {
            if (!GetCaster())
                return;

            count++;

            if (count > 11)
            {
                GetCaster()->RemoveAura(SPELL_COLDFLAME);
                return;
            }

            Position pos;
            GetCaster()->GetNearPosition(pos, 3.0f * (count / 2), 0.0f);
            GetCaster()->CastSpell(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), SPELL_COLDFLAME_DMG, true);
        }

        void Register()
        {
            OnEffectPeriodic += AuraEffectPeriodicFn(spell_queen_azshara_coldflame_AuraScript::PeriodicTick, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
        }

    private:
        uint8 count;
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_queen_azshara_coldflame_AuraScript();
    }
};

class spell_queen_azshara_arcane_bomb : public SpellScriptLoader
{
public:
    spell_queen_azshara_arcane_bomb() : SpellScriptLoader("spell_queen_azshara_arcane_bomb") { }

    class spell_queen_azshara_arcane_bomb_SpellScript : public SpellScript
    {
        PrepareSpellScript(spell_queen_azshara_arcane_bomb_SpellScript);

        void ChangeSummonPos(SpellEffIndex /*effIndex*/)
        {
            WorldLocation summonPos = *GetExplTargetDest();
            Position offset = {0.0f, 0.0f, 15.0f, 0.0f};
            summonPos.RelocateOffset(offset);
            SetExplTargetDest(summonPos);
            GetHitDest()->RelocateOffset(offset);
        }

        void Register()
        {
            OnEffectHit += SpellEffectFn(spell_queen_azshara_arcane_bomb_SpellScript::ChangeSummonPos, EFFECT_0, SPELL_EFFECT_SUMMON);
        }
    };


    SpellScript* GetSpellScript() const
    {
        return new spell_queen_azshara_arcane_bomb_SpellScript();
    }
};

void AddSC_boss_queen_azshara()
{
    new boss_queen_azshara();
    new npc_queen_azshara_enchanted_magus();
    new npc_queen_azshara_hammer_of_divinity();
    new spell_queen_azshara_coldflame();
    //new spell_queen_azshara_arcane_bomb();
}