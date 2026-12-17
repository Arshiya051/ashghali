/*
 * PlayerBots (Cataclysm 4.3.4) - class rotations (spell ids of client 4.3.4.15595).
 * GPL v2+, see PlayerBotMgr.h
 *
 * Spec index = order in the talent frame:
 *   Warrior  0 Arms      1 Fury       2 Protection
 *   Paladin  0 Holy      1 Protection 2 Retribution
 *   Hunter   0 BeastM.   1 Marksman.  2 Survival
 *   Rogue    0 Assassin. 1 Combat     2 Subtlety
 *   Priest   0 Discipl.  1 Holy       2 Shadow
 *   DK       0 Blood     1 Frost      2 Unholy
 *   Shaman   0 Elemental 1 Enhanc.    2 Restoration
 *   Mage     0 Arcane    1 Fire       2 Frost
 *   Warlock  0 Afflict.  1 Demonol.   2 Destruct.
 *   Druid    0 Balance   1 Feral      2 Restoration
 */

#include "BotClassData.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Log.h"
#include <map>

namespace BotClassData
{

static Action& Push(ActionList& list, Action const& a)
{
    list.push_back(a);
    return list.back();
}
#define ADD(list, ...) Push((list), Action(__VA_ARGS__))

// ---------------------------------------------------------------------------------------------------------
// WARRIOR
// ---------------------------------------------------------------------------------------------------------
static void BuildWarrior(uint8 spec, BotRole role, Rotation& r)
{
    r.melee = true; r.idealRange = 0.0f;
    bool tank = (role == BOT_ROLE_TANK) || spec == 2;

    // buffs / stance
    if (tank)
    {
        ADD(r.buffs, 71, AK_STANCE).Aura(71);                                   // Defensive Stance
        ADD(r.buffs, 469, AK_SELF_BUFF).Aura(469);                              // Commanding Shout
    }
    else
    {
        if (spec == 1)
            ADD(r.buffs, 2458, AK_STANCE).Aura(2458);                           // Berserker Stance
        else
            ADD(r.buffs, 2457, AK_STANCE).Aura(2457);                           // Battle Stance
        ADD(r.buffs, 6673, AK_SELF_BUFF).Aura(6673);                            // Battle Shout
    }

    // support
    ADD(r.support, 6552, AK_INTERRUPT, AF_MELEE | AF_IGNORE_GCD);               // Pummel
    if (tank)
    {
        ADD(r.support, 355, AK_TAUNT, AF_IGNORE_GCD);                           // Taunt
        ADD(r.support, 871, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 25);   // Shield Wall
        ADD(r.support, 12975, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 35); // Last Stand
        ADD(r.support, 2565, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 85);   // Shield Block
        ADD(r.support, 1161, AK_PBAOE, AF_COMBAT | AF_IGNORE_GCD).Targets(3).Interval(180000); // Challenging Shout (adds everywhere)
        ADD(r.support, 23920, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Interval(25000);       // Spell Reflection (casters)
    }
    else
    {
        ADD(r.support, 55694, AK_SELF_HEAL, AF_COMBAT).SelfHp(0, 40);           // Enraged Regeneration
        ADD(r.support, 18499, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Power(0, 40); // Berserker Rage
        ADD(r.support, 34428, AK_DAMAGE, AF_COMBAT | AF_MELEE).NeedSelfAura(32216); // Victory Rush
    }

    // combat
    if (tank)
    {
        ADD(r.combat, 100, AK_DAMAGE, AF_OOC).MinDist(9);                       // Charge
        ADD(r.combat, 57755, AK_DAMAGE).MinDist(12);                            // Heroic Throw
        ADD(r.combat, 1160, AK_PBAOE, AF_COMBAT).Aura(1160).Targets(2).Interval(15000); // Demoralizing Shout
        ADD(r.combat, 6343, AK_PBAOE, AF_COMBAT | AF_MELEE).Aura(6343).Targets(1).Interval(12000); // Thunder Clap
        ADD(r.combat, 23922, AK_DAMAGE, AF_MELEE);                              // Shield Slam
        ADD(r.combat, 6572, AK_DAMAGE, AF_MELEE);                               // Revenge
        ADD(r.combat, 46968, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(2);        // Shockwave
        ADD(r.combat, 845, AK_AOE_DAMAGE, AF_MELEE).Targets(2).Power(50, 100);  // Cleave
        ADD(r.combat, 7386, AK_DEBUFF, AF_MELEE).Aura(58567).Interval(6000);    // Sunder Armor
        ADD(r.combat, 20243, AK_DAMAGE, AF_MELEE);                              // Devastate
        ADD(r.combat, 78, AK_DAMAGE, AF_MELEE).Power(60, 100);                  // Heroic Strike
    }
    else if (spec == 1)         // Fury
    {
        ADD(r.combat, 100, AK_DAMAGE, AF_OOC).MinDist(9);                       // Charge
        ADD(r.combat, 20252, AK_DAMAGE, AF_COMBAT).MinDist(10);                 // Intercept
        ADD(r.combat, 1719, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD); // Recklessness
        ADD(r.combat, 12292, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);// Death Wish
        ADD(r.combat, 5308, AK_DAMAGE, AF_MELEE).TargetHp(0, 20);               // Execute
        ADD(r.combat, 23881, AK_DAMAGE, AF_MELEE);                              // Bloodthirst
        ADD(r.combat, 85288, AK_DAMAGE, AF_MELEE);                              // Raging Blow
        ADD(r.combat, 1680, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(1);         // Whirlwind
        ADD(r.combat, 845, AK_AOE_DAMAGE, AF_MELEE).Targets(3).Power(50, 100);  // Cleave
        ADD(r.combat, 1464, AK_DAMAGE, AF_MELEE).Power(30, 100);                // Slam
        ADD(r.combat, 78, AK_DAMAGE, AF_MELEE).Power(60, 100);                  // Heroic Strike
        ADD(r.combat, 57755, AK_DAMAGE).MinDist(12);                            // Heroic Throw
    }
    else                         // Arms
    {
        ADD(r.combat, 100, AK_DAMAGE, AF_OOC).MinDist(9);                       // Charge
        ADD(r.combat, 1719, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD); // Recklessness
        ADD(r.combat, 46924, AK_PBAOE, AF_COMBAT | AF_MELEE | AF_ELITE).Targets(3); // Bladestorm
        ADD(r.combat, 772, AK_DEBUFF, AF_MELEE).Aura(94009).Interval(5000);     // Rend
        ADD(r.combat, 5308, AK_DAMAGE, AF_MELEE).TargetHp(0, 20);               // Execute
        ADD(r.combat, 86346, AK_DAMAGE, AF_MELEE);                              // Colossus Smash
        ADD(r.combat, 12294, AK_DAMAGE, AF_MELEE);                              // Mortal Strike
        ADD(r.combat, 7384, AK_DAMAGE, AF_MELEE);                               // Overpower
        ADD(r.combat, 6343, AK_PBAOE, AF_COMBAT | AF_MELEE).Aura(6343).Targets(3).Interval(12000); // Thunder Clap
        ADD(r.combat, 1464, AK_DAMAGE, AF_MELEE).Power(35, 100);                // Slam
        ADD(r.combat, 78, AK_DAMAGE, AF_MELEE).Power(70, 100);                  // Heroic Strike
        ADD(r.combat, 57755, AK_DAMAGE).MinDist(12);                            // Heroic Throw
    }
}

// ---------------------------------------------------------------------------------------------------------
// PALADIN
// ---------------------------------------------------------------------------------------------------------
static void BuildPaladin(uint8 spec, BotRole role, Rotation& r)
{
    bool healer = (role == BOT_ROLE_HEALER) || spec == 0;
    bool tank   = (role == BOT_ROLE_TANK) || spec == 1;
    r.melee = !healer; r.idealRange = healer ? 25.0f : 0.0f;

    // buffs
    if (healer)
    {
        ADD(r.buffs, 19746, AK_SELF_BUFF).Aura(19746);                          // Concentration Aura
        ADD(r.buffs, 20165, AK_SELF_BUFF).Aura(20165);                          // Seal of Insight
    }
    else if (tank)
    {
        ADD(r.buffs, 465, AK_SELF_BUFF).Aura(465);                              // Devotion Aura
        ADD(r.buffs, 25780, AK_SELF_BUFF).Aura(25780);                          // Righteous Fury
        ADD(r.buffs, 20154, AK_SELF_BUFF).Aura(20154);                          // Seal of Righteousness
    }
    else
    {
        ADD(r.buffs, 7294, AK_SELF_BUFF).Aura(7294);                            // Retribution Aura
        ADD(r.buffs, 31801, AK_SELF_BUFF).Aura(31801);                          // Seal of Truth
    }
    ADD(r.buffs, 20217, AK_GROUP_BUFF).Aura(20217);                             // Blessing of Kings
    ADD(r.buffs, 19740, AK_SELF_BUFF, AF_FALLBACK).Aura(19740);                              // Blessing of Might (fallback when Kings is not known)
    ADD(r.buffs, 7328, AK_RESURRECT, AF_OOC);                                   // Redemption

    // support
    ADD(r.support, 96231, AK_INTERRUPT, AF_MELEE | AF_IGNORE_GCD);              // Rebuke
    if (healer)
    {
        ADD(r.support, 53563, AK_HOT, AF_TANK_ONLY).TargetHp(0, 100).Aura(53563).Interval(20000);              // Beacon of Light on the tank
        ADD(r.support, 85285, AK_HOT, AF_TANK_ONLY).TargetHp(0, 100).Aura(85285).Interval(20000);              // Sacred Shield on the tank
        ADD(r.support, 6940, AK_HOT, AF_COMBAT | AF_TANK_ONLY | AF_IGNORE_GCD).TargetHp(0, 45).Aura(6940).Interval(30000); // Hand of Sacrifice
        ADD(r.support, 633, AK_HEAL, AF_COMBAT | AF_IGNORE_GCD).TargetHp(0, 15);   // Lay on Hands
        ADD(r.support, 31842, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Aura(31842);  // Divine Favor
        ADD(r.support, 4987, AK_DISPEL).Param(0x1A);                            // Cleanse (magic, disease, poison)
        ADD(r.support, 85673, AK_HEAL, AF_HOLY_POWER).Combo(3).TargetHp(0, 60); // Word of Glory
        ADD(r.support, 85222, AK_AOE_HEAL, AF_HOLY_POWER).Combo(3).TargetHp(0, 80).Targets(3); // Light of Dawn
        ADD(r.support, 20473, AK_HEAL).TargetHp(0, 92);                         // Holy Shock
        ADD(r.support, 82327, AK_AOE_HEAL).TargetHp(0, 70).Targets(3);          // Holy Radiance
        ADD(r.support, 82326, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 60);          // Divine Light
        ADD(r.support, 19750, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 45);          // Flash of Light
        ADD(r.support, 635, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 85);            // Holy Light
        ADD(r.support, 54428, AK_MANA_RESTORE, AF_COMBAT).Power(0, 40);         // Divine Plea
        ADD(r.combat, 20271, AK_DAMAGE).Power(40, 100);                         // Judgement (holy power / mana gain)
        ADD(r.combat, 879, AK_DAMAGE).Power(60, 100);                           // Exorcism
    }
    else
    {
        ADD(r.support, 86150, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 45);  // Guardian of Ancient Kings
        ADD(r.support, 85285, AK_SELF_BUFF, AF_COMBAT).Aura(85285);             // Sacred Shield
        ADD(r.support, 498, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 60);    // Divine Protection
        ADD(r.support, 31850, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 35);  // Ardent Defender
        ADD(r.support, 633, AK_HEAL, AF_COMBAT | AF_IGNORE_GCD).TargetHp(0, 15);       // Lay on Hands
        ADD(r.support, 85673, AK_HEAL, AF_HOLY_POWER).Combo(3).TargetHp(0, 50);        // Word of Glory
        if (tank)
            ADD(r.support, 62124, AK_TAUNT);                                    // Hand of Reckoning

        if (tank)
        {
            ADD(r.combat, 31935, AK_DAMAGE);                                    // Avenger's Shield
            ADD(r.combat, 53600, AK_DAMAGE, AF_MELEE | AF_HOLY_POWER).Combo(3); // Shield of the Righteous
            ADD(r.combat, 53595, AK_AOE_DAMAGE, AF_MELEE).Targets(2);           // Hammer of the Righteous
            ADD(r.combat, 35395, AK_DAMAGE, AF_MELEE);                          // Crusader Strike
            ADD(r.combat, 20271, AK_DAMAGE);                                    // Judgement
            ADD(r.combat, 26573, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(2).Power(30, 100); // Consecration
            ADD(r.combat, 2812, AK_PBAOE, AF_COMBAT).Targets(3).Power(30, 100); // Holy Wrath
            ADD(r.combat, 879, AK_DAMAGE).Power(40, 100);                       // Exorcism
            ADD(r.combat, 24275, AK_DAMAGE).TargetHp(0, 20);                    // Hammer of Wrath
        }
        else
        {
            ADD(r.combat, 31884, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);        // Avenging Wrath
            ADD(r.combat, 85696, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_HOLY_POWER | AF_IGNORE_GCD).Combo(3); // Zealotry
            ADD(r.combat, 84963, AK_SELF_BUFF, AF_COMBAT | AF_HOLY_POWER).Aura(84963).Combo(3);  // Inquisition
            ADD(r.combat, 85256, AK_DAMAGE, AF_MELEE | AF_HOLY_POWER).Combo(3); // Templar's Verdict
            ADD(r.combat, 53385, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(2);    // Divine Storm
            ADD(r.combat, 35395, AK_DAMAGE, AF_MELEE);                          // Crusader Strike
            ADD(r.combat, 20271, AK_DAMAGE);                                    // Judgement
            ADD(r.combat, 24275, AK_DAMAGE).TargetHp(0, 20);                    // Hammer of Wrath
            ADD(r.combat, 879, AK_DAMAGE).Power(40, 100);                       // Exorcism
            ADD(r.combat, 26573, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3).Power(40, 100); // Consecration
            ADD(r.combat, 2812, AK_PBAOE, AF_COMBAT).Targets(3).Power(40, 100); // Holy Wrath
        }
    }
}

// ---------------------------------------------------------------------------------------------------------
// HUNTER
// ---------------------------------------------------------------------------------------------------------
static void BuildHunter(uint8 spec, BotRole /*role*/, Rotation& r)
{
    r.melee = false; r.idealRange = 28.0f;

    ADD(r.buffs, 13165, AK_SELF_BUFF).Aura(13165);                              // Aspect of the Hawk
    ADD(r.buffs, 883, AK_PET_SUMMON, AF_OOC);                                   // Call Pet
    ADD(r.buffs, 19506, AK_SELF_BUFF).Aura(19506);                              // Trueshot Aura

    ADD(r.support, 34477, AK_HOT, AF_COMBAT | AF_TANK_ONLY | AF_IGNORE_GCD).TargetHp(0, 100).Aura(34477).Interval(30000); // Misdirection on the tank
    ADD(r.support, 34490, AK_INTERRUPT, AF_IGNORE_GCD);                         // Silencing Shot
    ADD(r.support, 136, AK_PET_HEAL, AF_COMBAT).TargetHp(0, 60);                // Mend Pet
    ADD(r.support, 5384, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 20);// Feign Death
    ADD(r.support, 781, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD | AF_MELEE).SelfHp(0, 50); // Disengage when beaten up in melee
    ADD(r.support, 3045, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);    // Rapid Fire
    ADD(r.support, 19574, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);   // Bestial Wrath
    ADD(r.support, 23989, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD).Aura(23989); // Readiness (only when aura gate allows)

    ADD(r.combat, 1130, AK_DEBUFF).Aura(1130).Interval(30000);                  // Hunter's Mark
    ADD(r.combat, 75, AK_AUTOSHOT);                                             // Auto Shot
    ADD(r.combat, 34026, AK_DAMAGE, AF_COMBAT);                                 // Kill Command
    ADD(r.combat, 53351, AK_DAMAGE).TargetHp(0, 20);                            // Kill Shot
    ADD(r.combat, 1978, AK_DEBUFF).Aura(1978).Interval(12000);                  // Serpent Sting
    if (spec == 2)
        ADD(r.combat, 53301, AK_DAMAGE);                                        // Explosive Shot
    ADD(r.combat, 3674, AK_DEBUFF).Aura(3674).Interval(15000);                  // Black Arrow
    ADD(r.combat, 53209, AK_DAMAGE);                                            // Chimera Shot
    ADD(r.combat, 19434, AK_DAMAGE);                                            // Aimed Shot
    ADD(r.combat, 2643, AK_AOE_DAMAGE).Targets(3).Power(40, 100);               // Multi-Shot
    ADD(r.combat, 3044, AK_DAMAGE).Power(45, 100);                              // Arcane Shot
    ADD(r.combat, 77767, AK_DAMAGE, AF_NOT_MOVING);                             // Cobra Shot
    ADD(r.combat, 56641, AK_DAMAGE, AF_NOT_MOVING);                             // Steady Shot
    ADD(r.combat, 2973, AK_DAMAGE, AF_MELEE);                                   // Raptor Strike (melee fallback)
}

// ---------------------------------------------------------------------------------------------------------
// ROGUE
// ---------------------------------------------------------------------------------------------------------
static void BuildRogue(uint8 spec, BotRole /*role*/, Rotation& r)
{
    r.melee = true; r.idealRange = 0.0f;

    ADD(r.support, 57934, AK_HOT, AF_COMBAT | AF_TANK_ONLY | AF_IGNORE_GCD).TargetHp(0, 100).Aura(57934).Interval(30000); // Tricks of the Trade on the tank
    ADD(r.support, 1766, AK_INTERRUPT, AF_MELEE | AF_IGNORE_GCD);               // Kick
    ADD(r.support, 5277, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 35);// Evasion
    ADD(r.support, 31224, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 20);// Cloak of Shadows
    ADD(r.support, 73651, AK_SELF_HEAL, AF_COMBAT).SelfHp(0, 55).Combo(1).Aura(73651); // Recuperate
    ADD(r.support, 13750, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);   // Adrenaline Rush
    ADD(r.support, 51690, AK_PBAOE, AF_COMBAT | AF_ELITE | AF_MELEE);           // Killing Spree
    ADD(r.support, 13877, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Targets(2);   // Blade Flurry
    ADD(r.support, 51713, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD).Power(0, 40); // Shadow Dance

    // opener
    ADD(r.combat, 8676, AK_DAMAGE, AF_BEHIND | AF_MELEE).NeedSelfAura(1784);    // Ambush (from stealth)
    ADD(r.combat, 36554, AK_DAMAGE, AF_COMBAT).MinDist(10);                     // Shadowstep

    // finishers first (>= 5 combo points)
    ADD(r.combat, 5171, AK_SELF_BUFF, AF_COMBAT | AF_MELEE).Aura(5171).Combo(1); // Slice and Dice
    if (spec == 0)      // Assassination
    {
        ADD(r.combat, 1943, AK_DEBUFF, AF_MELEE).Aura(1943).Combo(4).Interval(8000); // Rupture
        ADD(r.combat, 32645, AK_DAMAGE, AF_MELEE).Combo(4);                     // Envenom
        ADD(r.combat, 1329, AK_DAMAGE, AF_MELEE).Combo(0, 4);                   // Mutilate
        ADD(r.combat, 53, AK_DAMAGE, AF_MELEE | AF_BEHIND).Combo(0, 4);        // Backstab
    }
    else if (spec == 2) // Subtlety
    {
        ADD(r.combat, 1943, AK_DEBUFF, AF_MELEE).Aura(1943).Combo(4).Interval(8000); // Rupture
        ADD(r.combat, 2098, AK_DAMAGE, AF_MELEE).Combo(5);                      // Eviscerate
        ADD(r.combat, 16511, AK_DEBUFF, AF_MELEE).Aura(16511).Combo(0, 4).Interval(15000); // Hemorrhage (bleed)
        ADD(r.combat, 53, AK_DAMAGE, AF_MELEE | AF_BEHIND).Combo(0, 4);        // Backstab
        ADD(r.combat, 1752, AK_DAMAGE, AF_MELEE).Combo(0, 4);                   // Sinister Strike (fallback)
    }
    else                // Combat
    {
        ADD(r.combat, 84617, AK_DEBUFF, AF_MELEE).Aura(84617).Combo(0, 4).Interval(20000); // Revealing Strike
        ADD(r.combat, 2098, AK_DAMAGE, AF_MELEE).Combo(5);                      // Eviscerate
        ADD(r.combat, 1752, AK_DAMAGE, AF_MELEE).Combo(0, 4);                   // Sinister Strike
    }
    ADD(r.combat, 51723, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(4);            // Fan of Knives
}

// ---------------------------------------------------------------------------------------------------------
// PRIEST
// ---------------------------------------------------------------------------------------------------------
static void BuildPriest(uint8 spec, BotRole role, Rotation& r)
{
    bool shadow = (spec == 2) && role != BOT_ROLE_HEALER;
    r.melee = false; r.idealRange = shadow ? 28.0f : 24.0f;

    ADD(r.buffs, 21562, AK_GROUP_BUFF).Aura(21562);                             // Power Word: Fortitude
    ADD(r.buffs, 588, AK_SELF_BUFF).Aura(588);                                  // Inner Fire
    if (shadow)
        ADD(r.buffs, 15473, AK_STANCE).Aura(15473);                             // Shadowform
    ADD(r.buffs, 2006, AK_RESURRECT, AF_OOC);                                   // Resurrection

    if (shadow)
    {
        ADD(r.support, 15286, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Aura(15286); // Vampiric Embrace
        ADD(r.support, 47585, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 30); // Dispersion
        ADD(r.support, 17, AK_HOT, AF_COMBAT).SelfHp(0, 100).TargetHp(0, 70).NotOnTarget(6788).Aura(17); // Power Word: Shield (on whoever is hurt)
        ADD(r.support, 34433, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD).Power(0, 60); // Shadowfiend
        ADD(r.support, 527, AK_DISPEL).Param(0x2);                              // Dispel Magic
        ADD(r.combat, 34914, AK_DEBUFF, AF_NOT_MOVING).Aura(34914).Interval(15000); // Vampiric Touch
        ADD(r.combat, 589, AK_DEBUFF).Aura(589).Interval(15000);                // Shadow Word: Pain
        ADD(r.combat, 2944, AK_DEBUFF).Aura(2944).Interval(20000);              // Devouring Plague
        ADD(r.combat, 8092, AK_DAMAGE, AF_NOT_MOVING);                          // Mind Blast
        ADD(r.combat, 32379, AK_DAMAGE).TargetHp(0, 25);                        // Shadow Word: Death
        ADD(r.combat, 73510, AK_DAMAGE, AF_NOT_MOVING);                         // Mind Spike
        ADD(r.combat, 15407, AK_DAMAGE, AF_NOT_MOVING);                         // Mind Flay
        ADD(r.combat, 585, AK_DAMAGE, AF_NOT_MOVING);                           // Smite (low level fallback)
        return;
    }

    // healer: discipline (0) shields and uses Penance, holy (1) heals over time and in groups
    ADD(r.support, 33206, AK_HEAL, AF_COMBAT | AF_IGNORE_GCD).TargetHp(0, 30); // Pain Suppression
    ADD(r.support, 47788, AK_HEAL, AF_COMBAT | AF_IGNORE_GCD).TargetHp(0, 25); // Guardian Spirit
    ADD(r.support, 64843, AK_AOE_HEAL, AF_COMBAT | AF_NOT_MOVING).TargetHp(0, 50).Targets(3); // Divine Hymn
    ADD(r.support, 89485, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Power(0, 70).Interval(45000); // Inner Focus
    ADD(r.support, 527, AK_DISPEL).Param(0x2);                                  // Dispel Magic
    ADD(r.support, 528, AK_DISPEL).Param(0x8);                                  // Cure Disease
    if (spec == 0)
    {
        ADD(r.support, 17, AK_HOT, AF_COMBAT | AF_TANK_ONLY).TargetHp(0, 100).NotOnTarget(6788).Aura(17).Interval(5000); // Power Word: Shield on the tank, always
        ADD(r.support, 17, AK_HOT, AF_COMBAT).TargetHp(0, 80).NotOnTarget(6788).Aura(17);   // Power Word: Shield on whoever is hurt
        ADD(r.support, 47540, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 80);          // Penance
        ADD(r.support, 2061, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 45);           // Flash Heal
        ADD(r.support, 596, AK_AOE_HEAL, AF_NOT_MOVING).TargetHp(0, 72).Targets(3); // Prayer of Healing
        ADD(r.support, 33076, AK_HOT, AF_COMBAT | AF_TANK_ONLY).TargetHp(0, 100).Aura(41635).Interval(8000); // Prayer of Mending on the tank
        ADD(r.support, 2060, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 68);           // Greater Heal
        ADD(r.support, 2050, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 85);           // Heal
        ADD(r.support, 139, AK_HOT).TargetHp(0, 85).Aura(139);                  // Renew
    }
    else
    {
        ADD(r.support, 33076, AK_HOT, AF_COMBAT | AF_TANK_ONLY).TargetHp(0, 100).Aura(41635).Interval(8000); // Prayer of Mending on the tank
        ADD(r.support, 139, AK_HOT, AF_TANK_ONLY).TargetHp(0, 100).Aura(139).Interval(4000);  // Renew on the tank
        ADD(r.support, 17, AK_HOT, AF_COMBAT).TargetHp(0, 60).NotOnTarget(6788).Aura(17);    // Power Word: Shield (emergency)
        ADD(r.support, 2061, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 38);           // Flash Heal
        ADD(r.support, 88684, AK_HEAL).TargetHp(0, 65);                         // Holy Word: Serenity
        ADD(r.support, 34861, AK_AOE_HEAL).TargetHp(0, 82).Targets(3);          // Circle of Healing
        ADD(r.support, 596, AK_AOE_HEAL, AF_NOT_MOVING).TargetHp(0, 72).Targets(3); // Prayer of Healing
        ADD(r.support, 32546, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 65);          // Binding Heal
        ADD(r.support, 139, AK_HOT).TargetHp(0, 90).Aura(139);                  // Renew
        ADD(r.support, 2060, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 68);           // Greater Heal
        ADD(r.support, 2050, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 85);           // Heal
    }
    ADD(r.support, 64901, AK_MANA_RESTORE, AF_COMBAT).Power(0, 20);             // Hymn of Hope
    // nothing to heal: contribute some damage
    ADD(r.combat, 14914, AK_DEBUFF, AF_NOT_MOVING).Aura(14914).Power(50, 100).Interval(10000); // Holy Fire
    ADD(r.combat, 589, AK_DEBUFF).Aura(589).Power(50, 100).Interval(15000);     // Shadow Word: Pain
    ADD(r.combat, 585, AK_DAMAGE, AF_NOT_MOVING).Power(50, 100);                // Smite
}

// ---------------------------------------------------------------------------------------------------------
// DEATH KNIGHT
// ---------------------------------------------------------------------------------------------------------
static void BuildDeathKnight(uint8 spec, BotRole role, Rotation& r)
{
    bool tank = (role == BOT_ROLE_TANK) || spec == 0;
    r.melee = true; r.idealRange = 0.0f;

    ADD(r.buffs, tank ? 48266 : (spec == 2 ? 48265 : 48263), AK_STANCE).Aura(tank ? 48266 : (spec == 2 ? 48265 : 48263)); // Presence
    ADD(r.buffs, 57330, AK_SELF_BUFF).Aura(57330);                              // Horn of Winter
    if (spec == 2)
        ADD(r.buffs, 46584, AK_PET_SUMMON, AF_OOC);                             // Raise Dead
    if (tank)
        ADD(r.buffs, 49222, AK_SELF_BUFF).Aura(49222);                          // Bone Shield
    ADD(r.buffs, 61999, AK_RESURRECT, AF_OOC);                                  // Raise Ally
    ADD(r.support, 61999, AK_RESURRECT, AF_COMBAT);                             // Raise Ally in combat (healer / tank)

    ADD(r.support, 47528, AK_INTERRUPT, AF_IGNORE_GCD);                         // Mind Freeze
    ADD(r.support, 48707, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 50); // Anti-Magic Shell
    ADD(r.support, 48792, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 35); // Icebound Fortitude
    ADD(r.support, 49998, AK_DAMAGE, AF_COMBAT | AF_MELEE).SelfHp(0, 55);       // Death Strike (heal)
    if (tank)
    {
        ADD(r.support, 56222, AK_TAUNT, AF_IGNORE_GCD);                         // Dark Command
        ADD(r.support, 49576, AK_TAUNT, AF_IGNORE_GCD).MinDist(8);              // Death Grip
        ADD(r.support, 55233, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 55); // Vampiric Blood
        ADD(r.support, 48982, AK_SELF_HEAL, AF_COMBAT).SelfHp(0, 60);           // Rune Tap
        ADD(r.support, 49028, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);// Dancing Rune Weapon
    }
    else
        ADD(r.support, 47568, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD); // Empower Rune Weapon

    ADD(r.combat, 49576, AK_DAMAGE, AF_OOC).MinDist(10);                        // Death Grip (opener)
    ADD(r.combat, 77575, AK_DEBUFF, AF_COMBAT).Aura(55095).Interval(15000);     // Outbreak (diseases)
    ADD(r.combat, 45477, AK_DEBUFF, AF_COMBAT).Aura(55095).Interval(12000);     // Icy Touch (Frost Fever)
    ADD(r.combat, 45462, AK_DEBUFF, AF_MELEE).Aura(55078).Interval(12000);      // Plague Strike (Blood Plague)
    if (tank)
    {
        ADD(r.combat, 50842, AK_PBAOE, AF_COMBAT).Targets(2).Interval(8000);    // Pestilence
        ADD(r.combat, 55050, AK_DAMAGE, AF_MELEE);                              // Heart Strike
        ADD(r.combat, 45902, AK_DAMAGE, AF_MELEE);                              // Blood Strike
        ADD(r.combat, 43265, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3);        // Death and Decay
        ADD(r.combat, 48721, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(2);        // Blood Boil
        ADD(r.combat, 56815, AK_DAMAGE, AF_MELEE).Power(40, 100);               // Rune Strike
        ADD(r.combat, 47541, AK_DAMAGE).Power(45, 100);                         // Death Coil
    }
    else if (spec == 2)     // Unholy
    {
        ADD(r.combat, 63560, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);// Dark Transformation
        ADD(r.combat, 49206, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);// Summon Gargoyle
        ADD(r.combat, 85948, AK_DAMAGE, AF_MELEE);                              // Festering Strike
        ADD(r.combat, 55090, AK_DAMAGE, AF_MELEE);                              // Scourge Strike
        ADD(r.combat, 43265, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3);        // Death and Decay
        ADD(r.combat, 48721, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3);        // Blood Boil
        ADD(r.combat, 47541, AK_DAMAGE).Power(40, 100);                         // Death Coil
        ADD(r.combat, 45902, AK_DAMAGE, AF_MELEE);                              // Blood Strike
    }
    else                    // Frost
    {
        ADD(r.combat, 51271, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);// Pillar of Frost
        ADD(r.combat, 49184, AK_AOE_DAMAGE).Targets(3);                         // Howling Blast (aoe)
        ADD(r.combat, 49020, AK_DAMAGE, AF_MELEE);                              // Obliterate
        ADD(r.combat, 49143, AK_DAMAGE, AF_MELEE).Power(40, 100);               // Frost Strike
        ADD(r.combat, 43265, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3);        // Death and Decay
        ADD(r.combat, 49184, AK_DAMAGE);                                        // Howling Blast
        ADD(r.combat, 45902, AK_DAMAGE, AF_MELEE);                              // Blood Strike
        ADD(r.combat, 47541, AK_DAMAGE).Power(40, 100);                         // Death Coil
    }
}

// ---------------------------------------------------------------------------------------------------------
// SHAMAN
// ---------------------------------------------------------------------------------------------------------
static void BuildShaman(uint8 spec, BotRole role, Rotation& r)
{
    bool healer = (role == BOT_ROLE_HEALER) || spec == 2;
    bool melee  = !healer && ((role == BOT_ROLE_MELEE_DPS) || spec == 1);
    r.melee = melee; r.idealRange = melee ? 0.0f : (healer ? 24.0f : 28.0f);

    ADD(r.buffs, healer || spec == 0 ? 52127 : 324, AK_SELF_BUFF).Aura(healer || spec == 0 ? 52127 : 324); // Water / Lightning Shield
    if (melee)
    {
        ADD(r.buffs, 8232, AK_WEAPON_IMBUE).Param(0);                           // Windfury Weapon
        ADD(r.buffs, 8024, AK_WEAPON_IMBUE).Param(1);                           // Flametongue Weapon
    }
    else if (healer)
        ADD(r.buffs, 51730, AK_WEAPON_IMBUE).Param(0);                          // Earthliving Weapon
    else
        ADD(r.buffs, 8024, AK_WEAPON_IMBUE).Param(0);                           // Flametongue Weapon
    ADD(r.buffs, 8075, AK_TOTEM).Param(2);                                      // Strength of Earth Totem (earth slot)
    ADD(r.buffs, 8071, AK_TOTEM).Param(2);                                      // Stoneskin Totem (fallback)
    ADD(r.buffs, melee ? 8512 : 3738, AK_TOTEM).Param(4);                       // Windfury / Wrath of Air Totem (air slot)
    ADD(r.buffs, healer ? 5394 : 3599, AK_TOTEM, AF_COMBAT).Param(healer ? 3 : 1); // Healing Stream (water slot) / Searing Totem (fire slot)
    ADD(r.buffs, 2008, AK_RESURRECT, AF_OOC);                                   // Ancestral Spirit

    ADD(r.support, 57994, AK_INTERRUPT, AF_IGNORE_GCD);                         // Wind Shear
    if (healer)
    {
        ADD(r.support, 974, AK_HOT, AF_TANK_ONLY).TargetHp(0, 100).Aura(974).Interval(15000);   // Earth Shield on the tank
        ADD(r.support, 16188, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Aura(16188).Power(0, 100); // Nature's Swiftness (next heal is instant)
        ADD(r.support, 51886, AK_DISPEL).Param(0x6);                            // Cleanse Spirit (curse, magic)
        ADD(r.support, 98008, AK_AOE_HEAL, AF_COMBAT | AF_IGNORE_GCD).TargetHp(0, 55).Targets(3); // Spirit Link Totem
        ADD(r.support, 73920, AK_AOE_HEAL, AF_NOT_MOVING).TargetHp(0, 75).Targets(3); // Healing Rain
        ADD(r.support, 1064, AK_AOE_HEAL, AF_NOT_MOVING).TargetHp(0, 75).Targets(2);  // Chain Heal
        ADD(r.support, 61295, AK_HOT).TargetHp(0, 90).Aura(61295);              // Riptide
        ADD(r.support, 73680, AK_HEAL).TargetHp(0, 80).Interval(15000);          // Unleash Elements (Earthliving: Unleash Life)
        ADD(r.support, 8004, AK_HEAL).TargetHp(0, 45);                          // Healing Surge
        ADD(r.support, 77472, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 65);          // Greater Healing Wave
        ADD(r.support, 331, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 85);            // Healing Wave
        ADD(r.support, 16190, AK_MANA_RESTORE, AF_COMBAT | AF_IGNORE_GCD).Power(0, 25); // Mana Tide Totem
        ADD(r.combat, 8050, AK_DEBUFF).Aura(8050).Power(50, 100).Interval(15000); // Flame Shock
        ADD(r.combat, 403, AK_DAMAGE, AF_NOT_MOVING).Power(50, 100);            // Lightning Bolt
        return;
    }

    ADD(r.support, 2825, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD).Aura(2825);  // Bloodlust
    if (melee)
    {
        ADD(r.support, 51533, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_MELEE);    // Feral Spirit
        ADD(r.combat, 73680, AK_DAMAGE, AF_MELEE | AF_COMBAT);                  // Unleash Elements
        ADD(r.combat, 8050, AK_DEBUFF, AF_COMBAT).Aura(8050).Interval(15000);   // Flame Shock
        ADD(r.combat, 17364, AK_DAMAGE, AF_MELEE);                              // Stormstrike
        ADD(r.combat, 60103, AK_DAMAGE, AF_MELEE);                              // Lava Lash
        ADD(r.combat, 1535, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3);         // Fire Nova
        ADD(r.combat, 421, AK_AOE_DAMAGE, AF_NOT_MOVING).Targets(3);            // Chain Lightning
        ADD(r.combat, 73899, AK_DAMAGE, AF_MELEE);                              // Primal Strike
    }
    else
    {
        ADD(r.support, 16166, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);// Elemental Mastery
        ADD(r.combat, 8050, AK_DEBUFF).Aura(8050).Interval(18000);              // Flame Shock
        ADD(r.combat, 51505, AK_DAMAGE, AF_NOT_MOVING);                         // Lava Burst
        ADD(r.combat, 51490, AK_PBAOE, AF_COMBAT).Targets(3).Interval(30000);   // Thunderstorm
        ADD(r.combat, 421, AK_AOE_DAMAGE, AF_NOT_MOVING).Targets(3);            // Chain Lightning
        ADD(r.combat, 403, AK_DAMAGE, AF_NOT_MOVING);                           // Lightning Bolt
        ADD(r.combat, 8056, AK_DAMAGE).Power(0, 100);                           // Frost Shock (moving)
    }
}

// ---------------------------------------------------------------------------------------------------------
// MAGE
// ---------------------------------------------------------------------------------------------------------
static void BuildMage(uint8 spec, BotRole /*role*/, Rotation& r)
{
    r.melee = false; r.idealRange = 28.0f;

    ADD(r.buffs, 30482, AK_SELF_BUFF).Aura(30482);                              // Molten Armor
    ADD(r.buffs, 6117, AK_SELF_BUFF, AF_FALLBACK).Aura(6117);                                // Mage Armor (fallback for low levels)
    ADD(r.buffs, 1459, AK_GROUP_BUFF).Aura(79058);                              // Arcane Brilliance
    if (spec == 2)
        ADD(r.buffs, 31687, AK_PET_SUMMON, AF_OOC);                             // Summon Water Elemental

    ADD(r.support, 2139, AK_INTERRUPT, AF_IGNORE_GCD);                          // Counterspell
    ADD(r.support, 45438, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 20); // Ice Block
    ADD(r.support, 12051, AK_MANA_RESTORE, AF_COMBAT | AF_NOT_MOVING).Power(0, 15);// Evocation
    ADD(r.support, 122, AK_PBAOE, AF_COMBAT | AF_MELEE).SelfHp(0, 60).Targets(1);  // Frost Nova when something is on us
    ADD(r.support, 55342, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);   // Mirror Image
    ADD(r.support, 80353, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD).Aura(80353); // Time Warp

    if (spec == 0)          // Arcane
    {
        ADD(r.support, 12042, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD); // Arcane Power
        ADD(r.support, 12043, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);  // Presence of Mind
        ADD(r.combat, 1449, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(4).Power(30, 100); // Arcane Explosion
        ADD(r.combat, 44425, AK_DAMAGE).Power(0, 25);                           // Arcane Barrage (low mana dump)
        ADD(r.combat, 5143, AK_DAMAGE, AF_NOT_MOVING).NeedSelfAura(79683);      // Arcane Missiles
        ADD(r.combat, 30451, AK_DAMAGE, AF_NOT_MOVING);                         // Arcane Blast
    }
    else if (spec == 1)     // Fire
    {
        ADD(r.support, 11129, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);  // Combustion
        ADD(r.combat, 44457, AK_DEBUFF, AF_NOT_MOVING).Aura(44457).Interval(12000); // Living Bomb
        ADD(r.combat, 11366, AK_DAMAGE, AF_NOT_MOVING).NeedSelfAura(48108);     // Pyroblast (Hot Streak)
        ADD(r.combat, 2120, AK_AOE_DAMAGE, AF_NOT_MOVING).Targets(4).Power(40, 100); // Flamestrike
        ADD(r.combat, 2136, AK_DAMAGE);                                         // Fire Blast
        ADD(r.combat, 133, AK_DAMAGE, AF_NOT_MOVING);                           // Fireball
        ADD(r.combat, 2948, AK_DAMAGE);                                         // Scorch (moving)
    }
    else                    // Frost
    {
        ADD(r.support, 12472, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);  // Icy Veins
        ADD(r.combat, 44572, AK_DAMAGE).Aura(44572);             // Deep Freeze
        ADD(r.combat, 30455, AK_DAMAGE).NeedSelfAura(44544);                    // Ice Lance (Fingers of Frost)
        ADD(r.combat, 44614, AK_DAMAGE, AF_NOT_MOVING).NeedSelfAura(57761);     // Frostfire Bolt (Brain Freeze)
        ADD(r.combat, 10, AK_AOE_DAMAGE, AF_NOT_MOVING).Targets(4).Power(40, 100);  // Blizzard
        ADD(r.combat, 116, AK_DAMAGE, AF_NOT_MOVING);                           // Frostbolt
        ADD(r.combat, 30455, AK_DAMAGE);                                        // Ice Lance (moving)
    }
    ADD(r.combat, 133, AK_DAMAGE, AF_NOT_MOVING);                               // Fireball (low level fallback)
    ADD(r.combat, 2136, AK_DAMAGE);                                             // Fire Blast
}

// ---------------------------------------------------------------------------------------------------------
// WARLOCK
// ---------------------------------------------------------------------------------------------------------
static void BuildWarlock(uint8 spec, BotRole /*role*/, Rotation& r)
{
    r.melee = false; r.idealRange = 28.0f;

    ADD(r.buffs, 28176, AK_SELF_BUFF).Aura(28176);                              // Fel Armor
    ADD(r.buffs, 687, AK_SELF_BUFF, AF_FALLBACK).Aura(687);                                  // Demon Armor (fallback)
    ADD(r.buffs, 80398, AK_GROUP_BUFF).Aura(80398);                             // Dark Intent
    ADD(r.buffs, spec == 1 ? 30146 : (spec == 0 ? 691 : 688), AK_PET_SUMMON, AF_OOC);   // Felguard / Felhunter / Imp
    ADD(r.buffs, 688, AK_PET_SUMMON, AF_OOC | AF_FALLBACK);                                   // Imp (fallback while the preferred demon is not learned)
    ADD(r.buffs, 6201, AK_SELF_BUFF, AF_OOC).Aura(0).Interval(300000);          // Create Healthstone (best effort)

    ADD(r.support, 1454, AK_MANA_RESTORE, AF_COMBAT).Power(0, 25).SelfHp(50, 100); // Life Tap
    ADD(r.support, 689, AK_SELF_HEAL, AF_COMBAT | AF_NOT_MOVING).SelfHp(0, 35); // Drain Life
    ADD(r.support, 6789, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 30);// Death Coil
    ADD(r.support, 77801, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);   // Demon Soul
    if (spec == 1)
        ADD(r.support, 59672, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD).Aura(47241); // Metamorphosis
    ADD(r.support, 1454, AK_MANA_RESTORE).Power(0, 40).SelfHp(60, 100);         // Life Tap (out of combat too)

    ADD(r.combat, 1490, AK_DEBUFF).Aura(1490).Interval(60000);                  // Curse of the Elements
    if (spec == 0)          // Affliction
    {
        ADD(r.combat, 980, AK_DEBUFF).Aura(980).Interval(20000);                // Bane of Agony
        ADD(r.combat, 172, AK_DEBUFF).Aura(172).Interval(14000);                // Corruption
        ADD(r.combat, 30108, AK_DEBUFF, AF_NOT_MOVING).Aura(30108).Interval(12000); // Unstable Affliction
        ADD(r.combat, 48181, AK_DAMAGE, AF_NOT_MOVING);                         // Haunt
        ADD(r.combat, 1120, AK_DAMAGE, AF_NOT_MOVING).TargetHp(0, 25);          // Drain Soul
        ADD(r.combat, 686, AK_DAMAGE, AF_NOT_MOVING);                           // Shadow Bolt
    }
    else if (spec == 1)     // Demonology
    {
        ADD(r.combat, 603, AK_DEBUFF).Aura(603).Interval(60000);                // Bane of Doom
        ADD(r.combat, 172, AK_DEBUFF).Aura(172).Interval(14000);                // Corruption
        ADD(r.combat, 348, AK_DEBUFF, AF_NOT_MOVING).Aura(348).Interval(12000); // Immolate
        ADD(r.combat, 71521, AK_DAMAGE, AF_NOT_MOVING);                         // Hand of Gul'dan
        ADD(r.combat, 6353, AK_DAMAGE, AF_NOT_MOVING).TargetHp(0, 35);          // Soul Fire (Decimation window: target under 35%)
        ADD(r.combat, 686, AK_DAMAGE, AF_NOT_MOVING);                           // Shadow Bolt
    }
    else                    // Destruction
    {
        ADD(r.combat, 348, AK_DEBUFF, AF_NOT_MOVING).Aura(348).Interval(12000); // Immolate
        ADD(r.combat, 172, AK_DEBUFF).Aura(172).Interval(14000);                // Corruption
        ADD(r.combat, 17962, AK_DAMAGE);                                        // Conflagrate
        ADD(r.combat, 50796, AK_DAMAGE, AF_NOT_MOVING);                         // Chaos Bolt
        ADD(r.combat, 5740, AK_AOE_DAMAGE, AF_NOT_MOVING).Targets(4).Power(40, 100); // Rain of Fire
        ADD(r.combat, 29722, AK_DAMAGE, AF_NOT_MOVING);                         // Incinerate
        ADD(r.combat, 686, AK_DAMAGE, AF_NOT_MOVING);                           // Shadow Bolt (low level fallback)
    }
    ADD(r.combat, 5019, AK_AUTOSHOT);                                           // Shoot (wand)
}

// ---------------------------------------------------------------------------------------------------------
// DRUID
// ---------------------------------------------------------------------------------------------------------
static void BuildDruid(uint8 spec, BotRole role, Rotation& r)
{
    bool healer = (role == BOT_ROLE_HEALER) || spec == 2;
    bool bear   = !healer && role == BOT_ROLE_TANK;
    bool cat    = !healer && !bear && (role == BOT_ROLE_MELEE_DPS || spec == 1);

    r.melee = bear || cat;
    r.idealRange = (bear || cat) ? 0.0f : (healer ? 24.0f : 28.0f);

    // buffs: Mark of the Wild is a form-independent group buff cast in humanoid form only
    ADD(r.buffs, 1126, AK_GROUP_BUFF).Aura(1126);                               // Mark of the Wild
    ADD(r.buffs, 467, AK_SELF_BUFF).Aura(467);                                  // Thorns
    ADD(r.buffs, 50769, AK_RESURRECT, AF_OOC);                                  // Revive
    if (bear)
        ADD(r.buffs, 5487, AK_STANCE).Aura(5487);                               // Bear Form
    else if (cat)
        ADD(r.buffs, 768, AK_STANCE).Aura(768);                                 // Cat Form
    else if (!healer)
        ADD(r.buffs, 24858, AK_STANCE).Aura(24858);                             // Moonkin Form

    if (bear)
    {
        ADD(r.support, 80964, AK_INTERRUPT, AF_MELEE | AF_IGNORE_GCD);          // Skull Bash (bear)
        ADD(r.support, 6795, AK_TAUNT, AF_IGNORE_GCD);                          // Growl
        ADD(r.support, 5209, AK_PBAOE, AF_COMBAT | AF_IGNORE_GCD).Targets(3).Interval(180000); // Challenging Roar (adds everywhere)
        ADD(r.support, 16979, AK_TAUNT, AF_IGNORE_GCD).MinDist(10);              // Feral Charge (Bear) to the add that hits a healer
        ADD(r.support, 50334, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 40); // Berserk
        ADD(r.support, 22812, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 60); // Barkskin
        ADD(r.support, 61336, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 35); // Survival Instincts
        ADD(r.support, 22842, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 50); // Frenzied Regeneration
        ADD(r.support, 62600, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Aura(62600);    // Savage Defense
        ADD(r.support, 5229, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Power(0, 30);    // Enrage
        ADD(r.combat, 16857, AK_DEBUFF, AF_COMBAT).Aura(91565).Interval(30000);       // Faerie Fire (Feral)
        ADD(r.combat, 99, AK_PBAOE, AF_COMBAT | AF_MELEE).Aura(99).Targets(2).Interval(30000); // Demoralizing Roar
        ADD(r.combat, 77758, AK_PBAOE, AF_COMBAT | AF_MELEE).Aura(77758).Targets(2).Interval(6000); // Thrash
        ADD(r.combat, 80313, AK_DAMAGE, AF_MELEE);                              // Pulverize
        ADD(r.combat, 33878, AK_DAMAGE, AF_MELEE);                              // Mangle (Bear)
        ADD(r.combat, 33745, AK_DEBUFF, AF_MELEE).Aura(33745).Interval(4000);   // Lacerate
        ADD(r.combat, 779, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3);          // Swipe (Bear)
        ADD(r.combat, 6807, AK_DAMAGE, AF_MELEE).Power(40, 100);                // Maul
    }
    else if (cat)
    {
        ADD(r.support, 80965, AK_INTERRUPT, AF_MELEE | AF_IGNORE_GCD);          // Skull Bash (cat)
        ADD(r.support, 22812, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 50); // Barkskin
        ADD(r.support, 61336, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 30); // Survival Instincts
        ADD(r.support, 5217, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Power(0, 40);    // Tiger's Fury
        ADD(r.support, 50334, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);     // Berserk
        ADD(r.combat, 16857, AK_DEBUFF, AF_COMBAT).Aura(91565).Interval(30000);       // Faerie Fire (Feral)
        ADD(r.combat, 52610, AK_SELF_BUFF, AF_COMBAT | AF_MELEE).Aura(52610).Combo(1);// Savage Roar
        ADD(r.combat, 1079, AK_DEBUFF, AF_MELEE).Aura(1079).Combo(5).Interval(8000);  // Rip
        ADD(r.combat, 22568, AK_DAMAGE, AF_MELEE).Combo(5).TargetHp(0, 100);          // Ferocious Bite
        ADD(r.combat, 1822, AK_DEBUFF, AF_MELEE).Aura(59881).Combo(0, 4).Interval(6000); // Rake
        ADD(r.combat, 62078, AK_PBAOE, AF_COMBAT | AF_MELEE).Targets(3).Combo(0, 4);  // Swipe (Cat)
        ADD(r.combat, 33876, AK_DAMAGE, AF_MELEE).Combo(0, 4);                  // Mangle (Cat)
        ADD(r.combat, 5221, AK_DAMAGE, AF_MELEE | AF_BEHIND).Combo(0, 4);       // Shred
        ADD(r.combat, 1082, AK_DAMAGE, AF_MELEE).Combo(0, 4);                   // Claw (low level)
    }
    else if (healer)
    {
        ADD(r.support, 20484, AK_RESURRECT, AF_COMBAT);                          // Rebirth (battle resurrection of a healer / tank)
        ADD(r.support, 18562, AK_HEAL, AF_COMBAT | AF_IGNORE_GCD).TargetHp(0, 55);    // Swiftmend
        ADD(r.support, 17116, AK_COOLDOWN, AF_COMBAT | AF_IGNORE_GCD).Aura(17116);    // Nature's Swiftness
        ADD(r.support, 29166, AK_MANA_RESTORE, AF_COMBAT | AF_IGNORE_GCD).Power(0, 25); // Innervate
        ADD(r.support, 2782, AK_DISPEL).Param(0x16);                            // Remove Corruption (magic, curse, poison)
        ADD(r.support, 740, AK_AOE_HEAL, AF_COMBAT | AF_NOT_MOVING).TargetHp(0, 45).Targets(3); // Tranquility
        ADD(r.support, 48438, AK_AOE_HEAL).TargetHp(0, 80).Targets(3);          // Wild Growth
        ADD(r.support, 33763, AK_HOT, AF_TANK_ONLY).TargetHp(0, 100).Aura(33763);// Lifebloom
        ADD(r.support, 774, AK_HOT).TargetHp(0, 92).Aura(774);                  // Rejuvenation
        ADD(r.support, 8936, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 50);           // Regrowth
        ADD(r.support, 50464, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 75);          // Nourish
        ADD(r.support, 5185, AK_HEAL, AF_NOT_MOVING).TargetHp(0, 85);           // Healing Touch
        ADD(r.combat, 8921, AK_DEBUFF).Aura(8921).Power(50, 100).Interval(15000);// Moonfire
        ADD(r.combat, 5176, AK_DAMAGE, AF_NOT_MOVING).Power(50, 100);           // Wrath
    }
    else                    // Balance
    {
        ADD(r.support, 29166, AK_MANA_RESTORE, AF_COMBAT | AF_IGNORE_GCD).Power(0, 25); // Innervate
        ADD(r.support, 22812, AK_SELF_HEAL, AF_COMBAT | AF_IGNORE_GCD).SelfHp(0, 50);   // Barkskin
        ADD(r.support, 33831, AK_COOLDOWN, AF_COMBAT | AF_ELITE | AF_IGNORE_GCD);       // Force of Nature
        ADD(r.combat, 8921, AK_DEBUFF).Aura(8921).Interval(16000).Param(0);     // Moonfire
        ADD(r.combat, 93402, AK_DEBUFF).Aura(93402).Interval(16000);            // Sunfire
        ADD(r.combat, 5570, AK_DEBUFF).Aura(5570).Interval(14000);              // Insect Swarm
        ADD(r.combat, 78674, AK_DAMAGE);                                        // Starsurge
        ADD(r.combat, 50516, AK_PBAOE, AF_COMBAT).Targets(3).Interval(20000);   // Typhoon (aoe knockback; only when swarmed)
        ADD(r.combat, 2912, AK_DAMAGE, AF_NOT_MOVING | AF_ECLIPSE_SOLAR);       // Starfire
        ADD(r.combat, 5176, AK_DAMAGE, AF_NOT_MOVING | AF_ECLIPSE_LUNAR);       // Wrath
        ADD(r.combat, 5176, AK_DAMAGE, AF_NOT_MOVING);                          // Wrath (fallback)
    }
}

// ---------------------------------------------------------------------------------------------------------
// Table
// ---------------------------------------------------------------------------------------------------------

static std::map<uint32, Rotation*>& Table()
{
    static std::map<uint32, Rotation*> table;
    return table;
}

// Raid wide cooldowns, used when the boss is about to deal raid damage (see BossTactics 'raiddmg')
static void AddRaidCooldowns(uint8 classId, uint8 spec, BotRole role, Rotation& r)
{
    ActionList extra;
    switch (classId)
    {
        case CLASS_PRIEST:
            if (role == BOT_ROLE_HEALER || spec != 2)
            {
                if (spec == 1) ADD(extra, 64843, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD | AF_NOT_MOVING);   // Divine Hymn
                else           ADD(extra, 62618, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD);                    // Power Word: Barrier
            }
            break;
        case CLASS_PALADIN:
            if (role == BOT_ROLE_HEALER || spec == 0)
                ADD(extra, 31821, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD | AF_IGNORE_GCD);                   // Aura Mastery
            break;
        case CLASS_SHAMAN:
            if (role == BOT_ROLE_HEALER || spec == 2)
                ADD(extra, 98008, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD | AF_IGNORE_GCD);                   // Spirit Link Totem
            break;
        case CLASS_DRUID:
            if (role == BOT_ROLE_HEALER || spec == 2)
                ADD(extra, 740, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD | AF_NOT_MOVING);                     // Tranquility
            break;
        case CLASS_WARRIOR:
            ADD(extra, 97462, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD | AF_IGNORE_GCD);                       // Rallying Cry
            break;
        case CLASS_DEATH_KNIGHT:
            ADD(extra, 51052, AK_COOLDOWN, AF_COMBAT | AF_RAID_CD | AF_IGNORE_GCD);                       // Anti-Magic Zone
            break;
        default:
            break;
    }
    // they go to the front of the support list
    r.support.insert(r.support.begin(), extra.begin(), extra.end());
}

Rotation const* Get(uint8 classId, uint8 specIndex, BotRole role)
{
    if (specIndex > 2)
        specIndex = 0;
    // the rotation only depends on the role for the hybrid classes; collapse the key for the others
    uint32 key = (uint32(classId) << 8) | (uint32(specIndex) << 4) | uint32(role);
    std::map<uint32, Rotation*>::iterator itr = Table().find(key);
    if (itr != Table().end())
        return itr->second;

    Rotation* r = new Rotation();
    r->melee = false;
    r->idealRange = 25.0f;
    switch (classId)
    {
        case CLASS_WARRIOR:       BuildWarrior(specIndex, role, *r); break;
        case CLASS_PALADIN:       BuildPaladin(specIndex, role, *r); break;
        case CLASS_HUNTER:        BuildHunter(specIndex, role, *r); break;
        case CLASS_ROGUE:         BuildRogue(specIndex, role, *r); break;
        case CLASS_PRIEST:        BuildPriest(specIndex, role, *r); break;
        case CLASS_DEATH_KNIGHT:  BuildDeathKnight(specIndex, role, *r); break;
        case CLASS_SHAMAN:        BuildShaman(specIndex, role, *r); break;
        case CLASS_MAGE:          BuildMage(specIndex, role, *r); break;
        case CLASS_WARLOCK:       BuildWarlock(specIndex, role, *r); break;
        case CLASS_DRUID:         BuildDruid(specIndex, role, *r); break;
        default: break;
    }
    AddRaidCooldowns(classId, specIndex, role, *r);
    Table()[key] = r;
    return r;
}

static void ValidateList(char const* what, uint8 cls, uint8 spec, ActionList const& list, std::map<uint32, bool>& reported)
{
    for (size_t i = 0; i < list.size(); ++i)
    {
        uint32 id = list[i].spell;
        if (!sSpellMgr->GetSpellInfo(id) && !reported[id])
        {
            reported[id] = true;
            sLog->outError(LOG_FILTER_SERVER_LOADING, "PlayerBots: class %u spec %u (%s) uses unknown spell id %u - the action is ignored.", uint32(cls), uint32(spec), what, id);
        }
    }
}

void Validate()
{
    std::map<uint32, bool> reported;
    for (uint8 cls = CLASS_WARRIOR; cls < MAX_CLASSES; ++cls)
        for (uint8 spec = 0; spec < 3; ++spec)
            for (uint8 role = BOT_ROLE_TANK; role <= BOT_ROLE_RANGE_DPS; ++role)
            {
                Rotation const* r = Get(cls, spec, BotRole(role));
                ValidateList("buffs", cls, spec, r->buffs, reported);
                ValidateList("support", cls, spec, r->support, reported);
                ValidateList("combat", cls, spec, r->combat, reported);
            }
}

} // namespace BotClassData
