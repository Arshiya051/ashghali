#include "ScriptMgr.h"
#include "throne_of_the_tides.h"
#include "ScriptedCreature.h"

#define GOSSIP_READY "We are ready!"
#define SAY_1 "As I purify these waters, the servants of filth will surely be stirred. Beware!"
#define SAY_2 "Patience guests. The waters are nearly cleansed."
#define SAY_3 "The beast has returned! It must not pollute my waters!"
#define SAY_DEATH "Your kind... cannot be... trusted..."
#define SAY_CLEANSED "My waters are cleansed! Drink in their power!"

enum Phases
{
    PHASE_NULL                    = 0, // Used to avoid wrong behaviour
    PHASE_FILTHY_INVADERS_1       = 1, // Starting phase
    PHASE_FILTHY_INVADERS_2       = 2, // Murlocs
    PHASE_FILTHY_INVADERS_3       = 3, // Mindlashers
    PHASE_FILTHY_INVADERS_4       = 4, // Behemont
    PHASE_BEAST_RETURN            = 5, // Real phase 2
    PHASE_TIDAL_SURGE             = 6, // Real phase 3
};

const Position spawns[] =
{
    {-122.412041f, 947.492188f, 231.579025f, 2.279974f},
    {-118.400780f, 1014.799866f, 230.195724f, 4.366778f},
};

enum Spells
{
    SPELL_AURA_PURIFIED                   = 76952,
    SPELL_OZUMAT_SUMMON_LITTLE_CHANCRE    = 83524,
    SPELL_OZUMAT_BIG_CHANCRE              = 83672,
    SPELL_OZUMAT_CHANCRE                  = 83608,

    SPELL_MAREE_POWER                     = 76133,

    SPELL_BEHEMOT_BLIGHT_SPRAY            = 83985,
};

enum OzumatPhase
{
    PHASE_ONE,
    PHASE_TWO,
};

enum actionOzumat
{
    ACTION_CHANGE_PHASE,
};

// Final phase placement: on the platform floor, inside the fight area, at a size players can click and reach.
// Raise/lower OZUMAT_FIGHT_SCALE if he looks too small or is still too big to target.
const Position ozumatFightPos = {-128.356f, 980.962f, 231.0f, 2.86f};
const float OZUMAT_FIGHT_SCALE = 0.35f;

