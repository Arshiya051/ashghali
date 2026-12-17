/* ScriptData
SDName: boss_warmaster_blackhorn
SD%Complete: 70%
SDComment: v4 (Wowhead): 3 waves of Twilight Elite Dreadblade + Slayer, 6 Twilight Assault Drakes (phase 1 ends when all 6 are dead),
           Twilight Barrage (soak, 280k split in 5 yd), Twilight Onslaught (3M split in 10 yd), Twilight Sappers, Skyfire hull
           (unsoaked blasts damage it, 0% = wipe, frozen in phase 2), heroic deck fire. Phase 2: Goriona (Twilight Flames; heroic:
           lands at 80%, Twilight Breath), she leaves at 20%; Blackhorn at 20% with Goriona still there = Siphon Vitality wipe (heroic).
           v3. The encounter starts either automatically a few seconds after the raid arrives on the
           Skyfire deck (BLACKHORN_AUTO_START) or from Sky Captain Swayze's gossip
           (DS_ACTION_START_BLACKHORN, see dragon_soul_teleport_and_transport.cpp).
           Phase 1 = 3 waves of Twilight Elite adds (Blackhorn untouchable, flying on Goriona).
           Phase 2 = Blackhorn drops onto the deck, hostile and attackable.
           NOT done: Consuming Shroud (heroic Goriona absorb), harpoon animation of the drakes.
SDCategory: Dragon Soul
EndScriptData
*/

#include "ScriptPCH.h"
#include "dragon_soul.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <map>
#include <list>
#include <ctime>
#include <cstdarg>
#include <string>

// =====================================================================================================
//  FIGHT LOG (v16)  -  everything that happens in this fight is written to  DragonSoul_Blackhorn_FightLog.txt
//  (in the folder worldserver runs from). One block per fight: start, every NPC that appears (HP, damage, faction),
//  every spell an NPC starts casting (id + target), every hit >= 3% of a player's health (source NPC + the spell
//  it was casting), every health drop >= 10% (with ALL auras of that player and who cast them), deaths, and the
//  script's own damage (HurtPlayer / KillRaid / Burst ...). Send this file to find "where does the damage come from".
//  Set BH_FIGHT_LOG to 0 to switch it off.
// =====================================================================================================
#define BH_FIGHT_LOG 1

namespace BHLog
{
    static bool g_on = false;
    static uint32 g_t0 = 0;
    static uint32 g_pollTimer = 0;
    static uint32 g_stateTimer = 0;
    static std::map<uint64, uint32> g_hp;       // player guid -> health at the last poll
    static std::map<uint64, uint32> g_cast;     // creature guid -> spell it was casting at the last poll
    static std::map<uint64, uint32> g_seen;     // creature guid -> entry

    static char const* const FILENAME = "DragonSoul_Blackhorn_FightLog.txt";

    static void Write(char const* fmt, ...)
    {
#if BH_FIGHT_LOG
        if (!g_on)
            return;
        char body[1000];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(body, sizeof(body), fmt, ap);
        va_end(ap);
        body[sizeof(body) - 1] = '\0';
        uint32 ms = getMSTimeDiff(g_t0, getMSTime());
        if (FILE* f = fopen(FILENAME, "a"))
        {
            fprintf(f, "[%02u:%02u.%03u] %s\n", ms / 60000, (ms / 1000) % 60, ms % 1000, body);
            fclose(f);
        }
#endif
    }

    static char const* ModeName(Map* map)
    {
        switch (map->GetSpawnMode())
        {
            case 0: return "10 normal";
            case 1: return "25 normal";
            case 2: return "10 heroic";
            case 3: return "25 heroic";
        }
        return "?";
    }

    static void Desc(Unit* u, char* out, size_t n)
    {
        if (!u)
        {
            snprintf(out, n, "-");
            return;
        }
        if (u->GetTypeId() == TYPEID_PLAYER)
            snprintf(out, n, "P:%s(%u/%u)", std::string(u->GetName()).c_str(), u->GetHealth(), u->GetMaxHealth());
        else
            snprintf(out, n, "C:%u:%s#%u(%u/%u)", u->GetEntry(), std::string(u->GetName()).c_str(), GUID_LOPART(u->GetGUID()), u->GetHealth(), u->GetMaxHealth());
        out[n - 1] = '\0';
    }

    static uint32 CastingId(Unit* u, Unit** targetOut = NULL)
    {
        for (uint32 type = CURRENT_GENERIC_SPELL; type <= CURRENT_CHANNELED_SPELL; ++type)
            if (Spell* s = u->GetCurrentSpell(type))
            {
                if (targetOut)
                    *targetOut = s->m_targets.GetUnitTarget();
                return s->GetSpellInfo()->Id;
            }
        return 0;
    }

    static void Begin(Map* map)
    {
#if BH_FIGHT_LOG
        g_on = true;
        g_t0 = getMSTime();
        g_pollTimer = g_stateTimer = 0;
        g_hp.clear();
        g_cast.clear();
        g_seen.clear();
        if (FILE* f = fopen(FILENAME, "a"))
        {
            time_t now = time(NULL);
            char tb[64] = "";
            if (struct tm* lt = localtime(&now))
                strftime(tb, sizeof(tb), "%Y-%m-%d %H:%M:%S", lt);
            fprintf(f, "\n====================== WARMASTER BLACKHORN fight started %s | mode: %s | players in map: %u ======================\n",
                tb, ModeName(map), uint32(map->GetPlayers().getSize()));
            fclose(f);
        }
        Map::PlayerList const& pl = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                Write("PLAYER  %s  class %u  level %u  health %u  alive %u  gm %u", std::string(p->GetName()).c_str(), uint32(p->getClass()), uint32(p->getLevel()),
                    p->GetMaxHealth(), uint32(p->isAlive()), uint32(p->isGameMaster()));
#endif
    }

    static void End(char const* why)
    {
        if (!g_on)
            return;
        Write("====== FIGHT END: %s ======", why);
        g_on = false;
    }

    static void AuraList(Unit* u, char* out, size_t n)
    {
        out[0] = '\0';
        size_t len = 0;
        uint32 count = 0;
        Unit::AuraApplicationMap const& m = u->GetAppliedAuras();
        for (Unit::AuraApplicationMap::const_iterator a = m.begin(); a != m.end() && count < 14; ++a, ++count)
        {
            Aura* aura = a->second->GetBase();
            uint64 cg = aura->GetCasterGUID();
            uint32 centry = IS_CREATURE_GUID(cg) ? GUID_ENPART(cg) : 0;
            int w = snprintf(out + len, n - len, "%u(x%u,from %s%u) ", aura->GetId(), uint32(aura->GetStackAmount()),
                centry ? "npc " : (cg ? "player/other " : "none "), centry);
            if (w < 0 || size_t(w) >= n - len)
                break;
            len += w;
        }
    }

