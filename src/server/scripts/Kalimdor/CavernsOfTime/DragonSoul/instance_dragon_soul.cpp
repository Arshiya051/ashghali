/* ScriptData
SDName: Instance dragon soul
SD%Complete: 100%
SDComment:
SDCategory: Instance
EndScriptData
*/

#include "ScriptPCH.h"
#include "dragon_soul.h"
#include "Map.h"

// ---------------------------------------------------------------------------
// Valor Points reward for killing a Dragon Soul boss
//   Normal (10N / 25N): 70 Valor Points     Heroic (10H / 25H): 120 Valor Points
// Only real bosses pay out (see DS_IsValorBoss); the reward is given once per kill.
// ---------------------------------------------------------------------------
#define DS_CURRENCY_VALOR_POINTS     396     // CurrencyTypes.dbc id of Valor Points
#define DS_VALOR_NORMAL              70
#define DS_VALOR_HEROIC              120
// 4.3.4 stores Valor Points with 2 decimals (high precision currency), so Player::ModifyCurrency
// takes the amount * 100. If your core multiplies by itself and you receive 7000 / 12000, set this to 1.
#define DS_VALOR_PRECISION           100

static bool DS_IsValorBoss(uint32 type)
{
    switch (type)
    {
        case BOSS_MORCHOK:
        case BOSS_WARLORD:
        case BOSS_UNSLEEPING:
        case BOSS_HAGARA:
        case BOSS_ULTRAXION:
        case BOSS_WARMASTER:
        case BOSS_DEATHWING:
        case BOSS_SPINE_OF_DEATHWING:
            return true;
        default:    // DATA_PORTALS_ON_OFF, DATA_WAVE, DATA_TRALL_VS_ULTRAXION are not bosses
            return false;
    }
}

static void DS_RewardValorPoints(Map* map)
{
    if (!map)
        return;

    const int32 amount = (map->IsHeroic() ? DS_VALOR_HEROIC : DS_VALOR_NORMAL) * DS_VALOR_PRECISION;

    Map::PlayerList const& players = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        if (Player* player = itr->getSource())
            player->ModifyCurrency(DS_CURRENCY_VALOR_POINTS, amount);
}

class instance_dragon_soul : public InstanceMapScript
{
public:
    instance_dragon_soul() : InstanceMapScript("instance_dragon_soul", 967) { }

    struct instance_dragon_soul_InstanceMapScript : public InstanceScript
    {
        instance_dragon_soul_InstanceMapScript(InstanceMap* map) : InstanceScript(map)
        {
        }

        // Creatures
        uint64 MorchokGUID;
        uint64 UnsleepingGUID;
        uint64 WarlordGUID;
        uint64 HagaraGUID;
        uint64 UltraxionGUID;
        bool UltraxionSummoned;
        uint32 UltraxionGauntletKills;
        uint64 WarmasterGUID;
        uint64 PortalGUID;
        uint64 SpineDeathwingGUID;

        uint64 Maelstrom_trall;
        uint64 Maelstrom_kalecgos;
        uint64 Maelstrom_ysera;
        uint64 Maelstrom_nozdormy;
        uint64 Maelstrom_alexstrasza;

        uint64 Aspect_Of_MagicGUID;
        uint64 AlexstraszaGUID;
        uint64 YseraGUID;
        uint64 NozdormuGUID;
        uint64 Trall_Vs_UltraxionGUID;
        uint64 DeathwingGUID;

        uint32 MorchokHealth;

        // ---- encounter reset system ----------------------------------------------------------
        std::vector<uint64> allCreatures;       // every creature that was created in this instance
        uint32 watchTimer;
        uint32 portalTimer;
        uint32 wipeTimer[MAX_ENCOUNTER];
        bool loading;

        uint64 arm_tentacle_1;
        uint64 arm_tentacle_2;
        uint64 wing_tentacle_1;
        uint64 wing_tentacle_2;

        // Yor'sahj - Deep Corruption
        static const uint32 SPELL_DEEP_CORRUPTION = 105171;