class npc_neptulon : public CreatureScript
{
public:
    npc_neptulon() : CreatureScript("npc_neptulon") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_neptulonAI (creature);
    }

    struct npc_neptulonAI : public ScriptedAI
    {
        npc_neptulonAI(Creature* creature) : ScriptedAI(creature), Summons(me)
        {
            instance = creature->GetInstanceScript();
            _resetting = false;
            sappersDead = false;
        }

        void Reset()
        {
            // Despawn the old summons FIRST and ignore their despawn callbacks. Before, the three Sappers that were
            // despawned here counted as "killed" and left the encounter in phase 2 -> after a wipe / reset no adds and no
            // Ozumat ever came again.
            _resetting = true;
            Summons.DespawnAll();
            _resetting = false;

            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            InProgress = false;
            sappersDead = false;
            sumSapper.clear();
            sumMindlasher.clear();
            sumMurlocs.clear();
            phase = PHASE_FILTHY_INVADERS_1;
            MindlasherTimer     = 20000;
            sumonslasher        = false;
            behemontTimer       = 30000;
            summonbehemont      = false;
            summonMurlocTimer   = 8000;
            phase2_timer        = 60000;
            ozumatGUID          = 0;
            ozumatSummoned      = false;
            flagged             = false;
            deadSappers         = 0;
            slasherphased       = false;
            mui_event = 8000;
            event = 0;
            _ph = 0;
            mui_beast = 20000;
            me->RemoveAura(SPELL_AURA_PURIFIED);
            speakIntro = true;
            _wipeCheckTimer = 5000;
            me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            me->RemoveAura(SPELL_AURA_PURIFIED);
        }

        void MoveInLineOfSight(Unit* who)
        {
            if (me->IsWithinDistInMap(who, 15) && !speakIntro)
                Talk(0);
        }

        // Phase 2: Ozumat becomes attackable
        void StartOzumatPhase()
        {
            _ph = 2;
            mui_beast = 5000;
            Talk(6);
        }

        // Makes sure Ozumat exists (summons him again if he is missing) and switches him to the attackable phase
        void ActivateOzumat()
        {
            Creature* ozumat = Unit::GetCreature(*me, ozumatGUID);
            if ((!ozumat || !ozumat->isAlive()) && instance)
                ozumat = Unit::GetCreature(*me, instance->GetData64(DATA_OZUMAT));

            if (!ozumat || !ozumat->isAlive())
                ozumat = me->SummonCreature(BOSS_OZUMAT, -111.39f, 933.09f, 244.87f, 2.241692f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30000);

            if (ozumat && ozumat->AI())
                ozumat->AI()->DoAction(ACTION_CHANGE_PHASE);
        }

        void SummonedCreatureDespawn(Creature* summon)
        {
            if (_resetting || !InProgress)
                return;

            switch(summon->GetEntry())
            {
                case NPC_SAPPER:
                    ++deadSappers;
                    if (deadSappers > 2 && !sappersDead)
                    {
                        sappersDead = true;
                        if (ozumatSummoned)
                            StartOzumatPhase();
                        else if (mui_event > 1000)
                            mui_event = 1000;       // Sappers died fast: hurry up, Ozumat is summoned by the next step
                    }
                    break;
               case NPC_MINDLASHER:
                   if (event == 7)
                       event++;
                   break;
            }
        }

        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            damage = 0;
        }

        void JustSummoned(Creature* summon)
        {
            switch (summon->GetEntry())
            {
                case NPC_DEEP_MURLOC:
                    sumMurlocs.push_back(summon->GetGUID());
                    summon->GetMotionMaster()->MoveChase(me);
                    break;
                case NPC_MINDLASHER:
                    sumMindlasher.push_back(summon->GetGUID());
                    summon->GetMotionMaster()->MoveChase(me);
                    break;
                case NPC_BEHEMOTH:
                    summon->GetMotionMaster()->MoveChase(me);
                    break;
                case NPC_SAPPER:
                    sumSapper.push_back(summon->GetGUID());
                    summon->CastSpell(me, 83463, true);
                    break;
                case BOSS_OZUMAT:
                   ozumatGUID = summon->GetGUID();
                   summon->setFaction(14);
                   summon->SetInCombatWithZone();
                   break;
                case NPC_BEAST:
                    summon->GetMotionMaster()->MoveChase(me);
                    summon->CastSpell(summon, 83970,  true);
                    summon->AddAura(83971,  summon);
                    summon->SetInCombatWithZone();
                    break;
                default:
                    summon->SetInCombatWithZone();
                    break;
            }
            Summons.Summon(summon);
        }

        void JustDied(Unit* killer)
        {
            if (killer)
                me->MonsterSay(SAY_DEATH, LANG_UNIVERSAL, killer->GetGUID());
            //            Talk(8);
            Summons.DespawnAll();
        }

        void SummonAdd(uint32 entry, uint32 count)
        {
            if (entry == BOSS_OZUMAT)
            {
                me->SummonCreature(entry, -111.39f, 933.09f, 244.87f, 2.241692f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30000);
                return;
            }

            if (entry == NPC_SAPPER)
            {
                me->SummonCreature(entry, -142.599869f, 1001.389221f, 230.390076f, 4.424302f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000);
                me->SummonCreature(entry, -128.356040f, 980.962253f, 230.372058f, 3.170475f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000);
                me->SummonCreature(entry, -154.590064f, 963.942871f, 229.926407f, 1.250507f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000);
                me->AddAura(83463, me);
                return;
            }

            for (uint32 x = 0; x < count; ++x)
               me->SummonCreature(entry, RAND(spawns[0], spawns[1]), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 3000);
        }

        void UpdateAI(const uint32 diff)
        {
            if (!InProgress)
                return;

            if (_wipeCheckTimer <= diff)
            {
                _wipeCheckTimer = 5000;
                // Wipe = nobody alive left in the instance. (The old 60 yd check around Neptulon reset the whole
                // fight - and despawned Ozumat - when the group fought away from him.)
                bool anyAlive = false;
                Map::PlayerList const& players = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    if (Player* plr = itr->getSource())
                        if (plr->isAlive() && !plr->isGameMaster())
                        {
                            anyAlive = true;
                            break;
                        }
                if (!anyAlive)
                {
                    Reset();
                    return;
                }
            }
            else
                _wipeCheckTimer -= diff;

            if (phase == PHASE_FILTHY_INVADERS_1)
            {
                me->SetFacingTo(0.166467f);
                phase = PHASE_FILTHY_INVADERS_2;
                Talk(2);
                me->AddAura(SPELL_AURA_PURIFIED, me);
            }

            if (_ph == 0)
            {
                if (mui_event <= diff)
                {
                    switch (event)
                    {
                        case 0:
                           SummonAdd(NPC_DEEP_MURLOC, 6);
                           mui_event = 6000;
                           break;
                        case 1:
                           SummonAdd(NPC_MINDLASHER, 1);
                           mui_event = 15000;
                           break;
                        case 2:
                            SummonAdd(NPC_BEHEMOTH, 1);
                            mui_event = 10000;
                            break;
                        case 3:
                            SummonAdd(NPC_DEEP_MURLOC, 6);
                            mui_event = 9000;
                            break;
                        case 4:
                            SummonAdd(NPC_MINDLASHER, 1);
                            mui_event = 20000;
                            break;
                        case 5:
                            SummonAdd(NPC_DEEP_MURLOC, 6);
                            mui_event = 15000;
                            break;
                        case 6:
                            Talk(3);
                            SummonAdd(NPC_MINDLASHER, 1);
                            mui_event = 1000;
                            break;
                        case 7:
                            mui_event = 1000;
                            break;
                        case 8:
                            mui_event = 5000;
                            break;
                        case 9:
                            SummonAdd(NPC_SAPPER, 3);
                            me->RemoveAura(SPELL_AURA_PURIFIED);
                            mui_event = 9000;
                            Talk(4);
                            break;
                        case 10:
                            SummonAdd(NPC_BEAST, 1);
                            mui_event = 1000;
                            SummonAdd(BOSS_OZUMAT, 1);
                            ozumatSummoned = true;
                            Talk(5);
                            // Sappers already dead? (before this fix _ph was overwritten and Ozumat never became attackable)
                            if (sappersDead)
                                StartOzumatPhase();
                            else
                                _ph = 1;
                            break;
                        default :
                            mui_event = 1000;
                            break;
                    }
                    if (event <= 11 && event != 7)
                        event++;
                }
                else
                    mui_event -= diff;
            }
            else if (_ph == 1)
            {
                if (mui_beast <= diff)
                {
                    SummonAdd(NPC_BEAST, 1);
                    mui_beast = 20000;
                }
                else mui_beast -= diff;
            }
            else if (_ph == 2)
            {
                if (mui_beast <= diff)
                {
                    ActivateOzumat();
                    _ph = 3;
                    mui_beast = 6000;
                }
                else mui_beast -= diff;
            }
            else if (_ph == 3)
            {
                if (mui_beast <= diff)
                {
                    Talk(7);
                    if (instance)
                    {
                        instance->DoCastSpellOnPlayers(SPELL_MAREE_POWER);
                        // Tidal Surge enlarges/buffs the players. Reassert the
                        // boss attack and damage state after the player aura lands.
                        ActivateOzumat();
                    }
                    me->RemoveAura(83463);
                    _ph = 4;
                    mui_beast = 6000;
                }
                else mui_beast -= diff;
            }
        }


        bool InProgress;
    private :
        bool sumonslasher, summonbehemont, ozumatSummoned, flagged, slasherphased;
        uint32 phase;
        uint32 summonMurlocTimer;
        uint32 MindlasherTimer;
        std::list<uint64 > sumMurlocs;
        std::list<uint64 > sumMindlasher;
        std::list<uint64 > sumSapper;
        uint32 behemontTimer;
        uint32 phase2_timer;
        InstanceScript* instance;
        uint64 ozumatGUID;
        uint32 deadSappers;
        uint32 event;
        uint32 mui_event;
        uint32 _ph;
        uint32 mui_beast;
        uint32 _wipeCheckTimer;
        bool speakIntro;
        bool sappersDead;
        bool _resetting;
        SummonList Summons;
    };

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action)
    {
        player->PlayerTalkClass->ClearMenus();
        if (action == 1000 && !CAST_AI(npc_neptulon::npc_neptulonAI, creature->AI())->InProgress)
        {
            CAST_AI(npc_neptulon::npc_neptulonAI, creature->AI())->InProgress = true;
            CAST_AI(npc_neptulon::npc_neptulonAI, creature->AI())->DoZoneInCombat();
            CAST_AI(npc_neptulon::npc_neptulonAI, creature->AI())->Talk(1);
            creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }
        player->PlayerTalkClass->SendCloseGossip();
        return true;
    }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        InstanceScript* instance = creature->GetInstanceScript();
        if (instance)
        {
            if (instance->GetData(DATA_LADY_NAZJAR_EVENT) == DONE && instance->GetData(DATA_COMMANDER_ULTHOK_EVENT) == DONE && instance->GetData(DATA_ERUNAK_STONESPEAKER_EVENT) == DONE)
            {
                player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_READY, GOSSIP_SENDER_MAIN, 1000);
                player->PlayerTalkClass->SendGossipMenu(player->GetGossipTextId(creature), creature->GetGUID());
            }
        }
        return true;
    }
};