    // called every update of the boss: NPCs, casts, player health
    static void Poll(Creature* boss, uint32 diff)
    {
#if BH_FIGHT_LOG
        if (!g_on)
            return;
        g_pollTimer += diff;
        if (g_pollTimer < 250)
            return;
        g_pollTimer = 0;

        std::list<Creature*> cl;
        boss->GetCreatureListWithEntryInGrid(cl, 0, 250.0f);
        std::map<uint64, uint32> nowSeen;
        for (std::list<Creature*>::iterator it = cl.begin(); it != cl.end(); ++it)
        {
            Creature* c = *it;
            if (!c || !c->isAlive())
                continue;
            uint64 g = c->GetGUID();
            nowSeen[g] = c->GetEntry();
            if (g_seen.find(g) == g_seen.end())
            {
                g_seen[g] = c->GetEntry();
                char d[160];
                Desc(c, d, sizeof(d));
                Write("NPC-SEEN   %s  level %u  melee %.0f-%.0f  faction %u  pos %.1f %.1f %.1f  summoner %u", d, uint32(c->getLevel()),
                    c->GetFloatValue(UNIT_FIELD_MINDAMAGE), c->GetFloatValue(UNIT_FIELD_MAXDAMAGE), c->getFaction(),
                    c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), uint32(c->GetOwnerGUID() ? GUID_LOPART(c->GetOwnerGUID()) : 0));
            }
            Unit* tgt = NULL;
            uint32 sp = CastingId(c, &tgt);
            uint32& last = g_cast[g];
            if (sp && sp != last)
            {
                char d[160], t[160];
                Desc(c, d, sizeof(d));
                Desc(tgt, t, sizeof(t));
                Write("CAST-START %s  spell %u  target %s", d, sp, t);
            }
            last = sp;
        }
        for (std::map<uint64, uint32>::iterator it = g_seen.begin(); it != g_seen.end();)
        {
            if (nowSeen.find(it->first) == nowSeen.end())
            {
                Creature* c = Unit::GetCreature(*boss, it->first);
                Write("NPC-%s  entry %u  #%u", (c && !c->isAlive()) ? "DIED  " : "GONE  ", it->second, GUID_LOPART(it->first));
                g_cast.erase(it->first);
                g_seen.erase(it++);
            }
            else
                ++it;
        }

        // players
        Map::PlayerList const& pl = boss->GetMap()->GetPlayers();
        uint32 alive = 0, total = 0;
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p)
                continue;
            ++total;
            if (p->isAlive())
                ++alive;
            uint64 g = p->GetGUID();
            uint32 hp = p->GetHealth();
            std::map<uint64, uint32>::iterator h = g_hp.find(g);
            uint32 prev = (h != g_hp.end()) ? h->second : hp;
            g_hp[g] = hp;
            uint32 maxhp = p->GetMaxHealth();
            if (!maxhp)
                continue;
            if (prev > hp && (prev - hp) * 10 >= maxhp)
            {
                char au[420];
                AuraList(p, au, sizeof(au));
                Write("PLAYER-DROP  %s  hp %u -> %u  (-%u = %u%% of max)  auras: %s", std::string(p->GetName()).c_str(), prev, hp, prev - hp,
                    (prev - hp) * 100 / maxhp, au);
            }
            if (prev > 0 && hp == 0)
            {
                char au[420];
                AuraList(p, au, sizeof(au));
                Write("PLAYER-DIED  %s  (last hp %u)  auras: %s", std::string(p->GetName()).c_str(), prev, au);
            }
        }

        g_stateTimer += 250;
        if (g_stateTimer >= 5000)
        {
            g_stateTimer = 0;
            Write("STATE  players alive %u/%u  | controller hp %u%%", alive, total, uint32(boss->GetHealthPct()));
        }
#endif
    }
}

// hits on players: who hit, and which spell that NPC was casting right then
class BHDamageLog : public UnitScript
{
public:
    BHDamageLog() : UnitScript("bh_damage_log") { }

    static void Log(char const* kind, Unit* target, Unit* attacker, int32 dmg, uint32 minPct)
    {
#if BH_FIGHT_LOG
        if (!BHLog::g_on || !target || dmg <= 0 || target->GetTypeId() != TYPEID_PLAYER || target->GetMapId() != 967)
            return;
        uint32 maxhp = target->GetMaxHealth();
        if (!maxhp || uint32(dmg) * 100 < maxhp * minPct)
            return;
        char a[160], t[160];
        BHLog::Desc(attacker, a, sizeof(a));
        BHLog::Desc(target, t, sizeof(t));
        uint32 sp = attacker ? BHLog::CastingId(attacker) : 0;
        BHLog::Write("%s%-6s %s -> %s  damage %d (%u%% of max)  attacker is casting spell %u", (uint32(dmg) * 5 >= maxhp) ? "!!BIGHIT!! " : "",
            kind, a, t, dmg, uint32(uint32(dmg) * 100 / maxhp), sp);
#endif
    }

    void ModifyPeriodicDamageAurasTick(Unit* target, Unit* attacker, uint32& damage) { Log("DOT", target, attacker, int32(damage), 2); }
    void ModifyMeleeDamage(Unit* target, Unit* attacker, uint32& damage) { Log("MELEE", target, attacker, int32(damage), 3); }
    void ModifySpellDamageTaken(Unit* target, Unit* attacker, int32& damage) { Log("SPELL", target, attacker, damage, 3); }
};

enum BlackhornEvents
{
    EVENT_CHECK_WIPE = 1,
    EVENT_NEXT_WAVE,
    EVENT_WAVE_CHECK,
    EVENT_BARRAGE,
    EVENT_ONSLAUGHT,
    EVENT_SAPPER,
    EVENT_TICK,
    EVENT_FLAMES,
    EVENT_BREATH,
    EVENT_MOUNT,
    EVENT_ORBIT,
    EVENT_RIDE,

    // phase 2
    EVENT_PHASE_2,
    EVENT_ATTACK_PHASE2_1,
    EVENT_ATTACK_PHASE2_2,
    EVENT_ATTACK_PHASE2_3,
    EVENT_ATTACK_PHASE2_4,
};

enum BlackhornSpells
{
    SPELL_DEVASTATE       = 108042,
    SPELL_DISRUPTING_ROAR = 108044,
    SPELL_SHOCKWAVE       = 108046,
    SPELL_SIPHON_VITALITY = 110313, // not used yet
    SPELL_SUNDER_ARMOR    = 108043, // not used yet
    SPELL_VENGEANCE       = 108045,

    SPELL_TWILIGHT_ONSLAUGHT = 107588,  // Goriona, 3 s cast, missile to the destination
    SPELL_TWILIGHT_FLAMES    = 108051,  // Goriona: shadow burst (8 yd) + summons the lingering Twilight Flames
};

enum BlackhornMisc
{
    WAVE_COUNT          = 3,
    WAVE_DELAY          = 8000,
    FIRST_WAVE_DELAY    = 3000,

