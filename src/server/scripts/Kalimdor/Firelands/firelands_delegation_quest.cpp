/*
 * Dragonwrath, Tarecgosa's Rest - "Delegation" stage (Firelands)
 * Shared scripting layer for the four "focus" mini-quests, the fragment drops
 * and the last fight of the stage (Volcanus).
 *
 * How the real quest works (Wowhead / Gnub guide):
 *   1. Loot 3 fragments per boss  -> combine them -> "Dull ... Focus" item.
 *   2. Use the Dull Focus = it is thrown on the ground (a game object, 2 min).
 *   3. The boss ability hits the object ->  object becomes charged -> loot
 *      the "Charged ... Focus".
 *        Shannox   : Hurl Spear              (Emberstone)
 *        Beth'tilac: Smoldering Devastation  (Chitinous)  - on her level
 *        Rhyolith  : Concussive Stomp        (Rhyolite)
 *        Alysrazor : Full Power at 100 energy(Pyreshell)
 *   4. 4 charged foci -> Circle of Thorns portal -> Anvil of Conflagration
 *      (Harbingers -> Tormented Protector -> Volcanus) -> Branch of Nordrassil.
 *
 * What this file does:
 *   - FirelandsChargeFocus()    : step 3 (called from the four boss scripts)
 *   - FirelandsSpawnFragments() : step 1 (called where the fragments drop)
 *   - npc_volcanus_legendary    : last phase of the Anvil of Conflagration
 *
 * The Dull Focus game-object entry is NOT hard-coded: it is read from the
 * item's "use" spell (summon-object effect), so it always matches your DBC.
 */

#include "ScriptPCH.h"
#include "firelands.h"
#include "Group.h"

// ---------------------------------------------------------------------------
// IDs taken from the Wowhead guide to Dragonwrath, Tarecgosa's Rest
// ---------------------------------------------------------------------------
enum LegendaryQuestIds
{
    QUEST_ALL_SEEING_EYE    = 29135, // 25 Eternal Ember + 3 Sands of Time
    QUEST_DELEGATION        = 29234, // 4 charged foci -> portal -> Anvil -> Branch of Nordrassil
    QUEST_TIME_GROWS_SHORT  = 29270, // 1000 Seething Cinder
    QUEST_HEART_OF_FLAME_1  = 29307, // 250 Smouldering Essence + Heart of Flame (one per faction)
    QUEST_HEART_OF_FLAME_2  = 29308,
};

enum LegendaryQuestItems2
{
    ITEM_ETERNAL_EMBER      = 71141,
    ITEM_SEETHING_CINDER    = 69815,
    ITEM_BRANCH_QUEST       = 69646, // dropped by Volcanus (quest item of Delegation)
    ITEM_HEART_OF_FLAME     = 69848,
};

enum LegendarySpells
{
    SPELL_RAGE_OF_RAGNAROS_MARK = 101110, // marker on the wielder of the staff during the Ragnaros fight
    SPELL_RAGE_OF_RAGNAROS_TICK = 101109, // every minute: 5s countdown, knockback + damage within 8 yards
    SPELL_BLESSED_DEFENDER_BUFF = 100276, // 2 hours, title "Blessed Defender of Nordrassil"
    SPELL_SIPHON_ESSENCE_STAFF  = 101140, // secondary effect of the Runestaff of Nordrassil

    ESSENCES_REQUIRED           = 250,
    CINDERS_REQUIRED            = 1000,
    EMBERS_REQUIRED             = 25,
};

static bool IsQuestActive(Player* player, uint32 questId)
{
    return player && player->GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE;
}

// Quest objective credit entry used by "Smouldering Essences Collected (250)": read from the quest itself.
static uint32 GetEssenceCreditEntry(uint32 questId)
{
    static std::map<uint32, uint32> cache;
    std::map<uint32, uint32>::iterator itr = cache.find(questId);
    if (itr != cache.end())
        return itr->second;

    uint32 entry = 0;
    QueryResult result = WorldDatabase.PQuery("SELECT RequiredNpcOrGo1 FROM quest_template WHERE Id = %u", questId);
    if (result)
    {
        Field* fields = result->Fetch();
        int32 value = fields[0].GetInt32();
        if (value > 0)
            entry = uint32(value);
    }
    cache[questId] = entry;
    return entry;
}