class boss_ozumat : public CreatureScript
{
public:
    boss_ozumat() : CreatureScript("boss_ozumat") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_ozumatAI (creature);
    }

    struct boss_ozumatAI : public ScriptedAI
    {
        boss_ozumatAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        void Reset()
        {
            Finished = false;
            _phase = PHASE_ONE;
            _damageEnabled = false;
            mui_timer_little_chancre = 10000;
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        }

        // This explicit gate is enabled by Neptulon's final phase transition.
        // It prevents a stale phase value from silently absorbing all player hits.
        void DamageTaken(Unit* /*attacker*/, uint32& damage)
        {
            if (!_damageEnabled || Finished)
            {
                damage = 0;
                return;
            }

            if (damage >= me->GetHealth())
                damage = me->GetHealth() > 1 ? me->GetHealth() - 1 : 0;
        }

        // He has no real combat AI: never evade (evade -> Reset() would make him unattackable again)
        void EnterEvadeMode() {}

        void DoAction(const int32 action)
        {
            if (action == ACTION_CHANGE_PHASE)
            {
                // Idempotently re-apply the final-phase attack state both when
                // Ozumat appears and after Neptulon's Tidal Surge affects players.
                me->SetVisible(true);
                me->RemoveFlag(UNIT_FIELD_FLAGS,
                    UNIT_FLAG_NON_ATTACKABLE |
                    UNIT_FLAG_NOT_ATTACKABLE_1 |
                    UNIT_FLAG_NOT_SELECTABLE |
                    UNIT_FLAG_IMMUNE_TO_PC |
                    UNIT_FLAG_UNK_6);
                me->setFaction(14);
                // Passive + rooted: he stays where players can hit him instead of chasing someone away
                me->SetReactState(REACT_PASSIVE);
                me->AttackStop();
                if (_phase != PHASE_TWO)
                {
                    // The full size model hovering high above the platform cannot be clicked
                    me->SetObjectScale(OZUMAT_FIGHT_SCALE);
                    me->NearTeleportTo(ozumatFightPos.GetPositionX(), ozumatFightPos.GetPositionY(),
                        ozumatFightPos.GetPositionZ(), ozumatFightPos.GetOrientation());
                    me->SetControlled(true, UNIT_STATE_ROOT);
                }
                _phase = PHASE_TWO;
                _damageEnabled = true;
                me->SetInCombatWithZone();
                if (!me->HasAura(SPELL_OZUMAT_BIG_CHANCRE))
                    me->CastSpell(me, SPELL_OZUMAT_BIG_CHANCRE, false);
            }
        }


        void UpdateAI(const uint32 diff)
        {
            if (!instance)
                return;

            switch (_phase)
            {
                case PHASE_ONE:
                    if (mui_timer_little_chancre <= diff)
                    {
                        if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0))
                            me->CastSpell(target, 83524, true);
                        mui_timer_little_chancre = 10000;
                    }
                    else
                        mui_timer_little_chancre -= diff;
                    break;
                case PHASE_TWO:
                    if (me->HealthBelowPct(5) && Finished == false)
                    {
                        me->setFaction(35);

                        if (Creature *Neptulon = Unit::GetCreature(*me, instance->GetData64(DATA_NEPTULON)))
                            Neptulon->DespawnOrUnsummon(35000);
                        me->CombatStop();
                        if (instance)
                        {
                            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_MAREE_POWER);
                            instance->SetData(DATA_OZUMAT_EVENT, DONE);
                            instance->DoCompleteAchievement(DUNGEON_MODE(NORMAL_OZUMAT_DEFEAT, HEROIC_OZUMAT_DEFEAT));
                            if (instance->IsInGuildGroup() && IsHeroic())
                                instance->DoCompleteAchievement(HEROIC_OZUMAT_DEFEAT_WHILE_IN_GUILD_GROUP);
                        }

                        me->DespawnOrUnsummon();
                        Finished = true;
                    }
                    break;
                default :
                    break;
            }
        }

    private:
        InstanceScript* instance;
        bool Finished;
        uint8 _phase;
        uint32 mui_timer_little_chancre;
        bool _damageEnabled;
    };
};