    // auto start: everybody on deck -> start after 8s, otherwise after 45s
    AUTO_START_ALL_ON_DECK = 8000,
    AUTO_START_TIMEOUT     = 45000,
    DECK_RADIUS            = 120,

    // phase 1 -> 2 waits at most this long for the Twilight Assault Drakes
    DRAKE_WAIT_MAX         = 20000,
};

enum BlackhornExtra
{
    NPC_TWILIGHT_SAPPER_ENTRY = 56923,   // only used when creature_template has it
    DRAKES_PER_WAVE           = 2,       // 3 waves x 2 = the 6 Twilight Assault Drakes of the guide

    BARRAGE_DAMAGE            = 280000,  // split between the players inside 5 yd
    ONSLAUGHT_DAMAGE          = 3000000, // split between the players inside 10 yd (and the ship)
    SAPPER_DAMAGE             = 150000,
};

// deck geometry (taken from the add spawn points)
static float const DeckCenterX = 13440.0f, DeckCenterY = -12131.0f, DeckZ = 151.5f;
static float const SapperStartX = 13392.0f, SapperStartY = -12131.0f;

struct PendingBlast { float x, y, z; int32 timer; uint8 kind; };   // kind 0 = Barrage, 1 = Onslaught
struct DeckZone     { float x, y, z; int32 life; float radius; uint32 damage; };

// Drake rails (the drakes hover next to the deck, in reach of ranged DPS and of the tanked adds' cleave)
static float const DrakePos[2][4] =
{
    { 13438.0f, -12163.0f, 153.0f, 1.57f },
    { 13438.0f, -12099.0f, 153.0f, 4.71f },
};

static float const BH_PI = 3.14159265f;

// Starts the encounter by itself when the raid arrives on the Skyfire.
// Set to false if you only want Swayze's gossip to start it.
static bool const BLACKHORN_AUTO_START = false;   // v14: only "Begin the assault" at Sky Captain Swayze starts the fight

// Goriona stays in the air for the whole fight (she used to land on the deck at 80% in heroic and melee the raid).
// true = old behaviour.
static bool const BLACKHORN_GORIONA_LANDS = false;

// v15: false = Goriona is removed from the encounter completely (all modes): she is not summoned, Blackhorn does not
// ride her, no Twilight Flames, no landing. Phase 1 (Onslaught / Barrage / drakes) and phase 2 (Blackhorn on the deck)
// are unchanged. true = the v14 behaviour.
static bool const BLACKHORN_GORIONA_ENABLED = false;

// Goriona's flight path above the ship (Blackhorn rides her in phase 1)
static float const ORBIT_RADIUS = 38.0f;
static float const ORBIT_Z      = 173.0f;
static uint32 const ORBIT_STEP  = 3500;
static uint32 const MOUNT_DELAY = 7000;   // ms after the start: Goriona arrives, Blackhorn climbs on

// Goriona really casts Twilight Flames (108051) in phase 2 (visible fire + the 8 yd burst).
// false = old behaviour (script-only damage, no visible spell).
static bool const BLACKHORN_REAL_FLAMES_SPELL = true;

// Goriona also casts the real Twilight Onslaught (107588) missile in phase 1 and the script no longer
// damages the players itself (only the ship). Only enable it if your core divides that damage between
// the players (SPELL_ATTR0_CU_SHARE_DAMAGE on the triggered spell) - otherwise every soaker takes the whole hit.
static bool const BLACKHORN_REAL_ONSLAUGHT_SPELL = false;

// Twilight Assault Drake (flying wave adds). The phase change waits for the ones that exist
// near the ship; if this entry is wrong / none exist the encounter still progresses.
enum BlackhornNPCs
{
    NPC_TWILIGHT_ASSAULT_DRAKE_ENTRY = 56855
};

// Deck spawn points of the add waves (taken from the previous version of this script)
struct WaveSpawn { uint32 entry; float x, y, z, o; };
static const WaveSpawn WaveA[3] =
{
    { NPC_TWILIGHT_ELITE_SLAYER,    13424.7f,   -12149.9f, 150.797f,  1.478f },
    { NPC_TWILIGHT_ELITE_SLAYER,    13426.8f,   -12113.1f, 151.503f,  4.746f },
    { NPC_TWILIGHT_ELITE_DREADBLADE,13430.574f, -12151.136f, 151.067f, 1.513f },
};
static const WaveSpawn WaveB[3] =
{
    { NPC_TWILIGHT_ELITE_SLAYER,    13450.2f,   -12112.2f, 151.971f,  4.746f },
    { NPC_TWILIGHT_ELITE_SLAYER,    13448.9f,   -12153.3f, 151.457f,  1.47f  },
    { NPC_TWILIGHT_ELITE_DREADBLADE,13432.279f, -12113.684f, 151.2567f, 4.705f },
};