        void Initialize()
        {
            SetBossNumber(MAX_ENCOUNTER);

            MorchokGUID = 0;
            UnsleepingGUID = 0;
            WarlordGUID = 0;
            HagaraGUID = 0;
            UltraxionGUID = 0;

            UltraxionSummoned = false;
            UltraxionGauntletKills = 0;

            WarmasterGUID = 0;
            PortalGUID = 0;
            SpineDeathwingGUID = 0;

            Maelstrom_trall = 0;
            Maelstrom_kalecgos = 0;
            Maelstrom_ysera = 0;
            Maelstrom_nozdormy = 0;
            Maelstrom_alexstrasza = 0;

            Aspect_Of_MagicGUID = 0;
            AlexstraszaGUID = 0;
            YseraGUID = 0;
            NozdormuGUID = 0;

            Trall_Vs_UltraxionGUID = 0;
            DeathwingGUID = 0;

            arm_tentacle_1 = 0;
            arm_tentacle_2 = 0;
            wing_tentacle_1 = 0;
            wing_tentacle_2 = 0;

            MorchokHealth = 0;

            allCreatures.clear();
            watchTimer = 0;
            portalTimer = 0;
            loading = false;
            for (uint32 i = 0; i < MAX_ENCOUNTER; ++i)
                wipeTimer[i] = 0;
        }

