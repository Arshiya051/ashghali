/*
 * PlayerBots (Cataclysm 4.3.4) - boss knowledge tables.
 * GPL v2+, see PlayerBotMgr.h
 */

#include "BossTactics.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Log.h"
#include "Config.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

#include "BossData.inc"
#include "BossRules.inc"

namespace
{
    std::vector<BossTactic*>    s_tactics;
    std::map<std::string, BossTactic*> s_byName;
    bool                        s_loaded = false;

    std::string Lower(std::string s)
    {
        for (size_t i = 0; i < s.size(); ++i)
            if (s[i] >= 'A' && s[i] <= 'Z')
                s[i] = char(s[i] - 'A' + 'a');
        return s;
    }

    std::string Trim(std::string const& s)
    {
        size_t b = s.find_first_not_of(" \t");
        if (b == std::string::npos)
            return "";
        size_t e = s.find_last_not_of(" \t");
        return s.substr(b, e - b + 1);
    }

    void Split(char const* text, std::vector<std::string>& out)
    {
        if (!text)
            return;
        std::string cur;
        for (char const* p = text; ; ++p)
        {
            if (*p == ',' || *p == '\0')
            {
                std::string t = Trim(cur);
                if (!t.empty())
                    out.push_back(t);
                cur.clear();
                if (*p == '\0')
                    break;
            }
            else
                cur += *p;
        }
    }

    // "Impale x2" -> name "Impale", count 2 (count 0 when absent)
    std::string SplitCount(std::string const& in, uint32& count)
    {
        count = 0;
        size_t pos = in.rfind(" x");
        if (pos != std::string::npos && pos + 2 < in.size())
        {
            bool digits = true;
            for (size_t i = pos + 2; i < in.size(); ++i)
                if (in[i] < '0' || in[i] > '9')
                    digits = false;
            if (digits)
            {
                count = uint32(atoi(in.c_str() + pos + 2));
                return in.substr(0, pos);
            }
        }
        return in;
    }
}


namespace
{
    std::vector<BossRule*> s_rules;

    struct RuleSpells
    {
        std::vector<std::string> bossAura, bossCast, selfAura, allyAura;
    };

    void SplitBy(std::string const& text, char sep, std::vector<std::string>& out)
    {
        std::string cur;
        for (size_t i = 0; i <= text.size(); ++i)
        {
            if (i == text.size() || text[i] == sep)
            {
                std::string t = Trim(cur);
                if (!t.empty())
                    out.push_back(t);
                cur.clear();
            }
            else
                cur += text[i];
        }
    }

    void SplitList(std::string const& text, std::vector<std::string>& out)
    {
        SplitBy(text, ',', out);
    }