class npc_behemot : public CreatureScript
{
public:
    npc_behemot() : CreatureScript("npc_behemot") {}

    CreatureAI* GetAI(Creature* creature) const
    {
        return new npc_behemotAI (creature);
    }

    struct npc_behemotAI : public ScriptedAI
    {
        npc_behemotAI(Creature* creature) : ScriptedAI(creature)
        {
            instance = creature->GetInstanceScript();
        }

        void Reset()
        {
            mui_blight_spray_timer = 3000;
        }

        void JustDied(Unit* killer)
        {
            if (killer->HasAura(HEROIC_DEFEAT_BEHEMOT_WITH_SURGE_EFFECT) && IsHeroic())
                instance->DoCompleteAchievement(SPELL_MAREE_POWER);
        }

        void UpdateAI(const uint32 diff)
        {
            if (mui_blight_spray_timer <= diff)
            {
                DoCastAOE(SPELL_BEHEMOT_BLIGHT_SPRAY);
                mui_blight_spray_timer = urand(5000, 7000);
            }
            else mui_blight_spray_timer -= diff;
        }

    private :
        InstanceScript* instance;
        uint32 mui_blight_spray_timer;
    };
};

void AddSC_boss_ozumat()
{
    new npc_neptulon();
    new boss_ozumat();
    new npc_behemot();
}