        void OnCreatureCreate(Creature* creature)
        {
            allCreatures.push_back(creature->GetGUID());

            switch (creature->GetEntry())
            {
                case NPC_MORCHOK:
                    MorchokGUID = creature->GetGUID();
                    break;

                case NPC_WARLORD:
                    WarlordGUID = creature->GetGUID();
                    break;

                case NPC_UNSLEEPING:
                    UnsleepingGUID = creature->GetGUID();
                    break;

                case NPC_HAGARA:
                    HagaraGUID = creature->GetGUID();
                    break;

                case NPC_ULTRAXION:
                    UltraxionGUID = creature->GetGUID();
                    creature->SetVisible(false);
                    creature->SetFlag(UNIT_FIELD_FLAGS,
                        UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                    break;

                case NPC_WARMASTER:
                    WarmasterGUID = creature->GetGUID();
                    break;

                case NPC_PORTAL:
                    PortalGUID = creature->GetGUID();
                    break;

                // The Spine controller registers itself here. GetData64(NPC_SPINE_DEATHWING) used to
                // return 0, so no Corruption / Amalgamation / Tendon could ever report back to the
                // controller and the Spine encounter never progressed.
                case NPC_SPINE_DEATHWING:
                    SpineDeathwingGUID = creature->GetGUID();
                    break;

                case NPC_TRALL_VS_ULTRAXION:
                    Trall_Vs_UltraxionGUID = creature->GetGUID();
                    break;

                case NPC_ALEXSTRASZA:
                    AlexstraszaGUID = creature->GetGUID();
                    break;

                case NPC_YSERA:
                    YseraGUID = creature->GetGUID();
                    break;

                case NPC_NOZDORMU:
                    NozdormuGUID = creature->GetGUID();
                    break;

                case NPC_ASPECT_OF_MAGIC:
                    Aspect_Of_MagicGUID = creature->GetGUID();
                    break;

                case NPC_MAELSTROM_TRALL:
                    Maelstrom_trall = creature->GetGUID();
                    break;

                case NPC_MAELSTROM_KALECGOS:
                    Maelstrom_kalecgos = creature->GetGUID();
                    break;

                case NPC_MAELSTROM_YSERA:
                    Maelstrom_ysera = creature->GetGUID();
                    break;

                case NPC_MAELSTROM_NOZDORMY:
                    Maelstrom_nozdormy = creature->GetGUID();
                    break;

                case NPC_MAELSTROM_ALEXSTRASZA:
                    Maelstrom_alexstrasza = creature->GetGUID();
                    break;

                case NPC_DEATHWING_1:
                    DeathwingGUID = creature->GetGUID();
                    break;

                case NPC_ARM_TENTACLE_1:
                    arm_tentacle_1 = creature->GetGUID();
                    break;

                case NPC_ARM_TENTACLE_2:
                    arm_tentacle_2 = creature->GetGUID();
                    break;

                case NPC_WING_TENTACLE_1:
                    wing_tentacle_1 = creature->GetGUID();
                    break;

                case NPC_WING_TENTACLE_2:
                    wing_tentacle_2 = creature->GetGUID();
                    break;
            }
        }

        void SetData(uint32 type, uint32 data)
        {
            switch (type)
            {
                case DATA_PORTALS_ON_OFF:
                    if (data <= SPECIAL)
                        SetBossState(DATA_PORTALS_ON_OFF, EncounterState(data));
                    break;

                case DATA_ULTRAXION_SUMMONED:
                    UltraxionSummoned = (data != 0);
                    break;

                case DATA_ULTRAXION_GAUNTLET_KILLS:
                    UltraxionGauntletKills = data;
                    break;

                case DATA_DAMAGE_DEATHWING:
                    if (data == DONE)
                    {
                        if (Creature* creature = instance->GetCreature(DeathwingGUID))
                            creature->CastSpell(creature, 106548);
                    }

                    SaveToDB();
                    break;

                case DATA_ATTACK_DEATHWING:
                {
                    switch (data)
                    {
                        case IN_PROGRESS:
                            if (Creature* creature = instance->GetCreature(arm_tentacle_1))
                            {
                                creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                                creature->SetVisible(true);
                            }

                            if (Creature* creature = instance->GetCreature(arm_tentacle_2))
                            {
                                creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                                creature->SetVisible(true);
                            }

                            if (Creature* creature = instance->GetCreature(wing_tentacle_1))
                            {
                                creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                                creature->SetVisible(true);
                            }

                            if (Creature* creature = instance->GetCreature(wing_tentacle_2))
                            {
                                creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                                creature->SetVisible(true);
                            }

                            break;
                    }

                    SaveToDB();
                    break;
                }

                case DATA_MORCHOK:
                    MorchokHealth = data;
                    break;

                case DATA_DS_RESET_ENCOUNTER:
                    ResetEncounter(data);
                    break;

                default:
                    break;
            }
        }

        uint32 GetData(uint32 identifier) const
        {
            if (identifier == DATA_ULTRAXION_SUMMONED)
                return UltraxionSummoned ? 1 : 0;

            if (identifier == DATA_ULTRAXION_GAUNTLET_KILLS)
                return UltraxionGauntletKills;

            if (identifier == DATA_MORCHOK)
                return MorchokHealth;

            return 0;
        }

        uint64 GetData64(uint32 identifier) const
        {
            switch (identifier)
            {
                case NPC_ULTRAXION:
                    return UltraxionGUID;
				case NPC_MAELSTROM_TRALL:
					return Maelstrom_trall;
				case NPC_DEATHWING_1:
					return DeathwingGUID;
				case NPC_SPINE_DEATHWING:
					return SpineDeathwingGUID;
			}

             return 0;
        }

        bool SetBossState(uint32 type, EncounterState state)
        {
            if (!InstanceScript::SetBossState(type, state))
                return false;

            // Every real boss kill is written to the instance save at once, so Hagara, Ultraxion,
            // Blackhorn, the Spine and Madness stay killed exactly like Morchok / Zon'ozz / Yor'sahj.
            // never save while the saved data is still being loaded: SaveToDB() at that moment wrote a
            // half loaded state (bosses after the current one still NOT_STARTED) over the real lockout
            if (!loading)
            {
                if (state == DONE && type <= BOSS_DEATHWING)
                    SaveToDB();
                if (state == DONE && type == BOSS_SPINE_OF_DEATHWING)
                    SaveToDB();

                // Valor Points: 70 normal / 120 heroic, bosses only
                if (state == DONE && DS_IsValorBoss(type))
                    DS_RewardValorPoints(instance);
            }

            switch (type)
            {
                case BOSS_MORCHOK:
                case BOSS_WARLORD:
                case BOSS_WARMASTER:
                case BOSS_DEATHWING:
                    break;

                // Hagara: no fight aura may stay on a player after a kill / wipe / reset
                case BOSS_HAGARA:
                {
                    static const uint32 hagaraAuras[] = { 107850, 107851, 109325, 104448, 104451, 105289, 105313,
                        105369, 105367, 105465, 105409, 105256, 105265, 109315, 105312, 105311, 108934 };
                    if (state == NOT_STARTED || state == FAIL || state == DONE)
                        for (uint32 i = 0; i < sizeof(hagaraAuras) / sizeof(hagaraAuras[0]); ++i)
                            DoRemoveAurasDueToSpellOnPlayers(hagaraAuras[i]);
                    if (state == DONE)
                    {
                        // buffs that must not follow the raid after Hagara
                        DoRemoveAurasDueToSpellOnPlayers(LAST_DEFENDER_OF_AZEROTH);
                        DoRemoveAurasDueToSpellOnPlayers(TIMELOOP);
                        DoRemoveAurasDueToSpellOnPlayers(SOURCE_OF_MAGIC);
                        DoRemoveAurasDueToSpellOnPlayers(ESSENCE_OF_DREAMS);
                        DoRemoveAurasDueToSpellOnPlayers(GIFT_OF_LIFE);
                        DoRemoveAurasDueToSpellOnPlayers(105554);
                        DoRemoveAurasDueToSpellOnPlayers(106368);
                    }
                    break;
                }

                case BOSS_SPINE_OF_DEATHWING:
                    if (state == NOT_STARTED || state == FAIL || state == DONE)
                    {
                        static const uint32 spineAuras[] = { 105479, 105490, 105510, 105563, 106005, 106199, 106200, 106213, 105834, 105248 };
                        for (uint32 i = 0; i < sizeof(spineAuras) / sizeof(spineAuras[0]); ++i)
                            DoRemoveAurasDueToSpellOnPlayers(spineAuras[i]);
                    }
                    break;

                // Yor'sahj the Unsleeping
                case BOSS_UNSLEEPING:
                {
                    if (state == NOT_STARTED ||
                        state == FAIL ||
                        state == DONE)
                    {
                        // Remove Deep Corruption from every player
                        // when the encounter resets, fails or ends.
                        DoRemoveAurasDueToSpellOnPlayers(SPELL_DEEP_CORRUPTION);
                    }

                    break;
                }

                case BOSS_ULTRAXION:
                    if (state == DONE)
                    {
                        UltraxionSummoned = true;

                        if (Creature* creature = instance->GetCreature(Trall_Vs_UltraxionGUID))
                        {
                            if (!creature->FindNearestCreature(NPC_PORTAL_SKYFIRE, 40.0f, true))
                            {
                                creature->SummonCreature(
                                    NPC_PORTAL_SKYFIRE,
                                    -1802.141f,
                                    -2364.638f,
                                    340.796f,
                                    5.234f,
                                    DS_PORTAL_SUMMON_TYPE);
                            }
                        }
                    }
                    else if ((state == NOT_STARTED || state == FAIL) && !loading)
                    {
                        // wipe / evade / failed gauntlet: Thrall, the aspects and every add go back to the start
                        ResetUltraxionNpcs();
                    }

                    break;

                case DATA_TRALL_VS_ULTRAXION:
                    switch (state)
                    {
                        case DONE:
                            if (Creature* creature = instance->GetCreature(Trall_Vs_UltraxionGUID))
                            {
                                creature->AddAura(LAST_DEFENDER_OF_AZEROTH, creature);
                                creature->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
                            }

                            if (Creature* creature = instance->GetCreature(AlexstraszaGUID))
                                creature->CastSpell(creature, GIFT_OF_LIFE);

                            if (Creature* creature = instance->GetCreature(YseraGUID))
                                creature->CastSpell(creature, ESSENCE_OF_DREAMS);

                            if (Creature* creature = instance->GetCreature(NozdormuGUID))
                                creature->AddAura(TIMELOOP, creature);

                            if (Creature* creature = instance->GetCreature(Aspect_Of_MagicGUID))
                                creature->CastSpell(creature, SOURCE_OF_MAGIC);

                            break;

                        case FAIL:
                        case NOT_STARTED:
                            DoRemoveAurasDueToSpellOnPlayers(105554);
                            DoRemoveAurasDueToSpellOnPlayers(106368);
                            DoRemoveAurasDueToSpellOnPlayers(LAST_DEFENDER_OF_AZEROTH);
                            DoRemoveAurasDueToSpellOnPlayers(TIMELOOP);
                            DoRemoveAurasDueToSpellOnPlayers(SOURCE_OF_MAGIC);
                            DoRemoveAurasDueToSpellOnPlayers(ESSENCE_OF_DREAMS);
                            DoRemoveAurasDueToSpellOnPlayers(GIFT_OF_LIFE);
                            break;

                        default:
                            break;
                    }

                    break;

                case DATA_PORTALS_ON_OFF:
                    break;
            }

            return true;
        }

        // =====================================================================================
        //  ENCOUNTER RESET SYSTEM
        // =====================================================================================
        static bool IsEncounterBoss(uint32 id)
        {
            return id <= BOSS_DEATHWING || id == BOSS_SPINE_OF_DEATHWING;
        }

        // portals / travel NPCs that must survive an encounter reset
        static bool IsPersistentEntry(uint32 entry)
        {
            switch (entry)
            {
                case NPC_PORTAL:
                case NPC_PORTAL_WYRMREST_BASE:
                case NPC_PORTAL_ETERNITY:
                case NPC_PORTAL_SKYFIRE:
                case NPC_PORTAL_WYRMREST_SUMMIT:
                case NPC_PORTAL_MAELSTROM:
                    return true;
                default:
                    return false;
            }
        }

        uint64 BossGuid(uint32 id) const
        {
            switch (id)
            {
                case BOSS_MORCHOK:             return MorchokGUID;
                case BOSS_WARLORD:             return WarlordGUID;
                case BOSS_UNSLEEPING:          return UnsleepingGUID;
                case BOSS_HAGARA:              return HagaraGUID;
                case BOSS_ULTRAXION:           return UltraxionGUID;
                case BOSS_WARMASTER:           return WarmasterGUID;
                case BOSS_DEATHWING:           return DeathwingGUID;
                case BOSS_SPINE_OF_DEATHWING:  return SpineDeathwingGUID;
                default:                       return 0;
            }
        }

        bool AnyPlayerAlive() const
        {
            Map::PlayerList const& players = instance->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && !player->isGameMaster())
                        return true;
            return false;
        }