    // "names # when # do # roles # text"
    bool ParseRule(std::string const& line, BossRule& r, RuleSpells& sp)
    {
        std::vector<std::string> parts;
        {
            std::string cur;
            for (size_t i = 0; i <= line.size(); ++i)
            {
                if (i == line.size() || line[i] == '#')
                {
                    parts.push_back(Trim(cur));
                    cur.clear();
                }
                else
                    cur += line[i];
            }
        }
        if (parts.size() < 3 || parts[0].empty())
            return false;

        std::vector<std::string> names;
        SplitList(parts[0], names);
        for (size_t i = 0; i < names.size(); ++i)
            r.names.push_back(Lower(names[i]));

        std::vector<std::string> items;
        SplitBy(parts[1], ';', items);
        for (size_t i = 0; i < items.size(); ++i)
        {
            std::string const& it = items[i];
            if (it.compare(0, 3, "hp<") == 0)
                r.hpMax = float(atof(it.c_str() + 3));
            else if (it.compare(0, 3, "hp>") == 0)
                r.hpMin = float(atof(it.c_str() + 3));
            else
            {
                size_t eq = it.find('=');
                if (eq == std::string::npos)
                    continue;
                std::string key = Lower(Trim(it.substr(0, eq))), val = Trim(it.substr(eq + 1));
                std::vector<std::string> list;
                SplitList(val, list);
                if (key == "bossaura") sp.bossAura = list;
                else if (key == "bosscast") sp.bossCast = list;
                else if (key == "selfaura") sp.selfAura = list;
                else if (key == "allyaura") sp.allyAura = list;
                else if (key == "add") for (size_t k = 0; k < list.size(); ++k) r.addAlive.push_back(Lower(list[k]));
                else if (key == "noadd") for (size_t k = 0; k < list.size(); ++k) r.addGone.push_back(Lower(list[k]));
            }
        }

        items.clear();
        SplitBy(parts[2], ';', items);
        for (size_t i = 0; i < items.size(); ++i)
        {
            std::string const& it = items[i];
            size_t eq = it.find('=');
            std::string key = Lower(Trim(eq == std::string::npos ? it : it.substr(0, eq)));
            std::string val = eq == std::string::npos ? "" : Trim(it.substr(eq + 1));
            if (key == "away") r.away = float(atof(val.c_str()));
            else if (key == "hide") r.hide = true;
            else if (key == "noattack") r.noAttack = true;
            else if (key == "spread") r.spread = float(atof(val.c_str()));
            else if (key == "stack") r.stack = true;
            else if (key == "raid") r.raid = true;
            else if (key == "kill")
            {
                std::vector<std::string> list;
                SplitList(val, list);
                for (size_t k = 0; k < list.size(); ++k)
                    r.kill.push_back(Lower(list[k]));
            }
        }

        if (parts.size() > 3 && !parts[3].empty() && parts[3] != "*")
        {
            r.roles = 0;
            for (size_t i = 0; i < parts[3].size(); ++i)
                switch (parts[3][i])
                {
                    case 'T': case 't': r.roles |= RR_TANK; break;
                    case 'H': case 'h': r.roles |= RR_HEALER; break;
                    case 'M': case 'm': r.roles |= RR_MELEE; break;
                    case 'R': case 'r': r.roles |= RR_RANGED; break;
                    case 'D': case 'd': r.roles |= RR_MELEE | RR_RANGED; break;
                    default: break;
                }
        }
        if (parts.size() > 4)
            r.text = parts[4];
        return true;
    }

    void LoadRules()
    {
        std::vector<std::string> lines;
        for (char const* const* p = s_bossRules; *p; ++p)
            lines.push_back(*p);
        // extra rules from a text file, one rule per line in the same format
        std::string path = ConfigMgr::GetStringDefault("PlayerBots.BossRulesFile", "playerbot_rules.txt");
        if (FILE* f = fopen(path.c_str(), "r"))
        {
            char buf[2048];
            uint32 n = 0;
            while (fgets(buf, sizeof(buf), f))
            {
                std::string l = Trim(buf);
                if (l.empty() || l[0] == '/' || l[0] == ';')
                    continue;
                lines.push_back(l);
                ++n;
            }
            fclose(f);
            sLog->outInfo(LOG_FILTER_GENERAL, "PlayerBots: read %u boss rules from %s", n, path.c_str());
        }

        std::vector<RuleSpells> spells;
        std::map<std::string, std::set<uint32> > resolve;
        for (size_t i = 0; i < lines.size(); ++i)
        {
            BossRule* r = new BossRule();
            RuleSpells sp;
            if (!ParseRule(lines[i], *r, sp))
            {
                sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: bad boss rule: %s", lines[i].c_str());
                delete r;
                continue;
            }
            std::vector<std::string>* const all[4] = { &sp.bossAura, &sp.bossCast, &sp.selfAura, &sp.allyAura };
            for (int k = 0; k < 4; ++k)
                for (size_t j = 0; j < all[k]->size(); ++j)
                    resolve[Lower((*all[k])[j])];
            s_rules.push_back(r);
            spells.push_back(sp);
        }
        for (uint32 id = 0; id < sSpellMgr->GetSpellInfoStoreSize(); ++id)
        {
            SpellInfo const* si = sSpellMgr->GetSpellInfo(id);
            if (!si || !si->SpellName)
                continue;
            std::map<std::string, std::set<uint32> >::iterator itr = resolve.find(Lower(si->SpellName));
            if (itr != resolve.end())
                itr->second.insert(id);
        }
        uint32 missing = 0;
        for (size_t i = 0; i < s_rules.size(); ++i)
        {
            BossRule* r = s_rules[i];
            RuleSpells& sp = spells[i];
            std::vector<std::string>* const all[4] = { &sp.bossAura, &sp.bossCast, &sp.selfAura, &sp.allyAura };
            std::set<uint32>* const sets[4] = { &r->bossAura, &r->bossCast, &r->selfAura, &r->allyAura };
            for (int k = 0; k < 4; ++k)
                for (size_t j = 0; j < all[k]->size(); ++j)
                {
                    std::set<uint32> const& ids = resolve[Lower((*all[k])[j])];
                    if (ids.empty())
                    {
                        ++missing;
                        sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: boss rule '%s': spell '%s' not found in Spell.dbc", r->names.empty() ? "?" : r->names[0].c_str(), (*all[k])[j].c_str());
                    }
                    sets[k]->insert(ids.begin(), ids.end());
                }
        }
        sLog->outInfo(LOG_FILTER_GENERAL, "PlayerBots: loaded %u boss phase rules (%u unresolved spell names)", uint32(s_rules.size()), missing);
    }
}