class boss_warmaster_blackhorn : public CreatureScript
{
public:
    boss_warmaster_blackhorn() : CreatureScript("boss_warmaster_blackhorn") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetDragonSoulAI<boss_warmaster_blackhornAI>(creature);
    }

    struct boss_warmaster_blackhornAI : public BossAI
    {
        boss_warmaster_blackhornAI(Creature* creature) : BossAI(creature, BOSS_WARMASTER)
        {
            instance = creature->GetInstanceScript();
            started = false;
            phase2 = false;
            engaged = false;
            wavesSpawned = 0;
            pollTimer = 0;
            gatherTimer = 0;
            drakeWait = 0;
            shipPct = 100;
            sappersSpawned = 0;
            gorionaGuid = 0;
            gorionaLanded = false;
            gorionaGone = false;
            shockLock = false;
            shockTimer = 0;
            mounted = false;
            orbitIdx = 0;
        }

        InstanceScript* instance;
        bool started;
        bool phase2;
        bool engaged;
        uint8 wavesSpawned;
        uint32 pollTimer;
        uint32 gatherTimer;
        uint32 drakeWait;
        std::list<uint64> waveGuids;

        // v4 state
        int32 shipPct;
        uint8 sappersSpawned;
        uint64 gorionaGuid;
        bool gorionaLanded;
        bool gorionaGone;
        bool shockLock;       // Shockwave: boss may not turn until the cast is over
        uint32 shockTimer;
        bool mounted;         // Blackhorn is riding Goriona (phase 1)
        uint8 orbitIdx;
        std::vector<uint64> drakeGuids;
        std::vector<uint64> sapperGuids;
        std::vector<PendingBlast> pending;
        std::vector<DeckZone> zones;

        void Reset()
        {
            // already killed (saved lockout): never reset the state back to NOT_STARTED
            if (instance && instance->GetBossState(BOSS_WARMASTER) == DONE)
            {
                events.Reset();
                me->SetVisible(false);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
                me->SetReactState(REACT_PASSIVE);
                return;
            }

            events.Reset();
            CleanupFight();
            me->RemoveAllAuras();
            started = false;
            phase2 = false;
            engaged = false;
            wavesSpawned = 0;
            pollTimer = 0;
            gatherTimer = 0;
            drakeWait = 0;
            shockLock = false;
            shockTimer = 0;
            me->ClearUnitState(UNIT_STATE_ROTATING);
            if (mounted)
            {
                // wipe while Blackhorn was in the air: back to his post on the deck
                mounted = false;
                me->SetCanFly(false);
                Position h = me->GetHomePosition();
                me->NearTeleportTo(h.GetPositionX(), h.GetPositionY(), h.GetPositionZ(), h.GetOrientation());
            }
            orbitIdx = 0;
            DespawnWave();
            _Reset();

            // Blackhorn can not be touched until the raid beat the waves; the encounter is
            // started automatically / from the Sky Captain's gossip, never by walking up to him.
            // Faction 14 is forced here: with a friendly faction in the DB he could never be fought.
            me->setFaction(14);
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
            me->SetReactState(REACT_PASSIVE);

            // already killed: he must not stand on the deck again
            if (instance && instance->GetBossState(BOSS_WARMASTER) == DONE)
                me->SetVisible(false);
            else
                me->SetVisible(true);
        }

        // -------------------------------------------------------------------------------------
        // v4 helpers
        // -------------------------------------------------------------------------------------
        void CleanupFight()
        {
            BHLog::End("reset / wipe");
            shipPct = 100;
            sappersSpawned = 0;
            gorionaLanded = false;
            gorionaGone = false;
            pending.clear();
            zones.clear();

            for (std::vector<uint64>::iterator itr = drakeGuids.begin(); itr != drakeGuids.end(); ++itr)
                if (Creature* c = Unit::GetCreature(*me, *itr))
                    c->DespawnOrUnsummon();
            drakeGuids.clear();

            for (std::vector<uint64>::iterator itr = sapperGuids.begin(); itr != sapperGuids.end(); ++itr)
                if (Creature* c = Unit::GetCreature(*me, *itr))
                    c->DespawnOrUnsummon();
            sapperGuids.clear();

            if (gorionaGuid)
                if (Creature* g = Unit::GetCreature(*me, gorionaGuid))
                    g->DespawnOrUnsummon();
            gorionaGuid = 0;
        }

        Player* RandomDeckPlayer()
        {
            std::vector<Player*> v;
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (p->isAlive() && !p->isGameMaster())
                        v.push_back(p);
            if (v.empty())
                return NULL;
            return v[urand(0, v.size() - 1)];
        }

        void HurtPlayer(Player* p, uint32 amount, SpellSchoolMask school)
        {
            // normal mode: a single hit never takes more than 70% of the max health, heroic: 95%
            uint32 cap = p->CountPctFromMaxHealth(me->GetMap()->IsHeroic() ? 95 : 70);
            if (amount > cap)
                amount = cap;
            BHLog::Write("SCRIPT-DAMAGE  HurtPlayer %s  amount %u (cap %u)", std::string(p->GetName()).c_str(), amount, cap);
            me->DealDamage(p, amount, NULL, SPELL_DIRECT_DAMAGE, school, NULL, false);
        }

        void KillRaid()
        {
            BHLog::Write("SCRIPT-DAMAGE  !!! KillRaid() called - every player is killed by the script (ship destroyed / Siphon Vitality)");
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (p->isAlive() && !p->isGameMaster())
                        me->DealDamage(p, p->GetHealth(), NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW, NULL, false);
        }

        // The Skyfire has its own health bar in phase 1; in phase 2 it does not go any lower.
        void DamageShip(int32 pct)
        {
            if (phase2 || shipPct <= 0 || pct <= 0)
                return;

            shipPct -= pct;
            if (shipPct < 0)
                shipPct = 0;
            BHLog::Write("SHIP  hull -%d%% -> %d%%", int(pct), int(shipPct));

            char buf[96];
            sprintf(buf, "The Skyfire is hit! Hull integrity: %d%%", int(shipPct));
            me->MonsterTextEmote(buf, 0, true);

            if (shipPct == 0)
            {
                me->MonsterTextEmote("The Skyfire is destroyed!", 0, true);
                KillRaid();
            }
        }

        void AddZone(float x, float y, float z, int32 life, float radius, uint32 damage)
        {
            DeckZone zone;
            zone.x = x; zone.y = y; zone.z = z;
            zone.life = life; zone.radius = radius; zone.damage = damage;
            zones.push_back(zone);
        }

        void QueueBlast(uint8 kind)
        {
            Player* target = RandomDeckPlayer();
            if (!target)
                return;

            PendingBlast b;
            b.x = target->GetPositionX() + frand(-3.0f, 3.0f);
            b.y = target->GetPositionY() + frand(-3.0f, 3.0f);
            b.z = target->GetPositionZ();
            b.timer = 3000;
            b.kind = kind;
            pending.push_back(b);

            if (kind == 1 && BLACKHORN_REAL_ONSLAUGHT_SPELL && gorionaGuid)
                if (Creature* g = Unit::GetCreature(*me, gorionaGuid))
                    g->CastSpell(b.x, b.y, b.z, SPELL_TWILIGHT_ONSLAUGHT, false);

            if (kind == 1 && !BLACKHORN_REAL_ONSLAUGHT_SPELL)
                OnslaughtVisual(b.x, b.y, b.z);

            if (kind == 1)
                me->MonsterTextEmote(BLACKHORN_GORIONA_ENABLED ? "Goriona unleashes Twilight Onslaught! Gather and soak it!" : "Twilight Onslaught! Gather and soak it!", 0, true);
        }

        // Twilight Barrage: 280000 split between everybody within 5 yd. Twilight Onslaught: 3 000 000 split
        // between everybody within 10 yd and the ship. Nobody inside = the ship takes the whole hit.
        void ResolveBlast(PendingBlast const& b)
        {
            float radius = (b.kind == 0) ? 5.0f : 10.0f;
            uint32 total = (b.kind == 0) ? uint32(BARRAGE_DAMAGE) : uint32(ONSLAUGHT_DAMAGE);

            std::vector<Player*> hit;
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (p->isAlive() && !p->isGameMaster() && p->GetDistance2d(b.x, b.y) <= radius)
                        hit.push_back(p);

            int32 shipFull = (b.kind == 0) ? 8 : 30;

            if (hit.empty())
            {
                DamageShip(shipFull);
                // heroic: fire patches appear where the ship was hit
                if (me->GetMap()->IsHeroic() && !phase2)
                    AddZone(b.x, b.y, b.z, 25000, 5.0f, 30000);
                return;
            }

            if (b.kind == 1 && BLACKHORN_REAL_ONSLAUGHT_SPELL)
                return;     // the spell hurts the players, the script only handled the ship above

            uint32 parts = uint32(hit.size()) + (b.kind == 1 ? 1 : 0);
            uint32 share = total / parts;
            for (uint32 i = 0; i < hit.size(); ++i)
                HurtPlayer(hit[i], share, SPELL_SCHOOL_MASK_SHADOW);

            if (b.kind == 1)
                DamageShip(shipFull / int32(parts));
        }

        bool InCone(WorldObject const* src, WorldObject const* tgt, float halfArc)
        {
            float a = src->GetAngle(tgt) - src->GetOrientation();
            while (a > BH_PI)  a -= 2.0f * BH_PI;
            while (a < -BH_PI) a += 2.0f * BH_PI;
            return fabs(a) <= halfArc;
        }

        void SpawnSapper()
        {
            if (!sObjectMgr->GetCreatureTemplate(NPC_TWILIGHT_SAPPER_ENTRY))
                return;

            if (Creature* c = me->SummonCreature(NPC_TWILIGHT_SAPPER_ENTRY, SapperStartX, SapperStartY, DeckZ, 0.0f,
                TEMPSUMMON_CORPSE_DESPAWN, 60000))
            {
                c->setFaction(14);
                c->SetReactState(REACT_PASSIVE);
                c->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
                c->GetMotionMaster()->MovePoint(1, DeckCenterX, DeckCenterY, DeckZ);
                sapperGuids.push_back(c->GetGUID());
                me->MonsterTextEmote("A Twilight Sapper is running for the ship! Stop it!", 0, true);
            }
            ++sappersSpawned;
        }

        // Twilight Flames: Goriona fires a blast at a random player (real spell 108051: 8 yd burst + the
        // visible Twilight Flames), the script adds the 30 s fire patch damage on that spot.
        void CastFlames()
        {
            Player* target = RandomDeckPlayer();
            if (!target)
                return;

            float x = target->GetPositionX(), y = target->GetPositionY(), z = target->GetPositionZ();
            Creature* g = gorionaGuid ? Unit::GetCreature(*me, gorionaGuid) : NULL;

            if (BLACKHORN_REAL_FLAMES_SPELL && g)
                g->CastSpell(target, SPELL_TWILIGHT_FLAMES, true);
            else
            {
                Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                    if (Player* p = itr->getSource())
                        if (p->isAlive() && !p->isGameMaster() && p->GetDistance2d(x, y) <= 8.0f)
                            HurtPlayer(p, urand(57000, 63000), SPELL_SCHOOL_MASK_SHADOW);
            }
            AddZone(x, y, z, 15000, 7.0f, 45000);
        }

        // Shockwave: the direction is fixed when the cast STARTS. The core turns a creature to its spell
        // target when the cast finishes (Spell::cast -> SetInFront), which made the boss swing round to the
        // tank. UNIT_STATE_ROTATING blocks that, so the cone stays where it was shown.
        void CastShockwave()
        {
            Unit* victim = me->GetVictim();
            Unit* target = victim;

            std::vector<Player*> pool;
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (p->isAlive() && !p->isGameMaster() && p != victim && me->GetDistance(p) <= 40.0f)
                        pool.push_back(p);
            if (!pool.empty())
                target = pool[urand(0, pool.size() - 1)];
            if (!target)
                return;

            float ang = me->GetAngle(target);
            me->StopMoving();
            me->SetOrientation(ang);
            me->SetFacingTo(ang);
            me->AddUnitState(UNIT_STATE_ROTATING);
            shockLock = true;
            shockTimer = 0;
            // While a creature casts, the core points its visible target (UNIT_FIELD_TARGET) at the spell target and the
            // client swings the model round to it - that was the visible turn. TRIGGERED_IGNORE_SET_FACING skips
            // that (the cast time and all checks stay normal) and the target is kept empty until the cast is over.
            me->CastSpell(target, SPELL_SHOCKWAVE, TriggerCastFlags(TRIGGERED_IGNORE_SET_FACING));
            me->SetUInt64Value(UNIT_FIELD_TARGET, 0);
        }

        // Goriona flies in when the fight starts (from far away, over the ship, to Blackhorn's post), Blackhorn
        // climbs on (EVENT_MOUNT) and she circles above the deck. Untargetable in phase 1; in phase 2
        // ActivateGoriona() makes her attackable (ranged) - she never lands on the deck.
        void SummonGoriona()
        {
            if (!BLACKHORN_GORIONA_ENABLED || gorionaGuid)
                return;

            uint32 entry = RAID_MODE(56781, 57937, 56781, 57937);
            float sx = DeckCenterX + 130.0f, sy = DeckCenterY - 110.0f, sz = ORBIT_Z + 30.0f;
            if (Creature* g = me->SummonCreature(entry, sx, sy, sz, 2.4f, TEMPSUMMON_MANUAL_DESPAWN))
            {
                gorionaGuid = g->GetGUID();
                g->setFaction(14);
                g->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                g->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                g->SetReactState(REACT_PASSIVE);
                g->SetCanFly(true);
                g->SetHover(true);
                g->SetSpeed(MOVE_FLIGHT, 1.8f, true);
                gorionaLanded = false;
                gorionaGone = false;
                // fly in to a point just above Blackhorn
                g->GetMotionMaster()->MovePoint(10, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 9.0f, false);
            }
        }

        void ActivateGoriona()
        {
            if (!BLACKHORN_GORIONA_ENABLED)
                return;
            if (!gorionaGuid)
                SummonGoriona();

            if (Creature* g = Unit::GetCreature(*me, gorionaGuid))
            {
                g->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_DISABLE_MOVE);
                g->SetReactState(REACT_PASSIVE);
                gorionaLanded = false;
                gorionaGone = false;
                events.ScheduleEvent(EVENT_FLAMES, 6000);
                if (!mounted)
                    events.ScheduleEvent(EVENT_ORBIT, 500);   // (when Blackhorn is riding her the orbit already runs)
            }
        }

        // Blackhorn climbs on Goriona
        void MountBlackhorn()
        {
            if (!BLACKHORN_GORIONA_ENABLED)
                return;
            Creature* g = gorionaGuid ? Unit::GetCreature(*me, gorionaGuid) : NULL;
            if (!g)
                return;
            mounted = true;
            me->SetCanFly(true);
            me->SetSpeed(MOVE_FLIGHT, 2.6f, true);
            me->MonsterYell("Goriona, to me! Let them burn!", LANG_UNIVERSAL, 0);
            events.ScheduleEvent(EVENT_ORBIT, 300);
            events.ScheduleEvent(EVENT_RIDE, 100);
        }

        // Blackhorn lands on the deck (phase 2)
        void DismountBlackhorn()
        {
            if (!mounted)
                return;
            mounted = false;
            events.CancelEvent(EVENT_RIDE);
            me->SetCanFly(false);
            me->GetMotionMaster()->MoveFall();
        }

        // fire-and-forget visual of the Onslaught missile: a FRIENDLY invisible trigger casts it, so the real spell can
        // not hurt anybody (the damage is done by the script) but the purple missile is visible.
        void OnslaughtVisual(float x, float y, float z)
        {
            if (!BLACKHORN_GORIONA_ENABLED)
                return;
            Creature* g = gorionaGuid ? Unit::GetCreature(*me, gorionaGuid) : NULL;
            float gx = g ? g->GetPositionX() : me->GetPositionX();
            float gy = g ? g->GetPositionY() : me->GetPositionY();
            float gz = g ? g->GetPositionZ() : me->GetPositionZ() + 6.0f;
            if (Creature* tr = me->SummonCreature(57238, gx, gy, gz, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 6000))
            {
                tr->setFaction(35);
                tr->SetReactState(REACT_PASSIVE);
                tr->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
                tr->CastSpell(x, y, z, SPELL_TWILIGHT_ONSLAUGHT, true);
            }
        }

        void LandGoriona(Creature* g)
        {
            gorionaLanded = true;
            events.CancelEvent(EVENT_FLAMES);
            g->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
            g->SetCanFly(false);
            g->SetHover(false);
            g->SetReactState(REACT_AGGRESSIVE);
            g->GetMotionMaster()->MovePoint(2, 13412.0f, -12131.0f, 151.2f);
            g->SetInCombatWithZone();
            if (g->AI())
                g->AI()->DoAction(1);
            me->MonsterTextEmote("Goriona lands on the deck! Tank her away from the raid.", 0, true);
            events.ScheduleEvent(EVENT_BREATH, 10000);
        }

        void GorionaLeaves(Creature* g)
        {
            gorionaGone = true;
            gorionaGuid = 0;
            events.CancelEvent(EVENT_FLAMES);
            events.CancelEvent(EVENT_BREATH);
            g->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            g->DespawnOrUnsummon(2000);
            me->MonsterTextEmote("Goriona breaks off and flees!", 0, true);
        }

        // once a second: pending blasts, fire patches, sappers, Goriona's health thresholds
        void TickDeck()
        {
            // blasts
            for (std::vector<PendingBlast>::iterator itr = pending.begin(); itr != pending.end();)
            {
                itr->timer -= 1000;
                if (itr->timer <= 0)
                {
                    PendingBlast b = *itr;
                    itr = pending.erase(itr);
                    ResolveBlast(b);
                }
                else
                    ++itr;
            }

            // fire patches
            for (std::vector<DeckZone>::iterator itr = zones.begin(); itr != zones.end();)
            {
                Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator pit = pl.begin(); pit != pl.end(); ++pit)
                    if (Player* p = pit->getSource())
                        if (p->isAlive() && !p->isGameMaster() && p->GetDistance2d(itr->x, itr->y) <= itr->radius)
                            HurtPlayer(p, itr->damage, SPELL_SCHOOL_MASK_FIRE);

                itr->life -= 1000;
                if (itr->life <= 0)
                    itr = zones.erase(itr);
                else
                    ++itr;
            }

            // sappers: they blow up as soon as they reach the middle of the ship
            for (std::vector<uint64>::iterator itr = sapperGuids.begin(); itr != sapperGuids.end();)
            {
                Creature* c = Unit::GetCreature(*me, *itr);
                if (!c || !c->isAlive())
                {
                    itr = sapperGuids.erase(itr);
                    continue;
                }

                if (c->GetDistance2d(DeckCenterX, DeckCenterY) <= 4.0f)
                {
                    Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                    for (Map::PlayerList::const_iterator pit = pl.begin(); pit != pl.end(); ++pit)
                        if (Player* p = pit->getSource())
                            if (p->isAlive() && !p->isGameMaster() && p->GetDistance2d(c->GetPositionX(), c->GetPositionY()) <= 10.0f)
                                HurtPlayer(p, SAPPER_DAMAGE, SPELL_SCHOOL_MASK_SHADOW);
                    DamageShip(10);
                    c->DespawnOrUnsummon();
                    itr = sapperGuids.erase(itr);
                    continue;
                }

                if (!c->HasUnitState(UNIT_STATE_MOVE))
                    c->GetMotionMaster()->MovePoint(1, DeckCenterX, DeckCenterY, DeckZ);
                ++itr;
            }

            // Goriona's thresholds (phase 2)
            if (phase2 && gorionaGuid && !gorionaGone)
            {
                Creature* g = Unit::GetCreature(*me, gorionaGuid);
                if (!g || !g->isAlive())
                {
                    gorionaGone = true;
                    gorionaGuid = 0;
                    events.CancelEvent(EVENT_FLAMES);
                    events.CancelEvent(EVENT_BREATH);
                }
                else
                {
                    float pct = g->GetHealthPct();
                    if (pct <= 20.0f)
                        GorionaLeaves(g);
                    else if (BLACKHORN_GORIONA_LANDS && me->GetMap()->IsHeroic() && !gorionaLanded && pct <= 80.0f)
                        LandGoriona(g);
                    else if (me->GetMap()->IsHeroic() && me->GetHealthPct() <= 20.0f)
                    {
                        // heroic: Blackhorn at 20% while Goriona is still around = Siphon Vitality
                        me->MonsterYell("Siphon Vitality!", LANG_UNIVERSAL, 0);
                        KillRaid();
                    }
                }
            }
        }

        void DespawnWave()
        {
            for (std::list<uint64>::iterator itr = waveGuids.begin(); itr != waveGuids.end(); ++itr)
                if (Creature* add = Unit::GetCreature(*me, *itr))
                    add->DespawnOrUnsummon();
            waveGuids.clear();
        }

        // Sent by Sky Captain Swayze
        void DoAction(const int32 action)
        {
            if (action == DS_ACTION_START_BLACKHORN)
                StartEncounter();
        }

        void StartEncounter()
        {
            if (started || !me->isAlive())
                return;
            if (instance->GetBossState(BOSS_WARMASTER) == DONE ||
                instance->GetBossState(BOSS_WARMASTER) == IN_PROGRESS)
                return;

            started = true;
            gatherTimer = 0;
            drakeWait = 0;
            BHLog::Begin(me->GetMap());
            BHLog::Write("EVENT  encounter started by the gossip (Swayze)");
            instance->SetBossState(BOSS_WARMASTER, IN_PROGRESS);
            me->MonsterYell("You won't get near the Master. Dragonriders, attack!", LANG_UNIVERSAL, 0);

            SummonGoriona();
            events.ScheduleEvent(EVENT_MOUNT, MOUNT_DELAY);
            events.ScheduleEvent(EVENT_NEXT_WAVE, FIRST_WAVE_DELAY);
            events.ScheduleEvent(EVENT_CHECK_WIPE, 2000);
            events.ScheduleEvent(EVENT_BARRAGE, 14000);
            events.ScheduleEvent(EVENT_ONSLAUGHT, 30000);
            events.ScheduleEvent(EVENT_SAPPER, 50000);
            events.ScheduleEvent(EVENT_TICK, 1000);
        }

        // Auto start: Ultraxion must be dead, then wait for the raid to arrive on the deck.
        void CheckAutoStart(uint32 diff)
        {
            if (instance->GetBossState(BOSS_ULTRAXION) != DONE)
                return;

            EncounterState state = instance->GetBossState(BOSS_WARMASTER);
            if (state == DONE || state == IN_PROGRESS)
                return;

            pollTimer += diff;
            if (pollTimer < 1000)
                return;

            uint32 elapsed = pollTimer;
            pollTimer = 0;

            uint32 total = 0;
            uint32 onDeck = 0;

            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (!p || !p->isAlive() || p->isGameMaster())
                    continue;

                ++total;
                if (me->GetDistance(p) < float(DECK_RADIUS))
                    ++onDeck;
            }

            if (!onDeck)
            {
                gatherTimer = 0;
                return;
            }

            gatherTimer += elapsed;

            if ((onDeck >= total && gatherTimer >= AUTO_START_ALL_ON_DECK) || gatherTimer >= AUTO_START_TIMEOUT)
                StartEncounter();
        }

        bool DrakesAlive()
        {
            for (std::vector<uint64>::iterator itr = drakeGuids.begin(); itr != drakeGuids.end(); ++itr)
                if (Creature* c = Unit::GetCreature(*me, *itr))
                    if (c->isAlive())
                        return true;

            return false;
        }

        void SpawnWave()
        {
            WaveSpawn const* wave = (wavesSpawned % 2) ? WaveB : WaveA;
            for (uint8 i = 0; i < 3; ++i)
            {
                if (Creature* add = me->SummonCreature(wave[i].entry, wave[i].x, wave[i].y, wave[i].z, wave[i].o,
                    TEMPSUMMON_CORPSE_DESPAWN, 600000))
                {
                    waveGuids.push_back(add->GetGUID());
                    add->SetInCombatWithZone();
                    BHLog::Write("EVENT  wave %u: spawned add entry %u", uint32(wavesSpawned), add->GetEntry());
                }
            }
            // 2 Twilight Assault Drakes per wave (6 in total) - killing them ends phase 1
            for (uint8 i = 0; i < DRAKES_PER_WAVE; ++i)
            {
                float const* pos = DrakePos[(wavesSpawned + i) % 2];
                if (Creature* drake = me->SummonCreature(NPC_TWILIGHT_ASSAULT_DRAKE_ENTRY, pos[0] + frand(-4.0f, 4.0f), pos[1], pos[2], pos[3],
                    TEMPSUMMON_MANUAL_DESPAWN))
                {
                    drake->setFaction(14);
                    drake->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
                    drake->SetReactState(REACT_PASSIVE);
                    drake->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_DISABLE_MOVE);
                    drake->SetCanFly(true);
                    drake->SetHover(true);
                    drakeGuids.push_back(drake->GetGUID());
                }
            }
            ++wavesSpawned;
        }

        bool WaveAlive()
        {
            for (std::list<uint64>::iterator itr = waveGuids.begin(); itr != waveGuids.end(); ++itr)
                if (Creature* add = Unit::GetCreature(*me, *itr))
                    if (add->isAlive())
                        return true;
            return false;
        }

        bool AnyPlayerAlive()
        {
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    if (p->isAlive() && !p->isGameMaster())
                        return true;
            return false;
        }

        void StartPhase2()
        {
            phase2 = true;
            me->MonsterYell("Looks like I'm doing this myself. Good!", LANG_UNIVERSAL, 0);

            // phase 1 mechanics end here (the ship's hull stays where it is)
            events.CancelEvent(EVENT_BARRAGE);
            events.CancelEvent(EVENT_ONSLAUGHT);
            events.CancelEvent(EVENT_SAPPER);
            pending.clear();
            zones.clear();
            for (std::vector<uint64>::iterator itr = sapperGuids.begin(); itr != sapperGuids.end(); ++itr)
                if (Creature* c = Unit::GetCreature(*me, *itr))
                    c->DespawnOrUnsummon();
            sapperGuids.clear();
            DismountBlackhorn();
            ActivateGoriona();

            // hostile + attackable
            me->setFaction(14);
            me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
            me->SetReactState(REACT_AGGRESSIVE);
            me->SetInCombatWithZone();

            if (Player* target = me->FindNearestPlayer(150.0f))
                AttackStart(target);

            // do not rely on the core calling EnterCombat() for this
            EngagePhase2();
        }

        void EngagePhase2()
        {
            if (!phase2 || engaged)
                return;

            engaged = true;
            events.ScheduleEvent(EVENT_PHASE_2, 1);
            DoCast(me, SPELL_VENGEANCE);
            _EnterCombat();
        }

        void EnterCombat(Unit* /*who*/)
        {
            EngagePhase2();
        }

        void UpdateAI(uint32 const diff)
        {
            if (!started)
            {
                if (BLACKHORN_AUTO_START)
                    CheckAutoStart(diff);
                return;
            }

            BHLog::Poll(me, diff);

            if (shockLock)
            {
                shockTimer += diff;
                me->SetUInt64Value(UNIT_FIELD_TARGET, 0);   // the client must not turn the boss to anybody
                if ((shockTimer >= 600 && !me->HasUnitState(UNIT_STATE_CASTING)) || shockTimer >= 8000)
                {
                    me->ClearUnitState(UNIT_STATE_ROTATING);
                    shockLock = false;
                    if (Unit* v = me->GetVictim())
                        me->SetUInt64Value(UNIT_FIELD_TARGET, v->GetGUID());
                }
            }

            events.Update(diff);

            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    // ---- phase 1 ----
                    case EVENT_CHECK_WIPE:
                        if (!AnyPlayerAlive())
                        {
                            events.Reset();
                            instance->SetBossState(BOSS_WARMASTER, FAIL);
                            Reset();                // gossip on Swayze is available again
                            return;
                        }
                        events.ScheduleEvent(EVENT_CHECK_WIPE, 2000);
                        break;
                    case EVENT_NEXT_WAVE:
                        SpawnWave();
                        events.ScheduleEvent(EVENT_WAVE_CHECK, 3000);
                        break;
                    case EVENT_WAVE_CHECK:
                        if (WaveAlive())
                            events.ScheduleEvent(EVENT_WAVE_CHECK, 2000);
                        else if (wavesSpawned < WAVE_COUNT)
                            events.ScheduleEvent(EVENT_NEXT_WAVE, WAVE_DELAY);
                        else if (DrakesAlive())
                        {
                            // all 6 Twilight Assault Drakes must be dead before Blackhorn drops
                            events.ScheduleEvent(EVENT_WAVE_CHECK, 2000);
                        }
                        else
                            StartPhase2();
                        break;

                    case EVENT_BARRAGE:
                        if (!phase2)
                        {
                            if (DrakesAlive())
                                QueueBlast(0);
                            events.ScheduleEvent(EVENT_BARRAGE, 9000);
                        }
                        break;
                    case EVENT_ONSLAUGHT:
                        if (!phase2)
                        {
                            QueueBlast(1);
                            events.ScheduleEvent(EVENT_ONSLAUGHT, 35000);
                        }
                        break;
                    case EVENT_SAPPER:
                        if (!phase2)
                        {
                            SpawnSapper();
                            if (sappersSpawned < 3)
                                events.ScheduleEvent(EVENT_SAPPER, 60000);
                        }
                        break;
                    case EVENT_TICK:
                        TickDeck();
                        events.ScheduleEvent(EVENT_TICK, 1000);
                        break;
                    case EVENT_MOUNT:
                        MountBlackhorn();
                        break;
                    case EVENT_RIDE:
                        if (mounted && gorionaGuid)
                        {
                            if (Creature* g = Unit::GetCreature(*me, gorionaGuid))
                                me->GetMotionMaster()->MovePoint(1, g->GetPositionX(), g->GetPositionY(), g->GetPositionZ() + 4.0f, false);
                            events.ScheduleEvent(EVENT_RIDE, 450);
                        }
                        break;
                    case EVENT_ORBIT:
                        if (gorionaGuid && !gorionaGone)
                        {
                            if (Creature* g = Unit::GetCreature(*me, gorionaGuid))
                            {
                                float a = orbitIdx * (BH_PI / 4.0f);
                                orbitIdx = (orbitIdx + 1) % 8;
                                g->GetMotionMaster()->MovePoint(2, DeckCenterX + ORBIT_RADIUS * cos(a),
                                    DeckCenterY + ORBIT_RADIUS * sin(a), ORBIT_Z, false);
                                events.ScheduleEvent(EVENT_ORBIT, ORBIT_STEP);
                            }
                        }
                        break;
                    case EVENT_FLAMES:
                        if (phase2 && gorionaGuid && !gorionaGone && !gorionaLanded)
                        {
                            CastFlames();
                            events.ScheduleEvent(EVENT_FLAMES, 8000);
                        }
                        break;
                    case EVENT_BREATH:
                        if (phase2 && gorionaGuid && gorionaLanded && !gorionaGone)
                        {
                            if (Creature* g = Unit::GetCreature(*me, gorionaGuid))
                            {
                                Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                                for (Map::PlayerList::const_iterator pit = pl.begin(); pit != pl.end(); ++pit)
                                    if (Player* p = pit->getSource())
                                        if (p->isAlive() && !p->isGameMaster() && g->GetDistance2d(p) <= 40.0f &&
                                            InCone(g, p, BH_PI / 6.0f))
                                            HurtPlayer(p, urand(95000, 105000), SPELL_SCHOOL_MASK_SHADOW);
                            }
                            events.ScheduleEvent(EVENT_BREATH, 18000);
                        }
                        break;

                    // ---- phase 2 ----
                    case EVENT_PHASE_2:
                        events.ScheduleEvent(EVENT_ATTACK_PHASE2_1, urand(2500, 3500));
                        events.ScheduleEvent(EVENT_ATTACK_PHASE2_2, urand(5500, 15000));
                        // Disrupting Roar: raid-wide, cast every ~20 seconds
                        events.ScheduleEvent(EVENT_ATTACK_PHASE2_3, urand(12000, 16000));
                        break;
                    case EVENT_ATTACK_PHASE2_1:
                        DoCastVictim(SPELL_DEVASTATE, true);
                        events.ScheduleEvent(EVENT_ATTACK_PHASE2_1, urand(9500, 14000));
                        break;
                    case EVENT_ATTACK_PHASE2_2:
                        CastShockwave();
                        events.ScheduleEvent(EVENT_ATTACK_PHASE2_2, urand(16000, 30000));
                        break;
                    case EVENT_ATTACK_PHASE2_3:
                        DoCastVictim(SPELL_DISRUPTING_ROAR);
                        events.ScheduleEvent(EVENT_ATTACK_PHASE2_3, urand(19000, 21000));
                        break;
                    default:
                        break;
                }
            }

            if (!phase2)
                return;

            if (!UpdateVictim() || me->HasUnitState(UNIT_STATE_CASTING))
                return;

            DoMeleeAttackIfReady();
        }

        void JustDied(Unit* killer)
        {
            BHLog::End("Blackhorn killed");
            events.Reset();
            DespawnWave();
            me->MonsterYell("Well... done, heh. But I wonder if you're good enough... to best him.", LANG_UNIVERSAL, 0);
            instance->SetBossState(BOSS_WARMASTER, DONE);
            instance->SaveToDB();
            CleanupFight();
            _JustDied();    // despawns the summon list, so the portal is created after it
            // portal back to Wyrmrest Summit (kept from the old script); Swayze now offers the jump to the Spine
            // permanent (was: gone after 5 minutes) - the portal stays until the instance is reset
            if (!me->FindNearestCreature(NPC_PORTAL_WYRMREST_SUMMIT, 15.0f, true))
                me->SummonCreature(NPC_PORTAL_WYRMREST_SUMMIT, 13405.485f, -12131.544f, 150.971f, 6.213f,
                    TEMPSUMMON_MANUAL_DESPAWN);

            // tell the raid how to continue: Swayze's gossip jumps the whole group onto Deathwing's back
            me->MonsterTextEmote("Blackhorn is down! Talk to Sky Captain Swayze on the deck to jump onto Deathwing's back (Spine of Deathwing).", 0, true);
        }
    };
};