        // a fight is "active" while the boss is IN_PROGRESS; Ultraxion also while Thrall's gauntlet runs
        bool EncounterActive(uint32 id) const
        {
            EncounterState state = GetBossState(id);
            if (state == IN_PROGRESS)
                return true;
            if (id == BOSS_ULTRAXION && UltraxionSummoned && state != DONE)
                return true;
            return false;
        }

        void RestoreGossipNpc(uint64 guid, bool gossip)
        {
            Creature* npc = instance->GetCreature(guid);
            if (!npc)
                return;
            if (!npc->isAlive())
                npc->Respawn();
            npc->SetVisible(true);
            if (gossip)
                npc->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        }


        // Thrall, the four aspects and the gauntlet are put back into the state before the event:
        // Thrall talks again (only while Hagara is dead and Ultraxion is not), his gauntlet script is
        // reset, every gauntlet add is removed, spells / auras of the aspects are cleared.
        void ResetUltraxionNpcs()
        {
            if (GetBossState(BOSS_ULTRAXION) == DONE)
                return;

            UltraxionSummoned = false;
            UltraxionGauntletKills = 0;

            for (std::vector<uint64>::iterator itr = allCreatures.begin(); itr != allCreatures.end(); ++itr)
            {
                Creature* creature = instance->GetCreature(*itr);
                if (!creature)
                    continue;

                switch (creature->GetEntry())
                {
                    case DS_NPC_ULTRAXION_GAUNTLET:
                        if (creature->ToTempSummon())
                            creature->DespawnOrUnsummon();
                        break;
                    case NPC_ALEXTRASZA_THE_LIFE_BINDER:
                    case NPC_YSERA_THE_AWAKENED:
                    case NPC_NOZDORMU_THE_TIMELESS_ONE:
                    case NPC_KALECGOS:
                        if (!creature->isAlive())
                            creature->Respawn();
                        creature->InterruptNonMeleeSpells(true);
                        creature->RemoveAllAuras();
                        break;
                    default:
                        break;
                }
            }

            if (Creature* thrall = instance->GetCreature(Trall_Vs_UltraxionGUID))
            {
                if (!thrall->isAlive())
                    thrall->Respawn();
                thrall->SetVisible(true);
                thrall->InterruptNonMeleeSpells(true);
                thrall->RemoveAllAuras();
                if (thrall->AI())
                    thrall->AI()->DoAction(DS_ACTION_RESET_THRALL_GAUNTLET);

                if (GetBossState(BOSS_HAGARA) == DONE)
                    thrall->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
            }

            DoRemoveAurasDueToSpellOnPlayers(105554);
            DoRemoveAurasDueToSpellOnPlayers(106368);
            DoRemoveAurasDueToSpellOnPlayers(LAST_DEFENDER_OF_AZEROTH);
            DoRemoveAurasDueToSpellOnPlayers(TIMELOOP);
            DoRemoveAurasDueToSpellOnPlayers(SOURCE_OF_MAGIC);
            DoRemoveAurasDueToSpellOnPlayers(ESSENCE_OF_DREAMS);
            DoRemoveAurasDueToSpellOnPlayers(GIFT_OF_LIFE);
        }