namespace BossTactics
{

namespace
{
    struct DefS
    {
        std::string names, instance, avoid, interrupt, dispel, nodispel, runout, stack, swap, kill, ignore, raiddmg, spread, burn, note;
    };

    void SetField(DefS& d, std::string const& key, std::string const& value)
    {
        if (key == "avoid") d.avoid = value;
        else if (key == "interrupt") d.interrupt = value;
        else if (key == "dispel") d.dispel = value;
        else if (key == "nodispel") d.nodispel = value;
        else if (key == "runout") d.runout = value;
        else if (key == "stack") d.stack = value;
        else if (key == "swap") d.swap = value;
        else if (key == "kill") d.kill = value;
        else if (key == "ignore") d.ignore = value;
        else if (key == "raiddmg") d.raiddmg = value;
        else if (key == "spread") d.spread = value;
        else if (key == "burn") d.burn = value;
        else if (key == "note") d.note = value;
    }

    // extra encounters from a text file (same format as bosses.txt); later entries override built in ones by name
    void LoadFile(char const* path, std::vector<DefS>& defs)
    {
        FILE* f = fopen(path, "r");
        if (!f)
            return;
        char line[2048];
        uint32 added = 0;
        while (fgets(line, sizeof(line), f))
        {
            std::string l = Trim(line);
            if (l.empty() || l[0] == '#')
                continue;
            if (l.compare(0, 5, "BOSS ") == 0)
            {
                DefS d;
                std::string rest = l.substr(5);
                size_t bar = rest.find('|');
                d.names = Trim(bar == std::string::npos ? rest : rest.substr(0, bar));
                d.instance = bar == std::string::npos ? "" : Trim(rest.substr(bar + 1));
                defs.push_back(d);
                ++added;
                continue;
            }
            size_t colon = l.find(':');
            if (colon == std::string::npos || defs.empty())
                continue;
            SetField(defs.back(), Trim(l.substr(0, colon)), Trim(l.substr(colon + 1)));
        }
        fclose(f);
        sLog->outInfo(LOG_FILTER_GENERAL, "PlayerBots: read %u encounters from %s", added, path);
    }
}

void Load()
{
    if (s_loaded)
        return;
    s_loaded = true;

    std::vector<DefS> defs;
    for (BossDef const* b = s_bossDefs; b->names; ++b)
    {
        DefS d;
        d.names = b->names; d.instance = b->instance; d.avoid = b->avoid; d.interrupt = b->interrupt; d.dispel = b->dispel;
        d.nodispel = b->nodispel; d.runout = b->runout; d.stack = b->stack; d.swap = b->swap; d.kill = b->kill;
        d.ignore = b->ignore; d.raiddmg = b->raiddmg; d.spread = b->spread; d.burn = b->burn; d.note = b->note;
        defs.push_back(d);
    }
    LoadFile(ConfigMgr::GetStringDefault("PlayerBots.BossTacticsFile", "playerbot_bosses.txt").c_str(), defs);

    // 1. build the entries, remember every spell name that has to be resolved
    std::map<std::string, std::set<uint32> > resolve;        // lower case spell name -> ids
    for (size_t di = 0; di < defs.size(); ++di)
    {
        DefS const& d = defs[di];
        BossTactic* t = new BossTactic();
        t->names = d.names;
        t->instance = d.instance;
        t->note = d.note;
        t->spread = d.spread.empty() ? 0.0f : float(atof(d.spread.c_str()));
        t->burn = d.burn.empty() ? 0 : uint32(atoi(d.burn.c_str()));

        t->nameList.push_back(Lower(t->names));
        std::vector<std::string> tokens;
        Split(d.names.c_str(), tokens);
        for (size_t i = 0; i < tokens.size(); ++i)
            t->nameList.push_back(Lower(tokens[i]));

        std::vector<std::string> tmp;
        Split(d.kill.c_str(), tmp);
        for (size_t i = 0; i < tmp.size(); ++i)
            t->kill.push_back(Lower(tmp[i]));
        tmp.clear();
        Split(d.ignore.c_str(), tmp);
        for (size_t i = 0; i < tmp.size(); ++i)
            t->ignore.push_back(Lower(tmp[i]));

        std::string const* lists[7] = { &d.avoid, &d.interrupt, &d.dispel, &d.nodispel, &d.runout, &d.stack, &d.raiddmg };
        for (int l = 0; l < 7; ++l)
        {
            std::vector<std::string> names;
            Split(lists[l]->c_str(), names);
            for (size_t i = 0; i < names.size(); ++i)
                resolve[Lower(names[i])];
        }
        std::vector<std::string> swapNames;
        Split(d.swap.c_str(), swapNames);
        for (size_t i = 0; i < swapNames.size(); ++i)
        {
            uint32 c;
            resolve[Lower(SplitCount(swapNames[i], c))];
        }
        s_tactics.push_back(t);
    }

    // 2. one pass over all spells
    for (uint32 id = 0; id < sSpellMgr->GetSpellInfoStoreSize(); ++id)
    {
        SpellInfo const* si = sSpellMgr->GetSpellInfo(id);
        if (!si || !si->SpellName)
            continue;
        std::map<std::string, std::set<uint32> >::iterator itr = resolve.find(Lower(si->SpellName));
        if (itr != resolve.end())
            itr->second.insert(id);
    }

    // 3. fill the sets (a name that appears twice: the LAST entry wins)
    uint32 missing = 0;
    for (size_t di = 0; di < defs.size(); ++di)
    {
        DefS const& d = defs[di];
        BossTactic* t = s_tactics[di];
        std::string const* lists[7] = { &d.avoid, &d.interrupt, &d.dispel, &d.nodispel, &d.runout, &d.stack, &d.raiddmg };
        std::set<uint32>* const sets[7] = { &t->avoid, &t->interrupt, &t->dispel, &t->nodispel, &t->runout, &t->stack, &t->raiddmg };
        for (int l = 0; l < 7; ++l)
        {
            std::vector<std::string> names;
            Split(lists[l]->c_str(), names);
            for (size_t i = 0; i < names.size(); ++i)
            {
                std::set<uint32> const& ids = resolve[Lower(names[i])];
                if (ids.empty())
                {
                    ++missing;
                    sLog->outError(LOG_FILTER_GENERAL, "PlayerBots: boss '%s': spell '%s' not found in Spell.dbc", d.names.c_str(), names[i].c_str());
                }
                sets[l]->insert(ids.begin(), ids.end());
            }
        }
        std::vector<std::string> swapNames;
        Split(d.swap.c_str(), swapNames);
        for (size_t i = 0; i < swapNames.size(); ++i)
        {
            uint32 count;
            std::string n = SplitCount(swapNames[i], count);
            BossTactic::Swap sw;
            sw.stacks = count ? count : 3;
            std::set<uint32> const& ids = resolve[Lower(n)];
            sw.auras.insert(ids.begin(), ids.end());
            if (ids.empty())
                ++missing;
            else
                t->swaps.push_back(sw);
        }

        for (size_t i = 0; i < t->nameList.size(); ++i)
            s_byName[t->nameList[i]] = t;           // later entries (the text file) override
    }

    LoadRules();
    sLog->outInfo(LOG_FILTER_GENERAL, "PlayerBots: loaded tactics for %u encounters (%u unresolved spell names)", uint32(s_tactics.size()), missing);
}

void FindRules(Unit const* boss, std::vector<BossRule const*>& out)
{
    out.clear();
    if (!boss || boss->GetTypeId() != TYPEID_UNIT || s_rules.empty())
        return;
    std::string n = Lower(boss->GetName());
    for (size_t i = 0; i < s_rules.size(); ++i)
        for (size_t k = 0; k < s_rules[i]->names.size(); ++k)
            if (s_rules[i]->names[k] == n)
            {
                out.push_back(s_rules[i]);
                break;
            }
}

uint32 RuleCount()
{
    return uint32(s_rules.size());
}

BossTactic const* Find(Unit const* unit)
{
    if (!unit || unit->GetTypeId() != TYPEID_UNIT)
        return NULL;
    std::map<std::string, BossTactic*>::const_iterator itr = s_byName.find(Lower(unit->GetName()));
    return itr != s_byName.end() ? itr->second : NULL;
}

bool IsBossLike(Unit const* unit)
{
    if (!unit || unit->GetTypeId() != TYPEID_UNIT)
        return false;
    if (Find(unit))
        return true;
    Creature const* c = unit->ToCreature();
    CreatureTemplate const* ct = c->GetCreatureTemplate();
    if (!ct)
        return false;
    return c->IsDungeonBoss() || c->isWorldBoss() || (ct->type_flags & CREATURE_TYPEFLAGS_BOSS) != 0;
}

int KillPriority(BossTactic const* tactic, Unit const* unit)
{
    if (!tactic || !unit)
        return -1;
    std::string n = Lower(unit->GetName());
    for (size_t i = 0; i < tactic->kill.size(); ++i)
        if (tactic->kill[i] == n)
            return int(i);
    return -1;
}

bool IsIgnored(BossTactic const* tactic, Unit const* unit)
{
    if (!tactic || !unit)
        return false;
    std::string n = Lower(unit->GetName());
    for (size_t i = 0; i < tactic->ignore.size(); ++i)
        if (tactic->ignore[i] == n)
            return true;
    return false;
}

BossTactic const* FindByName(std::string const& name)
{
    std::string n = Lower(name);
    std::map<std::string, BossTactic*>::const_iterator itr = s_byName.find(n);
    if (itr != s_byName.end())
        return itr->second;
    for (size_t i = 0; i < s_tactics.size(); ++i)
        if (Lower(s_tactics[i]->names).find(n) != std::string::npos)
            return s_tactics[i];
    return NULL;
}

uint32 Count()
{
    return uint32(s_tactics.size());
}

static void AddSpellList(std::vector<std::string>& lines, char const* label, std::set<uint32> const& ids)
{
    if (ids.empty())
        return;
    // print every distinct spell name once
    std::set<std::string> seen;
    std::string text;
    for (std::set<uint32>::const_iterator itr = ids.begin(); itr != ids.end(); ++itr)
    {
        SpellInfo const* si = sSpellMgr->GetSpellInfo(*itr);
        if (!si || !si->SpellName || seen.count(si->SpellName))
            continue;
        seen.insert(si->SpellName);
        if (!text.empty())
            text += ", ";
        text += si->SpellName;
    }
    lines.push_back(std::string(label) + text);
}

void Describe(BossTactic const* t, std::vector<std::string>& lines)
{
    if (!t)
        return;
    lines.push_back(t->names + " (" + t->instance + ")");
    if (!t->note.empty())
        lines.push_back("tactic: " + t->note);
    AddSpellList(lines, "move out of: ", t->avoid);
    AddSpellList(lines, "interrupt: ", t->interrupt);
    AddSpellList(lines, "dispel: ", t->dispel);
    AddSpellList(lines, "run away from the group when you have: ", t->runout);
    AddSpellList(lines, "raid damage (healer cooldowns): ", t->raiddmg);
    if (!t->kill.empty())
    {
        std::string s;
        for (size_t i = 0; i < t->kill.size(); ++i)
            s += (i ? ", " : "") + t->kill[i];
        lines.push_back("kill first: " + s);
    }
    if (!t->swaps.empty())
        lines.push_back("tank swap on stacking debuffs: yes");
}

} // namespace BossTactics