// 250 essences already collected on the Heart of Flame quest?
static bool HasAllEssences(Player* player)
{
    uint32 quests[2] = { QUEST_HEART_OF_FLAME_1, QUEST_HEART_OF_FLAME_2 };
    for (uint8 i = 0; i < 2; ++i)
    {
        if (!IsQuestActive(player, quests[i]))
            continue;

        uint16 slot = player->FindQuestSlot(quests[i]);
        if (slot < MAX_QUEST_LOG_SIZE && player->GetQuestSlotCounter(slot, 0) >= ESSENCES_REQUIRED)
            return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Focus helpers
// ---------------------------------------------------------------------------
static uint32 GetChargedItemFor(uint32 dullItemId)
{
    switch (dullItemId)
    {
        case ITEM_DULL_RHYOLITE_FOCUS:   return ITEM_CHARGED_RHYOLITE_FOCUS;
        case ITEM_DULL_CHITINOUS_FOCUS:  return ITEM_CHARGED_CHITINOUS_FOCUS;
        case ITEM_DULL_EMBERSTONE_FOCUS: return ITEM_CHARGED_EMBERSTONE_FOCUS;
        case ITEM_DULL_PYRESHELL_FOCUS:  return ITEM_CHARGED_PYRESHELL_FOCUS;
        default:                         return 0;
    }
}

// Reads which game object the Dull Focus item places on the ground.
static uint32 GetPlacedFocusEntry(uint32 dullItemId)
{
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(dullItemId);
    if (!proto)
        return 0;

    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
    {
        if (!proto->Spells[i].SpellId)
            continue;

        SpellInfo const* spell = sSpellMgr->GetSpellInfo(proto->Spells[i].SpellId);
        if (!spell)
            continue;

        for (uint8 e = 0; e < MAX_SPELL_EFFECTS; ++e)
        {
            uint32 effect = spell->Effects[e].Effect;
            if (effect == SPELL_EFFECT_SUMMON_OBJECT_WILD || effect == SPELL_EFFECT_TRANS_DOOR
                    || effect == SPELL_EFFECT_SUMMON_OBJECT_SLOT1)
                return uint32(spell->Effects[e].MiscValue);
        }
    }
    return 0;
}

bool FirelandsChargeFocus(WorldObject* source, uint32 dullItemId, float radius)
{
    if (!source)
        return false;

    uint32 chargedItemId = GetChargedItemFor(dullItemId);
    uint32 goEntry = GetPlacedFocusEntry(dullItemId);
    if (!chargedItemId || !goEntry)
        return false;

    std::list<GameObject*> focusList;
    GetGameObjectListWithEntryInGrid(focusList, source, goEntry, radius);

    bool charged = false;
    for (std::list<GameObject*>::iterator itr = focusList.begin(); itr != focusList.end(); ++itr)
    {
        GameObject* focus = *itr;
        if (!focus)
            continue;

        // The player who threw the focus gets the charged one.
        Player* receiver = NULL;
        if (Unit* owner = focus->GetOwner())
            receiver = owner->ToPlayer();

        // Fallback: the closest player (whoever threw it is standing next to it).
        if (!receiver)
        {
            float best = 15.0f;
            Map::PlayerList const& players = source->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator pitr = players.begin(); pitr != players.end(); ++pitr)
            {
                Player* player = pitr->getSource();
                if (!player)
                    continue;

                float dist = player->GetDistance(focus);
                if (dist < best)
                {
                    best = dist;
                    receiver = player;
                }
            }
        }

        if (!receiver || !IsQuestActive(receiver, QUEST_DELEGATION))
            continue;

        // Charged foci are unique: do not hand out a second one.
        if (receiver->GetItemCount(chargedItemId) > 0)
        {
            focus->SetRespawnTime(0);
            focus->Delete();
            continue;
        }

        if (receiver->AddItem(chargedItemId, 1))
        {
            focus->SetRespawnTime(0);
            focus->Delete();
            charged = true;
        }
    }

    return charged;
}

// The fragment object is the chest whose loot contains the fragment item. The entry is looked up in the
// database (falls back to the constant from firelands.h), so it works whatever IDs your DB uses.
static uint32 ResolveFragmentObject(uint32 defaultEntry)
{
    uint32 itemId = 0;
    switch (defaultEntry)
    {
        case GO_RHYOLITE_FRAGMENT:   itemId = 70997; break;
        case GO_CHITIN_FRAGMENT:     itemId = 70999; break;
        case GO_EMBERSTONE_FRAGMENT: itemId = 71000; break;
        case GO_PYRESHELL_FRAGMENT:  itemId = 70994; break;
        default: return defaultEntry;
    }

    static std::map<uint32, uint32> cache;
    std::map<uint32, uint32>::iterator itr = cache.find(defaultEntry);
    if (itr != cache.end())
        return itr->second;

    uint32 entry = defaultEntry;
    QueryResult result = WorldDatabase.PQuery(
            "SELECT g.entry FROM gameobject_template g INNER JOIN gameobject_loot_template l ON l.entry = g.data1 "
            "WHERE g.type = 3 AND l.item = %u ORDER BY (g.entry = %u) DESC, g.entry LIMIT 1", itemId, defaultEntry);
    if (result)
    {
        Field* fields = result->Fetch();
        entry = fields[0].GetUInt32();
    }

    cache[defaultEntry] = entry;
    return entry;
}

void FirelandsSpawnFragmentAt(WorldObject* source, uint32 goEntry, float x, float y, float z)
{
	if (!source)
		return;

	goEntry = ResolveFragmentObject(goEntry);

	// Fragments stay for 10 minutes (600 seconds)
	GameObject* go = source->SummonGameObject(
		goEntry,
		x, y, z,
		frand(0.0f, 2.0f * float(M_PI)),
		0, 0, 0, 0,
		600
		);

	if (go)
	{
		go->SetSpawnedByDefault(false);
	}
}

void FirelandsSpawnFragments(WorldObject* source, uint32 goEntry, uint8 count, float spread)
{
    if (!source)
        return;

    for (uint8 i = 0; i < count; ++i)
    {
        float angle = frand(0.0f, 2.0f * float(M_PI));
        float dist = spread > 0.0f ? frand(0.5f, spread) : 0.0f;
        FirelandsSpawnFragmentAt(source, goEntry, source->GetPositionX() + cos(angle) * dist,
                source->GetPositionY() + sin(angle) * dist, source->GetPositionZ() + 0.3f);
    }
}

// ---------------------------------------------------------------------------
// All-Seeing Eye / Time Grows Short: Eternal Embers and Seething Cinders
// "drop these items if someone has the quest" (all Firelands bosses except Ragnaros)
//   Eternal Ember  : 10-man 0-1, 25-man 1-3 (same on heroic)       - need 25
//   Seething Cinder: 10N 18-23, 10H 23-26, 25N 48-55, 25H 55-66    - need 1000
// ---------------------------------------------------------------------------
void FirelandsLegendaryBossKilled(Map* map)
{
    if (!map)
        return;

    bool heroic = map->IsHeroic();
    bool is25 = map->Is25ManRaid();

    Map::PlayerList const& players = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player)
            continue;

        if (IsQuestActive(player, QUEST_ALL_SEEING_EYE))
        {
            uint32 have = player->GetItemCount(ITEM_ETERNAL_EMBER);
            if (have < EMBERS_REQUIRED)
            {
                uint32 amount = is25 ? urand(1, 3) : urand(0, 1);
                if (have + amount > EMBERS_REQUIRED)
                    amount = EMBERS_REQUIRED - have;
                if (amount)
                    player->AddItem(ITEM_ETERNAL_EMBER, amount);
            }
        }

        if (IsQuestActive(player, QUEST_TIME_GROWS_SHORT))
        {
            uint32 have = player->GetItemCount(ITEM_SEETHING_CINDER);
            if (have < CINDERS_REQUIRED)
            {
                uint32 amount;
                if (is25)
                    amount = heroic ? urand(55, 66) : urand(48, 55);
                else
                    amount = heroic ? urand(23, 26) : urand(18, 23);

                if (have + amount > CINDERS_REQUIRED)
                    amount = CINDERS_REQUIRED - have;
                if (amount)
                    player->AddItem(ITEM_SEETHING_CINDER, amount);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Heart of Flame: Ragnaros
//   * the wielder (250 essences collected) gets Rage of Ragnaros; once a minute the debuff counts down
//     5s and knocks back everybody within 8 yards (the spell itself comes from the DBC)
//   * Heart of Flame goes to the players that are alive at the end. On heroic it is given
//     regardless of the debuff (hotfix 2011-09-08); on normal the debuff has to be still there
//     (it is removed when the player dies).
// ---------------------------------------------------------------------------
class RagnarosRageEvent: public BasicEvent
{
    public:
        RagnarosRageEvent(Creature* owner) : _owner(owner) { }

        bool Execute(uint64 e_time, uint32 /*p_time*/)
        {
            if (!_owner || !_owner->IsInWorld() || !_owner->isAlive() || !_owner->isInCombat())
                return true;

            Map::PlayerList const& players = _owner->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                if (Player* player = itr->getSource())
                    if (player->isAlive() && player->HasAura(SPELL_RAGE_OF_RAGNAROS_MARK))
                        player->CastSpell(player, SPELL_RAGE_OF_RAGNAROS_TICK, true);

            _owner->m_Events.AddEvent(new RagnarosRageEvent(_owner), e_time + 60000);
            return true;
        }

    private:
        Creature* _owner;
};

void FirelandsLegendaryRagnarosStart(Creature* boss)
{
    if (!boss)
        return;

    bool any = false;
    Map::PlayerList const& players = boss->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (player && player->isAlive() && HasAllEssences(player))
        {
            player->CastSpell(player, SPELL_RAGE_OF_RAGNAROS_MARK, true);
            any = true;
        }
    }

    if (any)
        boss->m_Events.AddEvent(new RagnarosRageEvent(boss), boss->m_Events.CalculateTime(60000));
}

void FirelandsLegendaryRagnarosKilled(Creature* boss)
{
    if (!boss)
        return;

    bool heroic = boss->GetMap()->IsHeroic();

    Map::PlayerList const& players = boss->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        Player* player = itr->getSource();
        if (!player || !HasAllEssences(player))
            continue;

        bool survived = player->isAlive() && (heroic || player->HasAura(SPELL_RAGE_OF_RAGNAROS_MARK));
        player->RemoveAurasDueToSpell(SPELL_RAGE_OF_RAGNAROS_MARK);

        if (survived && player->GetItemCount(ITEM_HEART_OF_FLAME) == 0)
            player->AddItem(ITEM_HEART_OF_FLAME, 1);
    }
}

// ---------------------------------------------------------------------------
// Heart of Flame: Siphon Essence (secondary effect of the Runestaff of Nordrassil)
// Used on the corpse of a Firelands boss (not Ragnaros) it gives credit for the
// "Smouldering Essences Collected" objective, once per boss and player:
//   10N 3-5, 10H 7-9, 25N 7-9, 25H 9-11
// ---------------------------------------------------------------------------
class spell_firelands_siphon_essence: public SpellScriptLoader
{
    public:
        spell_firelands_siphon_essence() : SpellScriptLoader("spell_firelands_siphon_essence") { }

        class spell_firelands_siphon_essence_SpellScript: public SpellScript
        {
                PrepareSpellScript(spell_firelands_siphon_essence_SpellScript);

                void HandleAfterHit()
                {
                    Player* player = GetCaster() ? GetCaster()->ToPlayer() : NULL;
                    Creature* corpse = GetHitUnit() ? GetHitUnit()->ToCreature() : NULL;
                    if (!player || !corpse || corpse->isAlive() || corpse->GetMapId() != 720)
                        return;

                    if (!corpse->IsDungeonBoss() || corpse->GetName() == "Ragnaros")
                        return;

                    uint32 questId = 0;
                    if (IsQuestActive(player, QUEST_HEART_OF_FLAME_1))
                        questId = QUEST_HEART_OF_FLAME_1;
                    else if (IsQuestActive(player, QUEST_HEART_OF_FLAME_2))
                        questId = QUEST_HEART_OF_FLAME_2;
                    if (!questId)
                        return;

                    // one siphon per boss corpse and player
                    static std::map<uint32, std::set<uint32> > siphoned;
                    if (!siphoned[player->GetGUIDLow()].insert(corpse->GetGUIDLow()).second)
                        return;

                    uint32 credit = GetEssenceCreditEntry(questId);
                    if (!credit)
                        return;

                    Map* map = corpse->GetMap();
                    bool heroic = map->IsHeroic();
                    bool is25 = map->Is25ManRaid();
                    uint32 amount;
                    if (is25)
                        amount = heroic ? urand(9, 11) : urand(7, 9);
                    else
                        amount = heroic ? urand(7, 9) : urand(3, 5);

                    for (uint32 i = 0; i < amount; ++i)
                        player->KilledMonsterCredit(credit, 0);
                }

                void Register()
                {
                    AfterHit += SpellHitFn(spell_firelands_siphon_essence_SpellScript::HandleAfterHit);
                }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_firelands_siphon_essence_SpellScript();
        }
};

// ---------------------------------------------------------------------------
// Volcanus - last phase of the Anvil of Conflagration
// (spawned by the Tormented Protector in firelands.cpp when it sacrifices itself)
// ---------------------------------------------------------------------------
enum VolcanusData
{
    SPELL_VOLCANUS_BLESSED_DEFENDER = 100274, // 95% damage reduction, applied by the Protector

    EVENT_VOLCANUS_START  = 1,
    EVENT_VOLCANUS_FIXATE = 2,
    EVENT_VOLCANUS_ENRAGE = 3,

    MAX_FIRE_IT_UP_STACKS = 30,
};

class npc_volcanus_legendary: public CreatureScript
{
    public:
        npc_volcanus_legendary() : CreatureScript("npc_volcanus_legendary") { }

        CreatureAI* GetAI(Creature* creature) const
        {
            return new npc_volcanus_legendaryAI(creature);
        }

        struct npc_volcanus_legendaryAI: public ScriptedAI
        {
                npc_volcanus_legendaryAI(Creature* creature) : ScriptedAI(creature), stacks(0)
                {
                }

                EventMap events;
                uint8 stacks;

                void Reset()
                {
                    events.Reset();
                    stacks = 0;
                }

                void IsSummonedBy(Unit* /*summoner*/)
                {
                    me->SetReactState(REACT_PASSIVE);
                    events.ScheduleEvent(EVENT_VOLCANUS_START, 2500);
                }

                // "Molten Fixation": Volcanus only wants the player who carries Blessed Defender.
                void FixateOnBlessedPlayer()
                {
                    Unit* target = NULL;
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    {
                        Player* player = itr->getSource();
                        if (player && player->isAlive() && player->HasAura(SPELL_VOLCANUS_BLESSED_DEFENDER))
                        {
                            target = player;
                            break;
                        }
                    }

                    if (!target)
                        target = SelectTarget(SELECT_TARGET_RANDOM, 0, 200.0f, true);

                    if (!target)
                        return;

                    DoResetThreat();
                    me->AddThreat(target, 1000000.0f);
                    AttackStart(target);
                }

                // Branch of Nordrassil (quest item of Delegation) + the 2 hour "Blessed Defender" buff/title
                void JustDied(Unit* /*killer*/)
                {
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                    {
                        Player* player = itr->getSource();
                        if (!player || !IsQuestActive(player, QUEST_DELEGATION))
                            continue;

                        if (player->GetItemCount(ITEM_BRANCH_QUEST) == 0)
                            player->AddItem(ITEM_BRANCH_QUEST, 1);
                        player->CastSpell(player, SPELL_BLESSED_DEFENDER_BUFF, true);
                    }
                }

                void EnterCombat(Unit* /*who*/)
                {
                    events.ScheduleEvent(EVENT_VOLCANUS_FIXATE, 15000);
                    events.ScheduleEvent(EVENT_VOLCANUS_ENRAGE, 10000);
                }

                void UpdateAI(uint32 const diff)
                {
                    events.Update(diff);

                    while (uint32 eventId = events.ExecuteEvent())
                    {
                        switch (eventId)
                        {
                            case EVENT_VOLCANUS_START:
                                me->SetReactState(REACT_AGGRESSIVE);
                                DoZoneInCombat(me, 200.0f);
                                FixateOnBlessedPlayer();
                                break;

                            case EVENT_VOLCANUS_FIXATE:
                                FixateOnBlessedPlayer();
                                events.ScheduleEvent(EVENT_VOLCANUS_FIXATE, 15000);
                                break;

                            // "Fire It Up!": the only answer is to kill him fast (it is his enrage).
                            case EVENT_VOLCANUS_ENRAGE:
                                if (stacks < MAX_FIRE_IT_UP_STACKS)
                                {
                                    ++stacks;
                                    me->HandleStatModifier(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT, 8.0f, true);
                                }
                                events.ScheduleEvent(EVENT_VOLCANUS_ENRAGE, 10000);
                                break;
                        }
                    }

                    if (!UpdateVictim())
                        return;

                    DoMeleeAttackIfReady();
                }
        };
};

// ---------------------------------------------------------------------------
// Circle of Thorns portal: using a Charged Focus (with all four in the bags)
// opens the way to the Anvil of Conflagration.
// The item's own use-spell is bound to this script through spell_script_names
// (see firelands_legendary_checks.sql), so the spell ID is read from your DB.
// ---------------------------------------------------------------------------
enum PortalData
{
    MAP_FIRELANDS = 720,
};

// Destination = the Branch of Nordrassil spawn (the Anvil), read once from the creature table.
static bool GetAnvilPosition(float& x, float& y, float& z, float& o)
{
    static bool loaded = false;
    static bool found = false;
    static float cx = 0.0f, cy = 0.0f, cz = 0.0f, co = 0.0f;

    if (!loaded)
    {
        loaded = true;
        QueryResult result = WorldDatabase.PQuery(
                "SELECT position_x, position_y, position_z, orientation FROM creature WHERE id = %u AND map = %u LIMIT 1",
                uint32(NPC_BRANCH_OF_NORDRASSIL), uint32(MAP_FIRELANDS));
        if (result)
        {
            Field* fields = result->Fetch();
            cx = fields[0].GetFloat();
            cy = fields[1].GetFloat();
            cz = fields[2].GetFloat();
            co = fields[3].GetFloat();
            found = true;
        }
    }

    x = cx; y = cy; z = cz; o = co;
    return found;
}

class spell_firelands_open_fire_portal: public SpellScriptLoader
{
    public:
        spell_firelands_open_fire_portal() : SpellScriptLoader("spell_firelands_open_fire_portal") { }

        class spell_firelands_open_fire_portal_SpellScript: public SpellScript
        {
                PrepareSpellScript(spell_firelands_open_fire_portal_SpellScript);

                SpellCastResult CheckCast()
                {
                    Player* player = GetCaster() ? GetCaster()->ToPlayer() : NULL;
                    if (!player || player->GetMapId() != MAP_FIRELANDS)
                        return SPELL_FAILED_DONT_REPORT;

                    // all four Charged foci are required
                    if (player->GetItemCount(ITEM_CHARGED_RHYOLITE_FOCUS) < 1
                            || player->GetItemCount(ITEM_CHARGED_CHITINOUS_FOCUS) < 1
                            || player->GetItemCount(ITEM_CHARGED_EMBERSTONE_FOCUS) < 1
                            || player->GetItemCount(ITEM_CHARGED_PYRESHELL_FOCUS) < 1)
                        return SPELL_FAILED_REAGENTS;

                    return SPELL_CAST_OK;
                }

                void HandleAfterCast()
                {
                    Player* caster = GetCaster() ? GetCaster()->ToPlayer() : NULL;
                    if (!caster)
                        return;

                    float dx, dy, dz, dor;
                    if (!GetAnvilPosition(dx, dy, dz, dor))
                    {
                        dx = 455.199f; dy = 515.552f; dz = 244.824f; dor = 5.645f; // Volcanus spawn area
                    }

                    // The caster and his group members standing close by enter together.
                    if (Group* group = caster->GetGroup())
                    {
                        for (GroupReference* ref = group->GetFirstMember(); ref != NULL; ref = ref->next())
                        {
                            Player* member = ref->getSource();
                            if (member && member->isAlive() && member->GetMapId() == MAP_FIRELANDS
                                    && member->IsWithinDist(caster, 80.0f))
                                member->TeleportTo(MAP_FIRELANDS, dx, dy, dz + 1.0f, dor);
                        }
                    }
                    else
                        caster->TeleportTo(MAP_FIRELANDS, dx, dy, dz + 1.0f, dor);
                }

                void Register()
                {
                    OnCheckCast += SpellCheckCastFn(spell_firelands_open_fire_portal_SpellScript::CheckCast);
                    AfterCast += SpellCastFn(spell_firelands_open_fire_portal_SpellScript::HandleAfterCast);
                }
        };

        SpellScript* GetSpellScript() const
        {
            return new spell_firelands_open_fire_portal_SpellScript();
        }
};

void AddSC_firelands_delegation_quest()
{
    // This function is reachable from AddSC_firelands() and may also be listed in ScriptLoader.cpp:
    // register the scripts only once, otherwise the server reports
    // "Script ... already assigned with the same script name".
    static bool registered = false;
    if (registered)
        return;
    registered = true;

    new npc_volcanus_legendary();
    new spell_firelands_open_fire_portal();
    new spell_firelands_siphon_essence();
}