        // Resets one encounter 100%: boss, every add / helper, the NPCs that start the fight,
        // the auras on the players and the boss state.
        void ResetEncounter(uint32 bossId)
        {
            if (!IsEncounterBoss(bossId) || GetBossState(bossId) == DONE)
                return;

            // 1. the boss itself goes back to its post with full health and a clean script state
            if (Creature* boss = instance->GetCreature(BossGuid(bossId)))
            {
                if (boss->isAlive() && boss->AI())
                {
                    boss->AI()->Reset();
                    if (!boss->ToTempSummon())
                    {
                        boss->RemoveAllAuras();
                        boss->CombatStop(true);
                        boss->AI()->EnterEvadeMode();
                        boss->SetHealth(boss->GetMaxHealth());
                    }
                }
            }

            // 2. every summoned add / helper / controller of the encounter disappears,
            //    hostile creatures that are still fighting are sent home
            for (std::vector<uint64>::iterator itr = allCreatures.begin(); itr != allCreatures.end(); ++itr)
            {
                Creature* creature = instance->GetCreature(*itr);
                if (!creature)
                    continue;

                if (creature->ToTempSummon())
                {
                    if (!IsPersistentEntry(creature->GetEntry()))
                        creature->DespawnOrUnsummon();
                }
                else if (creature->isAlive() && creature->isInCombat() && creature->AI() &&
                    creature->GetGUID() != BossGuid(bossId) && creature->GetEntry() != NPC_TRALL_VS_ULTRAXION)
                {
                    creature->AI()->EnterEvadeMode();
                }
            }

            // 3. NPCs that start the encounter are reset (so the raid can talk to them again)
            switch (bossId)
            {
                case BOSS_ULTRAXION:
                    ResetUltraxionNpcs();
                    break;
                case BOSS_DEATHWING:
                    // Thrall in the Maelstrom offers the fight again
                    RestoreGossipNpc(Maelstrom_trall, true);
                    break;
                case BOSS_SPINE_OF_DEATHWING:
                    RestoreGossipNpc(Maelstrom_trall, false);
                    break;
                default:
                    break;
            }

            // 4. shared encounter flags and the boss state
            SetBossState(DATA_WAVE, NOT_STARTED);
            SetData(DATA_PORTALS_ON_OFF, DONE);
            SetBossState(bossId, NOT_STARTED);
        }