// Goriona and the Twilight Assault Drakes (creature_template.ScriptName = npc_blackhorn_hover).
// They are scenery targets of the fight: with the default AI a passive creature that gets hit
// evades at once and refills its health. Here they never evade; Goriona only fights once she has landed.
class npc_blackhorn_hover : public CreatureScript
{
public:
    npc_blackhorn_hover() : CreatureScript("npc_blackhorn_hover") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return GetDragonSoulAI<npc_blackhorn_hoverAI>(creature);
    }

    struct npc_blackhorn_hoverAI : public ScriptedAI
    {
        npc_blackhorn_hoverAI(Creature* creature) : ScriptedAI(creature), landed(false) { }

        bool landed;

        void Reset() { landed = false; }

        void EnterEvadeMode() { }

        void DoAction(const int32 action)
        {
            if (action == 1)
                landed = true;
        }

        void DamageTaken(Unit* attacker, uint32& /*damage*/)
        {
            if (!attacker)
                return;
            me->SetInCombatWith(attacker);
            attacker->SetInCombatWith(me);
        }

        void JustDied(Unit* /*killer*/)
        {
            me->DespawnOrUnsummon(8000);
        }

        // Twilight Flames (108051) summons a fire NPC that never went away: after a few minutes the whole ship
        // was full of them. They live 15 s now (the fire patch damage of the script lasts as long).
        void JustSummoned(Creature* summon)
        {
            if (summon)
                summon->DespawnOrUnsummon(15000);
        }

        void UpdateAI(uint32 const /*diff*/)
        {
            if (!landed)
                return;

            if (!UpdateVictim())
                return;

            DoMeleeAttackIfReady();
        }
    };
};

void AddSC_boss_warmaster_blackhorn()
{
    new boss_warmaster_blackhorn();
    new npc_blackhorn_hover();
    new BHDamageLog();
}