        // Bosses that are already killed must not stand in the world again after a restart
        // (DB spawned bosses respawn together with the instance).
        void DespawnKilledBosses()
        {
            static const uint32 ids[] = { BOSS_MORCHOK, BOSS_WARLORD, BOSS_UNSLEEPING, BOSS_HAGARA, BOSS_WARMASTER, BOSS_SPINE_OF_DEATHWING };
            for (uint32 i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
            {
                if (GetBossState(ids[i]) != DONE)
                    continue;
                Creature* boss = instance->GetCreature(BossGuid(ids[i]));
                if (boss && boss->isAlive() && !boss->isInCombat() && !boss->ToTempSummon())
                    boss->DespawnOrUnsummon();
            }
        }

        void EnsurePortal(uint64 ownerGuid, uint32 entry, bool fixed, float fx, float fy, float fz, float fo)
        {
            Creature* owner = instance->GetCreature(ownerGuid);
            if (!owner)
                return;
            if (owner->FindNearestCreature(entry, 60.0f, true))
                return;

            if (fixed)
                owner->SummonCreature(entry, fx, fy, fz, fo, DS_PORTAL_SUMMON_TYPE);
            else
            {
                Position home = owner->GetHomePosition();
                owner->SummonCreature(entry, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ() + 3.0f, 1.5f, DS_PORTAL_SUMMON_TYPE);
            }
        }

        // The time portals that appear after a kill never time out; if they are gone (server restart,
        // map reload) they are created again.
        void EnsurePortals()
        {
            if (GetBossState(BOSS_WARLORD) == DONE)
                EnsurePortal(WarlordGUID, NPC_PORTAL_WYRMREST_BASE, false, 0, 0, 0, 0);
            if (GetBossState(BOSS_UNSLEEPING) == DONE)
                EnsurePortal(UnsleepingGUID, NPC_PORTAL_WYRMREST_BASE, false, 0, 0, 0, 0);
            if (GetBossState(BOSS_HAGARA) == DONE)
                EnsurePortal(HagaraGUID, NPC_PORTAL_WYRMREST_SUMMIT, false, 0, 0, 0, 0);
            if (GetBossState(BOSS_ULTRAXION) == DONE)
                EnsurePortal(Trall_Vs_UltraxionGUID, NPC_PORTAL_SKYFIRE, true, -1802.141f, -2364.638f, 340.796f, 5.234f);
            if (GetBossState(BOSS_WARMASTER) == DONE)
                EnsurePortal(WarmasterGUID, NPC_PORTAL_WYRMREST_SUMMIT, true, 13405.485f, -12131.544f, 150.971f, 6.213f);
        }

        void Update(uint32 diff)
        {
            watchTimer += diff;
            if (watchTimer < 1000)
                return;

            uint32 elapsed = watchTimer;
            watchTimer = 0;

            // ---- wipe watchdog: everybody dead / released = 100 % reset of the encounter ----
            static const uint32 ids[] = { BOSS_MORCHOK, BOSS_WARLORD, BOSS_UNSLEEPING, BOSS_HAGARA, BOSS_ULTRAXION,
                BOSS_WARMASTER, BOSS_DEATHWING, BOSS_SPINE_OF_DEATHWING };

            bool alive = AnyPlayerAlive();
            for (uint32 i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i)
            {
                uint32 id = ids[i];
                if (!EncounterActive(id) || alive)
                {
                    wipeTimer[id] = 0;
                    continue;
                }

                wipeTimer[id] += elapsed;
                // Madness / Spine have their own wipe code; the watchdog is only the safety net there
                uint32 grace = (id == BOSS_DEATHWING || id == BOSS_SPINE_OF_DEATHWING) ? 15000 : DS_WIPE_GRACE_MS;
                if (wipeTimer[id] >= grace)
                {
                    wipeTimer[id] = 0;
                    ResetEncounter(id);
                }
            }

            // ---- housekeeping every 5 s ----
            portalTimer += elapsed;
            if (portalTimer >= 5000)
            {
                portalTimer = 0;
                EnsurePortals();
                DespawnKilledBosses();

                // forget creatures that no longer exist
                std::vector<uint64> kept;
                for (std::vector<uint64>::iterator itr = allCreatures.begin(); itr != allCreatures.end(); ++itr)
                    if (instance->GetCreature(*itr))
                        kept.push_back(*itr);
                allCreatures.swap(kept);
            }
        }

        std::string GetSaveData()
        {
            OUT_SAVE_INST_DATA;

            std::ostringstream saveStream;
            saveStream << "D S " << GetBossSaveData();

            OUT_SAVE_INST_DATA_COMPLETE;
            return saveStream.str();
        }

        void Load(const char* str)
        {
            if (!str)
            {
                OUT_LOAD_INST_DATA_FAIL;
                return;
            }

            OUT_LOAD_INST_DATA(str);

            loading = true;
            char dataHead1, dataHead2;

            std::istringstream loadStream(str);
            loadStream >> dataHead1 >> dataHead2;

            if (dataHead1 == 'D' && dataHead2 == 'S')
            {
                for (uint32 i = 0; i < MAX_ENCOUNTER; ++i)
                {
                    uint32 tmpState;
                    loadStream >> tmpState;

                    // a fight that was running (or failed) when the server stopped starts clean
                    if (tmpState == IN_PROGRESS || tmpState == FAIL || tmpState > SPECIAL)
                        tmpState = NOT_STARTED;

                    SetBossState(i, EncounterState(tmpState));
                }

                // The helper states are not lockouts: DATA_TRALL_VS_ULTRAXION used to be reset to NOT_STARTED
                // by every load, so Thrall never offered the Ultraxion event again after a restart.
                SetBossState(DATA_PORTALS_ON_OFF, DONE);
                SetBossState(DATA_WAVE, NOT_STARTED);
                if (GetBossState(BOSS_ULTRAXION) == DONE)
                    SetBossState(DATA_TRALL_VS_ULTRAXION, DONE);
                else if (GetBossState(BOSS_HAGARA) == DONE)
                    SetBossState(DATA_TRALL_VS_ULTRAXION, SPECIAL);
                else
                    SetBossState(DATA_TRALL_VS_ULTRAXION, NOT_STARTED);
            }
            loading = false;

            OUT_LOAD_INST_DATA_COMPLETE;
        }
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const
    {
        return new instance_dragon_soul_InstanceMapScript(map);
    }
};

void AddSC_instance_dragon_soul()
{
    new instance_dragon_soul();
}