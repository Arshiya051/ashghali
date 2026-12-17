/* ScriptData
SDName: boss_madness_of_deathwing
SD%Complete: 97%
SDComment: v43: PLATFORM ADDS IN WAVES (MD_WAVES). Per platform the Mutated Corruption (the tentacle) and the Regenerative Bloods (the orbs) come exactly TWICE: wave 1 at the start of the platform, wave 2 when the limb (Deathwing's arm / wing) reaches 50 % HP.
           A wave = the Mutated Corruption + 6 orbs, the orbs come 2 at a time every 10 s (3 pairs). Nothing comes back in between (the 40 s respawn is off, the old Hemorrhage was already off). Mutated Corruption + orbs have 70 % of their health (MD_WAVE_ADDS_HP_PCT).
           ELEMENTIUM BOLT: the arrow that Deathwing throws from the middle of the whirlpool at the Aspect of the platform comes when the limb reaches 75 % HP (first bolt) and 25 % HP (second bolt), on all four platforms (MD_SPAWN_BOLT is 1 now, the timed bolt every 45 s is off).
           v42: (1) PORTALS: the travel portals / jump pads between the platforms (hidden with phaseMask 2 by md_v40_maelstrom_cleanup.sql) appear when the fight starts (SetPortals, the hidden spawns are read from the database) and are hidden again at the kill, at a wipe and at the start of phase 2 (MD_PORTALS, MD_PORTALS_IN_PHASE2).
           (2) WIND JUMP: the character now lands in the MIDDLE of the other platform (before: 7 yards behind its edge, which was partly void -> he fell again and was brought back to the first platform), the jump is longer / higher (air time grows with the distance, arc 26).
           (3) AFTER THE KILL the aspect buffs are removed for good: the Aspect NPCs carry the presence as an area aura and put it back on the raid again and again once the controller is dead -> they are stripped now, and for 25 s a timer on Thrall removes presences, Enter the Dream, Carrying Winds and the learned abilities every second.
           (4) TABLEAU: head and wings turned exactly 180 degrees more (MD_TABLEAU_HEAD_TURN / MD_TABLEAU_WING_TURN) - the face looks at the platforms.
           v41: (1) TABLEAU FINAL: the test cycle is gone. Head 39355 + two wings 39349, both scale 0.50, 18 yards further back toward the middle of the whirlpool (away from the platforms), the HEAD turned 60 degrees to the right (MD_TABLEAU_HEAD_TURN).
           When Deathwing dies the head takes look #21 of the test list (display 39355, scale 0.25, aura 29266) and the wings get the same aura; the end movie follows 8.5 s later. Everything stays 30 minutes, then it despawns.
           (2) WIND JUMP (MD_EDGE_JUMP) rebuilt like Blizzard's Carrying Winds: a character that jumps off / walks off / falls from ANY side of a platform (or ends up in the water) is caught in the air and carried by a REAL jump (no teleport)
           to the platform on the same side (left side = left platform, right side = right platform), lands near the edge across the gap and gets Carrying Winds 106664 (+60 % speed for 10 s, stacks twice). The outer ends (Alexstrasza left, Kalecgos right),
           the platform of a running round and phase 2 bring the character back to its own platform. Nobody falls into the Maelstrom any more. The display test NPC is switched off (MD_TEST_NPC 0).
           v40: END CINEMATIC: 4 s after Deathwing dies every player of the raid gets the Dragon Soul finale movie (movie id 76 = dsi_act4, MD_END_MOVIE_*), sent by Thrall's event so it survives the despawn of the controller.
           The victory chest is summoned by this script only AFTER the kill (as before); md_v40_maelstrom_cleanup.sql removes DB-spawned chests and hides the travel platform NPCs / jump pads of the arena.
           v39: (1) EDGE JUMP between the platforms (MD_EDGE_JUMP): a character that stands at the edge of a platform facing a neighbour platform jumps there by itself (left side = the platform on the left, right side = the platform on the right;
           left = towards Alexstrasza, right = towards Kalecgos when you look at the middle of the arena). No NPC / DB needed. The old 'Carrying Winds' gates stood in the void between the platforms, nobody could ever reach them.
           The platform of the running round can not be left until it is finished (MD_EDGE_LOCK_ACTIVE). GM characters jump too.
           (2) DISPLAY TEST NPC (entry 913030, md_v39_display_test.sql): add it by hand with .npc add 913030, it hovers there and changes display / scale / aura / animation every 20 s; the GM menu (click it) gives next / previous / pause / height / size.
           v38: SPELLS ON DEATHWING. Auto attacks worked, spells did not: the hit target stood ~110 yards from the raid at the head's spot, and the spell range check (client + server) is stricter than the melee swing.
           Now the invisible hit target stands ON YSERA'S PLATFORM (MD_TARGET_NEAR 1, a few yards toward the head, MD_TARGET_REACH 45), so ranged and melee spells reach it. The head model / tableau stay where they are, all hits still go to Deathwing.
           The reach / hit box of both head targets is also put back every 100 ms (SetObjectScale of the core resets it), and every 10 s 'SPELL-DIAG' lines in the log show distance + line of sight of up to 3 players to both targets.
           v37: DEATHWING IN THE MAELSTROM (MD_TABLEAU): at the encounter start a head + 2 wings (entries 913020 / 913021, md_v37_tableau.sql) appear in the middle of the Maelstrom and HOVER there (they cannot fall: flying template + position hold every second).
           Every 30 s (MD_TABLEAU_TEST_MS) the script switches to the next preset of g_TableauPresets (model, scale, aura, animation, height) and announces '[TABLEAU TEST n/N]' - tell me the number that looks right and I make it final (MD_TABLEAU_FIXED = that number - 1).
           v36: AUTO RETARGET: every poll, a raider whose selection is the head (or the controller) is switched to the invisible target on the server (selection + melee auto attack). MD_AUTO_RETARGET 0 = off.
           v35: the head is selectable again (MD_HEAD_VISUAL_SELECTABLE 1) and every poll unlocks the invisible target if its flags are still set.

           v34: (1) FIXED TARGET: when the head falls, an INVISIBLE target (entry 913002 / display 11686) is summoned at X -12014.761719 Y 12151.302734 Z -31.163763 O 0 (MD_TARGET_*). It becomes attackable when the burn phase starts, every hit goes to Deathwing.
           The visible head model is no longer selectable (MD_HEAD_VISUAL_SELECTABLE 0), so Tab / /target Deathwing / nameplates always land on the invisible target (the server cannot change a player's client target by itself).
           (2) HP BAR 20 % <-> 50 %: the head targets were out of combat, so the core REGENERATED them by 1/3 of max health every ~2 s (20 % + 33 % = 53 %), then the poll put them back. Regeneration is now switched off (MD_USE_REGEN_API)
           and the head AI + the poll no longer count the same hit twice (g_HeadAiShown). Poll 100 ms. The jaw test cycling is gone.
           v33: JAW HITBOX. The visible head keeps YOUR exact spot (origin -12014.76 / 12151.30 / -31.16), but its origin is ~66 yards BEHIND the jaw, ~100 yards from the raid - too far for the client / LoS. Now a second, INVISIBLE target
           (display 11686, attackable, selectable, tab-targetable, every hit goes to Deathwing, same HP bar) stands ON THE JAW: origin + MD_JAW_FWD yards along the facing, MD_JAW_Z_OFF yards up (the gap between Ysera's and Nozdormu's platform).
           Because that spot is a guess, the hitbox TESTS 9 positions (a new one every 15 s, announced '[JAW TEST n/9]'): the target circle shows where it stands. Tell me the number that sits on the jaw -> MD_JAW_FIXED_VARIANT.
           HP going up and down: that is the Regenerative / Congealing Bloods HEALING Deathwing when they reach the head (log: 'Regenerative Blood reached the head: Deathwing healed by'), by design - kill the bloods. MD_P2_BLOOD_HEAL_PERMILLE 0 = no healing.
           v32: YOUR LOG (09:33:27) SHOWED THE REAL CAUSE OF THE SUDDEN DEATH - NOT THE ASPECTS: the head target had a 1,000,000,000 HP pool while Deathwing has 25,000,000, so when a Regenerative Blood HEALED Deathwing by
           250,000 the mirrored bar of the head rose by 10,000,000 (x40) and the poll treated that rise as '10,000,000 damage' -> 'head target hit for 10000000: 4450000 -> 1 HP' -> killing blow. The same effect made the HP
           'go up and down'. Fixed: (1) the head target has the SAME max health as Deathwing (1:1, no more x40), (2) the poll compares the head with the value THIS script set last (headShownSet), so a heal / any change of Deathwing's
           health can never turn into damage, (3) only damage of PLAYERS (or their pets / guardians / vehicles) is passed on to Deathwing - damage of any NPC (Aspects, adds) on the head is ignored and logged,
           (4) reach 160 / hit box 25 so the head can be hit from the far end of the platforms (the far end of Ysera's platform is ~100 yards away), (5) limb effect locked to variant #3 (kits 22445 + 22446).
           v31: (1) PHASE 2 HEAD: the head target now SHOWS the real health of Deathwing (about 20 %) instead of a full bar, and it keeps showing it after every hit (MD_HEAD_SHOW_REAL_HP).
           (2) REACH: combat reach / hit box of the head are much bigger (MD_P2_REACH 80), so melee AND ranged can hit it from the platform edges although the head lies ~45 yards away and ~28 yards below.
           (3) LIMB EFFECT TEST SYSTEM: g_LimbVariants (retail order = visual kit 22445 -> spell 107991 -> visual kit 22446, with / without the grow animation, plus some aura candidates).
               Every limb replays the next variant every 10 s and announces '[LIMB TEST n/N] name' in chat + 'LIMB-TEST' lines in the log. Tell me the number -> MD_LIMB_FIXED_VARIANT.
           v30: LIMB EMERGE EFFECT. Every limb (Arm / Wing Tentacle) now APPEARS instead of popping in: (1) the retail 'limb emerge' visual spell 107991 is cast on it, (2) it GROWS from 15 % to its full size in 12 steps (~1.6 s),
           (3) optional: the retail spell visual kits 22445 (before) / 22446 (after) (MD_LIMB_USE_VISUALKIT, off because not every 4.3.4 core has SendPlaySpellVisualKit), (4) optional permanent aura on the limb (MD_LIMB_EXTRA_AURA).
           The limb becomes attackable 2 s after the round starts (it used to be 0.5 s) so nobody hits it while it is still growing. The log shows 'limb emerge: ...' lines, including whether spell 107991 exists in your DBC.
           v29: HEAD = YOUR EXACT SPOT: X -12014.761719  Y 12151.302734  Z -31.163763  O 2.341238, scale 0.35 (no set-back, no anchor override, variant #11 SLUMP locked).
           v28: YOUR LOG PROVED IT: the 'first' id of each pair (105825 / 105823 / 106456 / 106026) is only an EMITTER: a periodic aura that re-casts the 'second' id (106028 / 106027 / 106457 / 106029, duration ~1.4 s)
           on the character and on every party member, again and again. That is 8 icons and the flicker. The SECOND id is the real buff (+20% health / haste / healing / damage).
           Now ONE aura per aspect = the second id, put on directly (AddAura), made permanent; the emitter is never cast, and removed if it shows up (fallback: if AddAura gives nothing, the emitter is cast once and removed as soon as the buff exists).
           PHASE 2 HEAD: it is set BACK along its facing (MD_HEAD_BACK_YARDS) so the jaw / face end of the model lies in the gap between Ysera's and Nozdormu's platform; the variant is locked to #11 (SLUMP fall animation).
           v27: ASPECT PRESENCES, ONE CLEAN CYCLE. Rule: fight start = the 4 presence buffs land ONCE; when a platform is finished ITS buff is removed and stays removed; phase 2 = the 4 buffs land ONCE again.
           Cause of the 'Alexstrasza + Nozdormu added / removed every few seconds' loop (to be confirmed by your log): the aura of the pair ran OUT (spell duration, my notes say 21 s) or was pushed onto the player by an AURA of the
           Aspect NPC itself (area aura from the DB), and my refresh cast it again each time. Now: (1) every aura of the pair is made PERMANENT (duration -1) the moment it is seen; (2) it is only cast again if it is gone
           for 6 s and never more than once per 20 s (and the reason is logged: 'vanished N s after it was applied, source = ...'); (3) the log names the SOURCE of every aura (player / which NPC entry);
           (4) auras of these ids on the Aspect NPCs are stripped (a DB 'auras' column / area aura would re-apply them forever); (5) removing a platform clears the state so phase 2 can give the buff immediately.
           v26: HEAD ANIMATION FINDER (phase 2). Research: in the retail encounter the phase 2 head is NOT the controller: Deathwing (56173) casts SLUMP (spell 106708, 110062 on death) and a second Deathwing NPC (57962)
           is summoned at -12063.5 / 12198.9 / z -13.04 = in the GAP between Ysera's and Nozdormu's platform, about 10 yards BELOW the platform floor (Wowhead: 'landing between the two central platforms').
           So: (1) HeadPos now uses the retail x / y / facing; (2) the test system is gone (the 20 s 'Aspects strike him' safety net is removed, the head can no longer die by itself);
           (3) NEW: once the head has landed it CYCLES through every model / animation / spell variant every 15 s (MD_HEAD_CYCLE). Every change is announced in chat and logged as 'HEAD-TEST #n/N'.
           Tell me the number that looks right and I set MD_HEAD_FIXED_VARIANT to it (the cycle stops, that variant stays). Variant list = g_HeadVariants (add / change lines freely).
           v25: PRESENCE FLAPPING. Your report: Alexstrasza + Nozdormu appeared twice and were added / removed every few seconds (max health jumping). Two things of mine did that:
           (a) the 'double buff cleanup' removed the second id of the pair every second (if the first id's aura keeps re-applying the second one, that is a remove / re-add loop = the flapping);
           (b) v24 added the aura directly (AddAura) IMMEDIATELY after the cast, before a triggered second aura could arrive = a second copy.
           Now: nothing of the pair is ever removed while the aspect is active (MD_PRESENCE_REMOVE_DUPLICATE 0), AddAura only happens if 2.5 s after the cast there is STILL no aura, at most once per 30 s,
           and every CHANGE of what the character carries is logged ('presence state of ...: aura A YES/no, aura B YES/no') so the log shows exactly which ids appear.
           v24: (1) presences use YOUR four spell ids 105825 / 105823 / 106456 / 106026 (MD_PRESENCE_USE_VISIBLE_ID 0; they were cast with the second ids 106028 / 106027 / 106457 / 106029 that gave no aura),
           with an AddAura fallback if the cast puts no aura on the character; each one is removed when ITS platform is done (platDone) - unchanged;
           (2) the head kept the head model only until the DEAD stand state: the death animation of 39355 shrinks/hides the model and the claw next to it was all that was left.
           Now: no dead state (MD_HEAD_LIE_STATE 0), the claw backup is OFF, the head NPC also gets 39355 as NATIVE display, and every 150 ms the script checks the display and puts it back (logged).
           v23: (1) PHASE 2 head: scale 0.25, now lies BETWEEN Ysera's and Nozdormu's platform (HeadPos), falls from the air during the 5 s intro and then lies (death pose);
           (2) the 4 Aspect presences are real DBC buffs on the character from the first second (MD_PRESENCE_SCRIPT_ALEX_NOZ 0);
           (3) retail HP of every NPC by mode 10N/25N/10H/25H (MD_HP_PCT 100), test damage x1.0 and the Aspect wipe back on;
           (4) phase 1: every 40 s the Mutated Corruption and the Regenerative Bloods of the CURRENT platform come back if they are dead (limb still alive);
           (5) phase 2: 6-7 Elementium Fragments per wave, 9-10 Regenerative Bloods every 60 s that RUN TO THE HEAD and heal it when they arrive.
           v22: ROOT CAUSE (finally): the ENTRY NUMBERS. A 4.3.4 creature GUID has only 20 bits for the entry (max 1 048 575). 9100001 / 9100020 / 9100011-15 are bigger, so the GUID
           overflows into the type bits: the server finds the NPC (HaveAtClient=1, hostile, alive) but the CLIENT cannot draw it, cannot target it, and crashes at login when such an NPC is spawned
           statically. That is why EVERY version of the head was invisible, whatever model it wore (39354 and 39355 alike), and why '.npc add' crashed WoW. All head/anchor entries moved below 1 048 575:
           head NPC 913001, claw 913002, anchors 913011-913015 (md_v22_entry_fix.sql renames them). Everything else of v21 stays.
           v21: YOUR TESTS: '.npc add 9100001' showed nothing and the WoW client crashed at the next login until the spawn was deleted from the DB; 9100001 had modelid1 = 39355.
           => a creature TEMPLATE with model 39355 is dangerous on your client. NEW head NPC entry 9100020 'Deathwing' (md_v21_head_npc.sql, a clean copy of the visible NPC 58131): its template wears the
           safe model 39354, the SCRIPT puts display 39355 / scale 0.5 on it after the summon (nothing with 39355 is ever stored in the DB or spawned statically). The old claw 9100001 (model 39354)
           is summoned next to it as a second clickable target (MD_P2_CLAW_BACKUP) - both forward every hit to Deathwing. Cosmetic 9100015 head is off (MD_HEAD_VISUAL_ON 0).
           v20: YOUR LOG v19: the head target (9100001, display 39355 scale 0.5) WAS summoned, hostile, HaveAtClient=1, but 'forwarded damage 0' for 83 s = nobody could hit it.
           The server side is fine (selectable, attackable, in range), so it is the CLIENT: a creature with model 39355 is not drawn / not clickable where the origin lies (the mesh spans
           hundreds of yards around its origin). => the head is now TWO creatures: (1) the CLICKABLE TARGET wears the model that you proved visible in phase 1 (tentacle 39354, scale
           MD_HEAD_TARGET_SCALE) and stands on Ysera's platform; (2) a cosmetic, non-selectable 'visual head' (entry 9100015) wears 39355 at scale 0.5 (your GM test) - if your client draws it you see
           the head, if not nothing is lost. Test in game: /target Deathwing during phase 2.
           v19: ROOT CAUSE FOUND IN YOUR DB CHECK (q1): entry 9100001 has modelid1 = 39355 and 39355 has NO row in creature_model_info -> Creature::Create refuses it -> 'summon FAILED'.
           (1) md_v19_fix.sql adds the model info row and gives 9100001 the proven model 39354 as template model; (2) the script MORPHS the head target at runtime to display
           MD_HEAD_DISPLAY (39355) at scale MD_HEAD_SCALE (0.5) - exactly your GM morph test that looks right; (3) chain entry 58129 removed (it still carries the old script npc_wing_tentacle_two);
           (4) the log prints whether creature_model_info knows the head display. v18 safety net + polling stay.
           v18: PHASE 2 STUCK FIX. Your log: 'proxy entry 9100001 summon FAILED' and the controller fallback was not clickable, so Deathwing stayed at 20 % until the raid died.
           (1) the head target is now taken from a CHAIN of entries (9100001, then the visible '(2)' copies 58131/58132/58133/58129/58130) and every failure is logged with its entry;
           (2) damage on the head target is moved to Deathwing by polling (SyncHeadTarget every 150 ms), so it works with ANY entry, with or without the proxy script;
           (3) the target gets a huge health pool + faction/flags/scale set in code; (4) SAFETY NET (MD_P2_FAILSAFE): if nobody hurts Deathwing for 60 s the Aspects strike him
           (2 % per 3 s after 20 s without damage) until he dies, so the fight can ALWAYS be finished; (5) proxy is removed on wipe; more diag lines (candidate list, forwarded damage, idle time).
           v17: (1) display 39355 is OFF: adding NPC 56173 with it and logging in again closed your WoW client (deleting the NPC fixed it) and the model was never drawn in the fight
           -> the controller keeps the INVISIBLE template model (run md_v17_safe_display.sql), the visible head target is the proxy; (2) the Ysera/Kalecgos presence flapped: the script
           removed the OTHER id of the pair every second, but your spell data puts the aura under that id -> both ids are accepted now; (3) the head target logs every hit it passes on
           (your log: Deathwing stayed at 20.0% for 5 minutes = not one hit arrived) and its faction / flags.
           v16: (1) your log: the head NEVER falls (the server position stays z -2.7 for the whole phase 2, HaveAtClient=1) - it is the CLIENT that does not draw model 39355,
           so phase 2 gets its guaranteed visible target back (MD_P2_PROXY 1) and the head is pinned to its spot (HoldHead) with a height knob MD_HEAD_Z_LIFT for tests;
           (2) Ysera/Kalecgos presence spells were cast again EVERY second (HasAura never true) -> now at most once per 10 s per player.
           v15: (1) Deathwing's head = display 39355 at scale 0.2 (the only size your client draws), the head proxy target is switched off (MD_P2_PROXY 0), the
           controller itself is the target; (2) ALEXSTRASZA + NOZDORMU rebuilt after Wowhead / Icy Veins: Cauterize and Time Zone are abilities of the ASPECT NPCs, players never
           learn them (they used to get both in the spellbook = broken spells / client error); Alexstrasza's Presence (+20% max health) and Nozdormu's Presence (+20% haste) are applied
           by the script (no spell packet reaches the client); Time Zone = -50% attack speed on the whole platform (the old call made enemies attack FASTER); Cauterize hurts the
           heroic Corrupting Parasite (3% every 0.5 s) and weakens Corrupted Blood in phase 2; (3) flow fixes: phase 2 head position bug, a round without any NPC can no longer hang.
           v9: (1) all 4 aspect presences + abilities are on the raid from the start of the fight; when a platform is finished the buff and the ability of THAT
           aspect are removed (Wowhead: buffs last until the limb of the aspect's platform is dead); (2) limb sits at the START of its platform (11 yd from the landing
           spot), Mutated Corruption + Regenerative Bloods next to it; (3) PHASE 2 rebuilt after the Wowhead / Icy Veins guide: head falls on Ysera's platform
           (5 s crash, then attackable, 20 % HP, melee reachable), Corrupted Blood ticks every 2 s and grows with every 5 % lost, all 4 aspects for the whole
           phase, Elementium Fragments (3 / 8) every 90 s + Shrapnel, 2 Elementium Terrors + Tetanus every 90 s, Congealing Blood (8, heroic) at 15 / 10 / 5 %
           that heals 1 % when it reaches Deathwing and comes again if he is healed above the step, 15 min enrage, diag lines every 15 s, victory chest owned by Thrall.
           v6: PHASE 1 REWORK - sequential platforms Ysera -> Alexstrasza -> Nozdormu -> Kalecgos. Every platform gets its own limb (arm/wing)
           + 1 Mutated Corruption + 4 Regenerative Blood, summoned when the round starts (limbs are no longer DB spawns, they are summoned at the
           platform so they are always visible). Round is over when ALL of them are dead -> announcement, 10 s later the next platform starts,
           after the 4th the boss goes to phase 2. Only the aspect of the CURRENT platform gives its presence AND its ability (learned while the
           player stands on that platform: Enter the Dream / Cauterize / Time Zone / Spellweaving).
           v5: server log (MadnessOfDeathwing.log + worldserver console + [MD] chat lines for GMs) for every step / error, template check at start,
           limbs are no longer tracked in 'summons' (summons.DespawnAll() used to remove the other 3 limbs), temp limbs cleaned on wipe/kill,
           numbers taken 1:1 from the Wowhead ability table (Crush, Impale, Degenerative Bite, Tetanus, Blistering Heat, Shrapnel) via
           CastCustomSpell, Corrupting Parasite explodes for its remaining health, Elementium Bolt repeats every 45 s, x/4 Aspect attack counter.
           v4 (full Wowhead Cata Classic guide pass): corrected spell ids (Degenerative Bite 105841, Shrapnel 106794), single 15 min enrage for the
           whole fight, raid waits for the platform switch, Carrying Winds gates between platforms, Impale falls back to the nearest player,
           Bolt: initial hit with distance falloff + flat pulses every 5 s + Time Zone slow, per-swing Degenerative Bite / Tetanus (scales with
           Time Zone), Parasite also spawns when the host dies, Shrapnel 7 s cast cycle, 4 Congealing Blood spawn points (slow only, no stun/root),
           Deathwing head lands between Ysera and Nozdormu.
           v3 (Wowhead guide check): saved kill (explicit DONE + SaveToDB, Reset never overwrites DONE), Hemorrhage repeats until the limb dies,
           phase 2 add timings (Fragments a few seconds after the fall, Terrors 25 s later), 10 Congealing Bloods only at 15/10/5 %,
           an untanked Mutated Corruption kills the Aspect after 4 casts (wipe).
           Full rewrite (v2). Encounter is driven by the Deathwing (56173) controller NPC that is summoned
           by Thrall's gossip. The 4 limbs are the static spawns already in your DB (56167, 56846, 56168,
           57972); the controller finds them, assigns them to the nearest platform and runs the whole
           fight: Assault Aspects -> Mutated Corruption -> Corrupting Parasite (heroic) -> Elementium Bolt
           -> Cataclysm -> limb dies -> next platform -> phase 2 (Corrupted Blood, Fragments, Terrors,
           Congealing Blood on heroic).
           Spell ids are tagged:  [W] confirmed on Wowhead during the rewrite
                                  [R] recollection / carried over from the old script -> verify once with
                                      ".lookup spell <name>" before the first test.
           Anything that is NOT a DBC-driven spell is done in script (Burning Blood, Elementium Blast,
           Corrupted Blood, Parasitic Backlash, Unstable Corruption, Agonizing Pain, Expose Weakness,
           Regenerative energy, Congealing heal, Time Zone slow).
SDCategory: Dragon Soul
EndScriptData
*/

#include "ScriptPCH.h"
#include "SpellScript.h"
#include "SpellAuraEffects.h"
#include "dragon_soul.h"
#include "Chat.h"
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <set>
#include <map>

#define TRALL_MENU   "We are ready!"
#define TELE_MENU_1  "Alexstrasza's platform"
#define TELE_MENU_2  "Nozdormu's platform"
#define TELE_MENU_3  "Ysera's platform"
#define TELE_MENU_4  "Kalecgos' platform"

// ---- debug / test switches ------------------------------------------------------------------
#define MD_LOG_TO_FILE          1       // append every step to MadnessOfDeathwing.log (worldserver folder)
#define MD_LOG_TO_CONSOLE       1       // also print to the worldserver console
#define MD_GM_DEBUG             1       // send "[MD] ..." chat lines to every GM in the instance
#define MD_TEST_DAMAGE_PCT      100     // v23: 100 = Wowhead numbers (was 20 for the solo tests). Solo test: 5 = all scripted damage x0.05
#define MD_TEST_NO_ASPECT_WIPE  0       // v23: 0 = an untanked Mutated Corruption kills the Aspect (wipe) like retail. 1 = it only warns (solo tests)
#define MD_HP_PCT               100     // v23: 100 = retail health of every NPC (Icy Veins table). Solo test: 10 = a tenth

namespace
{

// ---------------------------------------------------------------------------------------------
// Spells
// ---------------------------------------------------------------------------------------------
enum MdSpells
{
    SPELL_ASSAULT_ASPECTS       = 107018, // [R] cast by Deathwing on the aspect of the chosen platform
    SPELL_CATACLYSM             = 106523, // [W] 60 s cast, ~1.5M raid damage when it completes
    SPELL_ELEMENTIUM_BOLT       = 105651, // [W] channel (visual), the bolt NPC does the damage
    SPELL_AGONIZING_PAIN        = 106548, // [W] documented only: 20% max health + stun is done in script
    SPELL_CORRUPTING_PARASITE   = 108649, // [W] heroic 10 s debuff, AuraScript below spawns the NPC
    SPELL_CRUSH                 = 106385, // [W] Mutated Corruption, line damage towards a random player
    SPELL_IMPALE                = 106400, // [W] Mutated Corruption, tank hit, +100% taken for 45 s
    SPELL_DEGENERATIVE_BITE     = 105841, // [W] was 105842 (wrong). Regenerative Blood, stacking dot, cast on every melee swing
    SPELL_BLISTERING_HEAT       = 105444, // [W] Blistering Tentacle, stacking raid debuff
    SPELL_SHRAPNEL              = 106794, // [W] was 106791 (wrong). Elementium Fragment, 7 s cast, 390k-410k unresistable physical
    SPELL_TETANUS               = 106728, // [W] cast by the Terror AI on every melee swing, stacks
    SPELL_PLAY_MOVIE            = 110112, // end cinematic (from old script)

    // reference ids from the Wowhead guide (the effects are done in script, kept here for documentation / .lookup spell)
    SPELL_BURNING_BLOOD         = 105401, // [W] limb pulse every 2 s, scales with missing limb health
    SPELL_HEMORRHAGE            = 105863, // [W] limb spawns the Regenerative Bloods
    SPELL_CORRUPTED_BLOOD       = 106835, // [W] phase 2 raid pulse every 2 s
    SPELL_CAUTERIZE             = 109045, // [W] Alexstrasza, kills Blistering Tentacles after 5 s
    SPELL_TIME_ZONE             = 105799, // [W] Nozdormu, -50% attack speed, slows the Bolt
    SPELL_EXPOSE_WEAKNESS       = 106613, // [W] +100% damage taken by the limb (done in limb AI)
    SPELL_CARRYING_WINDS        = 106664, // [W] Thrall, platform to platform transport
    SPELL_ENTER_THE_DREAM       = 106464, // [W] Ysera, -50% damage taken for 2.5 s
    SPELL_SPELLWEAVING          = 106040, // [W] Kalecgos, spell damage buff (ability the player uses)

    // Aspect presences (passive raid buffs) - ids confirmed on Wowhead
    SPELL_ALEXSTRASZA_PRESENCE  = 105825, // [W] +20% max health
    SPELL_NOZDORMU_PRESENCE     = 105823, // [W] +20% haste
    SPELL_YSERA_PRESENCE        = 106456, // [W] +20% healing done (grants Enter the Dream 106464)
    SPELL_KALECGOS_PRESENCE     = 106026, // [W] +20% damage done (Spellweaving 106040)
    // v14: Spell.dbc has TWO "Presence" spells for every aspect: the ids above (no description, duration 21) and these (they carry the tooltip text, attribute 1024):
    SPELL_ALEXSTRASZA_PRESENCE_2 = 106028,
    SPELL_NOZDORMU_PRESENCE_2   = 106027,
    SPELL_YSERA_PRESENCE_2      = 106457,
    SPELL_KALECGOS_PRESENCE_2   = 106029,
};

// v7: the NPCs of the fight are summoned with the entries that are VISIBLE on your client (the "(2)" copies of the original NPCs, which you can see
// after `.npc add`). md_v7_db.sql gives them the script, faction, level, damage, HP and immunities of the original NPCs, so they behave exactly
// like them. 0 = summon the original entries again.
// v9: distance (yards) of the limb from the landing spot of its platform: it stands at the START of the platform, next to where the raid arrives
// (it used to be 20 yards = the middle of the platform). Mutated Corruption stands 8 yards beside it, the Regenerative Bloods around it.
#define MD_LIMB_AT_RETAIL_SPOT  1       // v12: 1 = limbs at the original spawn spots (LimbRef), 0 = near PlatStart
#define MD_LIMB_FROM_START      9.0f    // v10: yards from the START point of the platform (PlatStart) towards its center
#define MD_MUTATED_NEAR_LIMB    0       // v14: 0 = Mutated Corruption at its retail spot at the back of the platform (inside the platform, your log: it can be killed there)
#define MD_USE_VISIBLE_ENTRIES  1
#if MD_USE_VISIBLE_ENTRIES
  #define MD_E_MUTATED          58137
  #define MD_E_BLOOD            58135
  #define MD_E_FRAGMENT         58140
  #define MD_E_TERROR           58127
#else
  #define MD_E_MUTATED          NPC_MYTATED_CORRUPTION
  #define MD_E_BLOOD            56263
  #define MD_E_FRAGMENT         NPC_ELEMENTIUM_FRAGMENT
  #define MD_E_TERROR           NPC_ELEMENTIUM_TERROR
#endif

// v7: phase 2 - the Deathwing head model (39355) is not rendered by your client, so the head would be invisible and could not be attacked. While phase 2
// runs the controller wears a model that IS visible (arm tentacle 39354 = same as the visible NPC 58131). 0 = keep the template model.
// v11: your phase 2 log shows the head alive at 20.0 % for 7 minutes: nobody could target it. The old Deathwing model (display 35361) was NOT drawn either.
// Until you tell me which display of md_dwhead_test.sql looks right, the head wears the claw tentacle (display 39354 = DEATHWINGCORRUPTEDCLAW.M2), the SAME model
// as the Arm Tentacle limb that you see and kill in phase 1 (so it is guaranteed to be drawn). Then ONLY these two numbers change:
//   MD_P2_STANDIN_DISPLAY = the display id you pick        MD_P2_STANDIN_SCALE = the creature scale (the "x0.xxx" in the test NPC name = about 25 yards)
// v15: YOUR TEST: display 39355 (DEATHWINGCORRUPTED = the head) is drawn by the client ONLY at scale 0.2 (bigger = invisible). Template + script use this pair now.
// v17: 0 = the controller keeps the model of its TEMPLATE (invisible stalker 11686 after md_v17_safe_display.sql). 39355 crashed your client on login.
#define MD_P2_STANDIN_DISPLAY   0
#define MD_P2_STANDIN_SCALE     0.2f
// v12: GUARANTEED TARGET for phase 2. Your tests: the head model is not drawn (35361 and the 4.3 models), so nobody could click Deathwing. While the real model is
// unknown, a normal NPC (entry MD_HEAD_PROXY_ENTRY, created by md_v12_head_proxy.sql as a clone of the Arm Tentacle (2) that you can see) stands at the head
// position. It is attackable, shows 'Deathwing' as name, never loses health and passes EVERY hit on to the real Deathwing controller; the killing blow kills him,
// so JustDied (victory, chest, achievements, lockout) runs normally. 0 = off.
// v16: 1 = a visible NPC (entry MD_HEAD_PROXY_ENTRY) stands at the head and passes every hit to Deathwing. Your v15 test: with 0 nobody could click the head (the client does
// not draw 39355 in the fight), the head stayed at 20% for the whole phase. Set 0 only when you SEE the head model.
#define MD_P2_PROXY             1
// v16: raises the head (yards) for tests. Server side it never falls (log: z -2.7 all the time). The model 39355 spans about -34 .. +59 yards around its origin at scale 0.2,
// so test 0, 20, 40. The anchor NPC 913015 overrides this (its own height is used).
#define MD_HEAD_Z_LIFT          0.0f
#define MD_HEAD_PROXY_ENTRY     913002  // v22: was 9100001 - entries above 1048575 overflow the 20-bit entry field of a 4.3.4 GUID (client cannot draw / target / survive them)
#define MD_P2_PROXY_SCALE       1.0f
// v18: head target chain + safety net
#define MD_HEAD_DISPLAY         39355   // v19: DEATHWINGCORRUPTED = the real head. Your GM test: morph 39355 + scale 0.5 looks right. 0 = keep the template model
#define MD_HEAD_SCALE           0.35f   // v23: was 0.5 (too big in the fight). 0.2 smaller / 0.3 bigger
#define MD_HEAD_FALL            1       // v23: 1 = the head starts MD_HEAD_FALL_HEIGHT yards up and falls onto the spot during the 5 s intro
#define MD_HEAD_FALL_HEIGHT     40.0f
#define MD_HEAD_FALL_SPEED      16.0f   // yards / second of the fall
#define MD_HEAD_FALL_MS         3200    // after this the head 'lies down'
#define MD_HEAD_LIE_STATE       0       // v24: stand state after the fall: 0 = none (pose stays). 7 (dead) made the model shrink / vanish on your client. 3 = sleep, 8 = kneel can be tried
#define MD_P2_PROXY_SCALE_V18   MD_HEAD_SCALE
// v20: the CLICKABLE target uses a model that is proven visible on your client (Arm Tentacle claw 39354, killed in phase 1); the head model 39355 is only cosmetic
#define MD_HEAD_TARGET_DISPLAY  39354
#define MD_HEAD_TARGET_SCALE    1.5f
#define MD_HEAD_NPC_ENTRY       913001  // v22: was 9100020. v21: the head NPC (template model 39354 = crash safe, the script morphs it to MD_HEAD_DISPLAY / MD_HEAD_SCALE)
#define MD_JAW_HITBOX           1       // v33: 1 = invisible hit target on the jaw (see variants). 0 = none
#define MD_JAW_DISPLAY          11686   // invisible stalker model
#define MD_JAW_SCALE            1.0f
#define MD_JAW_BOUNDING         8.0f
#define MD_JAW_REACH            45.0f       // v38: was 100 (the target now stands on the platform of the raid)
#define MD_JAW_TEST_MS          15000
#define MD_JAW_FIXED_VARIANT    0       // v34: 0 = no more test cycling (the invisible target stands at MD_TARGET_* below)
// v34: the invisible target: summoned when the head FALLS, attackable when the burn phase starts
#define MD_TARGET_X             -12014.761719f
#define MD_TARGET_Y             12151.302734f
#define MD_TARGET_Z             -31.163763f
#define MD_TARGET_O             0.0f
#define MD_HEAD_VISUAL_SELECTABLE 1     // v34: 0 = the visible head cannot be selected, so every 'Deathwing' target is the invisible one. 1 = head is clickable too (its hits are forwarded as well)
// v34: 1 = switch off the core's health regeneration of the head targets (the cause of 20 % -> 53 % jumps). If your core does not know 'setRegeneratingHealth' (error C2039), try 'SetRegeneratingHealth', or set 0 here
#define MD_USE_REGEN_API        1
#define MD_END_MOVIE            1       // v40: 1 = the end cinematic plays after the kill
#define MD_END_MOVIE_ID         76      // v40: 73 = act 1, 74 = act 2, 75 = act 3, 76 = act 4 / finale (Deathwing destroyed)
#define MD_END_MOVIE_DELAY_MS   8500    // v40: wait after the kill (death animation, loot chest, Thrall's line)
#define MD_END_MOVIE_MODE       1       // v40: 1 = Player::SendMovieStart(id). 2 = raw SMSG_TRIGGER_MOVIE packet. 3 = the old spell 110112 (only if your Spell.dbc has it). Compile error with 1? use 2.
#define MD_WAVES                1       // v43: 1 = Mutated Corruption + orbs in 2 waves per platform (start, limb 50 %), bolts at limb 75 % / 25 %. 0 = the old behaviour
#define MD_WAVE_BLOODS          6       // v43: orbs (Regenerative Blood) per wave
#define MD_WAVE_PAIR            2       // v43: orbs per delivery
#define MD_WAVE_PAIR_MS         10000   // v43: time between two deliveries
#define MD_WAVE_ADDS_HP_PCT     70      // v43: health of the Mutated Corruption and of the orbs of a wave, % of the retail value (100 = as before)
#define MD_EDGE_JUMP            1       // v41: 1 = wind jump: nobody falls into the Maelstrom, a character that leaves a platform is carried to the platform of that side
#define MD_EDGE_POLL_MS         100     // v41: how often every character is checked (a fall is caught after a few yards)
#define MD_EDGE_FALL_Z          4.5f    // v41: yards below the height of the platform = falling
#define MD_EDGE_OUTSIDE         0.5f    // v41: yards beyond the floor of the platform while in the air = jumped / walked off the edge
#define MD_EDGE_AIR_BASE        1.6f    // v42: seconds in the air for a very short jump ...
#define MD_EDGE_AIR_DIST        40.0f   // v42: ... plus 1 second for every 40 yards (50 yards = 2.9 s). The speed is distance / air time
#define MD_EDGE_ARC             26.0f   // v42: height of the arc (26 = about 17 yards high; was 20)
#define MD_PORTALS              1       // v42: 1 = the travel portals between the platforms appear when the fight starts (they are hidden before: md_v40_maelstrom_cleanup.sql)
#define MD_PORTALS_IN_PHASE2    0       // v42: 1 = they stay in phase 2 too (the gossip teleports the raid off Ysera's platform!)
#define MD_EDGE_COOLDOWN_MS     1200    // v41: after the landing the wind does not catch the character for this time
#define MD_EDGE_LOCK_ACTIVE     1       // v41: 1 = the platform of a running round can not be left (the wind brings the character back); 0 = always free
#define MD_EDGE_WINDS_BUFF      1       // v41: 1 = Carrying Winds 106664 (+60 % speed, 10 s, stacks twice) with every jump, as on retail
#define MD_ARENA_X1             -12250.0f   // v41: the arena box in which the wind works (the 4 platforms + the Maelstrom around them)
#define MD_ARENA_X2             -11850.0f
#define MD_ARENA_Y1             12000.0f
#define MD_ARENA_Y2             12350.0f
#define MD_TEST_NPC             0       // v41: 1 = the display test NPC 913030 is registered again

#define MD_TARGET_NEAR          1       // v38: 1 = the invisible hit target stands on Ysera's platform (spells reach it). 0 = at MD_TARGET_X/Y/Z (the head's spot, ~110 yards away)
#define MD_TARGET_TOWARD        6.0f    // v38: yards from the platform centre toward the head
#define MD_SPELL_DIAG           1       // v38: every 10 s a log line with distance / line of sight of up to 3 players to the head target and the hit target
#define MD_TABLEAU              1       // v37: 1 = Deathwing head + wings hover in the middle of the Maelstrom from the start of the fight (needs md_v37_tableau.sql)
#define MD_TABLEAU_HEAD_ENTRY   913020
#define MD_TABLEAU_WING_ENTRY   913021
#define MD_TABLEAU_X            -12014.761719f      // middle of the Maelstrom (the spot you gave for the head)
#define MD_TABLEAU_Y            12151.302734f
#define MD_TABLEAU_Z            -31.163763f
#define MD_TABLEAU_O            0.0f
#define MD_TABLEAU_WING_SPREAD  45.0f               // yards: the two wings stand this far to the left / right of the head
#define MD_TABLEAU_HEAD_DISPLAY 39355               // v41: final look = the first shape of the test
#define MD_TABLEAU_WING_DISPLAY 39349
#define MD_TABLEAU_HEAD_SCALE   0.50f
#define MD_TABLEAU_WING_SCALE   0.50f
#define MD_TABLEAU_BACK         18.0f               // v41: yards further back toward the middle of the whirlpool (straight away from the platforms)
#define MD_TABLEAU_HEAD_TURN    2.0944f             // v42: radians the HEAD is turned: 2.0944 = the 60 degrees to the right of v41 (-1.0472) + exactly 180 degrees
#define MD_TABLEAU_WING_TURN    3.14159265f         // v42: radians every wing is turned (exactly 180 degrees); 0 = as in v41
#define MD_TABLEAU_DEAD_AURA    29266               // v41: look #21 after the kill: head 39355 scale 0.25 + this aura
#define MD_TABLEAU_DEAD_SCALE   0.25f
#define MD_TABLEAU_DEAD_WINGS   1                   // v41: 1 = the wings get the aura too
#define MD_TABLEAU_DESPAWN_MS   1800000             // v41: the dead Deathwing stays this long after the kill
#define MD_AUTO_RETARGET        1       // v36: 1 = players who select the head are moved to the invisible target (server side)
#if MD_USE_REGEN_API
#define MD_NO_REGEN(c)          (c)->setRegeneratingHealth(false)
#else
#define MD_NO_REGEN(c)          ((void)0)
#endif
#define MD_P2_CLAW_BACKUP       1       // v24: 0 = no claw, only the head (1 = also a claw target 5 yd next to it; the safety net still ends a fight nobody can hit)
#define MD_P2_FRAGMENTS_MIN     6       // v23: Elementium Fragments per wave
#define MD_P2_FRAGMENTS_MAX     7
#define MD_P2_BLOOD_MIN         9       // v23: Regenerative Bloods per wave (every 60 s) that run to the head
#define MD_P2_BLOOD_MAX         10
#define MD_P2_BLOOD_RUN_RATE    0.9f    // v23: run speed of those bloods (1.0 = 7 yd/s). Lower = more time for the raid to kill them
#define MD_P2_BLOOD_REACH       8.0f    // v23: a blood this close to the head heals it and vanishes
#define MD_P2_BLOOD_HEAL_PERMILLE 10    // v23: heal per blood that arrives, in 1/1000 of Deathwing's max health (10 = 1 %)
#define MD_HEAD_VISUAL_ON       0       // v20 cosmetic head (9100015): off, the head NPC itself wears 39355 now
#define MD_HEAD_VISUAL_ENTRY    913015 // non-selectable stalker template that carries the cosmetic head (DS Anchor: Deathwing HEAD)
#define MD_HEAD_VISUAL_Z        0.0f    // raise/lower the cosmetic head (yards) if the mesh floats or sinks
#define MD_HEAD_SHOW_REAL_HP    1       // v31: 1 = the head target shows Deathwing's real health percentage (20 %) after every hit. 0 = always full
#define MD_P2_TARGET_HP         1000000000u   // health pool of the stand-in: it must never die before the poll moves its damage to Deathwing
#define MD_P2_SYNC_MS           100     // poll interval (ms)
// v26: the safety net (Aspects strike the head after 20 s without damage) is REMOVED. The head only dies when the raid kills it.
#define MD_HEAD_USE_ANCHOR      0       // v29: 0 = always the exact HeadPos (an anchor NPC 913015 in the world is ignored)
#define MD_HEAD_BACK_YARDS      0.0f   // v28: yards the head origin is moved BACK (against its facing). More = the face reaches further into the gap. 0 = retail spawn point
#define MD_HEAD_CYCLE           1       // v26: 1 = after the landing the head changes model / animation every MD_HEAD_CYCLE_MS (see g_HeadVariants). 0 = off
#define MD_HEAD_CYCLE_MS        15000
#define MD_HEAD_FIXED_VARIANT   10      // v28: LOCKED to #11 (SLUMP fall). Other picks: 13 = #14 lower in the gap, 17 = #18 bigger. -1 = cycle again. was -1      // v26: -1 = cycle through all. 0..N-1 = ONLY this variant (the one you picked), no cycling
#define MD_P2_REACH             160.0f   // combat reach of the head (melee can touch it from the edge of the model)
#define MD_P2_BOUNDING          25.0f    // hit box radius

enum MdCreatures
{
    NPC_MD_ELEMENTIUM_BOLT      = 56262,  // [W]
    NPC_MD_REGENERATIVE_BLOOD   = 56263,  // [W]
};

enum MdPlatforms
{
    PLAT_ALEXSTRASZA = 0,   // wing, left-most
    PLAT_NOZDORMU    = 1,   // arm
    PLAT_YSERA       = 2,   // arm, Thrall's platform, phase 2 happens here
    PLAT_KALECGOS    = 3,   // wing, right-most
    PLAT_COUNT       = 4,
    PLAT_NONE        = 255,
};

enum MdEvents
{
    // controller
    EV_START = 1,
    EV_CHECK,
    EV_ENRAGE,
    EV_ASSAULT,
    EV_ACTIVATE_LIMB,
    EV_MUTATED,
    EV_PARASITE_1,
    EV_PARASITE_2,
    EV_BOLT,
    EV_CATACLYSM,
    EV_PHASE2,
    EV_PRESENCE,
    EV_CORRUPTED_BLOOD,
    EV_P2_ENGAGE,       // v9: the head has crashed down -> attackable, Corrupted Blood + adds start
    EV_RESPAWN_ADDS,    // v23
    EV_P2_BLOODS,       // v23
    EV_P2_HEAD_LIE,     // v23
    EV_P2_CYCLE,        // v26: next head variant
    EV_P2_JAW,          // v33: next jaw hitbox position
    EV_TABLEAU_HOLD,    // v37: keeps head + wings hovering at their spot
    EV_EDGE,            // v39: edge jumps between the platforms
    EV_WAVE_PAIR,       // v43: the next two orbs of the running wave
    EV_P2_SYNC,         // v18: moves the damage of the head target to Deathwing + safety net
    EV_P2_CLAMP,        // v10: keeps the head at 20 % during the 5 s intro (out of combat a creature heals 1/3 of its max HP every 2 s: your log showed 86.7 %)
    EV_FRAGMENTS,
    EV_TERRORS,
    EV_CONGEAL_TIMEOUT,
    EV_WINDS,
    EV_STAGE_CHECK,     // v6: is the round over (all NPCs of the platform dead)?
    EV_NEXT_STAGE,      // v6: 10 s after a round: start the next platform

    // limb
    EV_BURNING_BLOOD,
    EV_HEMORRHAGE,

    // adds
    EV_CRUSH,
    EV_IMPALE,
    EV_BLISTERING_HEAT,
    EV_CAUTERIZE,
    EV_BITE,
    EV_SHRAPNEL,
    EV_UNSTABLE,
    EV_REGEN_ENERGY,
    EV_CONGEAL_MOVE,
    EV_CONGEAL_SELECTABLE,
};

enum MdActions
{
    ACTION_LIMB_ACTIVATE = 1,
    ACTION_LIMB_EXPOSE   = 2,
    ACTION_LIMB_RESET    = 3,
};

enum MdData
{
    DATA_MD_PLATFORM  = 1,
};

enum MdTimers
{
    T_ACTIVATE_LIMB     = 2000,     // v30: was 500; the limb now needs ~1.6 s to emerge
    T_MUTATED           = 10000,    // 10 s after Assault Aspects (Icy Veins)
    T_PARASITE_1        = 12000,    // heroic, ~ with the Mutated Corruption
    T_PARASITE_2        = 72000,    // heroic, 60 s later
    T_BOLT              = 45000,    // 45 s after Assault Aspects
    T_BOLT_REPEAT       = 45000,    // Wowhead: "periodically" - a new Bolt every 45 s while the platform is assaulted
    T_CATACLYSM         = 120000,   // 2 min after Assault Aspects, 60 s cast
    T_STUN              = 6500,     // Agonizing Pain stun
    T_HEMORRHAGE        = 25000,    // first Hemorrhage 25 s after the limb is engaged
    T_HEMORRHAGE_REPEAT = 60000,    // ... and again every 60 s until the limb is dead
    T_BURN_TICK         = 2000,
    T_BOLT_TRAVEL       = 7000,     // flight time of the bolt
    T_BOLT_TRAVEL_TZ    = 14000,    // flight time while Nozdormu's Time Zone is up
    T_BLAST_TICK        = 5000,     // Wowhead: additional damage every 5 sec until the Bolt is destroyed
    T_UNSTABLE          = 10000,    // Unstable Corruption cast time
    T_UNSTABLE_TZ       = 15000,    // +50% inside the Time Zone
    T_CORRUPTED_TICK    = 2000,
    T_P2_INTRO          = 5000,     // v9: the head crashes down for 5 s (not attackable), then phase 2 starts
    T_P2_FRAGMENTS      = 5000,     // Wowhead: fragments a few seconds after Deathwing falls (counted from the end of the intro)
    T_P2_TERRORS        = 30000,    // Wowhead: terrors 25 s after the fragments
    T_P2_ADDS_INTERVAL  = 90000,
    T_RESPAWN_ADDS      = 40000,    // v23: phase 1: Mutated Corruption + Regenerative Bloods of the platform come back every 40 s while the limb lives
    T_P2_BLOODS_FIRST   = 20000,    // v23: phase 2: first wave of Regenerative Bloods that run to the head
    T_P2_BLOODS_INTERVAL = 60000,
    T_CONGEAL_TIMEOUT   = 60000,
    T_ENRAGE            = 900000,   // 15 min hard enrage
};

enum MdMisc
{
    MD_LIMB_ENTRY_COUNT     = 4,
    TIME_ZONE_RADIUS        = 45,    // v15: Time Zone covers the WHOLE platform of the fight (Icy Veins: "a bubble on the platform where the raid is fighting"), measured from the platform centre
    PLATFORM_RADIUS         = 60,    // a player this close to an anchor counts as "on that platform"
    PARASITE_BACKLASH_RANGE = 10,
    PARASITE_BACKLASH_DMG   = 250000,
    CONGEAL_COUNT           = 8,     // v9: Icy Veins: waves of 8 Congealing Blood at 15 / 10 / 5 %
    CONGEAL_REACH           = 6,
    PRESENCE_RADIUS         = 45,    // v6: player must stand this close to the platform landing spot to get its aspect buff + ability
    STAGE_NEXT_DELAY        = 10000, // v6: 10 s between two platforms
    STAGE_BLOOD_COUNT       = 4,     // v6: Regenerative Blood per platform
    STAGE_MAX_GUIDS         = 16,    // v43: limb + 2 waves x (Mutated Corruption + 6 orbs) = 15
};

// v6: limb model scale applied by the script when the limb is summoned (template scale was 0.5 / 0.83 = tiny, maybe 'invisible' from far away)
// v6e: the limb model / flags now come ONLY from creature_template (md_v6_db.sql clones them from the NPCs that are visible on your client:
// 58131 / 58133 arm, 58129 wing). The script does not touch display id or scale any more. Set to 1 only to experiment with a display id.
#define MD_LIMB_OVERRIDE_DISPLAY  0
// v31: limb effect test system (replaces the v30 fixed effect)
#define MD_LIMB_EMERGE          1       // 1 = limbs appear with the effect of the chosen variant. 0 = they pop in like before
#define MD_LIMB_EMERGE_START    0.15f   // start size of the 'grow' variants (fraction of the full scale)
#define MD_LIMB_EMERGE_STEPS    12      // growth steps
#define MD_LIMB_EMERGE_STEP_MS  130     // ms per step (12 x 130 = 1.56 s)
#define MD_LIMB_USE_VISUALKIT   1       // 1 = SendPlaySpellVisualKit is used (needs a core that has Unit::SendPlaySpellVisualKit). COMPILE ERROR about it -> set 0
#define MD_LIMB_TEST_MS         10000   // ms between two variants on the same limb (test mode)
#define MD_LIMB_FIXED_VARIANT   2       // v32: LOCKED to #3 'kits 22445 + 22446 only'. -1 = test mode again. was -1      // -1 = TEST MODE (cycles through g_LimbVariants). 0..N-1 = only this variant, once, when the limb appears (the one you picked)
#define MD_LIMB_SCALE           1.0f
#define MD_LIMB_DISPLAY_ARM_1   39354   // entry 56167 (Ysera platform)
#define MD_LIMB_DISPLAY_ARM_2   39509   // entry 56846 (Nozdormu platform)
#define MD_LIMB_DISPLAY_WING    39349   // entries 56168 / 57972 (Alexstrasza + Kalecgos platforms)
// v6: 1 = a limb also spawns 6 more Regenerative Bloods every 60 s (old behaviour). 0 = exactly 4 bloods per platform as requested
#define MD_HEMORRHAGE_ENABLED  0

// v6f: CRASH BISECT SWITCHES. The client crashed (ERROR #132, null pointer read at 0x004E5487 in the main thread, player on the Ysera platform next to the
// limb / Mutated Corruption spawn point). Which NPC model the client cannot handle is unknown, so every NPC type of a round can be switched on/off:
//   0 = not spawned (the round then only needs the NPCs that ARE spawned to die), 1 = spawned.
// Test order: first build with everything 0 (limb only) -> kill the limb -> the "platform finished" message and the 10 s timer must work.
// Then set ONE switch to 1 per build/test (Mutated, then Blood, then Bolt). The switch that makes the client crash is the broken model.
#define MD_SPAWN_MUTATED        1
#define MD_SPAWN_BLOOD          1
// v7b: the Blistering Tentacle NPC (the one that closed the client) is REMOVED from this script: it is never summoned, there is no AI for it and no
// template check for it. The limb at 70% / 40% HP does nothing special any more.
#define MD_SPAWN_BOLT           1       // v43: 1 = the Elementium Bolt (the arrow) is thrown at limb 75 % and 25 % (was 0 = crash bisect switch)
// v6g: 1 = the player LEARNS the aspect ability (Enter the Dream, ...) on the platform. 0 = no learnSpell/removeSpell at all (bisect switch: the client
// reads Spell.dbc for every learned spell, a spell the CLIENT does not know can close it).
#define MD_GIVE_ABILITIES       1
// v6g: 1 = the aspect presence aura (106456 ...) is cast on players standing on the platform. 0 = no presence aura (bisect switch)
#define MD_GIVE_PRESENCE        1
// v15: 1 = Alexstrasza's Presence (+20% max health) and Nozdormu's Presence (+20% haste) are done by the SCRIPT (no aura / spell packet for the client, no spellbook entry).
// Your client closed / the spells misbehaved with the DBC presence ids of these two. 0 = cast the DBC spells again (Ysera + Kalecgos always use the DBC spells).
#define MD_PRESENCE_SCRIPT_ALEX_NOZ  0   // v23: 0 = ALL FOUR presences are real DBC buffs with an icon (set 1 only if your client closes with 106028 / 106027)
// v15: Wowhead: Cauterize on the heroic Corrupting Parasite = 3% of its health every 0.5 s (Icy Veins: about 25% in total) -> 8 ticks
#define MD_CAUTERIZE_PARASITE_TICKS  8

static const float BOLT_TZ_SPEED_FACTOR = 0.12f;   // Time Zone: the Bolt crawls at 12% speed
static const float GATE_RADIUS          = 14.0f;   // Carrying Winds trigger radius around the gap between 2 platforms
static const float GATE_MIN_PLAT_DIST   = 30.0f;   // ...and the player must be this far from both landing spots

// ---------------------------------------------------------------------------------------------
// Platform geometry.  Anchors = the 4 teleporter points of the old script (known good coordinates).
// Mutated Corruption spawn of Nozdormu / Ysera are the old script's coordinates, the other two
// are extrapolated -> [CALIBRATE with .gps]
// ---------------------------------------------------------------------------------------------
struct PlatformData
{
    float x, y, z, o;       // raid landing spot
    float mx, my, mz;       // Mutated Corruption spawn (back of the platform)
    uint32 aspect;          // Maelstrom aspect NPC hovering over the platform
};

static const PlatformData Platforms[PLAT_COUNT] =
{
    { -11961.371f, 12294.102f,  1.284f, 5.094f, -11963.800f, 12299.600f,  1.284f, NPC_MAELSTROM_ALEXSTRASZA },
    { -12058.748f, 12245.875f, -6.151f, 5.464f, -12060.653f, 12235.851f, -6.255f, NPC_MAELSTROM_NOZDORMY    },
    { -12121.120f, 12174.846f, -2.735f, 5.604f, -12110.934f, 12184.085f, -2.731f, NPC_MAELSTROM_YSERA       },
    { -12157.026f, 12090.791f,  2.308f, 6.029f, -12162.600f, 12093.000f,  2.308f, NPC_MAELSTROM_KALECGOS    },
};

// v6: platform order of phase 1 (round 1..4) and the ability each aspect lets the player use on its platform
static const uint8 StageOrder[PLAT_COUNT] = { PLAT_YSERA, PLAT_ALEXSTRASZA, PLAT_NOZDORMU, PLAT_KALECGOS };
static const uint32 AspectAbility[PLAT_COUNT] = { SPELL_CAUTERIZE, SPELL_TIME_ZONE, SPELL_ENTER_THE_DREAM, SPELL_SPELLWEAVING };
static const char* AspectAbilityName[PLAT_COUNT] = { "Cauterize", "Time Zone", "Enter the Dream", "Spellweaving" };
// v15: ONLY Ysera's "Enter the Dream" is a button the players get (Wowhead / Icy Veins: the Dream button). Cauterize + Time Zone are cast by the Aspects themselves,
// Spellweaving is a passive effect of Kalecgos' presence. A player that LEARNS those spells gets spellbook entries that do nothing (and can break the client).
static const bool AspectLearn[PLAT_COUNT] = { false, false, true, false };
static const char* AspectGenitive[PLAT_COUNT] = { "Alexstrasza's", "Nozdormu's", "Ysera's", "Kalecgos'" };

// v6: old DB limb positions, only used as a DIRECTION: the limb is summoned 20 yards from the landing spot towards this point, on the platform floor
static const float LimbRef[PLAT_COUNT][3] =       // v13: x, y, orientation = limbsPos of a Cataclysm-era Madness of Deathwing script (the retail spots)
{
    { -11941.2f, 12248.9f, 1.98968f },    // Alexstrasza (wing)
    { -12005.8f, 12190.3f, 2.12930f },    // Nozdormu (arm)
    { -12065.0f, 12127.2f, 2.33874f },    // Ysera (arm)
    { -12097.8f, 12067.4f, 2.21657f }     // Kalecgos (wing)
};

// v14: floor bounds of the 4 platforms (x min, x max, y min, y max), GetGround() of a Cataclysm-era Madness script. Order = PLAT_ALEXSTRASZA, NOZDORMU, YSERA, KALECGOS.
// Your log: the retail limb spot of Ysera (-12065.0 12127.2) is 2.3 yards OUTSIDE the platform (y min 12129.5); Regenerative Bloods summoned around it landed in the air /
// water, one of them could not be reached and round 1 never ended. Bloods are now summoned inside the bounds and every blood that ends up outside is carried back.
static const float PlatBounds[PLAT_COUNT][4] =
{
    { -11979.3f, -11938.9f, 12236.3f, 12299.1f },   // Alexstrasza
    { -12074.3f, -12002.3f, 12184.3f, 12256.7f },   // Nozdormu
    { -12135.3f, -12054.6f, 12129.5f, 12190.0f },   // Ysera
    { -12164.3f, -12075.5f, 12051.3f, 12107.8f }    // Kalecgos
};
static void MdClampToPlatform(uint8 plat, float& x, float& y, float margin)
{
    const float* b = PlatBounds[plat];
    if (x < b[0] + margin) x = b[0] + margin;
    if (x > b[1] - margin) x = b[1] - margin;
    if (y < b[2] + margin) y = b[2] + margin;
    if (y > b[3] - margin) y = b[3] - margin;
}
static bool MdOutsidePlatform(uint8 plat, float x, float y, float tolerance)
{
    const float* b = PlatBounds[plat];
    return x < b[0] - tolerance || x > b[1] + tolerance || y < b[2] - tolerance || y > b[3] + tolerance;
}
// v15: centre of the platform floor (Nozdormu's Time Zone is centred here)
static void MdPlatCenter(uint8 plat, float& x, float& y)
{
    const float* b = PlatBounds[plat];
    x = (b[0] + b[1]) * 0.5f;
    y = (b[2] + b[3]) * 0.5f;
}

// v39: EDGE JUMP helpers ------------------------------------------------------------------------------------
// Platform order (index) = the order along the arc: 0 Alexstrasza - 1 Nozdormu - 2 Ysera - 3 Kalecgos. Looking at the middle of the arena, the LEFT neighbour of platform i is i-1, the RIGHT one is i+1.
static float MdRectDist(float px, float py, const float* b)        // distance of a point to the floor box of a platform (0 = inside)
{
    const float dx = px < b[0] ? b[0] - px : (px > b[1] ? px - b[1] : 0.0f);
    const float dy = py < b[2] ? b[2] - py : (py > b[3] ? py - b[3] : 0.0f);
    return (float)sqrt(dx * dx + dy * dy);
}
// the platform whose floor is the nearest to a point (also the distance to it)
static uint8 MdNearestPlatform(float x, float y, float& dist)
{
    uint8 best = PLAT_YSERA;
    dist = 100000.0f;
    for (uint8 i = 0; i < PLAT_COUNT; ++i)
    {
        const float d = MdRectDist(x, y, PlatBounds[i]);
        if (d < dist)
        {
            dist = d;
            best = i;
        }
    }
    return best;
}
// where a character lands on a platform: around the MIDDLE of it (halfway between the middle of the floor box and the known landing spot, that one is sure floor)
static void MdArrival(uint8 plat, float /*px*/, float /*py*/, float& ax, float& ay)
{
    const float* b = PlatBounds[plat];
    const float cx = (b[0] + b[1]) * 0.5f, cy = (b[2] + b[3]) * 0.5f;
    ax = cx + (Platforms[plat].x - cx) * 0.5f;
    ay = cy + (Platforms[plat].y - cy) * 0.5f;
}
struct MdEdgeJump
{
    float x, y, z, o;       // where the jump ends
    uint32 deadline;        // edgeClock ms: not there by then -> the character is put there
};

// v10: START point of every platform = where the "Deathwing Travel Platforms" NPCs (57328) / Jump Pads of the map 967 spawn table stand (10N spawns).
// Order = PLAT_ALEXSTRASZA, PLAT_NOZDORMU, PLAT_YSERA, PLAT_KALECGOS. Platforms[].x / y is the CENTER of each platform.
static const float PlatStart[PLAT_COUNT][2] =
{
    { -11948.4f, 12280.6f },    // Alexstrasza
    { -12037.8f, 12243.1f },    // Nozdormu
    { -12099.9f, 12141.1f },    // Ysera
    { -12159.1f, 12089.4f }     // Kalecgos
};

// Phase 2: Deathwing's head crashes next to Ysera's platform.   [CALIBRATE with .gps]
// Wowhead: Deathwing falls forward and lands between the two central platforms (Nozdormu + Ysera) = midpoint of their landing spots.
// v9: Wowhead: phase 2 takes place ENTIRELY on Ysera's platform, the head falls forward onto it. 15 yards in front of the landing spot (towards the middle of the
// arena), so that melee and ranged can reach it from the platform (the old point was 47 yards away, over the water).
static const float HeadPos[4]       = { -12014.761719f, 12151.302734f, -31.163763f, 2.341238f };   // v29: your .gps spot of the head (model origin)   // v26: x / y / facing of the retail head spawn (z -13.04 = see variants with zOff -10.3)
//   // v23: BETWEEN Ysera's (NE corner) and Nozdormu's (SW corner) platform = midpoint of the two platform centres; was -12085 12186   // v13: inside the north edge of Ysera's platform (platform bounds x -12135..-12055, y 12129..12190)
// Congealing Blood: Wowhead shows 4 possible spawn points at the edge of the platform; one is picked per wave.   [CALIBRATE with .gps]
static const float CongealPoints[4][3] =
{
    { -12061.7f, 12238.7f, -4.4f },
    { -12118.3f, 12238.7f, -4.4f },
    { -12118.3f, 12182.1f, -4.4f },
    { -12061.7f, 12182.1f, -4.4f },
};

// Carrying Winds gates: midpoints between neighbouring landing spots (Alexstrasza-Nozdormu, Nozdormu-Ysera, Ysera-Kalecgos).   [CALIBRATE with .gps]
static const float WindGates[3][2] =
{
    { -12010.060f, 12269.988f },
    { -12089.934f, 12210.360f },
    { -12139.073f, 12132.818f },
};

// Chest + spawn point from the old script (kept)
static const float ChestPos[8]      = { -12075.2f, 12168.2f, -2.56926f, 3.57793f, 0.0f, 0.0f, -0.976295f, 0.216442f };

// ---------------------------------------------------------------------------------------------
// Damage tuning (10N, 25N, 10H, 25H).  Values that Icy Veins documents are used as-is; the rest are
// estimates -> [TUNE] against your server's gear level.
// ---------------------------------------------------------------------------------------------
#define MD_BLAST_DAMAGE(me)         RAID_MODE(390000, 390000, 468000, 468000)   // Icy Veins
#define MD_BURN_BASE(me)            RAID_MODE(2000, 2500, 3000, 3800)           // [TUNE] x (1 + 3 * missing%)
#define MD_CORRUPTED_BASE(me)       RAID_MODE(9000, 11000, 13000, 16000)        // [TUNE] x (1 + 0.5 * tier)

// ---------------------------------------------------------------------------------------------
// Logging: file + console + GM chat. Independent of the core's logger so it compiles on any 4.3.4 core.
// ---------------------------------------------------------------------------------------------

// ---------------------------------------------------------------------------------------------
// v26: HEAD ANIMATION FINDER. Every entry = one look of the head in phase 2. Fields:
//   name, display, scale, standState (0 none, 1 sit, 3 sleep, 7 dead, 8 kneel, 9 submerged), emoteState (UNIT_NPC_EMOTESTATE: 12 sleep, 64 stun, 65 dead, 68 kneel),
//   feign (UNIT_FLAG2_FEIGN_DEATH = dead pose but still targetable), spell (cast by the head on itself, 0 = none), zOff (yards added to the landing height; -10.3 = retail z -13.04)
// ---------------------------------------------------------------------------------------------
struct MdHeadVariant
{
    const char* name;
    uint32 display;
    float scale;
    uint8 stand;
    uint32 emote;
    bool feign;
    uint32 spell;
    float zOff;
};

static const MdHeadVariant g_HeadVariants[] =
{
    // name                              display  scale  stand emote feign spell   zOff
    { "head, no animation",              39355,  0.25f,  0,    0,   false, 0,       0.0f },
    { "stand state SLEEP (3)",           39355,  0.25f,  3,    0,   false, 0,       0.0f },
    { "stand state DEAD (7)",            39355,  0.25f,  7,    0,   false, 0,       0.0f },
    { "stand state KNEEL (8)",           39355,  0.25f,  8,    0,   false, 0,       0.0f },
    { "stand state SIT (1)",             39355,  0.25f,  1,    0,   false, 0,       0.0f },
    { "emote state SLEEP (12)",          39355,  0.25f,  0,    12,  false, 0,       0.0f },
    { "emote state DEAD (65)",           39355,  0.25f,  0,    65,  false, 0,       0.0f },
    { "emote state STUN (64)",           39355,  0.25f,  0,    64,  false, 0,       0.0f },
    { "emote state KNEEL (68)",          39355,  0.25f,  0,    68,  false, 0,       0.0f },
    { "feign death flag",                39355,  0.25f,  0,    0,   true,  0,       0.0f },
    { "spell SLUMP 106708 (retail)",     39355,  0.35f,  0,    0,   false, 106708,  0.0f },
    { "spell SLUMP 110062 (retail death)", 39355, 0.25f, 0,    0,   false, 110062,  0.0f },
    { "LOW z -10.3: no animation",       39355,  0.25f,  0,    0,   false, 0,     -10.3f },
    { "LOW z -10.3: SLUMP 106708",       39355,  0.25f,  0,    0,   false, 106708,-10.3f },
    { "LOW z -10.3: stand SLEEP",        39355,  0.25f,  3,    0,   false, 0,     -10.3f },
    { "LOW z -10.3: emote DEAD",         39355,  0.25f,  0,    65,  false, 0,     -10.3f },
    { "LOW z -10.3: feign death",        39355,  0.25f,  0,    0,   true,  0,     -10.3f },
    { "SLUMP 106708 + scale 0.40",       39355,  0.40f,  0,    0,   false, 106708,  0.0f },
    { "scale 0.10, no animation",        39355,  0.10f,  0,    0,   false, 0,       0.0f },
    { "claw model 39354 (control)",      39354,  1.50f,  0,    0,   false, 0,       0.0f },
};
#define MD_HEAD_VARIANT_COUNT   (sizeof(g_HeadVariants) / sizeof(g_HeadVariants[0]))



// ---------------------------------------------------------------------------------------------
// v31: LIMB EFFECT FINDER. One entry = one way the Arm / Wing tentacle can appear. Retail order (sniffs / 5.4.8 script): visual kit 22445 -> after ~100 ms cast spell 107991 on the limb -> after ~600 ms visual kit 22446.
//   kitBefore / kitAfter = SendPlaySpellVisualKit ids (0 = none), spell = visual spell the limb casts on itself at 100 ms (0 = none), grow = the limb also grows from 15 % to full size,
//   aura = aura that stays on the limb until the next variant (0 = none; ids marked '?' are only guesses from the DS spell list - the log says if the spell exists and if the aura stuck)
// ---------------------------------------------------------------------------------------------
struct MdLimbVariant
{
    const char* name;
    uint32 kitBefore;
    uint32 spell;
    uint32 kitAfter;
    bool grow;
    uint32 aura;
};

static const MdLimbVariant g_LimbVariants[] =
{
    // name                                          kit1   spell   kit2   grow   aura
    { "RETAIL: kit 22445 + spell 107991 + kit 22446", 22445, 107991, 22446, false, 0 },
    { "spell 107991 only",                            0,     107991, 0,     false, 0 },
    { "kits 22445 + 22446 only",                      22445, 0,      22446, false, 0 },
    { "grow only (no spell, no kit)",                 0,     0,      0,     true,  0 },
    { "RETAIL + grow",                                22445, 107991, 22446, true,  0 },
    { "spell 107991 + grow",                          0,     107991, 0,     true,  0 },
    { "RETAIL + aura 106187 (tentacle idle ?)",       22445, 107991, 22446, false, 106187 },
    { "RETAIL + aura 105401 (burning blood ?)",       22445, 107991, 22446, false, 105401 },
    { "RETAIL + aura 106548 (agonizing pain ?)",      22445, 107991, 22446, false, 106548 },
    { "RETAIL + aura 105969 (regen blood scale ?)",   22445, 107991, 22446, false, 105969 },
    { "RETAIL + aura 106940 (concentration ?)",       22445, 107991, 22446, false, 106940 },
    { "nothing (limb simply stands there)",           0,     0,      0,     false, 0 },
};
#define MD_LIMB_VARIANT_COUNT   (sizeof(g_LimbVariants) / sizeof(g_LimbVariants[0]))
static uint32 g_LimbNextVariant = 0;    // shared by all limbs: the next limb continues where the last one stopped

// v33: jaw hitbox positions: yards in front of the head origin (along its facing) and yards above the origin
struct MdJawVariant { float fwd; float up; };
static const MdJawVariant g_JawVariants[] =
{
    { 66.0f, 28.0f }, { 56.0f, 28.0f }, { 76.0f, 28.0f }, { 46.0f, 28.0f }, { 86.0f, 28.0f },
    { 66.0f, 20.0f }, { 66.0f, 36.0f }, { 36.0f, 28.0f }, { 26.0f, 28.0f },
};
#define MD_JAW_VARIANT_COUNT    (sizeof(g_JawVariants) / sizeof(g_JawVariants[0]))

static void MdOut(Map* map, const char* level, const char* msg)
{
    char ts[32] = "";
    time_t now = time(NULL);
    struct tm* lt = localtime(&now);
    if (lt)
        strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", lt);

    char line[1100];
    snprintf(line, sizeof(line), "%s [MadnessOfDeathwing] [%s] %s", ts, level, msg);
    line[sizeof(line) - 1] = '\0';

#if MD_LOG_TO_CONSOLE
    printf("%s\n", line);
    fflush(stdout);
#endif
#if MD_LOG_TO_FILE
    if (FILE* f = fopen("MadnessOfDeathwing.log", "a"))
    {
        fprintf(f, "%s\n", line);
        fclose(f);
    }
#endif
#if MD_GM_DEBUG
    if (map)
    {
        Map::PlayerList const& pl = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                if (p->isGameMaster() && p->GetSession())
                    ChatHandler(p->GetSession()).PSendSysMessage("|cff00ccff[MD]|r %s: %s", level, msg);
    }
#endif
}

static void MdInfo(Map* map, const char* fmt, ...)
{
    char msg[900];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    msg[sizeof(msg) - 1] = '\0';
    MdOut(map, "INFO", msg);
}

static void MdError(Map* map, const char* fmt, ...)
{
    char msg[900];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    msg[sizeof(msg) - 1] = '\0';
    MdOut(map, "ERROR", msg);
}

static const char* MdPlatName(uint8 plat)
{
    static const char* names[4] = { "Alexstrasza", "Nozdormu", "Ysera", "Kalecgos" };
    return plat < 4 ? names[plat] : "none";
}

// v6: message to every player of the instance (raid-warning style emote is sent by the caller, this one is a plain system chat line)
static void MdAnnounce(Map* map, const char* msg)
{
    if (!map)
        return;
    Map::PlayerList const& pl = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        if (Player* p = itr->getSource())
            if (p->GetSession())
                ChatHandler(p->GetSession()).PSendSysMessage("|cffff8000[Madness of Deathwing]|r %s", msg);
}

// v40: the end cinematic ---------------------------------------------------------------------------------
static void MdPlayEndMovie(Map* map)
{
#if MD_END_MOVIE
    if (!map)
        return;
    uint32 sent = 0;
    Map::PlayerList const& pl = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
    {
        Player* p = itr->getSource();
        if (!p || !p->GetSession())
            continue;
#if MD_END_MOVIE_MODE == 1
        p->SendMovieStart(MD_END_MOVIE_ID);
#elif MD_END_MOVIE_MODE == 2
        WorldPacket data(SMSG_TRIGGER_MOVIE, 4);
        data << uint32(MD_END_MOVIE_ID);
        p->GetSession()->SendPacket(&data);
#else
        p->CastSpell(p, SPELL_PLAY_MOVIE, true);
#endif
        ++sent;
    }
    MdInfo(map, "END MOVIE %u sent to %u players", (uint32)MD_END_MOVIE_ID, sent);
#endif
}

// runs on Thrall (he stays in the world, the controller despawns right after the kill)
class MdMovieEvent : public BasicEvent
{
public:
    MdMovieEvent(Creature* owner) : _owner(owner) { }
    bool Execute(uint64 /*e_time*/, uint32 /*p_time*/)
    {
        MdPlayEndMovie(_owner->GetMap());
        return true;
    }
private:
    Creature* _owner;
};


// v13: CALIBRATION ANCHORS. You decide where things stand: add the anchor NPC of a platform in game (md_v13_anchors.sql creates them) at the exact spot and
// facing where its limb should stand and the script uses THAT position (no rebuild needed). Anchor entries: MD_ANCHOR_BASE + platform index
// (Alexstrasza 913011, Nozdormu 913012, Ysera 913013, Kalecgos 913014) and 913015 for the head of phase 2. No anchor found = the retail spots.
#define MD_ANCHOR_BASE          913011  // v22: was 9100011
#define MD_ANCHOR_HEAD          913015  // v22: was 9100015
static bool MdFindAnchor(WorldObject* ref, uint32 entry, float& x, float& y, float& z, float& o)
{
    if (!ref)
        return false;
    std::list<Creature*> found;
    GetCreatureListWithEntryInGrid(found, ref, entry, 3000.0f);
    for (std::list<Creature*>::iterator itr = found.begin(); itr != found.end(); ++itr)
        if ((*itr)->isAlive() && !(*itr)->ToTempSummon())
        {
            x = (*itr)->GetPositionX();
            y = (*itr)->GetPositionY();
            z = (*itr)->GetPositionZ();
            o = (*itr)->GetOrientation();
            return true;
        }
    return false;
}

static const char* MdModeName(Map* map)
{
    static const char* names[4] = { "10N", "25N", "10H", "25H" };
    uint8 m = map ? map->GetSpawnMode() : 0;
    return names[m < 4 ? m : 0];
}

static uint32 MdPlayers(Map* map)
{
    uint32 n = 0;
    if (map)
    {
        Map::PlayerList const& pl = map->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            ++n;
    }
    return n;
}

// damage scaling for tests (MD_TEST_DAMAGE_PCT)
static uint32 MdDmg(uint32 dmg)
{
    return uint32((uint64(dmg) * MD_TEST_DAMAGE_PCT) / 100);
}

static int32 MdDmgI(uint32 dmg)
{
    return int32(MdDmg(dmg));
}

// v23: retail health of every NPC of the fight by mode (10N, 25N, 10H, 25H) - Icy Veins' Madness of Deathwing tables. MD_HP_PCT scales all of them.
enum MdHpKind { HP_DEATHWING, HP_LIMB, HP_MUTATED, HP_BLOOD, HP_FRAGMENT, HP_TERROR, HP_CONGEAL, HP_PARASITE, HP_BOLT, HP_KIND_COUNT };
static const uint32 MdHpTable[HP_KIND_COUNT][4] =
{
    { 25000000u, 76000000u, 29000000u,  87000000u },     // Deathwing (total, phase 2 starts at 20 %)
    { 28000000u, 84000000u, 38100000u, 114600000u },     // Arm / Wing Tentacle
    { 11000000u, 34000000u, 17100000u,  49000000u },     // Mutated Corruption
    {   664000u,  2000000u,  1260000u,   4100000u },     // Regenerative Blood
    {  1200000u,  1200000u,  1600000u,   1700000u },     // Elementium Fragment
    {  2900000u,  8700000u,  3200000u,  10000000u },     // Elementium Terror
    {   944000u,  3200000u,   944000u,   3200000u },     // Congealing Blood (heroic only)
    {  3000000u,  9000000u,  3000000u,   9000000u },     // Corrupting Parasite (heroic only)
    {   829000u,  2500000u,   950000u,   2800000u },     // Elementium Bolt
};
static void MdApplyHp(Creature* c, MdHpKind kind)
{
    if (!c || !c->GetMap())
        return;
    uint8 m = c->GetMap()->GetSpawnMode();
    if (m > 3)
        m = 0;
    uint64 hp = (uint64(MdHpTable[kind][m]) * MD_HP_PCT) / 100;
    if (hp < 1)
        hp = 1;
    c->SetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE, float(hp));    // so a later stat update does not bring the DB value back
    c->SetMaxHealth(uint32(hp));
    c->SetHealth(uint32(hp));
}

// every template the fight needs: a missing one is the most common reason for "nothing happens"
static void MdValidateTemplates(Map* map)
{
    static const uint32 need[] = { 56167, 56846, 56168, 57972, 56263, 56471, 57479, 56724, 56710, 57798, 56262 };
    uint32 missing = 0;
    for (uint8 i = 0; i < sizeof(need) / sizeof(need[0]); ++i)
    {
        if (!sObjectMgr->GetCreatureTemplate(need[i]))
        {
            MdError(map, "creature_template %u is MISSING (run madness_of_deathwing_rebuild.sql)", need[i]);
            ++missing;
        }
    }
    if (!missing)
        MdInfo(map, "template check OK (11 fight NPC templates found)");
}

// ---------------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------------
static bool IsValidRaider(Player* p)
{
    return p && p->isAlive() && !p->isGameMaster();
}

static bool AnyRaiderAlive(Map* map)
{
    Map::PlayerList const& pl = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        if (IsValidRaider(itr->getSource()))
            return true;
    return false;
}

// random living raider; radius <= 0 means anywhere in the map
static Player* GetRandomRaider(Map* map, float x, float y, float radius)
{
    std::list<Player*> candidates;
    Map::PlayerList const& pl = map->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
    {
        Player* p = itr->getSource();
        if (!IsValidRaider(p))
            continue;
        if (radius > 0.0f && p->GetDistance2d(x, y) > radius)
            continue;
        candidates.push_back(p);
    }
    if (candidates.empty())
        return NULL;
    std::list<Player*>::iterator it = candidates.begin();
    std::advance(it, urand(0, candidates.size() - 1));
    return *it;
}

// Plain script damage: used where the 4.3.4 spell is a pure-DBC aura with a scaling formula the
// core cannot reproduce (health-scaled ticks, distance-scaled blasts). Bypasses absorbs by design.
static void ScriptedDamage(Unit* src, Unit* victim, uint32 dmg, SpellSchoolMask school)
{
    dmg = MdDmg(dmg);
    if (!src || !victim || !victim->isAlive() || !dmg)
        return;
    if (victim->GetTypeId() == TYPEID_PLAYER && victim->GetHealth() > 0 && victim->GetHealth() <= dmg)
        MdError(src->GetMap(), "script damage %u KILLS player guid %u (HP %u) - source entry %u", dmg, (uint32)victim->GetGUIDLow(), victim->GetHealth(), src->GetEntry());
    src->DealDamage(victim, dmg, NULL, SPELL_DIRECT_DAMAGE, school, NULL, false);
}

static void DamageRaid(Unit* src, uint32 dmg, SpellSchoolMask school)
{
    Map::PlayerList const& pl = src->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        if (Player* p = itr->getSource())
            if (IsValidRaider(p))
                ScriptedDamage(src, p, dmg, school);
}

// v14: ONE presence spell per aspect (the character must carry exactly 4 aspect buffs, not 8). MD_PRESENCE_USE_VISIBLE_ID 1 = the second id (the one with the tooltip),
// 0 = the first id. The other id of the pair is only ever REMOVED. The old code asked HasAura(first id) every second: if the first id only triggers the second one
// that is always false -> it was cast again every second and the buff icons piled up.
#define MD_PRESENCE_REMOVE_DUPLICATE 0    // v25: 1 = old behaviour (remove the second id of the pair when both are on the character) - this caused the flapping
#define MD_PRESENCE_USE_VISIBLE_ID  1     // v28: 1 = the SECOND ids (the real buffs); the first ids are periodic emitters and are never cast
static uint32 PresenceSpellFirst(uint8 plat)
{
    switch (plat)
    {
        case PLAT_ALEXSTRASZA: return SPELL_ALEXSTRASZA_PRESENCE;
        case PLAT_NOZDORMU:    return SPELL_NOZDORMU_PRESENCE;
        case PLAT_YSERA:       return SPELL_YSERA_PRESENCE;
        case PLAT_KALECGOS:    return SPELL_KALECGOS_PRESENCE;
    }
    return 0;
}
static uint32 PresenceSpellSecond(uint8 plat)
{
    switch (plat)
    {
        case PLAT_ALEXSTRASZA: return SPELL_ALEXSTRASZA_PRESENCE_2;
        case PLAT_NOZDORMU:    return SPELL_NOZDORMU_PRESENCE_2;
        case PLAT_YSERA:       return SPELL_YSERA_PRESENCE_2;
        case PLAT_KALECGOS:    return SPELL_KALECGOS_PRESENCE_2;
    }
    return 0;
}
static uint32 PresenceSpell(uint8 plat)         // the ONE spell that is cast on the characters
{
#if MD_PRESENCE_USE_VISIBLE_ID
    return PresenceSpellSecond(plat);
#else
    return PresenceSpellFirst(plat);
#endif
}
static uint32 PresenceSpellOther(uint8 plat)    // the other id of the pair: never cast, always removed
{
#if MD_PRESENCE_USE_VISIBLE_ID
    return PresenceSpellFirst(plat);
#else
    return PresenceSpellSecond(plat);
#endif
}

// ---------------------------------------------------------------------------------------------
// v34: health values the head AI wrote itself (guid -> value). The poll of the controller reads them so one hit is never counted twice.
static std::map<uint64, uint32> g_HeadAiShown;
static void MdAiSetShown(Creature* c, uint32 v)
{
    c->SetHealth(v);
    g_HeadAiShown[c->GetGUID()] = v;
}

// Controller: Deathwing (56173)
// ---------------------------------------------------------------------------------------------
// v42: AFTER THE KILL: take every buff of the Aspects / Thrall off the raid for good.
// The Aspect NPCs carry the presences as an AREA AURA (creature_template_addon): while the fight runs the controller strips them every 5 s, once the controller is dead nobody does
// and the NPCs put the buffs back on the raid again and again. So: strip the NPCs, then remove from every character, repeated by a timer on Thrall (he stays in the world).
static void MdStripAspectAuras(Creature* owner)
{
    if (!owner || !owner->GetMap())
        return;
    static const uint32 npcs[4] = { NPC_MAELSTROM_ALEXSTRASZA, NPC_MAELSTROM_NOZDORMY, NPC_MAELSTROM_YSERA, NPC_MAELSTROM_KALECGOS };
    for (uint8 i = 0; i < 4; ++i)
    {
        std::list<Creature*> found;
        owner->GetCreatureListWithEntryInGrid(found, npcs[i], 600.0f);
        for (std::list<Creature*>::iterator it = found.begin(); it != found.end(); ++it)
            for (uint8 plat = 0; plat < PLAT_COUNT; ++plat)
            {
                if (uint32 id1 = PresenceSpellFirst(plat))
                    (*it)->RemoveAurasDueToSpell(id1);
                if (uint32 id2 = PresenceSpellSecond(plat))
                    (*it)->RemoveAurasDueToSpell(id2);
            }
    }
    Map::PlayerList const& pl = owner->GetMap()->GetPlayers();
    for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
    {
        Player* p = itr->getSource();
        if (!p)
            continue;
        for (uint8 plat = 0; plat < PLAT_COUNT; ++plat)
        {
            if (uint32 id1 = PresenceSpellFirst(plat))
                p->RemoveAurasDueToSpell(id1);
            if (uint32 id2 = PresenceSpellSecond(plat))
                p->RemoveAurasDueToSpell(id2);
            p->RemoveAurasDueToSpell(AspectAbility[plat]);
#if MD_GIVE_ABILITIES
            if (p->HasSpell(AspectAbility[plat]))
                p->removeSpell(AspectAbility[plat], false);
#endif
        }
        p->RemoveAurasDueToSpell(SPELL_CARRYING_WINDS);
        p->RemoveAurasDueToSpell(SPELL_ENTER_THE_DREAM);
        p->RemoveAurasDueToSpell(SPELL_SPELLWEAVING);
    }
}

class MdAspectCleanupEvent : public BasicEvent
{
public:
    MdAspectCleanupEvent(Creature* owner, uint32 left) : _owner(owner), _left(left) { }
    bool Execute(uint64 /*e_time*/, uint32 /*p_time*/)
    {
        MdStripAspectAuras(_owner);
        if (_left > 1)
            _owner->m_Events.AddEvent(new MdAspectCleanupEvent(_owner, _left - 1), _owner->m_Events.CalculateTime(1000));
        return true;
    }
private:
    Creature* _owner;
    uint32 _left;
};

struct boss_deathwingAI : public BossAI
{
    boss_deathwingAI(Creature* creature) : BossAI(creature, BOSS_DEATHWING)
    {
        ResetState();
    }

    uint64 limbGuid[PLAT_COUNT];
    bool platDone[PLAT_COUNT];
    uint8 curPlat;
    uint8 phase;                // 0 = idle, 1 = limbs, 2 = burn
    bool started;
    uint8 congealTier;          // 0..3, how many 15/10/5 % waves were already spawned
    uint32 elapsed;             // ms since the encounter started (ONE 15 min enrage for both phases)
    uint32 totalOnPlat;         // raiders standing on an unfinished platform (set by PickPlatform)
    uint8 waitTicks;            // seconds waited for the raid to reach the next platform
    uint8 loggedTier;           // last Corrupted Blood tier that was logged
    uint32 p2Tick;              // v9: CheckStage-like counter for the phase 2 diag lines
    uint64 headProxyGuid;       // v12: the attackable stand-in of the head
    uint64 headClawGuid;        // v21: backup claw target
    uint64 headVisualGuid;      // v20: cosmetic head (display 39355)
    uint32 headProxyEntry;      // v18: which entry of the chain finally worked (0 = none, controller itself is the target)
    uint32 headLastHp;          // v18: Deathwing's health at the last poll (a drop = somebody hit him directly)
    uint32 headIdleMs;          // v18: ms since the last damage on Deathwing
    uint32 headFailAcc;         // v18: ms since the last safety-net strike
    uint32 headForwarded;       // v18: total damage moved from the stand-in to Deathwing
    bool headFailAnnounced;     // v18: the safety-net message was shown
    uint32 limbDeadAt;          // v14: elapsed time (ms) when the limb of the running round died, 0 = alive
    float headX, headY, headZ, headO;   // v13: where the head lies (anchor 913015 or HeadPos)
    std::set<uint32> deadLogged;    // player guids whose death was already logged
    uint8 stage;                // v6: 0..3 = round (platform) index, 4 = all rounds done
    bool stageActive;           // v6: a round is running
    uint64 stageGuids[STAGE_MAX_GUIDS];  // v6: limb + mutated corruption + bloods of the running round
    uint8 stageGuidCount;
    uint8 stageKind[STAGE_MAX_GUIDS];    // v23: 0 limb, 1 Mutated Corruption, 2 Regenerative Blood (so a dead slot can be refilled)
    bool spawnRushBlood;        // v23: set while the phase 2 Regenerative Bloods are summoned (their AI then runs to the head)
    bool headLying;             // v23
    uint32 headCycleIdx;        // v26: next variant of g_HeadVariants
    uint32 jawIdx;              // v33: next position of g_JawVariants
    uint32 headCurDisplay;      // v26: the display the head should wear right now
    float headCurScale;         // v26
    uint32 headCurSpell;        // v26: aura of the running variant (removed before the next one)
    uint64 tabGuid[3];          // v37: Maelstrom tableau: head, wing left, wing right
    uint32 tabIdx;              // v37: running preset
    uint32 tabAura;             // v37: aura of the running preset
    uint32 diagAcc;             // v38: ms since the last SPELL-DIAG log
    uint32 edgeClock;           // v39: ms clock of the edge jumps
    uint8 waveNo;               // v43: running wave of the platform (1 or 2)
    uint8 wavePairsDone;        // v43: deliveries of the running wave already made
    uint8 wavePairsLeft;        // v43: deliveries still to come
    std::map<uint64, uint32> edgeCool;          // v39: guid -> edgeClock when the character may be carried again
    std::map<uint64, MdEdgeJump> edgeFly;       // v39: guid -> the jump in the air
    uint32 diagCount;           // v6b: counts CheckStage ticks for the visibility diagnostics

    void ResetState()
    {
        for (uint8 i = 0; i < PLAT_COUNT; ++i)
        {
            limbGuid[i] = 0;
            platDone[i] = false;
        }
        curPlat = PLAT_NONE;
        phase = 0;
        started = false;
        congealTier = 0;
        elapsed = 0;
        totalOnPlat = 0;
        waitTicks = 0;
        loggedTier = 0;
        p2Tick = 0;
        headProxyGuid = 0;
        headProxyEntry = 0;
        headVisualGuid = 0;
        headClawGuid = 0;
        headLastHp = 0;
        headIdleMs = 0;
        headFailAcc = 0;
        headForwarded = 0;
        headFailAnnounced = false;
        headShownSet.clear();
        g_HeadAiShown.clear();
        tabGuid[0] = tabGuid[1] = tabGuid[2] = 0;
        tabIdx = 0;
        tabAura = 0;
        diagAcc = 0;
        edgeClock = 0;
        waveNo = wavePairsDone = wavePairsLeft = 0;
        edgeCool.clear();
        edgeFly.clear();
        presenceState.clear();
        presenceSeenAt.clear();
        presenceAppliedAt.clear();
        lastPresenceCast.clear();
        presenceFallbackAt.clear();
        nextAspectNpcStrip = 0;
        headCycleIdx = 0;
        jawIdx = 0;
        headCurDisplay = MD_HEAD_DISPLAY;
        headCurScale = MD_HEAD_SCALE;
        headCurSpell = 0;
        limbDeadAt = 0;
        headX = HeadPos[0];
        headY = HeadPos[1];
        headZ = HeadPos[2];
        headO = HeadPos[3];
        deadLogged.clear();
        stage = 0;
        stageActive = false;
        stageGuidCount = 0;
        diagCount = 0;
        spawnRushBlood = false;
        headLying = false;
        for (uint8 i = 0; i < STAGE_MAX_GUIDS; ++i)
        {
            stageGuids[i] = 0;
            stageKind[i] = 0;
        }
    }

    // --- queries used by the adds --------------------------------------------------------------
    Creature* GetLimb(uint8 plat)
    {
        return plat < PLAT_COUNT ? Unit::GetCreature(*me, limbGuid[plat]) : NULL;
    }

    Creature* GetAspect(uint8 plat)
    {
        return plat < PLAT_COUNT ? me->FindNearestCreature(Platforms[plat].aspect, 1000.0f, true) : NULL;
    }

    bool IsAspectActive(uint8 plat) const
    {
        // v9: Wowhead: all 4 aspects help from the start of phase 1 and each one stays until the limb of ITS platform is dead; phase 2 = all aspects again
        return plat < PLAT_COUNT && (phase == 2 || (phase == 1 && !platDone[plat]));
    }

    uint8 GetCurrentPlatform() const { return curPlat; }
    uint8 GetPhase() const { return phase; }

    void GetPlatformPos(uint8 plat, float& x, float& y, float& z) const
    {
        if (plat >= PLAT_COUNT)
            plat = PLAT_YSERA;
        x = Platforms[plat].x;
        y = Platforms[plat].y;
        z = Platforms[plat].z;
    }

    // Nozdormu's Time Zone: -50% attack speed for enemies inside, slows the bolt, +50% parasite cast
    bool IsInTimeZone(Unit* unit) const
    {
        uint8 plat = PLAT_NONE;
        if (phase == 1)
        {
            // v9: Nozdormu makes a Time Zone on the platform that is fought on, as long as his own platform is not finished
            if (!stageActive || platDone[PLAT_NOZDORMU] || curPlat >= PLAT_COUNT)
                return false;
            plat = curPlat;
        }
        else if (phase == 2)
            plat = PLAT_YSERA;

        if (plat >= PLAT_COUNT || !unit)
            return false;

        float tzx, tzy;
        MdPlatCenter(plat, tzx, tzy);       // v15: whole platform, not only the 25 yards around the landing spot
        return unit->GetDistance2d(tzx, tzy) <= float(TIME_ZONE_RADIUS);
    }

    // --- lifecycle -----------------------------------------------------------------------------
    void Reset()
    {
        // already killed (saved lockout): keep the state DONE, the controller is not needed any more
        if (instance && instance->GetBossState(BOSS_DEATHWING) == DONE)
        {
            ResetState();
            me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
            me->SetReactState(REACT_PASSIVE);
            me->DespawnOrUnsummon(1000);
            return;
        }

        _Reset();
        ResetState();
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        me->SetCanFly(true);
#if MD_EDGE_JUMP
        events.ScheduleEvent(EV_EDGE, 1000);            // v39: edge jumps work from the moment the controller exists (also before Thrall starts the fight)
#endif
    }

    // The controller never fights by itself.
    void EnterCombat(Unit* /*who*/) { }
    void EnterEvadeMode() { }
    void AttackStart(Unit* /*who*/) { }
    void MoveInLineOfSight(Unit* /*who*/) { }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_DEATHWING);
        MdInfo(me->GetMap(), "Deathwing health set to %u (mode %s, MD_HP_PCT %u)", (uint32)me->GetMaxHealth(), MdModeName(me->GetMap()), (uint32)MD_HP_PCT);
        events.ScheduleEvent(EV_START, 5000);
    }

    // --- encounter start -----------------------------------------------------------------------
    // v6: the limbs are NOT taken from DB spawns any more (static limbs were the reason for the client crash / "limbs not on the platforms").
    // Every round summons its own limb on its platform (BeginStage). Static limb spawns that are still in the DB are despawned here.
    void DespawnStaticLimbs()
    {
        static const uint32 limbEntries[MD_LIMB_ENTRY_COUNT] =
            { NPC_ARM_TENTACLE_1, NPC_ARM_TENTACLE_2, NPC_WING_TENTACLE_1, NPC_WING_TENTACLE_2 };

        for (uint8 i = 0; i < MD_LIMB_ENTRY_COUNT; ++i)
        {
            std::list<Creature*> found;
            GetCreatureListWithEntryInGrid(found, me, limbEntries[i], 2000.0f);
            for (std::list<Creature*>::iterator itr = found.begin(); itr != found.end(); ++itr)
                if (!(*itr)->ToTempSummon())
                {
                    MdInfo(me->GetMap(), "static limb DB spawn entry %u (guid %u) despawned - run md_v6_db.sql to delete these rows", (*itr)->GetEntry(), (uint32)(*itr)->GetGUIDLow());
                    (*itr)->DespawnOrUnsummon();
                }
        }
    }

    // limb position of a platform: 20 yards from the landing spot towards the old DB spawn, on the platform floor
    // v12: your report: with the "start point" formula the limbs stood at the END of the platform (the Travel Platforms NPCs are where the raid LEAVES).
    // The limbs now stand exactly where the original (retail) spawn rows put them (LimbRef = the old creature rows of 56167 / 56846 / 56168 / 57972 of map 967),
    // on the floor of the platform. MD_LIMB_AT_RETAIL_SPOT 0 = the old "9 yards from the start point" formula.
    void GetLimbPos(uint8 plat, float& x, float& y, float& z, float& o) const
    {
        if (MdFindAnchor(me, MD_ANCHOR_BASE + plat, x, y, z, o))
        {
            MdInfo(me->GetMap(), "limb of the %s platform placed on its ANCHOR %u at %.1f %.1f %.1f", MdPlatName(plat), (uint32)(MD_ANCHOR_BASE + plat), x, y, z);
            return;
        }
#if MD_LIMB_AT_RETAIL_SPOT
        x = LimbRef[plat][0];
        y = LimbRef[plat][1];
        z = Platforms[plat].z + 0.5f;
        o = LimbRef[plat][2];
#else
        float sx = PlatStart[plat][0];
        float sy = PlatStart[plat][1];
        float dx = Platforms[plat].x - sx;
        float dy = Platforms[plat].y - sy;
        float len = sqrtf(dx * dx + dy * dy);
        if (len < 0.1f)
        {
            dx = 1.0f;
            dy = 0.0f;
            len = 1.0f;
        }
        x = sx + dx / len * MD_LIMB_FROM_START;
        y = sy + dy / len * MD_LIMB_FROM_START;
        z = Platforms[plat].z + 0.5f;
        o = atan2f(sy - y, sx - x);
        if (o < 0.0f)
            o += 6.2831853f;
#endif
    }

    uint32 LimbEntryFor(uint8 plat)
    {
        if (plat == PLAT_NOZDORMU)
            return NPC_ARM_TENTACLE_2;
        if (plat == PLAT_YSERA)
            return NPC_ARM_TENTACLE_1;
        return RAID_MODE(NPC_WING_TENTACLE_1, NPC_WING_TENTACLE_2, NPC_WING_TENTACLE_2, NPC_WING_TENTACLE_2);
    }

    // The limbs must NOT be in the 'summons' list: summons.DespawnAll() (limb death / phase 2 / wipe) would remove
    // the other three limbs of the fight.
    static bool IsLimbEntry(uint32 e)
    {
        return e == NPC_ARM_TENTACLE_1 || e == NPC_ARM_TENTACLE_2 || e == NPC_WING_TENTACLE_1 || e == NPC_WING_TENTACLE_2;
    }

	void JustSummoned(Creature* summon)
	{
		if (!summon)
			return;

		// Limbs are tracked separately and must not enter the BossAI summon list.
		if (IsLimbEntry(summon->GetEntry()) || summon->GetEntry() == MD_TABLEAU_HEAD_ENTRY || summon->GetEntry() == MD_TABLEAU_WING_ENTRY)
			return;      // v37: the tableau is tracked by tabGuid, summons.DespawnAll() (after every round) must not remove it

		BossAI::JustSummoned(summon);
	}

    // limbs that were summoned by this script (no DB spawn) are removed again after a wipe / kill
    void DespawnTempLimbs()
    {
        for (uint8 i = 0; i < PLAT_COUNT; ++i)
        {
            Creature* limb = GetLimb(i);
            if (limb && limb->ToTempSummon())
                limb->DespawnOrUnsummon();
            limbGuid[i] = 0;
        }
    }

    void ResetLimbs()
    {
        for (uint8 i = 0; i < PLAT_COUNT; ++i)
        {
            Creature* limb = GetLimb(i);
            if (!limb)
                continue;
            if (!limb->isAlive() && !limb->ToTempSummon())
                limb->Respawn(true);
            if (limb->AI())
                limb->AI()->DoAction(ACTION_LIMB_RESET);
        }
    }

    void StartEncounter()
    {
        started = true;
        MdInfo(me->GetMap(), "=== ENCOUNTER START === mode %s, players in instance: %u, heroic: %s",
            MdModeName(me->GetMap()), MdPlayers(me->GetMap()), me->GetMap()->IsHeroic() ? "yes" : "no");
        MdValidateTemplates(me->GetMap());
        {
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    MdInfo(me->GetMap(), "player guid %u level %u class %u max HP %u%s", (uint32)p->GetGUIDLow(), (uint32)p->getLevel(),
                        (uint32)p->getClass(), p->GetMaxHealth(), p->isGameMaster() ? " (GM: ignored by the fight)" : "");
        }

        DespawnStaticLimbs();
        for (uint8 i = 0; i < PLAT_COUNT; ++i)
            if (AspectLearn[i] && !sSpellMgr->GetSpellInfo(AspectAbility[i]))
                MdError(me->GetMap(), "ability spell %u (%s) is NOT in Spell.dbc - players will not get it", AspectAbility[i], AspectAbilityName[i]);
        MdInfo(me->GetMap(), "PHASE 1 begins: 4 rounds (Ysera, Alexstrasza, Nozdormu, Kalecgos), 15 min enrage armed");

        phase = 1;
        stage = 0;
        stageActive = false;
        RefreshPresences();     // v9: all 4 aspect presences + abilities are on the raid from the first second

        instance->SetBossState(BOSS_DEATHWING, IN_PROGRESS);
        instance->SetBossState(DATA_PORTALS_ON_OFF, SPECIAL);
        SetPortals(true);                       // v42: the portals between the platforms appear
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        me->setActive(true);

        Talk(0);    // "I AM DEATHWING, THE DESTROYER ..."
        if (Creature* thrall = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL)))
            thrall->AI()->Talk(0);

        RefreshPresences();

        events.ScheduleEvent(EV_ASSAULT, 3000);
        events.ScheduleEvent(EV_CHECK, 2000);
        events.ScheduleEvent(EV_PRESENCE, 1000);
        events.ScheduleEvent(EV_ENRAGE, T_ENRAGE);
        events.ScheduleEvent(EV_WINDS, 1000);
#if MD_TABLEAU
        StartTableau();
#endif
    }

    // --- v42: the travel portals between the platforms --------------------------------------------------
    // md_v40_maelstrom_cleanup.sql hid them with phaseMask 2. The hidden spawns are read from the database and put in the normal phase (show) or back (hide).
    void SetPortals(bool show)
    {
#if MD_PORTALS
        QueryResult result = WorldDatabase.PQuery("SELECT `guid`, `id` FROM `creature` WHERE `map` = 967 AND `phaseMask` = 2 "
            "AND `position_x` BETWEEN -12220 AND -11880 AND `position_y` BETWEEN 12020 AND 12340 "
            "AND `id` IN (SELECT `entry` FROM `creature_template` WHERE `entry` = 57328 OR `ScriptName` = 'Teleportation_to_the_platforms' "
            "OR `name` LIKE '%%Travel Platform%%' OR `name` LIKE '%%Jump Pad%%')");
        if (!result)
        {
            MdInfo(me->GetMap(), "portals: no hidden travel portal spawns in the database (phaseMask 2) - md_v40_maelstrom_cleanup.sql not run, or none exist");
            return;
        }
        uint32 found = 0, changed = 0;
        do
        {
            Field* f = result->Fetch();
            const uint32 guid = f[0].GetUInt32();
            const uint32 id = f[1].GetUInt32();
            ++found;
            if (Creature* c = Unit::GetCreature(*me, MAKE_NEW_GUID(guid, id, HIGHGUID_UNIT)))
            {
                c->SetPhaseMask(show ? 1 : 2, true);
                ++changed;
            }
        }
        while (result->NextRow());
        MdInfo(me->GetMap(), "portals: %s - %u travel portal spawns in the database, %u of them are in the world", show ? "SHOWN" : "hidden", found, changed);
#else
        (void)show;
#endif
    }

    // --- v41: WIND JUMP (Blizzard's Carrying Winds) ------------------------------------------------------
    void StartEdgeJump(Player* p, uint8 from, uint8 to)
    {
#if MD_EDGE_JUMP
        float ax, ay;
        MdArrival(to, p->GetPositionX(), p->GetPositionY(), ax, ay);
        const float az = Platforms[to].z + 1.0f;
        const float dist = p->GetDistance2d(ax, ay);
        const float airTime = MD_EDGE_AIR_BASE + dist / MD_EDGE_AIR_DIST;           // seconds in the air: the longer the way, the longer the flight
        const float speed = dist / airTime;
        MdEdgeJump j;
        j.x = ax;
        j.y = ay;
        j.z = az;
        j.o = Platforms[to].o;
        j.deadline = edgeClock + (uint32)(airTime * 1000.0f) + 3000;
        edgeFly[p->GetGUID()] = j;
        p->GetMotionMaster()->MoveJump(ax, ay, az, speed, MD_EDGE_ARC);             // a real jump along an arc, the character is NOT teleported
#if MD_EDGE_WINDS_BUFF
        p->CastSpell(p, SPELL_CARRYING_WINDS, true);                                  // +60 % speed for 10 s, stacks twice
#endif
        MdInfo(me->GetMap(), "wind jump: player %u from %.1f %.1f %.1f (nearest platform %s) -> %s platform %.1f %.1f %.1f, %.0f yards", (uint32)p->GetGUIDLow(),
            p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(), MdPlatName(from), from == to ? "SAME (brought back to the)" : MdPlatName(to), ax, ay, az, dist);
        if (from != to && p->GetSession())
            ChatHandler(p->GetSession()).PSendSysMessage("|cffff8000[Madness of Deathwing]|r The Carrying Winds take you to the %s platform.", MdPlatName(to));
#endif
    }

    // every MD_EDGE_POLL_MS: who jumped off / walked off / fell from a platform? He is caught and carried to the platform of that side.
    void EdgeJumps(uint32 dt)
    {
#if MD_EDGE_JUMP
        if (!me->isAlive())
            return;
        edgeClock += dt;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p || !p->isAlive() || !p->IsInWorld())
                continue;
            const uint64 g = p->GetGUID();

            // a jump in the air: when the character is not there in time it is put on the platform (the log tells when this happened)
            std::map<uint64, MdEdgeJump>::iterator fl = edgeFly.find(g);
            if (fl != edgeFly.end())
            {
                if (p->GetDistance2d(fl->second.x, fl->second.y) < 8.0f && (float)fabs(p->GetPositionZ() - fl->second.z) < 6.0f)
                {
                    edgeCool[g] = edgeClock + MD_EDGE_COOLDOWN_MS;
                    edgeFly.erase(fl);
                }
                else if (edgeClock >= fl->second.deadline)
                {
                    p->NearTeleportTo(fl->second.x, fl->second.y, fl->second.z, fl->second.o);
                    MdInfo(me->GetMap(), "wind jump: player %u did not arrive in time - put on the platform (the jump spline did not run?)", (uint32)p->GetGUIDLow());
                    edgeCool[g] = edgeClock + MD_EDGE_COOLDOWN_MS;
                    edgeFly.erase(fl);
                }
                continue;
            }
            std::map<uint64, uint32>::iterator cd = edgeCool.find(g);
            if (cd != edgeCool.end() && edgeClock < cd->second)
                continue;

            const float px = p->GetPositionX(), py = p->GetPositionY(), pz = p->GetPositionZ();
            if (px < MD_ARENA_X1 || px > MD_ARENA_X2 || py < MD_ARENA_Y1 || py > MD_ARENA_Y2)
                continue;
            if (p->HasUnitMovementFlag(MOVEMENTFLAG_FLYING))
                continue;                                   // a GM that flies is not carried

            float d;
            const uint8 cur = MdNearestPlatform(px, py, d);
            const bool airborne = p->HasUnitMovementFlag(MOVEMENTFLAG_FALLING);
            const bool below = pz < Platforms[cur].z - MD_EDGE_FALL_Z;
            const bool swimming = p->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING);
            const bool offEdge = airborne && d > MD_EDGE_OUTSIDE;
            if (!(below || swimming || offEdge))
                continue;

            // which platform? the one on the side the character left: left = towards Alexstrasza, right = towards Kalecgos
            uint8 dest = cur;
            if (phase != 2)
            {
                const float ax = (PlatBounds[PLAT_ALEXSTRASZA][0] + PlatBounds[PLAT_ALEXSTRASZA][1]) * 0.5f, ay = (PlatBounds[PLAT_ALEXSTRASZA][2] + PlatBounds[PLAT_ALEXSTRASZA][3]) * 0.5f;
                const float kx = (PlatBounds[PLAT_KALECGOS][0] + PlatBounds[PLAT_KALECGOS][1]) * 0.5f, ky = (PlatBounds[PLAT_KALECGOS][2] + PlatBounds[PLAT_KALECGOS][3]) * 0.5f;
                float lx = ax - kx, ly = ay - ky;           // points from the right end to the left end of the row of platforms
                const float len = (float)sqrt(lx * lx + ly * ly);
                if (len > 1.0f)
                {
                    lx /= len;
                    ly /= len;
                    const float cx = (PlatBounds[cur][0] + PlatBounds[cur][1]) * 0.5f, cy = (PlatBounds[cur][2] + PlatBounds[cur][3]) * 0.5f;
                    const int side = ((px - cx) * lx + (py - cy) * ly >= 0.0f) ? -1 : +1;      // -1 = left platform, +1 = right platform
                    const int j = (int)cur + side;
                    if (j >= 0 && j < (int)PLAT_COUNT)
                        dest = (uint8)j;                   // the outer ends have no platform on their outer side: dest stays = the own platform
                }
#if MD_EDGE_LOCK_ACTIVE
                if (stageActive && phase == 1 && cur == curPlat)
                    dest = cur;                            // the platform of the running round is left only after it is finished
#endif
            }
            else
                dest = PLAT_YSERA;                         // phase 2 takes place on Ysera's platform only
            StartEdgeJump(p, cur, dest);
        }
#endif
    }

    // --- Thrall's Carrying Winds: run into the gap between two platforms and get carried to the other side
    void CarryingWinds()
    {
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!IsValidRaider(p))
                continue;
            for (uint8 g = 0; g < PLAT_COUNT - 1; ++g)
            {
                if (p->GetDistance2d(WindGates[g][0], WindGates[g][1]) > GATE_RADIUS)
                    continue;
                float d1 = p->GetDistance2d(Platforms[g].x, Platforms[g].y);
                float d2 = p->GetDistance2d(Platforms[g + 1].x, Platforms[g + 1].y);
                if (d1 < GATE_MIN_PLAT_DIST || d2 < GATE_MIN_PLAT_DIST)
                    continue;
                uint8 dest = (d1 < d2) ? g + 1 : g;
                p->NearTeleportTo(Platforms[dest].x, Platforms[dest].y, Platforms[dest].z + 1.0f, Platforms[dest].o);
                break;
            }
        }
    }

    // --- aspect presences ----------------------------------------------------------------------
    // v6: the aspect buff AND the aspect ability are only given while the aspect is active (phase 1: until the limb of ITS platform is dead, phase 2: everybody).
    // v15 (Wowhead / Icy Veins):
    //   Alexstrasza: Presence = +20% max health (passive). Cauterize is cast BY ALEXSTRASZA (Blistering Tentacles, heroic Parasite, weaker Corrupted Blood in phase 2).
    //   Nozdormu:    Presence = +20% haste (passive). Time Zone is cast BY NOZDORMU on the platform of the fight (-50% enemy attack speed, slows Bolt + Parasite).
    //   Ysera:       Presence = +20% healing, the players get the "Enter the Dream" button.   Kalecgos: Presence = +20% damage (+ Spellweaving proc, passive).
    // Alexstrasza + Nozdormu presences are done by the script (MD_PRESENCE_SCRIPT_ALEX_NOZ), the other two by their DBC spells.
    std::map<uint64, Player*> scriptAlex;       // players that carry the script presence of Alexstrasza (guid -> the Player object it was applied to)
    std::map<uint64, Player*> scriptNoz;        // ... of Nozdormu
    std::map<uint64, uint8> presenceState;      // v25: (plat << 56 | guid) -> bit0 first id present, bit1 second id present (only used to log changes)
    std::map<uint64, uint32> presenceFallbackAt; // v25: ms time of the last direct AddAura
    std::map<uint64, uint32> headShownSet;      // v32: guid of a head target -> the health THIS script set last (the poll compares against it)
    std::map<uint64, uint32> presenceSeenAt;    // v27: ms time the aura of the pair was last SEEN on the character (0 = never since the last grant)
    std::map<uint64, uint32> presenceAppliedAt; // v27: ms time of the last cast / AddAura
    uint32 nextAspectNpcStrip;                  // v27: ms time of the next 'strip presence auras from the Aspect NPCs' pass
    std::map<uint64, uint32> lastPresenceCast;  // v16: (plat << 56 | guid) -> ms time of the last DBC presence cast

    static bool ScriptPresenceMode(uint8 plat)
    {
        return MD_PRESENCE_SCRIPT_ALEX_NOZ && (plat == PLAT_ALEXSTRASZA || plat == PLAT_NOZDORMU);
    }

    static void ApplyScriptPresence(Player* p, uint8 plat, bool apply)
    {
        if (plat == PLAT_ALEXSTRASZA)
            p->HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_PCT, 20.0f, apply);               // +20% maximum health
        else if (plat == PLAT_NOZDORMU)
        {
            p->ApplyAttackTimePercentMod(BASE_ATTACK, 20.0f, apply);                       // +20% haste (melee, ranged, spells)
            p->ApplyAttackTimePercentMod(OFF_ATTACK, 20.0f, apply);
            p->ApplyAttackTimePercentMod(RANGED_ATTACK, 20.0f, apply);
            p->ApplyCastTimePercentMod(20.0f, apply);
        }
    }

    std::map<uint64, Player*>& ScriptMap(uint8 plat)
    {
        return plat == PLAT_ALEXSTRASZA ? scriptAlex : scriptNoz;
    }

    void SetScriptPresence(Player* p, uint8 plat, bool grant)
    {
        std::map<uint64, Player*>& m = ScriptMap(plat);
        std::map<uint64, Player*>::iterator it = m.find(p->GetGUID());
        bool held = (it != m.end());
        if (held && it->second != p)        // the same character logged in again: the old modifiers are gone with the old Player object
        {
            m.erase(it);
            held = false;
        }
        if (grant && !held)
        {
            ApplyScriptPresence(p, plat, true);
            m[p->GetGUID()] = p;
            MdInfo(me->GetMap(), "presence of %s (script): applied to player %u", MdPlatName(plat), (uint32)p->GetGUIDLow());
            if (p->GetSession())
                ChatHandler(p->GetSession()).PSendSysMessage("|cffff8000[Madness of Deathwing]|r %s Presence: %s",
                    AspectGenitive[plat], plat == PLAT_ALEXSTRASZA ? "+20% maximum health." : "+20% haste.");
        }
        else if (!grant && held)
        {
            ApplyScriptPresence(p, plat, false);
            m.erase(p->GetGUID());
            MdInfo(me->GetMap(), "presence of %s (script): removed from player %u", MdPlatName(plat), (uint32)p->GetGUIDLow());
        }
    }

    // takes the modifiers away from everybody who is not in this instance any more (left, disconnected) and forgets stale entries
    void SweepScriptPresence(uint8 plat)
    {
        std::map<uint64, Player*>& m = ScriptMap(plat);
        for (std::map<uint64, Player*>::iterator it = m.begin(); it != m.end(); )
        {
            Player* cur = ObjectAccessor::FindPlayer(it->first);
            if (!cur || cur != it->second)
            {
                m.erase(it++);
                continue;
            }
            if (cur->GetMap() != me->GetMap())
            {
                ApplyScriptPresence(cur, plat, false);
                m.erase(it++);
                continue;
            }
            ++it;
        }
    }

    void ClearScriptPresence(uint8 plat)
    {
        std::map<uint64, Player*>& m = ScriptMap(plat);
        for (std::map<uint64, Player*>::iterator it = m.begin(); it != m.end(); ++it)
        {
            Player* cur = ObjectAccessor::FindPlayer(it->first);
            if (cur && cur == it->second)
                ApplyScriptPresence(cur, plat, false);
        }
        m.clear();
    }

    // v27: describes who put an aura on the character (player itself = our cast / AddAura, otherwise the NPC that owns it)
    static void PresenceSource(Aura* a, Player* p, char* out, size_t n)
    {
        Unit* c = a ? a->GetCaster() : NULL;
        if (!a)
            snprintf(out, n, "-");
        else if (!c)
            snprintf(out, n, "caster gone (guid %u)", (uint32)GUID_LOPART(a->GetCasterGUID()));
        else if (c == p)
            snprintf(out, n, "the player itself (script cast)");
        else if (c->GetTypeId() == TYPEID_UNIT)
            snprintf(out, n, "NPC entry %u (DB aura / area aura of that NPC!)", (uint32)c->GetEntry());
        else
            snprintf(out, n, "other player %u", (uint32)c->GetGUIDLow());
        out[n - 1] = '\0';
    }

    // v27: an Aspect NPC that carries one of the presence ids itself (creature_template_addon 'auras', area aura) would put it on the raid again and again
    void StripAspectNpcAuras()
    {
        static const uint32 npcs[4] = { NPC_MAELSTROM_ALEXSTRASZA, NPC_MAELSTROM_NOZDORMY, NPC_MAELSTROM_YSERA, NPC_MAELSTROM_KALECGOS };
        for (uint8 i = 0; i < 4; ++i)
        {
            std::list<Creature*> found;
            GetCreatureListWithEntryInGrid(found, me, npcs[i], 600.0f);
            for (std::list<Creature*>::iterator it = found.begin(); it != found.end(); ++it)
                for (uint8 plat = 0; plat < PLAT_COUNT; ++plat)
                    for (uint8 k = 0; k < 2; ++k)
                    {
                        uint32 id = k == 0 ? PresenceSpellFirst(plat) : PresenceSpellSecond(plat);
                        if (id && (*it)->HasAura(id))
                        {
                            (*it)->RemoveAurasDueToSpell(id);
                            MdInfo(me->GetMap(), "presence aura %u removed from Aspect NPC entry %u (it would re-apply it to the raid)", id, (uint32)npcs[i]);
                        }
                    }
        }
    }

    void RefreshPresences()
    {
        if (getMSTime() >= nextAspectNpcStrip)
        {
            nextAspectNpcStrip = getMSTime() + 5000;
            StripAspectNpcAuras();
        }
        SweepScriptPresence(PLAT_ALEXSTRASZA);
        SweepScriptPresence(PLAT_NOZDORMU);

        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p)
                continue;

            for (uint8 plat = 0; plat < PLAT_COUNT; ++plat)
            {
                uint32 spell = PresenceSpell(plat);
                uint32 ability = AspectAbility[plat];
                bool grant = p->isAlive() && IsAspectActive(plat);      // v9: no platform check, every raider carries every active aspect

                if (ScriptPresenceMode(plat))
                {
                    // v15: no DBC aura, no learned spell. Anything the older versions left on the character is cleaned up here.
                    if (spell && p->HasAura(spell))
                        p->RemoveAurasDueToSpell(spell);
                    if (uint32 other = PresenceSpellOther(plat))
                        p->RemoveAurasDueToSpell(other);
#if MD_GIVE_ABILITIES
                    if (p->HasSpell(ability))
                        p->removeSpell(ability, false);
#endif
                    SetScriptPresence(p, plat, grant);
                    continue;
                }

                if (grant)
                {
#if MD_GIVE_PRESENCE
                    {
                        // v28: exactly ONE aura per aspect = the real buff (second id). The first id is an emitter that must never be on the character.
                        const uint32 buff = PresenceSpellSecond(plat);
                        const uint32 emitter = PresenceSpellFirst(plat);
                        uint64 ckey = (((uint64)plat) << 56) | (uint64)p->GetGUID();
                        uint32 nowMs = getMSTime();
                        Aura* aBuff = buff ? p->GetAura(buff) : NULL;
                        Aura* aEmit = emitter ? p->GetAura(emitter) : NULL;

                        uint8 st = (aEmit ? 1 : 0) | (aBuff ? 2 : 0);
                        std::map<uint64, uint8>::iterator ps = presenceState.find(ckey);
                        if (ps == presenceState.end() || ps->second != st)
                        {
                            char srcA[120], srcB[120];
                            PresenceSource(aBuff, p, srcA, sizeof(srcA));
                            PresenceSource(aEmit, p, srcB, sizeof(srcB));
                            presenceState[ckey] = st;
                            MdInfo(me->GetMap(), "presence state of %s on player %u: BUFF %u %s [%s], emitter %u %s [%s]", MdPlatName(plat), (uint32)p->GetGUIDLow(),
                                buff, aBuff ? "YES" : "no", srcA, emitter, aEmit ? "YES" : "no", srcB);
                        }

                        // 1. the buff never runs out: permanent until THIS script removes it (platform finished)
                        if (aBuff)
                        {
                            if (aBuff->GetMaxDuration() != -1 || aBuff->GetDuration() != -1)
                            {
                                MdInfo(me->GetMap(), "presence buff %u of %s on player %u had a duration of %d ms -> made permanent", buff, MdPlatName(plat), (uint32)p->GetGUIDLow(), (int)aBuff->GetDuration());
                                aBuff->SetMaxDuration(-1);
                                aBuff->SetDuration(-1);
                            }
                            presenceSeenAt[ckey] = nowMs;
                        }

                        // 2. the emitter is removed as soon as the buff is there (it would re-cast the buff every second and show a second icon)
                        if (aEmit)
                        {
                            std::map<uint64, uint32>::iterator ap0 = presenceAppliedAt.find(ckey);
                            if (aBuff || ap0 == presenceAppliedAt.end() || nowMs - ap0->second >= 3000)
                            {
                                p->RemoveAurasDueToSpell(emitter);
                                MdInfo(me->GetMap(), "presence emitter %u of %s removed from player %u (buff %s)", emitter, MdPlatName(plat), (uint32)p->GetGUIDLow(), aBuff ? "present" : "NOT there");
                            }
                        }

                        // 3. no buff: put it on (first time at once; after that only if it was gone for 6 s and not more than once per 20 s)
                        if (!aBuff && buff)
                        {
                            std::map<uint64, uint32>::iterator seen = presenceSeenAt.find(ckey);
                            std::map<uint64, uint32>::iterator ap = presenceAppliedAt.find(ckey);
                            uint32 lastTouch = 0;
                            if (seen != presenceSeenAt.end() && seen->second > lastTouch) lastTouch = seen->second;
                            if (ap != presenceAppliedAt.end() && ap->second > lastTouch) lastTouch = ap->second;
                            const bool firstGrant = (ap == presenceAppliedAt.end());
                            if (firstGrant || (nowMs - lastTouch >= 6000 && nowMs - ap->second >= 20000))
                            {
                                if (!firstGrant)
                                    MdError(me->GetMap(), "presence of %s vanished from player %u (seen last %u s ago, applied %u s ago) - applying it again",
                                        MdPlatName(plat), (uint32)p->GetGUIDLow(), seen != presenceSeenAt.end() ? (nowMs - seen->second) / 1000 : 0u, (nowMs - ap->second) / 1000);
                                presenceAppliedAt[ckey] = nowMs;
                                p->AddAura(buff, p);
                                if (p->GetAura(buff))
                                    MdInfo(me->GetMap(), "presence of %s: buff %u put on player %u", MdPlatName(plat), buff, (uint32)p->GetGUIDLow());
                                else if (emitter)
                                {
                                    p->CastSpell(p, emitter, true);     // fallback: the emitter creates the buff, then it is removed above
                                    MdInfo(me->GetMap(), "presence of %s: AddAura(%u) gave no aura -> emitter %u cast on player %u (removed again when the buff exists)", MdPlatName(plat), buff, emitter, (uint32)p->GetGUIDLow());
                                }
                            }
                        }
                    }
#endif
#if MD_GIVE_ABILITIES
                    if (AspectLearn[plat])
                    {
                        if (!p->HasSpell(ability))
                        {
                            p->learnSpell(ability, false);
                            if (p->GetSession())
                                ChatHandler(p->GetSession()).PSendSysMessage("|cffff8000[Madness of Deathwing]|r %s power: use |cff71d5ff|Hspell:%u|h[%s]|h|r (it is in your spellbook).",
                                    AspectGenitive[plat], ability, AspectAbilityName[plat]);
                        }
                    }
                    else if (p->HasSpell(ability))
                        p->removeSpell(ability, false);                 // v15: not a player button (Spellweaving) - remove what an older version taught
#else
                    (void)ability;
#endif
                }
                else
                {
                    if (spell && p->HasAura(spell))
                    {
                        p->RemoveAurasDueToSpell(spell);
                        MdInfo(me->GetMap(), "presence of %s: spell %u removed from player %u", MdPlatName(plat), spell, (uint32)p->GetGUIDLow());
                    }
                    if (uint32 other = PresenceSpellOther(plat))
                        p->RemoveAurasDueToSpell(other);
                    {
                        uint64 ckey2 = (((uint64)plat) << 56) | (uint64)p->GetGUID();       // v27: forget the state, the next grant (phase 2) starts clean
                        presenceState.erase(ckey2);
                        presenceSeenAt.erase(ckey2);
                        presenceAppliedAt.erase(ckey2);
                        lastPresenceCast.erase(ckey2);
                        presenceFallbackAt.erase(ckey2);
                    }
#if MD_GIVE_ABILITIES
                    if (p->HasSpell(ability))
                        p->removeSpell(ability, false);
#endif
                }
            }
        }
    }

    void RemoveAllPresences()
    {
        presenceState.clear();
        presenceSeenAt.clear();
        presenceAppliedAt.clear();
        lastPresenceCast.clear();
        presenceFallbackAt.clear();
        ClearScriptPresence(PLAT_ALEXSTRASZA);
        ClearScriptPresence(PLAT_NOZDORMU);
        for (uint8 plat = 0; plat < PLAT_COUNT; ++plat)
        {
            if (uint32 spell = PresenceSpellFirst(plat))
                instance->DoRemoveAurasDueToSpellOnPlayers(spell);
            if (uint32 spell2 = PresenceSpellSecond(plat))
                instance->DoRemoveAurasDueToSpellOnPlayers(spell2);
        }
        {
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
#if MD_GIVE_ABILITIES
                    for (uint8 plat = 0; plat < PLAT_COUNT; ++plat)
                        if (p->HasSpell(AspectAbility[plat]))
                            p->removeSpell(AspectAbility[plat], false);
#else
                    (void)p;
#endif
        }
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_CORRUPTING_PARASITE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SHRAPNEL);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_BLISTERING_HEAT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_TETANUS);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_DEGENERATIVE_BITE);
    }

    // --- phase 1 -------------------------------------------------------------------------------
    uint8 PickPlatform()
    {
        uint32 count[PLAT_COUNT] = { 0, 0, 0, 0 };
        totalOnPlat = 0;

        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!IsValidRaider(p))
                continue;
            uint8 nearest = PLAT_NONE;
            float bestDist = float(PLATFORM_RADIUS);
            for (uint8 i = 0; i < PLAT_COUNT; ++i)
            {
                float d = p->GetDistance2d(Platforms[i].x, Platforms[i].y);
                if (d <= bestDist)
                {
                    bestDist = d;
                    nearest = i;
                }
            }
            if (nearest != PLAT_NONE && !platDone[nearest])
            {
                ++count[nearest];
                ++totalOnPlat;
            }
        }

        // most players wins; ties and an empty raid fall back to the recommended order
        static const uint8 order[PLAT_COUNT] = { PLAT_YSERA, PLAT_ALEXSTRASZA, PLAT_NOZDORMU, PLAT_KALECGOS };
        uint8 best = PLAT_NONE;
        uint32 bestCount = 0;
        for (uint8 i = 0; i < PLAT_COUNT; ++i)
        {
            uint8 p = order[i];
            if (platDone[p])
                continue;
            if (best == PLAT_NONE || count[p] > bestCount)
            {
                best = p;
                bestCount = count[p];
            }
        }
        return best;
    }

    void CancelPlatformEvents()
    {
        events.CancelEvent(EV_RESPAWN_ADDS);
        events.CancelEvent(EV_WAVE_PAIR);
        events.CancelEvent(EV_ACTIVATE_LIMB);
        events.CancelEvent(EV_MUTATED);
        events.CancelEvent(EV_PARASITE_1);
        events.CancelEvent(EV_PARASITE_2);
        events.CancelEvent(EV_BOLT);
        events.CancelEvent(EV_CATACLYSM);
    }

    // v6: start of a round: the platform of the current stage gets its limb, its Mutated Corruption and 4 Regenerative Bloods
    void BeginStage()
    {
        if (phase != 1)
            return;
        if (stage >= PLAT_COUNT)
        {
            events.ScheduleEvent(EV_PHASE2, 1000);
            return;
        }

        curPlat = StageOrder[stage];
        stageActive = true;
        stageGuidCount = 0;
        limbDeadAt = 0;
        MdInfo(me->GetMap(), "ROUND %u/4 begins on the %s platform (elapsed %u s)", (uint32)stage + 1, MdPlatName(curPlat), elapsed / 1000);

        char buf[200];
        snprintf(buf, sizeof(buf), "Round %u of 4: %s platform! Kill the %s, the Mutated Corruption and the %u Regenerative Bloods.",
            (uint32)stage + 1, MdPlatName(curPlat),
            (curPlat == PLAT_YSERA || curPlat == PLAT_NOZDORMU) ? "Arm Tentacle" : "Wing Tentacle", (uint32)(MD_WAVES ? MD_WAVE_BLOODS : STAGE_BLOOD_COUNT));
        buf[sizeof(buf) - 1] = '\0';
        me->MonsterTextEmote(buf, 0, true);
        MdAnnounce(me->GetMap(), buf);

        if (Creature* aspect = GetAspect(curPlat))
            DoCast(aspect, SPELL_ASSAULT_ASPECTS, true);

        // --- limb (arm / wing tentacle) ---
        float lx, ly, lz, lo;
        GetLimbPos(curPlat, lx, ly, lz, lo);
        uint32 entry = LimbEntryFor(curPlat);
        if (Creature* limb = me->SummonCreature(entry, lx, ly, lz, lo, TEMPSUMMON_MANUAL_DESPAWN))
        {
            limbGuid[curPlat] = limb->GetGUID();
            stageKind[stageGuidCount] = 0;
            stageGuids[stageGuidCount++] = limb->GetGUID();
            MdInfo(me->GetMap(), "limb entry %u summoned on the %s platform at %.1f %.1f %.1f", entry, MdPlatName(curPlat), lx, ly, lz);
            {
                char dbg[200];
                snprintf(dbg, sizeof(dbg), "[debug] limb %u summoned: display %u, scale %.1f, position %.1f %.1f %.1f (.go xyz %.1f %.1f %.1f 967)",
                    entry, limb->GetDisplayId(), limb->GetFloatValue(OBJECT_FIELD_SCALE_X), lx, ly, lz, lx, ly, lz);
                dbg[sizeof(dbg) - 1] = '\0';
                MdAnnounce(me->GetMap(), dbg);
            }
        }
        else
            MdError(me->GetMap(), "limb entry %u SummonCreature FAILED on the %s platform (template missing?)", entry, MdPlatName(curPlat));

        // --- v43: wave 1 of the Mutated Corruption + orbs (wave 2 comes when the limb is at 50 %) ---
#if MD_WAVES
        StartWave(1);
#endif
#if !MD_WAVES
        // --- Mutated Corruption (tracked) ---
#if MD_SPAWN_MUTATED
        SummonMutatedCorruption();
#endif
#endif

        // --- 4 Regenerative Blood around the limb ---
#if MD_SPAWN_BLOOD && !MD_WAVES
        for (uint8 i = 0; i < STAGE_BLOOD_COUNT && stageGuidCount < STAGE_MAX_GUIDS; ++i)
        {
            if (Creature* blood = SummonBloodNear(lx, ly, lz))
            {
                stageKind[stageGuidCount] = 2;
                stageGuids[stageGuidCount++] = blood->GetGUID();
            }
            else
                MdError(me->GetMap(), "Regenerative Blood (56263) SummonCreature FAILED");
        }
#endif
        MdInfo(me->GetMap(), "round %u tracks %u NPCs (limb + Mutated Corruption + bloods, depending on the MD_SPAWN_* switches)", (uint32)stage + 1, (uint32)stageGuidCount);

        RefreshPresences();
        if (IsAspectActive(PLAT_NOZDORMU))
            MdAnnounce(me->GetMap(), "Nozdormu's Time Zone covers this platform: enemies inside it attack 50% slower. Tank the adds in it!");

        events.ScheduleEvent(EV_ACTIVATE_LIMB, T_ACTIVATE_LIMB);
        if (me->GetMap()->IsHeroic())
        {
            events.ScheduleEvent(EV_PARASITE_1, T_PARASITE_1);
            events.ScheduleEvent(EV_PARASITE_2, T_PARASITE_2);
        }
#if !MD_WAVES
        events.ScheduleEvent(EV_BOLT, T_BOLT);          // v43: the bolts come at limb 75 % / 25 % now
#endif
        events.ScheduleEvent(EV_CATACLYSM, T_CATACLYSM);
        events.ScheduleEvent(EV_STAGE_CHECK, 1000);
#if !MD_WAVES
        events.ScheduleEvent(EV_RESPAWN_ADDS, T_RESPAWN_ADDS);        // v23
#endif
    }

    // --- v43: WAVES of the Mutated Corruption (the tentacle) + the Regenerative Bloods (the orbs) -------------------
    // wave 1 = start of the platform, wave 2 = limb at 50 % HP. A wave = 1 Mutated Corruption + MD_WAVE_BLOODS orbs, the orbs come MD_WAVE_PAIR at a time every MD_WAVE_PAIR_MS.
    static void MdScaleHp(Creature* c, uint32 pct)
    {
        if (!c || pct >= 100)
            return;
        uint32 hp = (uint32)((uint64)c->GetMaxHealth() * pct / 100);
        if (hp < 1)
            hp = 1;
        c->SetModifierValue(UNIT_MOD_HEALTH, BASE_VALUE, float(hp));
        c->SetMaxHealth(hp);
        c->SetHealth(hp);
    }

    void StartWave(uint8 n)
    {
#if MD_WAVES
        if (!stageActive || phase != 1 || curPlat >= PLAT_COUNT)
            return;
        waveNo = n;
        wavePairsDone = 0;
        wavePairsLeft = (uint8)(MD_WAVE_BLOODS / MD_WAVE_PAIR);
        events.CancelEvent(EV_WAVE_PAIR);
        MdInfo(me->GetMap(), "WAVE %u/2 on the %s platform: the Mutated Corruption + %u orbs, %u at a time every %u s", (uint32)n, MdPlatName(curPlat), (uint32)MD_WAVE_BLOODS, (uint32)MD_WAVE_PAIR, (uint32)(MD_WAVE_PAIR_MS / 1000));
        SpawnWavePair();
#else
        (void)n;
#endif
    }

    void SpawnWavePair()
    {
#if MD_WAVES
        if (!stageActive || phase != 1 || curPlat >= PLAT_COUNT || wavePairsLeft == 0)
            return;
        Creature* limb = GetLimb(curPlat);
        if (!limb || !limb->isAlive())
        {
            wavePairsLeft = 0;                  // the limb is dead: nothing more comes
            return;
        }
        float lx, ly, lz, lo;
        GetLimbPos(curPlat, lx, ly, lz, lo);
        uint32 tent = 0, orbs = 0;
#if MD_SPAWN_MUTATED
        if (wavePairsDone == 0)                 // the tentacle comes with the first pair of the wave
        {
            const uint8 before = stageGuidCount;
            if (SummonMutatedCorruption() && stageGuidCount > before)
            {
                MdScaleHp(Unit::GetCreature(*me, stageGuids[stageGuidCount - 1]), MD_WAVE_ADDS_HP_PCT);
                ++tent;
            }
        }
#endif
#if MD_SPAWN_BLOOD
        for (uint8 i = 0; i < MD_WAVE_PAIR && stageGuidCount < STAGE_MAX_GUIDS; ++i)
        {
            if (Creature* blood = SummonBloodNear(lx, ly, lz))
            {
                MdScaleHp(blood, MD_WAVE_ADDS_HP_PCT);
                stageKind[stageGuidCount] = 2;
                stageGuids[stageGuidCount++] = blood->GetGUID();
                ++orbs;
            }
            else
                MdError(me->GetMap(), "Regenerative Blood SummonCreature FAILED (wave %u)", (uint32)waveNo);
        }
#endif
        ++wavePairsDone;
        --wavePairsLeft;
        MdInfo(me->GetMap(), "wave %u: delivery %u/%u on the %s platform: %u Mutated Corruption, %u orbs (tracked NPCs of the round: %u)", (uint32)waveNo, (uint32)wavePairsDone,
            (uint32)(MD_WAVE_BLOODS / MD_WAVE_PAIR), MdPlatName(curPlat), tent, orbs, (uint32)stageGuidCount);
        if (wavePairsDone == 1)
        {
            char buf[200];
            snprintf(buf, sizeof(buf), "Wave %u of 2 on the %s platform: the Mutated Corruption and the Regenerative Bloods rise - the orbs come two at a time!", (uint32)waveNo, MdPlatName(curPlat));
            buf[sizeof(buf) - 1] = '\0';
            me->MonsterTextEmote(buf, 0, true);
            MdAnnounce(me->GetMap(), buf);
        }
        if (wavePairsLeft)
            events.ScheduleEvent(EV_WAVE_PAIR, MD_WAVE_PAIR_MS);
#endif
    }

    // called by the limb: its health passed 75 / 50 / 25 %
    void OnLimbHp(uint8 threshold)
    {
#if MD_WAVES
        if (phase != 1 || !stageActive || curPlat >= PLAT_COUNT)
            return;
        MdInfo(me->GetMap(), "limb of the %s platform reached %u %% HP", MdPlatName(curPlat), (uint32)threshold);
        if (threshold == 50)
            StartWave(2);
        else
            LaunchBolt();                       // 75 % = first bolt, 25 % = second bolt
#else
        (void)threshold;
#endif
    }

    // v23: one Regenerative Blood next to the limb (same formula the 4 start bloods always used)
    Creature* SummonBloodNear(float lx, float ly, float lz)
    {
        // v14: around a point 6 yards from the limb TOWARDS the platform center (the limb stands on the edge), clamped into the platform
        float bx = lx, by = ly;
        float cdx = Platforms[curPlat].x - lx, cdy = Platforms[curPlat].y - ly;
        float clen = sqrtf(cdx * cdx + cdy * cdy);
        if (clen > 0.1f)
        {
            bx += cdx / clen * 6.0f;
            by += cdy / clen * 6.0f;
        }
        bx += frand(-4.0f, 4.0f);
        by += frand(-4.0f, 4.0f);
        MdClampToPlatform(curPlat, bx, by, 3.0f);
        return me->SummonCreature(MD_E_BLOOD, bx, by, lz, frand(0.0f, 6.28f), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000);
    }

    // v23: slot >= 0 = refill that tracked slot (respawn), -1 = append (round start)
    bool SummonMutatedCorruption(int slot = -1)
    {
        if (curPlat >= PLAT_COUNT)
            return false;
        const PlatformData& pd = Platforms[curPlat];
        float mx = pd.mx, my = pd.my, mz = pd.mz, mo = pd.o;
#if MD_MUTATED_NEAR_LIMB
        {
            float lx, ly, lz, lo;
            GetLimbPos(curPlat, lx, ly, lz, lo);
            float dx = pd.x - lx, dy = pd.y - ly;
            float len = sqrtf(dx * dx + dy * dy);
            if (len < 0.1f)
            {
                dx = 1.0f;
                dy = 0.0f;
                len = 1.0f;
            }
            mx = lx - dy / len * 8.0f;      // v9: 8 yards BESIDE the limb (perpendicular to the line limb -> landing spot)
            my = ly + dx / len * 8.0f;
            mz = lz;
            mo = lo;
        }
#endif
        if (Creature* c = me->SummonCreature(MD_E_MUTATED, mx, my, mz, mo, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000))
        {
            if (slot >= 0 && slot < int(stageGuidCount))
                stageGuids[slot] = c->GetGUID();
            else if (stageGuidCount < STAGE_MAX_GUIDS)
            {
                stageKind[stageGuidCount] = 1;
                stageGuids[stageGuidCount++] = c->GetGUID();
            }
            c->SetInCombatWithZone();
            MdInfo(me->GetMap(), "Mutated Corruption spawned on the %s platform at %.1f %.1f %.1f (someone must tank it in melee)", MdPlatName(curPlat), mx, my, mz);
            {
                char dbg[200];
                snprintf(dbg, sizeof(dbg), "[debug] Mutated Corruption summoned at %.1f %.1f %.1f (.go xyz %.1f %.1f %.1f 967), display %u", mx, my, mz, mx, my, mz, c->GetDisplayId());
                dbg[sizeof(dbg) - 1] = '\0';
                MdAnnounce(me->GetMap(), dbg);
            }
            return true;
        }
        MdError(me->GetMap(), "Mutated Corruption (56471) SummonCreature FAILED");
        return false;
    }

    void CastParasite()
    {
        if (curPlat >= PLAT_COUNT)
            return;
        // never the tank-side Mutated Corruption victim; any raider standing on the platform
        if (Player* target = GetRandomRaider(me->GetMap(), Platforms[curPlat].x, Platforms[curPlat].y, float(PLATFORM_RADIUS)))
        {
            MdInfo(me->GetMap(), "Corrupting Parasite debuff on player guid %u (10 s)", (uint32)target->GetGUIDLow());
            me->CastSpell(target, SPELL_CORRUPTING_PARASITE, true);
        }
    }

    void LaunchBolt()
    {
        if (curPlat >= PLAT_COUNT)
            return;
#if !MD_SPAWN_BOLT
        return;                 // bisect switch: no Elementium Bolt NPC and no channel at all
#endif
        DoCast(me, SPELL_ELEMENTIUM_BOLT);
        if (Creature* bolt = me->SummonCreature(NPC_MD_ELEMENTIUM_BOLT, me->GetPositionX(), me->GetPositionY(),
            me->GetPositionZ() + 60.0f, 0.0f, TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 90000))
        {
            MdApplyHp(bolt, HP_BOLT);
            if (bolt->AI())
                bolt->AI()->SetData(DATA_MD_PLATFORM, curPlat);
        }
        me->MonsterTextEmote("Deathwing hurls an Elementium Bolt at the platform!", 0, true);
        MdInfo(me->GetMap(), "ELEMENTIUM BOLT launched at the %s platform", MdPlatName(curPlat));
    }

    void StartCataclysm()
    {
        MdInfo(me->GetMap(), "CATACLYSM channel started on the %s platform (60 s) + Expose Weakness (+100%% limb damage taken)", MdPlatName(curPlat));
        Talk(2);
        // Expose Weakness: the aspect of this platform makes the limb take +100% damage
        if (Creature* limb = GetLimb(curPlat))
            if (limb->AI())
                limb->AI()->DoAction(ACTION_LIMB_EXPOSE);
        me->CastSpell(me, SPELL_CATACLYSM, false);
    }

    // called by the limb AI. v6: the limb dying does NOT end the round, ALL NPCs of the platform have to die (CheckStage).
    void OnLimbDied(uint64 guid)
    {
        if (phase != 1 || !stageActive)
            return;
        MdInfo(me->GetMap(), "limb of the %s platform is dead - round ends when the Mutated Corruption and the Regenerative Bloods are dead too", MdPlatName(curPlat));
        limbDeadAt = elapsed ? elapsed : 1;
        {
            char buf[200];
            snprintf(buf, sizeof(buf), "The %s limb is dead! Now kill the Mutated Corruption and the Regenerative Bloods to finish this platform.", MdPlatName(curPlat));
            buf[sizeof(buf) - 1] = '\0';
            MdAnnounce(me->GetMap(), buf);
        }
        // the limb is dead: no new Cataclysm / Bolt / Parasite for this round, running channels and bolts stop
        events.CancelEvent(EV_WAVE_PAIR);       // v43: no more orbs
        wavePairsLeft = 0;
        events.CancelEvent(EV_BOLT);
        events.CancelEvent(EV_CATACLYSM);
        events.CancelEvent(EV_PARASITE_1);
        events.CancelEvent(EV_PARASITE_2);
        me->InterruptNonMeleeSpells(false);
        std::list<Creature*> bolts;
        GetCreatureListWithEntryInGrid(bolts, me, NPC_MD_ELEMENTIUM_BOLT, 1000.0f);
        for (std::list<Creature*>::iterator itr = bolts.begin(); itr != bolts.end(); ++itr)
            (*itr)->DespawnOrUnsummon();
        (void)guid;
    }

    // v6b diagnostics: does the server think the player's client HAS the limb / Mutated Corruption (HaveAtClient)?
    // HaveAtClient=1 for a limb the player cannot see  -> client-side problem (model / display).
    // HaveAtClient=0 although the player is close      -> server-side problem (phase, visibility, not in world).
    void LogVisibilityDiag()
    {
        for (uint8 k = 0; k < 2 && k < stageGuidCount; ++k)      // [0] = limb, [1] = Mutated Corruption
        {
            Creature* c = Unit::GetCreature(*me, stageGuids[k]);
            if (!c)
            {
                MdError(me->GetMap(), "DIAG %s: creature is NULL (not in map any more)", k == 0 ? "LIMB" : "MUTATED");
                continue;
            }
            MdInfo(me->GetMap(), "DIAG %s entry %u display %u scale %.2f alive %d inWorld %d phase %u pos %.1f %.1f %.1f unit_flags 0x%X dynflags 0x%X",
                k == 0 ? "LIMB" : "MUTATED", c->GetEntry(), c->GetDisplayId(), c->GetFloatValue(OBJECT_FIELD_SCALE_X), c->isAlive() ? 1 : 0, c->IsInWorld() ? 1 : 0,
                c->GetPhaseMask(), c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), c->GetUInt32Value(UNIT_FIELD_FLAGS), c->GetUInt32Value(UNIT_DYNAMIC_FLAGS));
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                if (Player* p = itr->getSource())
                    MdInfo(me->GetMap(), "DIAG   player %u pos %.1f %.1f %.1f phase %u distance to %s %.1f yd, HaveAtClient=%d",
                        (uint32)p->GetGUIDLow(), p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(), p->GetPhaseMask(),
                        k == 0 ? "LIMB" : "MUTATED", p->GetDistance(c), p->HaveAtClient(c) ? 1 : 0);
        }
    }

    // v6e: which tracked NPCs of the round are still alive (log only)
    void LogStageAlive()
    {
        uint32 alive = 0;
        for (uint8 i = 0; i < stageGuidCount; ++i)
            if (Creature* c = Unit::GetCreature(*me, stageGuids[i]))
                if (c->isAlive())
                {
                    ++alive;
                    MdInfo(me->GetMap(), "ROUND WAITS FOR: entry %u (%s) alive, HP %u/%u, pos %.1f %.1f %.1f, display %u", c->GetEntry(), std::string(c->GetName()).c_str(),
                        (uint32)c->GetHealth(), (uint32)c->GetMaxHealth(), c->GetPositionX(), c->GetPositionY(), c->GetPositionZ(), c->GetDisplayId());
                }
        MdInfo(me->GetMap(), "round %u: %u of %u tracked NPCs still alive", (uint32)stage + 1, alive, (uint32)stageGuidCount);
    }

    // v23: every 40 s while the limb of the platform lives: a dead Mutated Corruption / dead Regenerative Blood of THIS platform comes back.
    void RespawnPlatformAdds()
    {
        if (!stageActive || phase != 1 || curPlat >= PLAT_COUNT)
            return;
        Creature* limb = GetLimb(curPlat);
        if (!limb || !limb->isAlive())
            return;                     // limb dead: nothing comes back, the round only has to finish what is left
        float lx, ly, lz, lo;
        GetLimbPos(curPlat, lx, ly, lz, lo);
        uint32 mutBack = 0, bloodBack = 0;
        for (uint8 i = 1; i < stageGuidCount; ++i)
        {
            Creature* c = Unit::GetCreature(*me, stageGuids[i]);
            if (c && c->isAlive())
                continue;
            if (stageKind[i] == 1)
            {
#if MD_SPAWN_MUTATED
                if (SummonMutatedCorruption(int(i)))
                    ++mutBack;
#endif
            }
            else if (stageKind[i] == 2)
            {
#if MD_SPAWN_BLOOD
                if (Creature* b = SummonBloodNear(lx, ly, lz))
                {
                    stageGuids[i] = b->GetGUID();
                    ++bloodBack;
                }
#endif
            }
        }
        if (mutBack || bloodBack)
        {
            MdInfo(me->GetMap(), "RESPAWN on the %s platform: %u Mutated Corruption, %u Regenerative Blood(s) (limb still alive)", MdPlatName(curPlat), mutBack, bloodBack);
            char buf[200];
            snprintf(buf, sizeof(buf), "The limb is still alive: %s rise%s again on the %s platform!",
                (mutBack && bloodBack) ? "a Mutated Corruption and Regenerative Bloods" : (mutBack ? "a Mutated Corruption" : "Regenerative Bloods"),
                (mutBack && bloodBack) ? "" : "s", MdPlatName(curPlat));
            buf[sizeof(buf) - 1] = '\0';
            me->MonsterTextEmote(buf, 0, true);
            MdAnnounce(me->GetMap(), buf);
        }
    }

    // every second: is everything of this round dead?
    void CheckStage()
    {
        if (!stageActive)
            return;
        if (stageGuidCount == 0)
        {
            // v15: nothing of this round could be summoned (templates missing): without this the round would wait forever
            MdError(me->GetMap(), "round %u has NO tracked NPC (every SummonCreature failed): the round is skipped", (uint32)stage + 1);
            CompleteStage();
            return;
        }
        ++diagCount;
        if (diagCount == 3 || diagCount % 15 == 0)
            LogVisibilityDiag();
        if (diagCount % 15 == 5)
            LogStageAlive();
        // v14 watchdog: a Regenerative Blood outside the platform bounds is carried back inside; blood that is STILL alive 45 s after the limb died is removed,
        // so a round can never hang on one unreachable add (your log: 1 blood alive for 8 minutes at -12065.0 12126.2)
        for (uint8 i = 1; i < stageGuidCount; ++i)
        {
            Creature* c = Unit::GetCreature(*me, stageGuids[i]);
            if (!c || !c->isAlive() || c->GetEntry() != MD_E_BLOOD || curPlat >= PLAT_COUNT)
                continue;
            if (MdOutsidePlatform(curPlat, c->GetPositionX(), c->GetPositionY(), 2.0f))
            {
                float nx = c->GetPositionX(), ny = c->GetPositionY();
                MdClampToPlatform(curPlat, nx, ny, 4.0f);
                MdInfo(me->GetMap(), "Regenerative Blood was outside the %s platform (%.1f %.1f): carried to %.1f %.1f", MdPlatName(curPlat), c->GetPositionX(), c->GetPositionY(), nx, ny);
                c->NearTeleportTo(nx, ny, Platforms[curPlat].z + 0.5f, c->GetOrientation());
            }
            if (limbDeadAt && elapsed > limbDeadAt && elapsed - limbDeadAt > 45000)
            {
                MdInfo(me->GetMap(), "Regenerative Blood still alive 45 s after the limb died: removed (round must end)");
                c->DespawnOrUnsummon();
            }
        }
        for (uint8 i = 0; i < stageGuidCount; ++i)
        {
            Creature* c = Unit::GetCreature(*me, stageGuids[i]);
            if (c && c->isAlive())
                return;
        }
        CompleteStage();
    }

    void CompleteStage()
    {
        uint8 plat = curPlat;
        if (plat >= PLAT_COUNT)
            return;

        stageActive = false;
        platDone[plat] = true;
        ++stage;
        MdInfo(me->GetMap(), "ROUND %u/4 COMPLETE on the %s platform after %u s. Agonizing Pain (-20%% Deathwing HP)", (uint32)stage, MdPlatName(plat), elapsed / 1000);

        CancelPlatformEvents();
        events.CancelEvent(EV_STAGE_CHECK);
        summons.DespawnAll();                   // leftover Blistering Tentacles, Bolt, Parasites, corpses
        me->InterruptNonMeleeSpells(false);
        if (Creature* limb = GetLimb(plat))
            limb->DespawnOrUnsummon(5000);
        limbGuid[plat] = 0;
        stageGuidCount = 0;
        curPlat = PLAT_NONE;
        RefreshPresences();                     // that aspect's buff + ability are removed
        {
            char fade[200];
            snprintf(fade, sizeof(fade), "%s Presence fades from the raid - the Aspect now assaults Deathwing and keeps the limb from healing.", AspectGenitive[plat]);
            fade[sizeof(fade) - 1] = '\0';
            MdAnnounce(me->GetMap(), fade);
        }

        // Agonizing Pain: 20% of max health (done in script)
        uint32 pain = me->GetMaxHealth() / 5;
        uint32 hp = me->GetHealth();
        me->SetHealth(hp > pain ? hp - pain : 1);
        Talk(3);

        char buf[220];
        if (stage < PLAT_COUNT)
        {
            snprintf(buf, sizeof(buf), "Platform %u of 4 (%s) is finished! Go to %s platform - round %u starts in %u seconds!",
                (uint32)stage, MdPlatName(plat), MdPlatName(StageOrder[stage]), (uint32)stage + 1, (uint32)(STAGE_NEXT_DELAY / 1000));
            buf[sizeof(buf) - 1] = '\0';
            me->MonsterTextEmote(buf, 0, true);
            MdAnnounce(me->GetMap(), buf);
            events.ScheduleEvent(EV_NEXT_STAGE, STAGE_NEXT_DELAY);
        }
        else
        {
            snprintf(buf, sizeof(buf), "Platform 4 of 4 (%s) is finished! Deathwing falls - gather on Ysera's platform for phase 2!", MdPlatName(plat));
            buf[sizeof(buf) - 1] = '\0';
            me->MonsterTextEmote(buf, 0, true);
            MdAnnounce(me->GetMap(), buf);
            events.ScheduleEvent(EV_PHASE2, 4000);
        }
    }

    // --- phase 2 -------------------------------------------------------------------------------
    void StartPhaseTwo()
    {
        phase = 2;
        congealTier = 0;
        loggedTier = 0;
        p2Tick = 0;
        events.Reset();
        summons.DespawnAll();
        RescheduleTableau();                    // v37: events.Reset() removed the tableau timers
#if !MD_PORTALS_IN_PHASE2
        SetPortals(false);                      // v42: phase 2 is fought on Ysera's platform only
#endif
#if MD_EDGE_JUMP
        events.ScheduleEvent(EV_EDGE, 500);     // v41: the wind keeps catching characters in phase 2 (they are brought back to Ysera's platform)
#endif
        MdInfo(me->GetMap(), "=== PHASE 2 (Deathwing's head) === elapsed %u s of the 15 min enrage, Deathwing set to 20%% HP", elapsed / 1000);
#if MD_P2_PROXY
        MdInfo(me->GetMap(), "phase 2 template check: head NPC entry %u is %s in ObjectMgr", (uint32)MD_HEAD_NPC_ENTRY, sObjectMgr->GetCreatureTemplate(MD_HEAD_NPC_ENTRY) ? "PRESENT" : "MISSING (run md_v22_entry_fix.sql)");
        MdInfo(me->GetMap(), "phase 2 template check: proxy entry %u is %s in ObjectMgr",
            (uint32)MD_HEAD_PROXY_ENTRY,
            sObjectMgr->GetCreatureTemplate(MD_HEAD_PROXY_ENTRY) ? "PRESENT" : "MISSING");
#endif
#if MD_HEAD_DISPLAY
        MdInfo(me->GetMap(), "phase 2 head display %u: creature_model_info row %s (run md_v19_fix.sql if MISSING)", (uint32)MD_HEAD_DISPLAY,
            sObjectMgr->GetCreatureModelInfo(MD_HEAD_DISPLAY) ? "PRESENT" : "MISSING");
#endif
        headX = HeadPos[0];
        headY = HeadPos[1];     // v15: these three used to be "headY = headY" (no effect)
        headZ = HeadPos[2] + MD_HEAD_Z_LIFT;
        headO = HeadPos[3];
        if (MD_HEAD_USE_ANCHOR && MdFindAnchor(me, MD_ANCHOR_HEAD, headX, headY, headZ, headO))
            MdInfo(me->GetMap(), "head placed on its ANCHOR %u at %.1f %.1f %.1f", (uint32)MD_ANCHOR_HEAD, headX, headY, headZ);
        else
        {
            // v28: the model origin is NOT the face: the jaw / face end lies far in FRONT of it. Moving the origin BACK along its facing puts the face in the gap
            headX -= cosf(headO) * MD_HEAD_BACK_YARDS;
            headY -= sinf(headO) * MD_HEAD_BACK_YARDS;
            MdInfo(me->GetMap(), "head origin set back %.1f yards against its facing %.2f -> %.1f %.1f %.1f (tune MD_HEAD_BACK_YARDS)", (float)MD_HEAD_BACK_YARDS, headO, headX, headY, headZ);
        }

        // Wowhead: the last limb is gone, the head falls forward onto Ysera's platform. 5 s crash (not attackable), then the burn phase starts.
        me->NearTeleportTo(headX, headY, headZ, headO);
#if MD_P2_STANDIN_DISPLAY
        me->SetDisplayId(MD_P2_STANDIN_DISPLAY);
        me->SetObjectScale(MD_P2_STANDIN_SCALE);
        me->SetVisible(true);
#endif
        // melee / ranged reach: a big model needs a big hit box, otherwise nobody can touch it
        me->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, MD_P2_BOUNDING);
        me->SetFloatValue(UNIT_FIELD_COMBATREACH, MD_P2_REACH);
        MdInfo(me->GetMap(), "phase 2: the head lies at %.1f %.1f %.1f (display %u, scale %.1f, reach %.1f, hit box %.1f)", headX, headY, headZ,
            (uint32)me->GetDisplayId(), (float)MD_P2_STANDIN_SCALE, (float)MD_P2_REACH, (float)MD_P2_BOUNDING);

#if MD_HEAD_VISUAL_ON
        SummonHeadVisual();
#endif
#if MD_P2_PROXY
        // v23: the head target appears NOW (high in the air), is not attackable during the 5 s intro, falls and lies. EngagePhaseTwo makes it attackable.
        headLying = false;
        headProxyGuid = 0;
        if (Creature* hd = SummonHeadTarget(MD_HEAD_FALL ? (float)MD_HEAD_FALL_HEIGHT : 0.0f))
        {
            headProxyGuid = hd->GetGUID();
            hd->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            StartHeadFall(hd);
            SummonClawBackup(true);         // v34: the invisible target appears when the head falls (locked until the burn phase)
        }
#endif

        // everybody has to be on Ysera's platform: carry stragglers there
        {
            Map::PlayerList const& pl = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (IsValidRaider(p) && p->GetDistance2d(Platforms[PLAT_YSERA].x, Platforms[PLAT_YSERA].y) > float(PLATFORM_RADIUS))
                    p->NearTeleportTo(Platforms[PLAT_YSERA].x, Platforms[PLAT_YSERA].y, Platforms[PLAT_YSERA].z + 1.0f, Platforms[PLAT_YSERA].o);
            }
        }

        me->SetHealth(me->CountPctFromMaxHealth(20));
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);     // the crash: not attackable until EV_P2_ENGAGE
        events.ScheduleEvent(EV_P2_CLAMP, 400);
        me->SetReactState(REACT_PASSIVE);

        me->MonsterTextEmote("Deathwing's head crashes down onto Ysera's platform!", 0, true);
        MdAnnounce(me->GetMap(), "PHASE 2: Deathwing's head has fallen onto Ysera's platform. All four Aspects return their power to the raid!");

        if (Creature* thrall = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL)))
        {
            thrall->AI()->Talk(2);
            if (Player* p = thrall->FindNearestPlayer(500.0f))
                thrall->SendPlaySound(26600, p);
        }

        RefreshPresences();     // all four aspect presences + abilities are back for the whole phase

        events.ScheduleEvent(EV_CHECK, 2000);
        events.ScheduleEvent(EV_PRESENCE, 1000);
        // Wowhead: ONE 15 minute enrage for the whole fight, phase 2 only has what is left
        events.ScheduleEvent(EV_ENRAGE, elapsed < T_ENRAGE ? T_ENRAGE - elapsed : 1000);
        events.ScheduleEvent(EV_P2_ENGAGE, T_P2_INTRO);
    }

    // v9: the head is attackable, the burn phase begins
    void EngagePhaseTwo()
    {
        me->SetHealth(me->CountPctFromMaxHealth(20));       // v10: really 20 % when the fight starts (see EV_P2_CLAMP)
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        me->SetInCombatWithZone();
        MdInfo(me->GetMap(), "phase 2 ENGAGED: Deathwing is attackable (%.1f%%), Corrupted Blood / Fragments / Terrors start", me->GetHealthPct());
#if MD_P2_PROXY
        Creature* proxy = headProxyGuid ? Unit::GetCreature(*me, headProxyGuid) : NULL;
        if (proxy)
            proxy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        else
            proxy = SummonHeadTarget();
        if (proxy)
        {
            headProxyGuid = proxy->GetGUID();
            ApplyHeadSelectable(proxy);
            if (Creature* tg = headClawGuid ? Unit::GetCreature(*me, headClawGuid) : NULL)
                tg->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
            else
                SummonClawBackup(false);
            char dbg[240];
            snprintf(dbg, sizeof(dbg), "[debug] Deathwing's head (entry %u, /target Deathwing) stands at %.1f %.1f %.1f (.go xyz %.1f %.1f %.1f 967)%s - every hit on it goes to Deathwing.",
                (uint32)headProxyEntry, headX, headY, headZ, headX, headY, headZ, headClawGuid ? "; an invisible JAW hitbox is also attackable (see [JAW TEST])" : "");
            dbg[sizeof(dbg) - 1] = '\0';
            MdAnnounce(me->GetMap(), dbg);
        }
        else
        {
            // Last resort: the controller itself is the target.
            headProxyGuid = 0;
            headProxyEntry = 0;
            me->SetDisplayId(MD_HEAD_TARGET_DISPLAY);   // v20: the clickable model
            me->SetObjectScale(MD_HEAD_TARGET_SCALE);
            me->SetVisible(true);
            me->SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, 14);
            me->RemoveFlag(UNIT_FIELD_FLAGS,
                UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
            me->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, MD_P2_BOUNDING);
            me->SetFloatValue(UNIT_FIELD_COMBATREACH, MD_P2_REACH);
            MdError(me->GetMap(), "phase 2: NO entry of the head chain could be summoned - the controller itself is the target (display %u).",
                (uint32)MD_HEAD_TARGET_DISPLAY);
        }
#endif
        headLastHp = me->GetHealth();
        headIdleMs = 0;
        headFailAcc = 0;
        headForwarded = 0;
        headFailAnnounced = false;
        events.ScheduleEvent(EV_P2_SYNC, MD_P2_SYNC_MS);
        MdAnnounce(me->GetMap(), "Deathwing can be attacked! Kill the Elementium Fragments first, tank the Terrors, burn him down - Corrupted Blood grows with every 5% he loses.");
        events.ScheduleEvent(EV_CORRUPTED_BLOOD, T_CORRUPTED_TICK);
        events.ScheduleEvent(EV_FRAGMENTS, T_P2_FRAGMENTS);
        events.ScheduleEvent(EV_TERRORS, T_P2_TERRORS);
        events.ScheduleEvent(EV_P2_BLOODS, T_P2_BLOODS_FIRST);
    }

    // v18: ---------------------------------------------------------------------------------------------
    // The stand-in head. Chain of entries: the first one that Creature::Create accepts wins. Each failure is logged with its entry so the log tells
    // exactly which template is broken (usually: modelid1..4 of the template have no row in creature_model_info / CreatureDisplayInfo.dbc).
    void PrepareHeadTarget(Creature* c, uint32 display, float scale)
    {
        c->SetReactState(REACT_PASSIVE);
        c->SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, 14);
        c->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        c->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_QUESTGIVER);
        c->SetVisible(true);
        c->SetNativeDisplayId(display);             // v24: native = shown, so nothing can 'reset' it to the template claw
        c->SetDisplayId(display);                   // v21: order: display, scale, reach (like your GM morph)
        c->SetObjectScale(scale);
        c->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, MD_P2_BOUNDING);
        c->SetFloatValue(UNIT_FIELD_COMBATREACH, MD_P2_REACH);
        c->SetControlled(true, UNIT_STATE_ROOT);
        MD_NO_REGEN(c);                             // v34: out of combat the core refills 1/3 of the health every tick = the 20 % -> 50 % jumps
        c->SetMaxHealth(me->GetMaxHealth() ? me->GetMaxHealth() : MD_P2_TARGET_HP);     // v32: SAME pool as Deathwing (1:1)
        {
            const uint32 sh = HeadShownHp(c);       // starts at Deathwing's real percentage (20 %)
            c->SetHealth(sh);
            headShownSet[c->GetGUID()] = sh;
        }
    }

    Creature* SummonHeadTarget(float zOff = 0.0f)
    {
        static const uint32 chain[6] = { MD_HEAD_NPC_ENTRY, MD_HEAD_PROXY_ENTRY, 58131, 58132, 58133, 58130 };
        for (uint8 i = 0; i < 6; ++i)
        {
            uint32 e = chain[i];
            if (!sObjectMgr->GetCreatureTemplate(e))
            {
                MdInfo(me->GetMap(), "head target chain %u/6: entry %u has NO creature_template - skipped", (uint32)i + 1, e);
                continue;
            }
            Creature* c = me->SummonCreature(e, headX, headY, headZ + zOff, headO, TEMPSUMMON_MANUAL_DESPAWN);
            if (!c)
            {
                MdError(me->GetMap(), "head target chain %u/6: SummonCreature(entry %u) returned NULL = Creature::Create refused it (worldserver console shows the reason: model / creature_model_info / DisplayInfo of that template)", (uint32)i + 1, e);
                continue;
            }
            const bool headModel = (e == MD_HEAD_NPC_ENTRY);
            PrepareHeadTarget(c, headModel ? (uint32)MD_HEAD_DISPLAY : (uint32)MD_HEAD_TARGET_DISPLAY, headModel ? (float)MD_HEAD_SCALE : (float)MD_HEAD_TARGET_SCALE);
            headProxyEntry = e;
            MdInfo(me->GetMap(), "head target chain %u/6: entry %u WORKS (display %u, scale %.1f, HP %u) at %.1f %.1f %.1f", (uint32)i + 1, e, (uint32)c->GetDisplayId(),
                c->GetFloatValue(OBJECT_FIELD_SCALE_X), (uint32)c->GetMaxHealth(), headX, headY, headZ);
            return c;
        }
        return NULL;
    }

    // v23: the head falls (intro), then lies
    void StartHeadFall(Creature* hd)
    {
        if (!hd)
            return;
#if MD_HEAD_FALL
        hd->SetControlled(false, UNIT_STATE_ROOT);
        hd->GetMotionMaster()->MoveJump(headX, headY, headZ, MD_HEAD_FALL_SPEED, 0.5f);
        MdInfo(me->GetMap(), "head falls from %.0f yards to %.1f %.1f %.1f", (float)MD_HEAD_FALL_HEIGHT, headX, headY, headZ);
        events.ScheduleEvent(EV_P2_HEAD_LIE, MD_HEAD_FALL_MS);
#else
        events.ScheduleEvent(EV_P2_HEAD_LIE, 500);
#endif
    }

    void HeadLie()
    {
        Creature* hd = headProxyGuid ? Unit::GetCreature(*me, headProxyGuid) : NULL;
        if (!hd)
            return;
        hd->SetControlled(true, UNIT_STATE_ROOT);
#if MD_HEAD_LIE_STATE
        hd->SetStandState(MD_HEAD_LIE_STATE);
        headLying = true;
#endif
        MdInfo(me->GetMap(), "head has landed at %.1f %.1f %.1f (display %u, scale %.2f, stand state %u)", hd->GetPositionX(), hd->GetPositionY(), hd->GetPositionZ(),
            (uint32)hd->GetDisplayId(), hd->GetFloatValue(OBJECT_FIELD_SCALE_X), (uint32)MD_HEAD_LIE_STATE);
#if MD_HEAD_CYCLE
        headCycleIdx = (MD_HEAD_FIXED_VARIANT >= 0 && (uint32)MD_HEAD_FIXED_VARIANT < MD_HEAD_VARIANT_COUNT) ? (uint32)MD_HEAD_FIXED_VARIANT : 0;
        MdInfo(me->GetMap(), "HEAD-TEST: %u variants, %s", (uint32)MD_HEAD_VARIANT_COUNT,
            MD_HEAD_FIXED_VARIANT >= 0 ? "FIXED variant (no cycling)" : "one new variant every 15 s - tell me the number that looks right");
        events.ScheduleEvent(EV_P2_CYCLE, 500);
#endif
    }

    // v26: puts variant 'idx' of g_HeadVariants on the head target and logs / announces exactly what was set and what the server reads back
    void ApplyHeadVariant(uint32 idx)
    {
        Creature* hd = headProxyGuid ? Unit::GetCreature(*me, headProxyGuid) : NULL;
        if (!hd || !hd->isAlive())
        {
            MdError(me->GetMap(), "HEAD-TEST #%u: no head target (guid %u) - variant not applied", idx + 1, (uint32)headProxyGuid);
            return;
        }
        const MdHeadVariant& v = g_HeadVariants[idx];

        // 1. clean slate: everything the previous variant did is undone first
        if (headCurSpell)
            hd->RemoveAurasDueToSpell(headCurSpell);
        headCurSpell = 0;
        hd->SetStandState(0);
        hd->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
        hd->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);

        // 2. model + size
        headCurDisplay = v.display;
        headCurScale = v.scale;
        hd->SetNativeDisplayId(v.display);
        hd->SetDisplayId(v.display);
        hd->SetObjectScale(v.scale);

        // 3. height (retail z -13.04 = about 10 yards below the platform floor)
        const float z = headZ + v.zOff;
        if (hd->GetDistance(headX, headY, z) > 0.3f)
            hd->NearTeleportTo(headX, headY, z, headO);

        // 4. animation
        if (v.stand)
            hd->SetStandState(v.stand);
        if (v.emote)
            hd->SetUInt32Value(UNIT_NPC_EMOTESTATE, v.emote);
        if (v.feign)
            hd->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH);
        if (v.spell)
        {
            hd->CastSpell(hd, v.spell, true);
            headCurSpell = v.spell;
        }

        // 5. report: what we asked for and what the server reads back (aura YES / no tells if a spell id exists in your DBC)
        MdInfo(me->GetMap(), "HEAD-TEST #%u/%u '%s': display %u scale %.2f stand %u emote %u feign %d spell %u zOff %.1f | read back: display %u scale %.2f stand %u emote %u feign %d aura %s | pos %.1f %.1f %.1f",
            idx + 1, (uint32)MD_HEAD_VARIANT_COUNT, v.name, (uint32)v.display, v.scale, (uint32)v.stand, (uint32)v.emote, v.feign ? 1 : 0, (uint32)v.spell, v.zOff,
            (uint32)hd->GetDisplayId(), hd->GetFloatValue(OBJECT_FIELD_SCALE_X), (uint32)hd->GetByteValue(UNIT_FIELD_BYTES_1, 0), (uint32)hd->GetUInt32Value(UNIT_NPC_EMOTESTATE),
            hd->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FEIGN_DEATH) ? 1 : 0,
            v.spell ? (hd->HasAura(v.spell) ? "YES" : "NO (spell has no aura / is not in your DBC)") : "-",
            hd->GetPositionX(), hd->GetPositionY(), hd->GetPositionZ());

        char buf[220];
        snprintf(buf, sizeof(buf), "[HEAD TEST %u/%u] %s  -  if this looks right (lying / fallen / dead), tell me the number %u", idx + 1, (uint32)MD_HEAD_VARIANT_COUNT, v.name, idx + 1);
        buf[sizeof(buf) - 1] = '\0';
        MdAnnounce(me->GetMap(), buf);
    }

    void CycleHeadVariant()
    {
#if MD_HEAD_CYCLE
        if (phase != 2 || !me->isAlive())
            return;
        const uint32 idx = headCycleIdx % MD_HEAD_VARIANT_COUNT;
        ApplyHeadVariant(idx);
        if (MD_HEAD_FIXED_VARIANT < 0)
        {
            headCycleIdx = (idx + 1) % MD_HEAD_VARIANT_COUNT;
            events.ScheduleEvent(EV_P2_CYCLE, MD_HEAD_CYCLE_MS);
        }
#endif
    }

    // v23: phase 2, every 60 s: 9-10 Regenerative Bloods come from the far side of Ysera's platform and RUN TO THE HEAD; each one that arrives heals it
    void SpawnRushBloods()
    {
        static const float src[3][2] = { { -12122.0f, 12137.0f }, { -12122.0f, 12178.0f }, { -12064.0f, 12138.0f } };    // inside Ysera's platform, away from the head
        uint8 pt = urand(0, 2);
        uint32 count = urand(MD_P2_BLOOD_MIN, MD_P2_BLOOD_MAX);
        uint32 made = 0;
        spawnRushBlood = true;
        for (uint32 i = 0; i < count; ++i)
        {
            float x = src[pt][0] + frand(-4.0f, 4.0f);
            float y = src[pt][1] + frand(-4.0f, 4.0f);
            MdClampToPlatform(PLAT_YSERA, x, y, 3.0f);
            if (me->SummonCreature(MD_E_BLOOD, x, y, Platforms[PLAT_YSERA].z, frand(0.0f, 6.28f), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000))
                ++made;
        }
        spawnRushBlood = false;
        MdInfo(me->GetMap(), "REGENERATIVE BLOODS: %u of %u summoned at spawn point %u, they run to the head (%.1f %.1f)", made, count, (uint32)pt, headX, headY);
        char buf[200];
        snprintf(buf, sizeof(buf), "%u Regenerative Bloods pour out and rush to Deathwing's head - kill them before they heal him!", made);
        buf[sizeof(buf) - 1] = '\0';
        me->MonsterTextEmote(buf, 0, true);
        MdAnnounce(me->GetMap(), buf);
    }

    // v33: the JAW HITBOX: an invisible, attackable, selectable target standing on the jaw (the visible head's origin is ~66 yards behind it).
    void JawPos(uint32 /*idx*/, float& x, float& y, float& z)
    {
        x = MD_TARGET_X;        // v34: fixed spot given by you
        y = MD_TARGET_Y;
        z = MD_TARGET_Z;
#if MD_TARGET_NEAR
        // v38: on the platform where the raid fights (spells need the target within their range)
        float cx, cy;
        MdPlatCenter(PLAT_YSERA, cx, cy);
        const float dx = MD_TARGET_X - cx;
        const float dy = MD_TARGET_Y - cy;
        const float len = (float)sqrt(dx * dx + dy * dy);
        if (len > 1.0f)
        {
            cx += dx / len * MD_TARGET_TOWARD;
            cy += dy / len * MD_TARGET_TOWARD;
        }
        x = cx;
        y = cy;
        z = Platforms[PLAT_YSERA].z + 1.0f;
#endif
    }

    // v34: the visible head is not selectable (MD_HEAD_VISUAL_SELECTABLE 0): its hits are still forwarded, but nobody can pick it as a target
    void ApplyHeadSelectable(Creature* hd)
    {
#if !MD_HEAD_VISUAL_SELECTABLE
        if (hd)
            hd->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
#endif
    }

    // v34: the invisible target at MD_TARGET_*; locked = not attackable / not selectable until the burn phase starts
    void SummonClawBackup(bool locked = false)
    {
#if MD_P2_CLAW_BACKUP && MD_JAW_HITBOX
        static const uint32 claws[4] = { MD_HEAD_PROXY_ENTRY, 58131, 58132, 58133 };
        float jx, jy, jz;
        JawPos(0, jx, jy, jz);
        for (uint8 i = 0; i < 4; ++i)
        {
            uint32 e = claws[i];
            if (e == headProxyEntry || !sObjectMgr->GetCreatureTemplate(e))
                continue;
            Creature* c = me->SummonCreature(e, jx, jy, jz, MD_TARGET_O, TEMPSUMMON_MANUAL_DESPAWN);
            if (!c)
            {
                MdError(me->GetMap(), "invisible target: SummonCreature(entry %u) returned NULL", e);
                continue;
            }
            PrepareHeadTarget(c, MD_JAW_DISPLAY, MD_JAW_SCALE);
            c->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, MD_JAW_BOUNDING);
            c->SetFloatValue(UNIT_FIELD_COMBATREACH, MD_JAW_REACH);
            if (locked)
                c->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE);
            headClawGuid = c->GetGUID();
            MdInfo(me->GetMap(), "invisible target: entry %u (display %u) at %.2f %.2f %.2f o %.2f - %s, every hit goes to Deathwing", e, (uint32)c->GetDisplayId(), jx, jy, jz,
                (float)MD_TARGET_O, locked ? "locked until the burn phase" : "attackable");
            return;
        }
        MdError(me->GetMap(), "invisible target: none of the entries could be summoned");
#endif
    }

    // ---------------------------------------------------------------------------------------------
    // v37: DEATHWING IN THE MAELSTROM: head (index 0) + two wings (1 left, 2 right) hover in the middle of the Maelstrom, not attackable, not selectable
    // ---------------------------------------------------------------------------------------------
    void TableauPos(uint8 i, float& x, float& y, float& z, float& o)
    {
        x = MD_TABLEAU_X;
        y = MD_TABLEAU_Y;
        z = MD_TABLEAU_Z;
        o = MD_TABLEAU_O;
        // v41: MD_TABLEAU_BACK yards straight away from the platforms (the platforms stand on a line Alexstrasza - Kalecgos, the Maelstrom lies on one side of it)
        {
            const float ax = (PlatBounds[PLAT_ALEXSTRASZA][0] + PlatBounds[PLAT_ALEXSTRASZA][1]) * 0.5f, ay = (PlatBounds[PLAT_ALEXSTRASZA][2] + PlatBounds[PLAT_ALEXSTRASZA][3]) * 0.5f;
            const float kx = (PlatBounds[PLAT_KALECGOS][0] + PlatBounds[PLAT_KALECGOS][1]) * 0.5f, ky = (PlatBounds[PLAT_KALECGOS][2] + PlatBounds[PLAT_KALECGOS][3]) * 0.5f;
            float cx = kx - ax, cy = ky - ay;
            const float len = (float)sqrt(cx * cx + cy * cy);
            if (len > 1.0f)
            {
                cx /= len;
                cy /= len;
                float nx = -cy, ny = cx;
                if ((MD_TABLEAU_X - ax) * nx + (MD_TABLEAU_Y - ay) * ny < 0.0f)      // the side where the tableau stands
                {
                    nx = -nx;
                    ny = -ny;
                }
                x += nx * MD_TABLEAU_BACK;
                y += ny * MD_TABLEAU_BACK;
            }
        }
        if (i)
        {
            const float side = (i == 1) ? 1.0f : -1.0f;
            const float a = MD_TABLEAU_O + side * 1.5708f;      // the position of the wing (left / right of the head)
            x += (float)cos(a) * MD_TABLEAU_WING_SPREAD;
            y += (float)sin(a) * MD_TABLEAU_WING_SPREAD;
            o = a + MD_TABLEAU_WING_TURN;                       // v42: the wing itself is turned by MD_TABLEAU_WING_TURN
        }
        else
            o = MD_TABLEAU_O + MD_TABLEAU_HEAD_TURN;
        while (o < 0.0f)
            o += 6.2831853f;
        while (o >= 6.2831853f)
            o -= 6.2831853f;
    }

    Creature* TableauGet(uint8 i)
    {
        return tabGuid[i] ? Unit::GetCreature(*me, tabGuid[i]) : NULL;
    }

    void TableauSummon(uint8 i)
    {
#if MD_TABLEAU
        const uint32 entry = i ? MD_TABLEAU_WING_ENTRY : MD_TABLEAU_HEAD_ENTRY;
        if (!sObjectMgr->GetCreatureTemplate(entry))
        {
            MdError(me->GetMap(), "tableau: creature_template %u does not exist - run md_v37_tableau.sql", entry);
            return;
        }
        float x, y, z, o;
        TableauPos(i, x, y, z, o);
        Creature* c = me->SummonCreature(entry, x, y, z, o, TEMPSUMMON_MANUAL_DESPAWN);
        if (!c)
        {
            MdError(me->GetMap(), "tableau: SummonCreature(entry %u) returned NULL at %.1f %.1f %.1f", entry, x, y, z);
            return;
        }
        c->SetReactState(REACT_PASSIVE);
        c->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        c->SetControlled(true, UNIT_STATE_ROOT);
        c->SetCanFly(true);                 // hovers: no ground below, it must not fall
        c->setActive(true);
        tabGuid[i] = c->GetGUID();
        MdInfo(me->GetMap(), "tableau: %s summoned (entry %u) at %.1f %.1f %.1f o %.2f", i == 0 ? "HEAD" : (i == 1 ? "WING left" : "WING right"), entry, x, y, z, o);
#endif
    }

    // the final look of the fight: head + two wings, hovering
    void TableauApply()
    {
#if MD_TABLEAU
        for (uint8 i = 0; i < 3; ++i)
        {
            Creature* c = TableauGet(i);
            if (!c || !c->isAlive())
            {
                tabGuid[i] = 0;
                TableauSummon(i);
                c = TableauGet(i);
                if (!c)
                    continue;
            }
            const uint32 d = i ? MD_TABLEAU_WING_DISPLAY : MD_TABLEAU_HEAD_DISPLAY;
            const float sc = i ? MD_TABLEAU_WING_SCALE : MD_TABLEAU_HEAD_SCALE;
            c->SetNativeDisplayId(d);
            c->SetDisplayId(d);
            c->SetObjectScale(sc);

            float x, y, z, o;
            TableauPos(i, x, y, z, o);
            if (c->GetDistance(x, y, z) > 0.3f)
                c->NearTeleportTo(x, y, z, o);
            else
                c->SetOrientation(o);
        }
#endif
    }

    void StartTableau()
    {
#if MD_TABLEAU
        tabGuid[0] = tabGuid[1] = tabGuid[2] = 0;
        tabAura = 0;
        for (uint8 i = 0; i < 3; ++i)
            TableauSummon(i);
        TableauApply();
        RescheduleTableau();
#endif
    }

    void RescheduleTableau()
    {
#if MD_TABLEAU
        if (!tabGuid[0] && !tabGuid[1] && !tabGuid[2])
            return;
        events.ScheduleEvent(EV_TABLEAU_HOLD, 1000);
#endif
    }

    // every second: lost one -> summoned again; moved one -> put back (nothing may sink into the Maelstrom)
    void HoldTableau()
    {
#if MD_TABLEAU
        if (!me->isAlive())
            return;
        bool lost = false;
        for (uint8 i = 0; i < 3; ++i)
        {
            Creature* c = TableauGet(i);
            if (!c || !c->isAlive())
            {
                lost = true;
                continue;
            }
            float x, y, z, o;
            TableauPos(i, x, y, z, o);
            if (c->GetDistance(x, y, z) > 0.5f)
                c->NearTeleportTo(x, y, z, o);
        }
        if (lost)
            TableauApply();
        events.ScheduleEvent(EV_TABLEAU_HOLD, 1000);
#endif
    }

    // v41: Deathwing is dead: the head takes look #21 of the test (39355, scale 0.25, aura 29266), the wings the same aura. They stay MD_TABLEAU_DESPAWN_MS.
    void TableauDeath()
    {
#if MD_TABLEAU
        for (uint8 i = 0; i < 3; ++i)
        {
            Creature* c = TableauGet(i);
            if (!c)
                continue;
            if (i == 0)
            {
                c->SetNativeDisplayId(MD_TABLEAU_HEAD_DISPLAY);
                c->SetDisplayId(MD_TABLEAU_HEAD_DISPLAY);
                c->SetObjectScale(MD_TABLEAU_DEAD_SCALE);
            }
            if (i == 0 || MD_TABLEAU_DEAD_WINGS)
                c->CastSpell(c, MD_TABLEAU_DEAD_AURA, true);
            if (i == 0)
                MdInfo(me->GetMap(), "tableau: DEAD look - head display %u scale %.2f, aura %u (%s)", (uint32)MD_TABLEAU_HEAD_DISPLAY, (float)MD_TABLEAU_DEAD_SCALE, (uint32)MD_TABLEAU_DEAD_AURA,
                    c->HasAura(MD_TABLEAU_DEAD_AURA) ? "YES on the NPC" : "NO - not in your DBC");
            c->DespawnOrUnsummon(MD_TABLEAU_DESPAWN_MS);
        }
#endif
    }

    void DespawnTableau()
    {
        for (uint8 i = 0; i < 3; ++i)
        {
            if (Creature* c = TableauGet(i))
                c->DespawnOrUnsummon();
            tabGuid[i] = 0;
        }
        tabAura = 0;
    }

    void CycleJaw()
    {
#if MD_P2_CLAW_BACKUP && MD_JAW_HITBOX
        if (phase != 2 || !me->isAlive() || MD_JAW_FIXED_VARIANT >= 0)
            return;
        Creature* c = headClawGuid ? Unit::GetCreature(*me, headClawGuid) : NULL;
        if (!c || !c->isAlive())
            return;
        jawIdx = (jawIdx + 1) % MD_JAW_VARIANT_COUNT;
        float jx, jy, jz;
        JawPos(jawIdx, jx, jy, jz);
        c->NearTeleportTo(jx, jy, jz, headO);
        MdInfo(me->GetMap(), "JAW-TEST #%u/%u: hitbox moved to %.1f %.1f %.1f (%.0f yards in front of the head origin, %.0f up) | read back %.1f %.1f %.1f", jawIdx + 1, (uint32)MD_JAW_VARIANT_COUNT, jx, jy, jz,
            g_JawVariants[jawIdx].fwd, g_JawVariants[jawIdx].up, c->GetPositionX(), c->GetPositionY(), c->GetPositionZ());
        char buf[220];
        snprintf(buf, sizeof(buf), "[JAW TEST %u/%u] the hit target stands %.0f yards in front of the head, %.0f up (%.1f %.1f %.1f) - tell me the number %u if it sits on the jaw",
            jawIdx + 1, (uint32)MD_JAW_VARIANT_COUNT, g_JawVariants[jawIdx].fwd, g_JawVariants[jawIdx].up, jx, jy, jz, jawIdx + 1);
        buf[sizeof(buf) - 1] = '\0';
        MdAnnounce(me->GetMap(), buf);
        events.ScheduleEvent(EV_P2_JAW, MD_JAW_TEST_MS);
#endif
    }

    // v31: the health the head target must SHOW = the same percentage as the Deathwing controller (about 20 %)
    uint32 HeadShownHp(Creature* px)
    {
#if MD_HEAD_SHOW_REAL_HP
        if (me->GetMaxHealth())
        {
            uint64 v = (uint64)px->GetMaxHealth() * (uint64)me->GetHealth() / (uint64)me->GetMaxHealth();
            return v ? (uint32)v : 1u;
        }
#endif
        return px->GetMaxHealth();
    }

    void ShowHeadHealth(uint64 guid)
    {
        Creature* px = guid ? Unit::GetCreature(*me, guid) : NULL;
        if (!px || !px->isAlive())
            return;
        const uint32 shown = HeadShownHp(px);
        if (px->GetHealth() != shown)
            px->SetHealth(shown);
        headShownSet[guid] = shown;                 // v32: the poll compares against THIS value
    }

    uint32 PullTargetDamage(uint64 guid)
    {
        Creature* px = guid ? Unit::GetCreature(*me, guid) : NULL;
        if (!px || !px->isAlive())
            return 0;
        // v32: damage = how far the head fell BELOW the value this script set last. A change of Deathwing's health (heal, regen) never counts as damage.
        std::map<uint64, uint32>::iterator it = headShownSet.find(guid);
        uint32 expected = (it != headShownSet.end()) ? it->second : HeadShownHp(px);
        std::map<uint64, uint32>::iterator ai = g_HeadAiShown.find(guid);
        if (ai != g_HeadAiShown.end())              // v34: the head AI already forwarded this hit and set this value itself
        {
            expected = ai->second;
            headShownSet[guid] = expected;
            g_HeadAiShown.erase(ai);
        }
        uint32 hp = px->GetHealth();
        if (hp >= expected)
            return 0;
        px->SetHealth(expected);
        return expected - hp;
    }

    // v20: cosmetic head. Non-selectable, non-attackable: it can never steal the click from the real target.
    void SummonHeadVisual()
    {
#if MD_HEAD_DISPLAY
        if (Creature* old = headVisualGuid ? Unit::GetCreature(*me, headVisualGuid) : NULL)
            old->DespawnOrUnsummon();
        headVisualGuid = 0;
        Creature* v = me->SummonCreature(MD_HEAD_VISUAL_ENTRY, headX, headY, headZ + MD_HEAD_VISUAL_Z, headO, TEMPSUMMON_MANUAL_DESPAWN);
        if (!v)
        {
            MdError(me->GetMap(), "visual head: SummonCreature(entry %u) returned NULL - no cosmetic head (the clickable target is not affected)", (uint32)MD_HEAD_VISUAL_ENTRY);
            return;
        }
        v->SetReactState(REACT_PASSIVE);
        v->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        v->SetVisible(true);
        v->SetDisplayId(MD_HEAD_DISPLAY);
        v->SetObjectScale(MD_HEAD_SCALE);
        headVisualGuid = v->GetGUID();
        MdInfo(me->GetMap(), "visual head: entry %u wears display %u at scale %.2f at %.1f %.1f %.1f (cosmetic, not clickable)", (uint32)MD_HEAD_VISUAL_ENTRY, (uint32)v->GetDisplayId(),
            v->GetFloatValue(OBJECT_FIELD_SCALE_X), headX, headY, headZ + MD_HEAD_VISUAL_Z);
#endif
    }

    void DespawnHeadVisual()
    {
        if (Creature* cl = headClawGuid ? Unit::GetCreature(*me, headClawGuid) : NULL)
            cl->DespawnOrUnsummon();
        headClawGuid = 0;
        if (Creature* v = headVisualGuid ? Unit::GetCreature(*me, headVisualGuid) : NULL)
            v->DespawnOrUnsummon();
        headVisualGuid = 0;
    }

    Player* AnyHeadAttacker()
    {
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                if (IsValidRaider(p) && p->isAlive())
                    return p;
        return NULL;
    }

    // damage that arrives at the stand-in (or the safety net) is applied to Deathwing's real health; the killing blow runs JustDied (victory, chest, lockout)
    void ApplyHeadDamage(uint32 dmg)
    {
        if (!dmg || !me->isAlive())
            return;
        uint32 hp = me->GetHealth();
        if (hp > dmg + 1)
        {
            me->SetHealth(hp - dmg);
            return;
        }
        me->SetHealth(1);
        Unit* killer = AnyHeadAttacker();
        if (!killer)
            killer = me;
        MdInfo(me->GetMap(), "head target: killing blow on Deathwing (total forwarded %u)", headForwarded);
        killer->Kill(me);
    }

    // v36: a raider that selected the head / the controller is moved to the invisible target. The server cannot rewrite the client's target frame,
    // so this sets the server-side selection and the melee auto attack; spells still go to what the client has targeted (the head forwards those hits as well).
    void RedirectTargets(Creature* head, Creature* tg)
    {
#if MD_AUTO_RETARGET
        if (!tg || !tg->isAlive())
            return;
        const uint64 tgGuid = tg->GetGUID();
        const uint64 headGuid = head ? head->GetGUID() : 0;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!p || !IsValidRaider(p) || !p->isAlive())
                continue;
            const uint64 sel = p->GetSelection();
            if (sel && (sel == headGuid || sel == me->GetGUID()))
                p->SetSelection(tgGuid);
            if (Unit* v = p->GetVictim())
                if (v->GetGUID() == headGuid || v->GetGUID() == me->GetGUID())
                    p->Attack(tg, true);
        }
#endif
    }

    void SyncHeadTarget(uint32 dt)
    {
        if (!me->isAlive() || phase != 2)
            return;

        bool hit = false;
        if (me->GetHealth() < headLastHp)            // somebody (or an AoE) hit the controller directly
            hit = true;

        Creature* px = headProxyGuid ? Unit::GetCreature(*me, headProxyGuid) : NULL;
        if (headProxyGuid && (!px || !px->isAlive()))
        {
            MdError(me->GetMap(), "head target (entry %u) is dead or gone - summoning a new one", (uint32)headProxyEntry);
            headProxyGuid = 0;
            if (Creature* np = SummonHeadTarget())
            {
                headProxyGuid = np->GetGUID();
                ApplyHeadSelectable(np);
            }
        }
        Creature* cl = headClawGuid ? Unit::GetCreature(*me, headClawGuid) : NULL;
        if (headClawGuid && (!cl || !cl->isAlive()))
        {
            headClawGuid = 0;
            SummonClawBackup();
        }
        else if (cl && cl->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE))
            cl->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);     // v35: never stay locked in the burn phase
#if MD_HEAD_LIE_STATE
        if (headLying && headProxyGuid)
            if (Creature* hd = Unit::GetCreature(*me, headProxyGuid))
                if (hd->GetByteValue(UNIT_FIELD_BYTES_1, 0) != MD_HEAD_LIE_STATE)
                    hd->SetStandState(MD_HEAD_LIE_STATE);
#endif
#if MD_HEAD_DISPLAY
        // v24: the head must keep the head model. If anything puts the template model (the claw) back, it is logged and corrected.
        if (headProxyGuid && headProxyEntry == MD_HEAD_NPC_ENTRY)
            if (Creature* hd = Unit::GetCreature(*me, headProxyGuid))
                if (hd->GetDisplayId() != headCurDisplay)
                {
                    MdError(me->GetMap(), "head display was %u instead of %u - put back", (uint32)hd->GetDisplayId(), (uint32)headCurDisplay);
                    hd->SetDisplayId(headCurDisplay);
                    hd->SetObjectScale(headCurScale);
                }
#endif
        // v38: the core's SetObjectScale() puts the reach / hit box of the model back -> put ours back (nothing is sent when the value is already right)
        {
            Creature* rp = headProxyGuid ? Unit::GetCreature(*me, headProxyGuid) : NULL;
            if (rp && rp->isAlive() && rp != me)
            {
                rp->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, MD_P2_BOUNDING);
                rp->SetFloatValue(UNIT_FIELD_COMBATREACH, MD_P2_REACH);
            }
            if (cl && cl->isAlive())
            {
                cl->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, MD_JAW_BOUNDING);
                cl->SetFloatValue(UNIT_FIELD_COMBATREACH, MD_JAW_REACH);
            }
#if MD_SPELL_DIAG
            diagAcc += dt;
            if (diagAcc >= 10000)
            {
                diagAcc = 0;
                uint32 shown = 0;
                Map::PlayerList const& dpl = me->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator ditr = dpl.begin(); ditr != dpl.end() && shown < 3; ++ditr)
                {
                    Player* dp = ditr->getSource();
                    if (!dp || !dp->isAlive())
                        continue;
                    ++shown;
                    const uint64 sel = dp->GetSelection();
                    MdInfo(me->GetMap(), "SPELL-DIAG player %u: selection = %s | head target: dist %.1f reach %.1f LoS %d | hit target: dist %.1f reach %.1f LoS %d",
                        (uint32)dp->GetGUIDLow(), (rp && sel == rp->GetGUID()) ? "HEAD target" : ((cl && sel == cl->GetGUID()) ? "HIT target" : (sel ? "something else" : "nothing")),
                        rp ? dp->GetDistance(rp) : -1.0f, rp ? rp->GetFloatValue(UNIT_FIELD_COMBATREACH) : 0.0f, rp ? (dp->IsWithinLOSInMap(rp) ? 1 : 0) : -1,
                        cl ? dp->GetDistance(cl) : -1.0f, cl ? cl->GetFloatValue(UNIT_FIELD_COMBATREACH) : 0.0f, cl ? (dp->IsWithinLOSInMap(cl) ? 1 : 0) : -1);
                }
            }
#endif
        }
        RedirectTargets(px, headClawGuid ? Unit::GetCreature(*me, headClawGuid) : NULL);
        uint32 dmg = PullTargetDamage(headProxyGuid) + PullTargetDamage(headClawGuid);
        if (dmg)
        {
            headForwarded += dmg;
            hit = true;
            if (headForwarded == dmg || (headForwarded / 1000000) != ((headForwarded - dmg) / 1000000))
                MdInfo(me->GetMap(), "head target hit for %u: Deathwing %u -> %u HP (forwarded so far %u)", dmg, (uint32)me->GetHealth(),
                    me->GetHealth() > dmg ? (uint32)(me->GetHealth() - dmg) : 1u, headForwarded);
            ApplyHeadDamage(dmg);
            if (!me->isAlive() || phase != 2)
                return;
        }

        ShowHeadHealth(headProxyGuid);              // v31: the bar of the head follows Deathwing's real health
        ShowHeadHealth(headClawGuid);
        headLastHp = me->GetHealth();
        if (hit)
        {
            headIdleMs = 0;
            headFailAcc = 0;
            headFailAnnounced = false;
            return;
        }
        headIdleMs += dt;

        // v26: no safety net any more - the head only dies when the raid kills it
    }

    // v16: the head stays where it lies (it is a flying NPC without movement, so this only fires if something pushed it away)
    void HoldHead()
    {
        if (me->GetDistance(headX, headY, headZ) > 0.5f)
        {
            MdInfo(me->GetMap(), "head drifted to %.1f %.1f %.1f - put back to %.1f %.1f %.1f", me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), headX, headY, headZ);
            me->NearTeleportTo(headX, headY, headZ, headO);
        }
    }

    // v9: one line every ~14 s while phase 2 runs: what a log needs to find out why a try failed
    void LogPhase2Diag()
    {
        uint32 raiders = 0, alive = 0;
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            if (Player* p = itr->getSource())
                if (IsValidRaider(p))
                {
                    ++raiders;
                    if (p->isAlive())
                        ++alive;
                }
        std::list<Creature*> fr, te, cb;
        GetCreatureListWithEntryInGrid(fr, me, MD_E_FRAGMENT, 300.0f);
        GetCreatureListWithEntryInGrid(te, me, MD_E_TERROR, 300.0f);
        GetCreatureListWithEntryInGrid(cb, me, NPC_CONGEALING_BLOOD, 300.0f);
        uint32 nf = 0, nt = 0, nc = 0;
        for (std::list<Creature*>::iterator i = fr.begin(); i != fr.end(); ++i) if ((*i)->isAlive()) ++nf;
        for (std::list<Creature*>::iterator i = te.begin(); i != te.end(); ++i) if ((*i)->isAlive()) ++nt;
        for (std::list<Creature*>::iterator i = cb.begin(); i != cb.end(); ++i) if ((*i)->isAlive()) ++nc;
        {
            Creature* proxy = Unit::GetCreature(*me, headProxyGuid);
            Map::PlayerList const& pl2 = me->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl2.begin(); itr != pl2.end(); ++itr)
                if (Player* p = itr->getSource())
                    MdInfo(me->GetMap(), "PHASE 2 VISIBILITY: player %u at %.1f %.1f %.1f | head (display %u, pos %.1f %.1f %.1f): distance %.1f HaveAtClient=%d | proxy: %s",
                        (uint32)p->GetGUIDLow(), p->GetPositionX(), p->GetPositionY(), p->GetPositionZ(), (uint32)me->GetDisplayId(), me->GetPositionX(), me->GetPositionY(),
                        me->GetPositionZ(), p->GetDistance(me), p->HaveAtClient(me) ? 1 : 0,
                        proxy ? (p->HaveAtClient(proxy) ? "HaveAtClient=1" : "HaveAtClient=0") : "none");
            if (proxy)
                MdInfo(me->GetMap(), "PHASE 2 TARGET: proxy faction %u, unit_flags 0x%X, alive %d, in combat %d, hostile to the player: %d, hits passed on so far: see 'head target hit' lines",
                    proxy->GetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE), proxy->GetUInt32Value(UNIT_FIELD_FLAGS), proxy->isAlive() ? 1 : 0, proxy->isInCombat() ? 1 : 0,
                    pl2.begin() != pl2.end() && pl2.begin()->getSource() && pl2.begin()->getSource()->IsHostileTo(proxy) ? 1 : 0);
        }
        MdInfo(me->GetMap(), "PHASE 2 TARGET CHAIN: target entry %u (0 = controller itself), forwarded damage %u, idle %u s, head variant #%u/%u", (uint32)headProxyEntry, headForwarded, headIdleMs / 1000,
            (uint32)(headCycleIdx == 0 ? MD_HEAD_VARIANT_COUNT : headCycleIdx), (uint32)MD_HEAD_VARIANT_COUNT);
        MdInfo(me->GetMap(), "PHASE 2 DIAG: Deathwing %.1f%% (%u / %u HP), raiders alive %u/%u, Fragments %u, Terrors %u, Congealing Blood %u, step %u, enrage in %u s",
            me->GetHealthPct(), (uint32)me->GetHealth(), (uint32)me->GetMaxHealth(), alive, raiders, nf, nt, nc, (uint32)CurrentTier(),
            elapsed < T_ENRAGE ? (T_ENRAGE - elapsed) / 1000 : 0);
    }

    uint8 CurrentTier() const
    {
        float pct = me->GetHealthPct();
        if (pct > 15.0f) return 0;
        if (pct > 10.0f) return 1;
        if (pct > 5.0f)  return 2;
        return 3;
    }

    void SpawnAround(uint32 entry, uint8 count, float cx, float cy, float cz, float radius)
    {
        for (uint8 i = 0; i < count; ++i)
        {
            float x = cx + frand(-radius, radius);
            float y = cy + frand(-radius, radius);
            me->SummonCreature(entry, x, y, cz, frand(0.0f, 6.28f), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000);
        }
    }

    void SpawnCongealingWave()
    {
        if (congealTier >= 3)
            return;
        ++congealTier;
        uint8 pt = urand(0, 3);
        MdInfo(me->GetMap(), "CONGEALING BLOOD wave %u/3: %u adds at spawn point %u", (uint32)congealTier, (uint32)CONGEAL_COUNT, (uint32)pt);     // Wowhead: the group appears at one of 4 points on the platform edge
        SpawnAround(NPC_CONGEALING_BLOOD, CONGEAL_COUNT, CongealPoints[pt][0], CongealPoints[pt][1], CongealPoints[pt][2], 4.0f);
        me->MonsterTextEmote("Deathwing's wounds spew Congealing Blood!", 0, true);
    }

    // --- end / wipe ----------------------------------------------------------------------------
    void DespawnFightExtras()
    {
        // the 5 helper units that Thrall's gossip spawns
        static const uint32 extras[5] = { 57694, 57686, 57696, 57695, 56844 };
        for (uint8 i = 0; i < 5; ++i)
        {
            std::list<Creature*> found;
            me->GetCreatureListWithEntryInGrid(found, extras[i], 1000.0f);
            for (std::list<Creature*>::iterator itr = found.begin(); itr != found.end(); ++itr)
                (*itr)->DespawnOrUnsummon();
        }
    }

    void Wipe(const char* reason = "unspecified")
    {
        MdError(me->GetMap(), "WIPE: %s (elapsed %u s, phase %u, platforms done: %u/%u/%u/%u)", reason, elapsed / 1000, (uint32)phase,
            (uint32)platDone[0], (uint32)platDone[1], (uint32)platDone[2], (uint32)platDone[3]);
        events.Reset();
        if (Creature* px = headProxyGuid ? Unit::GetCreature(*me, headProxyGuid) : NULL)
            px->DespawnOrUnsummon();
        headProxyGuid = 0;
        DespawnHeadVisual();
        summons.DespawnAll();
        RemoveAllPresences();
        ResetLimbs();
        DespawnFightExtras();
        DespawnTempLimbs();
        DespawnTableau();

        instance->SetBossState(DATA_PORTALS_ON_OFF, DONE);
        SetPortals(false);                      // v42: hidden again
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->SetBossState(BOSS_DEATHWING, FAIL);

        if (Creature* thrall = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL)))
            thrall->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

        started = false;
        phase = 0;
        me->DespawnOrUnsummon(1000);
    }

    void KilledUnit(Unit* victim)
    {
        if (victim && victim->GetTypeId() == TYPEID_PLAYER)
            Talk(1);
    }

    void JustDied(Unit* /*killer*/)
    {
        MdInfo(me->GetMap(), "=== VICTORY === Deathwing died after %u s (mode %s), chest + achievements + lockout saved", elapsed / 1000, MdModeName(me->GetMap()));
        DespawnTempLimbs();
        TableauDeath();                         // v41: the head shows look #21 (dead), the wings the same aura
        if (Creature* px = Unit::GetCreature(*me, headProxyGuid))
            px->DespawnOrUnsummon();
        DespawnHeadVisual();
        events.Reset();
        phase = 0;
        RemoveAllPresences();
        MdStripAspectAuras(me);                 // v42: the Aspect NPCs would put their presences back on the raid
        if (Creature* cleaner = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL)))
            cleaner->m_Events.AddEvent(new MdAspectCleanupEvent(cleaner, 25), cleaner->m_Events.CalculateTime(1000));     // 25 x every second
#if MD_END_MOVIE
        {
            Creature* mv = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL));
            if (mv)
                mv->m_Events.AddEvent(new MdMovieEvent(mv), mv->m_Events.CalculateTime(MD_END_MOVIE_DELAY_MS));
            else
                MdPlayEndMovie(me->GetMap());
            MdInfo(me->GetMap(), "END MOVIE %u is sent in %u ms (%s)", (uint32)MD_END_MOVIE_ID, (uint32)MD_END_MOVIE_DELAY_MS, mv ? "through Thrall" : "at once, Thrall not found");
        }
#endif
        instance->SetBossState(DATA_PORTALS_ON_OFF, DONE);
        SetPortals(false);                      // v42: hidden again
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        DespawnFightExtras();

        // v9: the chest is owned by THRALL (stays in the world), not by this controller: everything a creature summons is bound to that creature and the
        // controller despawns right after the kill (the same reason the Spine chest was missing). Every step is logged.
        {
            uint32 chestEntry = RAID_MODE(GO_DEATHWING_LOOT_10N, GO_DEATHWING_LOOT_25N, GO_DEATHWING_LOOT_10H, GO_DEATHWING_LOOT_25H);
            Creature* chestThrall = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL));
            WorldObject* chestOwner = chestThrall ? (WorldObject*)chestThrall : (WorldObject*)me;
            GameObject* chest = chestOwner->SummonGameObject(chestEntry, ChestPos[0], ChestPos[1], ChestPos[2], ChestPos[3],
                ChestPos[4], ChestPos[5], ChestPos[6], ChestPos[7], 320000);
            if (chest)
                MdInfo(me->GetMap(), "VICTORY: chest gameobject %u summoned at %.1f %.1f %.1f (owner %s)", chestEntry, ChestPos[0], ChestPos[1], ChestPos[2],
                    chestThrall ? "Thrall" : "controller (Thrall not found)");
            else
                MdError(me->GetMap(), "VICTORY: the chest gameobject %u could NOT be summoned (is it in gameobject_template?)", chestEntry);
            MdAnnounce(me->GetMap(), "Deathwing is destroyed! The Greater Cache of the Aspects waits for you near Thrall.");
        }

        if (Creature* thrall = Unit::GetCreature(*me, instance->GetData64(NPC_MAELSTROM_TRALL)))
            thrall->AI()->Talk(3);

        instance->DoCompleteAchievement(6177);              // Destroyer's End
        if (me->GetMap()->IsHeroic())
            instance->DoCompleteAchievement(6116);          // Heroic: Madness of Deathwing

        instance->SetBossState(BOSS_DEATHWING, DONE);       // explicit kill + save (lockout)
        instance->SaveToDB();
        _JustDied();                                        // summons despawn
        me->DespawnOrUnsummon(5000);
    }

    void DoAction(const int32 /*action*/) { }

    void UpdateAI(const uint32 diff)
    {
        if (!me->isAlive())
            return;

        events.Update(diff);
        if (started)
            elapsed += diff;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_WINDS:
                    if (phase == 1)
                    {
                        CarryingWinds();
                        events.ScheduleEvent(EV_WINDS, 500);
                    }
                    break;
                case EV_WAVE_PAIR:
                    SpawnWavePair();
                    break;
                case EV_EDGE:
                    EdgeJumps(MD_EDGE_POLL_MS);
                    events.ScheduleEvent(EV_EDGE, MD_EDGE_POLL_MS);
                    break;
                case EV_START:
                    if (!started)
                        StartEncounter();
                    break;
                case EV_CHECK:
                    if (!started)
                        break;
                    {
                        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
                            if (Player* p = itr->getSource())
                                if (!p->isAlive() && !p->isGameMaster() && deadLogged.insert((uint32)p->GetGUIDLow()).second)
                                    MdError(me->GetMap(), "PLAYER DIED guid %u (max HP %u) at %u s, phase %u, platform %s - the cause is in the lines above",
                                        (uint32)p->GetGUIDLow(), p->GetMaxHealth(), elapsed / 1000, (uint32)phase, MdPlatName(curPlat));
                    }
                    if (phase == 2)
                        HoldHead();
                    if (phase == 2 && (++p2Tick % 7) == 0)
                        LogPhase2Diag();
                    if (!AnyRaiderAlive(me->GetMap()))
                    {
                        Wipe("no living non-GM player left (GM players are ignored by the fight)");
                        return;
                    }
                    events.ScheduleEvent(EV_CHECK, 2000);
                    break;
                case EV_ENRAGE:
                    MdError(me->GetMap(), "15 MINUTE ENRAGE reached (phase %u)", (uint32)phase);
                    // 15 min hard enrage: one last Cataclysm that cannot be interrupted by a limb
                    me->MonsterTextEmote("Deathwing's madness consumes everything!", 0, true);
                    me->CastSpell(me, SPELL_CATACLYSM, true);
                    break;
                case EV_PRESENCE:
                    RefreshPresences();
                    events.ScheduleEvent(EV_PRESENCE, 1000);
                    break;

                // ---- phase 1 ----
                case EV_ASSAULT:
                case EV_NEXT_STAGE:
                    BeginStage();
                    break;
                case EV_RESPAWN_ADDS:
                    RespawnPlatformAdds();
                    if (stageActive && phase == 1)
                        events.ScheduleEvent(EV_RESPAWN_ADDS, T_RESPAWN_ADDS);
                    break;
                case EV_STAGE_CHECK:
                    CheckStage();
                    if (stageActive)
                        events.ScheduleEvent(EV_STAGE_CHECK, 1000);
                    break;
                case EV_ACTIVATE_LIMB:
                    if (Creature* limb = GetLimb(curPlat))
                        if (limb->AI())
                            limb->AI()->DoAction(ACTION_LIMB_ACTIVATE);
                    break;
                case EV_MUTATED:
                    break;      // v6: the Mutated Corruption is summoned together with the limb in BeginStage
                case EV_PARASITE_1:
                case EV_PARASITE_2:
                    CastParasite();
                    break;
                case EV_BOLT:
                    LaunchBolt();
                    events.ScheduleEvent(EV_BOLT, T_BOLT_REPEAT);
                    break;
                case EV_CATACLYSM:
                    StartCataclysm();
                    break;
                case EV_PHASE2:
                    StartPhaseTwo();
                    return;

                // ---- phase 2 ----
                case EV_P2_ENGAGE:
                    events.CancelEvent(EV_P2_CLAMP);
                    EngagePhaseTwo();
                    break;
                case EV_P2_CLAMP:
                {
                    uint32 cap = me->CountPctFromMaxHealth(20);
                    if (me->GetHealth() > cap)
                        me->SetHealth(cap);
                    events.ScheduleEvent(EV_P2_CLAMP, 400);
                    break;
                }
                case EV_P2_SYNC:
                    SyncHeadTarget(MD_P2_SYNC_MS);
                    if (phase == 2 && me->isAlive())
                        events.ScheduleEvent(EV_P2_SYNC, MD_P2_SYNC_MS);
                    break;
                case EV_CORRUPTED_BLOOD:
                {
                    uint8 tier = CurrentTier();
                    if (tier != loggedTier)
                    {
                        loggedTier = tier;
                        MdInfo(me->GetMap(), "Deathwing at %.1f%% -> Corrupted Blood step %u (15/10/5 %% steps)", me->GetHealthPct(), (uint32)tier);
                    }
                    // Wowhead / Icy Veins: Corrupted Blood pulses fire damage on the whole raid every 2 s and "increases greatly for every 5% health Deathwing loses"
                    // 20-15 % x1.0 | 15-10 % x1.6 | 10-5 % x2.5 | 5-2.5 % x3.8 | below x5.5  (the burn phase: keep him at ~11 % while the adds are handled)
                    static const float cbStep[5] = { 1.0f, 1.6f, 2.5f, 3.8f, 5.5f };
                    float hpPct = me->GetHealthPct();
                    float lost = hpPct < 20.0f ? (20.0f - hpPct) : 0.0f;
                    uint32 si = uint32(lost / 5.0f);
                    if (si > 4)
                        si = 4;
                    float mult = cbStep[si];
                    if (IsAspectActive(PLAT_ALEXSTRASZA))
                        mult *= 0.8f;       // v15: Wowhead: Alexstrasza's CAUTERIZE reduces the damage of Corrupted Blood (while she is active)
                    DamageRaid(me, uint32(MD_CORRUPTED_BASE(me) * mult), SPELL_SCHOOL_MASK_FIRE);

                    // Icy Veins: if Deathwing is HEALED above a step (Congealing Blood reached him) the wave of that step comes again when he drops below it
                    if (tier < congealTier)
                    {
                        MdInfo(me->GetMap(), "Deathwing was healed above a Congealing Blood step (%.1f%%): wave %u will come again", hpPct, (uint32)congealTier);
                        congealTier = tier;
                    }
                    if (me->GetMap()->IsHeroic() && tier > congealTier)
                        SpawnCongealingWave();
                    events.ScheduleEvent(EV_CORRUPTED_BLOOD, T_CORRUPTED_TICK);
                    break;
                }
                case EV_CONGEAL_TIMEOUT:
                    break;      // no longer used
                case EV_P2_HEAD_LIE:
                    HeadLie();
                    break;
                case EV_P2_CYCLE:
                    CycleHeadVariant();
                    break;
                case EV_P2_JAW:
                    CycleJaw();
                    break;
                case EV_TABLEAU_HOLD:
                    HoldTableau();
                    break;
                case EV_P2_BLOODS:
                    SpawnRushBloods();
                    events.ScheduleEvent(EV_P2_BLOODS, T_P2_BLOODS_INTERVAL);
                    break;
                case EV_FRAGMENTS:
                {
                    uint32 nfr = urand(MD_P2_FRAGMENTS_MIN, MD_P2_FRAGMENTS_MAX);
                    MdInfo(me->GetMap(), "Elementium FRAGMENTS spawn: %u (Deathwing %.1f%%)", nfr, me->GetHealthPct());
                    me->MonsterTextEmote("Elementium Fragments tear loose from Deathwing - kill them before Shrapnel hits the raid!", 0, true);
                    SpawnAround(MD_E_FRAGMENT, (uint8)nfr,
                        Platforms[PLAT_YSERA].x, Platforms[PLAT_YSERA].y, Platforms[PLAT_YSERA].z, 16.0f);
                    events.ScheduleEvent(EV_FRAGMENTS, T_P2_ADDS_INTERVAL);
                    break;
                }
                case EV_TERRORS:
                    MdInfo(me->GetMap(), "Elementium TERRORS spawn: 2 (Deathwing %.1f%%)", me->GetHealthPct());
                    me->MonsterTextEmote("Two Elementium Terrors crawl out of Deathwing's wounds - tank them, Tetanus stacks fast!", 0, true);
                    SpawnAround(MD_E_TERROR, 2,
                        Platforms[PLAT_YSERA].x, Platforms[PLAT_YSERA].y, Platforms[PLAT_YSERA].z, 6.0f);
                    events.ScheduleEvent(EV_TERRORS, T_P2_ADDS_INTERVAL);
                    break;
                default:
                    break;
            }
        }
    }
};

class boss_deathwing : public CreatureScript
{
public:
    boss_deathwing() : CreatureScript("boss_deathwing") { }

    CreatureAI* GetAI(Creature* creature) const
    {
        return new boss_deathwingAI(creature);
    }
};

static boss_deathwingAI* GetMdAI(Creature* me)
{
    if (InstanceScript* instance = me->GetInstanceScript())
        if (Creature* boss = Unit::GetCreature(*me, instance->GetData64(NPC_DEATHWING_1)))
            return CAST_AI(boss_deathwingAI, boss->AI());
    return NULL;
}

// ---------------------------------------------------------------------------------------------
// Base class of the adds: Time Zone attack-speed slow
// ---------------------------------------------------------------------------------------------
struct MdAddAI : public ScriptedAI
{
    MdAddAI(Creature* creature) : ScriptedAI(creature), slowed(false), tzTimer(1000), origAttack(0) { }

    bool slowed;
    uint32 tzTimer;
    uint32 origAttack;      // v15: swing time before Time Zone

    // v15: Time Zone = -50% attack speed = the swing time DOUBLES. The old call ApplyAttackTimePercentMod(BASE_ATTACK, 100.0f, true) is the HASTE branch of the core
    // (+100% haste) and made enemies in the zone attack twice as FAST. The swing time is now set directly and restored when the enemy leaves the zone.
    void SetSlow(bool on)
    {
        if (on == slowed)
            return;
        if (on)
        {
            origAttack = me->GetAttackTime(BASE_ATTACK);
            if (origAttack)
                me->SetAttackTime(BASE_ATTACK, origAttack * 2);
        }
        else if (origAttack)
        {
            me->SetAttackTime(BASE_ATTACK, origAttack);
            origAttack = 0;
        }
        slowed = on;
    }

    void UpdateTimeZone(const uint32 diff)
    {
        if (tzTimer > diff)
        {
            tzTimer -= diff;
            return;
        }
        tzTimer = 1000;

        boss_deathwingAI* ai = GetMdAI(me);
        bool inZone = ai && ai->IsInTimeZone(me);
        if (inZone != slowed)
        {
            SetSlow(inZone);
            MdInfo(me->GetMap(), "Time Zone: entry %u %s (swing time %u ms)", me->GetEntry(), inZone ? "is SLOWED (-50% attack speed)" : "left the zone, speed restored", me->GetAttackTime(BASE_ATTACK));
        }
    }

    void Reset()
    {
        SetSlow(false);
        slowed = false;
        tzTimer = 1000;
    }
};

// ---------------------------------------------------------------------------------------------
// Limb tentacles (56167, 56846 arms - 56168, 57972 wings)
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_limbAI : public ScriptedAI
{
    npc_ds_md_limbAI(Creature* creature) : ScriptedAI(creature)
    {
        engaged = exposed = stage70 = stage40 = stage75 = stage50 = stage25 = false;
        burnTicks = 0;
        emergeStep = MD_LIMB_EMERGE_STEPS;
        emergeAcc = 0;
        emergeBase = 1.0f;
        limbVar = 0;
        limbVarClock = -1;
        limbSpellDone = limbKitDone = true;
        limbCurAura = 0;
        limbTestAcc = 0;
    }

    uint32 emergeStep;      // v30: growth step (== MD_LIMB_EMERGE_STEPS: finished)
    uint32 emergeAcc;
    float emergeBase;       // full scale of the limb
    uint32 limbVar;         // v31: running variant of g_LimbVariants
    int32 limbVarClock;     // v31: ms since the variant started (-1 = none)
    bool limbSpellDone;
    bool limbKitDone;
    uint32 limbCurAura;     // v31: aura of the running variant
    uint32 limbTestAcc;     // v31: ms until the next variant

    // v31: plays variant 'idx' on this limb and reports it
    void ApplyLimbVariant(uint32 idx)
    {
#if MD_LIMB_EMERGE
        const MdLimbVariant& v = g_LimbVariants[idx];
        if (limbCurAura)
            me->RemoveAurasDueToSpell(limbCurAura);
        limbCurAura = 0;
        limbVar = idx;
        limbVarClock = 0;
        limbSpellDone = (v.spell == 0);
        limbKitDone = (v.kitAfter == 0);
        limbTestAcc = 0;
        if (v.grow)
        {
            emergeStep = 0;
            emergeAcc = 0;
            me->SetObjectScale(emergeBase * MD_LIMB_EMERGE_START);
        }
        else
        {
            emergeStep = MD_LIMB_EMERGE_STEPS;
            me->SetObjectScale(emergeBase);
        }
#if MD_LIMB_USE_VISUALKIT
        if (v.kitBefore)
            me->SendPlaySpellVisualKit(v.kitBefore, 0);
#endif
        const char* auraState = "-";
        if (v.aura)
        {
            if (sSpellMgr->GetSpellInfo(v.aura))
            {
                me->AddAura(v.aura, me);
                limbCurAura = v.aura;
                auraState = me->HasAura(v.aura) ? "YES (aura is on the limb)" : "NO (spell exists but no aura came up)";
            }
            else
                auraState = "spell NOT in your Spell.dbc";
        }
        MdInfo(me->GetMap(), "LIMB-TEST #%u/%u '%s' on limb entry %u: kit %u, spell %u, kit %u, grow %d, aura %u -> %s", idx + 1, (uint32)MD_LIMB_VARIANT_COUNT, v.name, me->GetEntry(),
            v.kitBefore, v.spell, v.kitAfter, v.grow ? 1 : 0, v.aura, auraState);
        char buf[200];
        snprintf(buf, sizeof(buf), "[LIMB TEST %u/%u] %s  -  if this looks right, tell me the number %u", idx + 1, (uint32)MD_LIMB_VARIANT_COUNT, v.name, idx + 1);
        buf[sizeof(buf) - 1] = '\0';
        MdAnnounce(me->GetMap(), buf);
#endif
    }

    EventMap events;
    bool engaged;
    bool exposed;
    bool stage70;
    bool stage40;
    bool stage75;       // v43
    bool stage50;       // v43
    bool stage25;       // v43
    uint32 burnTicks;

    void Seal()
    {
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC);
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    // v6: the limb is summoned on its platform -> make sure it is visible and has a sane size
    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_LIMB);
        bool isArm = (me->GetEntry() == NPC_ARM_TENTACLE_1 || me->GetEntry() == NPC_ARM_TENTACLE_2);
#if MD_LIMB_OVERRIDE_DISPLAY
        me->SetDisplayId(!isArm ? MD_LIMB_DISPLAY_WING : (me->GetEntry() == NPC_ARM_TENTACLE_2 ? MD_LIMB_DISPLAY_ARM_2 : MD_LIMB_DISPLAY_ARM_1));
        me->SetObjectScale(MD_LIMB_SCALE);
#else
        (void)isArm;
#endif
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        me->SetVisible(true);
#if MD_LIMB_EMERGE
        // v31: the limb appears with the next variant of the test list (or the one you picked)
        emergeBase = me->GetFloatValue(OBJECT_FIELD_SCALE_X);
        if (MD_LIMB_FIXED_VARIANT >= 0 && (uint32)MD_LIMB_FIXED_VARIANT < MD_LIMB_VARIANT_COUNT)
            ApplyLimbVariant((uint32)MD_LIMB_FIXED_VARIANT);
        else
            ApplyLimbVariant(g_LimbNextVariant++ % MD_LIMB_VARIANT_COUNT);
#endif
        MdInfo(me->GetMap(), "limb entry %u spawned: displayId %u, scale %.2f, unit_flags 0x%X, pos %.1f %.1f %.1f", me->GetEntry(), me->GetDisplayId(),
            me->GetFloatValue(OBJECT_FIELD_SCALE_X), me->GetUInt32Value(UNIT_FIELD_FLAGS), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
    }

    void Reset()
    {
        events.Reset();
        engaged = exposed = stage70 = stage40 = stage75 = stage50 = stage25 = false;
        Seal();
        me->SetHealth(me->GetMaxHealth());
    }

    void DoAction(const int32 action)
    {
        switch (action)
        {
            case ACTION_LIMB_ACTIVATE:
                if (!me->isAlive() || engaged)
                    return;
                engaged = true;
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC);
                me->SetInCombatWithZone();
                MdInfo(me->GetMap(), "limb entry %u ACTIVE (HP %u): Burning Blood + Hemorrhage running", me->GetEntry(), me->GetMaxHealth());
                events.ScheduleEvent(EV_BURNING_BLOOD, T_BURN_TICK);
#if MD_HEMORRHAGE_ENABLED
                events.ScheduleEvent(EV_HEMORRHAGE, T_HEMORRHAGE);
#endif
                break;
            case ACTION_LIMB_EXPOSE:
                exposed = true;
                break;
            case ACTION_LIMB_RESET:
                Reset();
                break;
        }
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage)
    {
        if (!engaged)
        {
            damage = 0;
            return;
        }

        if (exposed)
            damage *= 2;                // Expose Weakness: +100% damage taken

        uint32 hp = me->GetHealth();
        uint32 after = hp > damage ? hp - damage : 0;
        float pct = after * 100.0f / me->GetMaxHealth();

#if MD_WAVES
        // v43: 75 % = first Elementium Bolt, 50 % = wave 2 of the Mutated Corruption + orbs, 25 % = second Elementium Bolt (the controller does the work)
        if (after && !stage75 && pct <= 75.0f)
        {
            stage75 = true;
            if (boss_deathwingAI* b75 = GetMdAI(me))
                b75->OnLimbHp(75);
        }
        if (after && !stage50 && pct <= 50.0f)
        {
            stage50 = true;
            if (boss_deathwingAI* b50 = GetMdAI(me))
                b50->OnLimbHp(50);
        }
        if (after && !stage25 && pct <= 25.0f)
        {
            stage25 = true;
            if (boss_deathwingAI* b25 = GetMdAI(me))
                b25->OnLimbHp(25);
        }
#endif
        if (after && !stage70 && pct <= 70.0f)
        {
            stage70 = true;
            MdInfo(me->GetMap(), "limb entry %u at 70%% HP (Blistering Tentacles are removed from this script)", me->GetEntry());
        }
        if (after && !stage40 && pct <= 40.0f)
        {
            stage40 = true;
            MdInfo(me->GetMap(), "limb entry %u at 40%% HP (Blistering Tentacles are removed from this script)", me->GetEntry());
        }
    }

    void SpawnRegenerativeBlood()
    {
        boss_deathwingAI* boss = GetMdAI(me);
        if (!boss)
            return;
        MdInfo(me->GetMap(), "HEMORRHAGE: 6 Regenerative Bloods spawn at the limb");
        for (uint8 i = 0; i < 6; ++i)
            boss->me->SummonCreature(MD_E_BLOOD,
                me->GetPositionX() + frand(-5.0f, 5.0f), me->GetPositionY() + frand(-5.0f, 5.0f), me->GetPositionZ(),
                0.0f, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 15000);
    }

    void JustDied(Unit* /*killer*/)
    {
        engaged = false;
        events.Reset();
        MdInfo(me->GetMap(), "limb entry %u killed", me->GetEntry());
        if (boss_deathwingAI* boss = GetMdAI(me))
            boss->OnLimbDied(me->GetGUID());
    }

    void UpdateAI(const uint32 diff)
    {
#if MD_LIMB_EMERGE
        if (me->isAlive())
        {
            // growth (only the 'grow' variants)
            if (emergeStep < MD_LIMB_EMERGE_STEPS)
            {
                emergeAcc += diff;
                if (emergeAcc >= MD_LIMB_EMERGE_STEP_MS)
                {
                    emergeAcc -= MD_LIMB_EMERGE_STEP_MS;
                    ++emergeStep;
                    me->SetObjectScale(emergeBase * (MD_LIMB_EMERGE_START + (1.0f - MD_LIMB_EMERGE_START) * float(emergeStep) / float(MD_LIMB_EMERGE_STEPS)));
                }
            }
            // retail timing: spell after 100 ms, closing visual kit after 600 ms
            if (limbVarClock >= 0)
            {
                limbVarClock += diff;
                const MdLimbVariant& v = g_LimbVariants[limbVar];
                if (!limbSpellDone && limbVarClock >= 100)
                {
                    limbSpellDone = true;
                    if (sSpellMgr->GetSpellInfo(v.spell))
                        me->CastSpell(me, v.spell, true);
                    else
                        MdError(me->GetMap(), "LIMB-TEST: spell %u is NOT in your Spell.dbc", v.spell);
                }
                if (!limbKitDone && limbVarClock >= 600)
                {
                    limbKitDone = true;
#if MD_LIMB_USE_VISUALKIT
                    me->SendPlaySpellVisualKit(v.kitAfter, 0);
#endif
                }
            }
            // test mode: next variant on the same limb
            if (MD_LIMB_FIXED_VARIANT < 0)
            {
                limbTestAcc += diff;
                if (limbTestAcc >= MD_LIMB_TEST_MS)
                    ApplyLimbVariant(g_LimbNextVariant++ % MD_LIMB_VARIANT_COUNT);
            }
        }
#endif
        if (!engaged || !me->isAlive())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_BURNING_BLOOD:
                {
                    // raid-wide fire tick every 2 s, stronger the lower the limb
                    float missing = 1.0f - float(me->GetHealth()) / float(me->GetMaxHealth());
                    uint32 burn = uint32(MD_BURN_BASE(me) * (1.0f + 3.0f * missing));
                    if ((burnTicks++ % 5) == 0)
                        MdInfo(me->GetMap(), "Burning Blood tick %u raid-wide (limb at %.0f%% HP)", MdDmg(burn), (1.0f - missing) * 100.0f);
                    DamageRaid(me, burn, SPELL_SCHOOL_MASK_FIRE);
                    events.ScheduleEvent(EV_BURNING_BLOOD, T_BURN_TICK);
                    break;
                }
                case EV_HEMORRHAGE:
                    SpawnRegenerativeBlood();
                    events.ScheduleEvent(EV_HEMORRHAGE, T_HEMORRHAGE_REPEAT);
                    break;
            }
        }
    }
};

class npc_ds_md_limb : public CreatureScript
{
public:
    npc_ds_md_limb() : CreatureScript("npc_ds_md_limb") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_limbAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Mutated Corruption (56471): Crush + Impale, must be tanked at the back of the platform
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_mutated_corruptionAI : public MdAddAI
{
    npc_ds_md_mutated_corruptionAI(Creature* creature) : MdAddAI(creature), aspectTimer(10000), aspectHits(0) { }

    EventMap events;
    uint32 aspectTimer;     // untanked: it attacks the Aspect every 10 s
    uint8 aspectHits;       // 4 hits = the Aspect dies = wipe (Wowhead)

    void Reset()
    {
        MdAddAI::Reset();
        events.Reset();
        SetCombatMovement(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_MUTATED);
        MdInfo(me->GetMap(), "Mutated Corruption AI npc_ds_md_mutated_corruption IS attached (entry %u)", me->GetEntry());
        me->SetInCombatWithZone();
    }

    void EnterCombat(Unit* /*who*/)
    {
        MdInfo(me->GetMap(), "Mutated Corruption in combat: Crush every 12 s, Impale every 35 s");
        events.ScheduleEvent(EV_CRUSH, 8000);
        events.ScheduleEvent(EV_IMPALE, 14000);
    }

    void UpdateAI(const uint32 diff)
    {
        // nobody in melee range: the Corruption turns on the Dragon Aspect, 4 casts kill it and the raid wipes
        if (me->isInCombat())
        {
            Unit* v = me->GetVictim();
            if (v && me->IsWithinMeleeRange(v))
            {
                aspectTimer = 10000;
            }
            else if (aspectTimer <= diff)
            {
                aspectTimer = 10000;
                ++aspectHits;
                char buf[160];
                snprintf(buf, sizeof(buf), "The Mutated Corruption attacks the Dragon Aspect (%u/4)! Get someone in melee range!", (uint32)aspectHits);
                buf[sizeof(buf) - 1] = '\0';
                MdError(me->GetMap(), "no raider in melee range of the Mutated Corruption: Aspect attacked %u/4", (uint32)aspectHits);
                if (aspectHits >= 4)
                {
#if MD_TEST_NO_ASPECT_WIPE
                    aspectHits = 3;
                    MdError(me->GetMap(), "Aspect would die now -> WIPE (disabled by MD_TEST_NO_ASPECT_WIPE)");
#else
                    me->MonsterTextEmote("The Mutated Corruption kills the Dragon Aspect!", 0, true);
                    MdError(me->GetMap(), "the Mutated Corruption KILLED the Dragon Aspect -> raid wipe");
                    DamageRaid(me, 2000000000u, SPELL_SCHOOL_MASK_SHADOW);
                    return;
#endif
                }
                me->MonsterTextEmote(buf, 0, true);
            }
            else
                aspectTimer -= diff;
        }

        if (!UpdateVictim())
            return;

        UpdateTimeZone(diff);
        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_CRUSH:
                    if (Unit* target = SelectTarget(SELECT_TARGET_RANDOM, 0, 100.0f, true))
                    {
                        int32 bp = MdDmgI(130000);      // Wowhead: 130000 physical in a cone/line
                        me->CastCustomSpell(target, SPELL_CRUSH, &bp, NULL, NULL, false);
                        MdInfo(me->GetMap(), "Mutated Corruption CRUSH %u on player guid %u (target HP %u/%u)", (uint32)bp, (uint32)target->GetGUIDLow(), target->GetHealth(), target->GetMaxHealth());
                    }
                    events.ScheduleEvent(EV_CRUSH, 12000);
                    break;
                case EV_IMPALE:
                {
                    // Wowhead: hits its target, or the NEAREST players if the aggro target is out of range
                    Unit* tankVictim = me->GetVictim();
                    Unit* impTarget = NULL;
                    if (tankVictim && me->IsWithinMeleeRange(tankVictim))
                        impTarget = tankVictim;
                    else
                        impTarget = SelectTarget(SELECT_TARGET_NEAREST, 0, 100.0f, true);
                    if (impTarget)
                    {
                        int32 bp = MdDmgI(1200000);     // Wowhead: 1200000 physical
                        me->CastCustomSpell(impTarget, SPELL_IMPALE, &bp, NULL, NULL, false);
                        MdInfo(me->GetMap(), "Mutated Corruption casts IMPALE for %u on player guid %u (target HP %u/%u)", (uint32)bp, (uint32)impTarget->GetGUIDLow(), impTarget->GetHealth(), impTarget->GetMaxHealth());
                    }
                    events.ScheduleEvent(EV_IMPALE, 35000);
                    break;
                }
            }
        }

        DoMeleeAttackIfReady();
    }
};

class npc_ds_md_mutated_corruption : public CreatureScript
{
public:
    npc_ds_md_mutated_corruption() : CreatureScript("npc_ds_md_mutated_corruption") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_mutated_corruptionAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Regenerative Blood (56263): +10 energy/s, heals to full at 100, Degenerative Bite on its victim
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_regenerative_bloodAI : public MdAddAI
{
    npc_ds_md_regenerative_bloodAI(Creature* creature) : MdAddAI(creature), energy(0), rush(false), rushTimer(500), rushTicks(0) { }

    EventMap events;
    uint8 energy;
    bool rush;              // v23: phase 2 blood: runs to the head and heals it instead of biting players
    uint32 rushTimer;
    uint32 rushTicks;

    void Reset()
    {
        MdAddAI::Reset();
        events.Reset();
        energy = 0;
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_BLOOD);
        boss_deathwingAI* ai = GetMdAI(me);
        if (ai && ai->spawnRushBlood)
        {
            rush = true;
            me->SetReactState(REACT_PASSIVE);
            me->SetSpeed(MOVE_RUN, MD_P2_BLOOD_RUN_RATE, true);
            events.ScheduleEvent(EV_REGEN_ENERGY, 1000);        // still heals itself to full every 10 s: kill it fast
            return;
        }
        me->SetInCombatWithZone();
    }

    void EnterCombat(Unit* /*who*/)
    {
        if (rush)
            return;
        events.ScheduleEvent(EV_REGEN_ENERGY, 1000);
        events.ScheduleEvent(EV_BITE, 1500);
    }

    // phase 2: run to the head; arriving = Deathwing is healed
    void UpdateRush(const uint32 diff)
    {
        UpdateTimeZone(diff);
        events.Update(diff);
        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EV_REGEN_ENERGY)
            {
                energy += 10;
                if (energy >= 100)
                {
                    energy = 0;
                    me->SetHealth(me->GetMaxHealth());
                }
                events.ScheduleEvent(EV_REGEN_ENERGY, 1000);
            }
        }
        if (rushTimer > diff)
        {
            rushTimer -= diff;
            return;
        }
        rushTimer = 500;

        Creature* boss = NULL;
        if (InstanceScript* instance = me->GetInstanceScript())
            boss = Unit::GetCreature(*me, instance->GetData64(NPC_DEATHWING_1));
        boss_deathwingAI* ai = GetMdAI(me);
        if (!boss || !boss->isAlive() || !ai || ai->GetPhase() != 2)
        {
            me->DespawnOrUnsummon();
            return;
        }
        float hx = ai->headX, hy = ai->headY, hz = ai->headZ;
        if (me->GetDistance2d(hx, hy) <= MD_P2_BLOOD_REACH)
        {
            uint32 heal = uint32((uint64(boss->GetMaxHealth()) * MD_P2_BLOOD_HEAL_PERMILLE) / 1000);
            boss->SetHealth(std::min(boss->GetMaxHealth(), boss->GetHealth() + heal));
            MdInfo(me->GetMap(), "Regenerative Blood reached the head: Deathwing healed by %u (now %.1f%%)", heal, boss->GetHealthPct());
            me->DespawnOrUnsummon();
            return;
        }
        if ((rushTicks++ % 2) == 0)
            me->GetMotionMaster()->MovePoint(1, hx, hy, hz);
    }

    void UpdateAI(const uint32 diff)
    {
        if (rush)
        {
            UpdateRush(diff);
            return;
        }
        if (!UpdateVictim())
            return;

        UpdateTimeZone(diff);
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_REGEN_ENERGY:
                    energy += 10;
                    if (energy >= 100)
                    {
                        energy = 0;
                        me->SetHealth(me->GetMaxHealth());
                    }
                    events.ScheduleEvent(EV_REGEN_ENERGY, 1000);
                    break;
                case EV_BITE:
                    // melee attacks cause Degenerative Bite -> once per swing; the swing time includes the Time Zone slow
                    if (me->GetVictim() && me->IsWithinMeleeRange(me->GetVictim()))
                    {
                        int32 bp = MdDmgI(urand(2340, 2460));       // Wowhead: 2340-2460 shadow / s for 10 s, stacks
                        me->CastCustomSpell(me->GetVictim(), SPELL_DEGENERATIVE_BITE, &bp, NULL, NULL, true);
                    }
                    events.ScheduleEvent(EV_BITE, me->GetAttackTime(BASE_ATTACK));
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }
};

class npc_ds_md_regenerative_blood : public CreatureScript
{
public:
    npc_ds_md_regenerative_blood() : CreatureScript("npc_ds_md_regenerative_blood") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_regenerative_bloodAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Elementium Bolt (56262): flies to a marked spot of the platform, Elementium Blast on landing and
// every 5.2 s until it is destroyed. Damage falls off with the distance to the impact point.
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_elementium_boltAI : public ScriptedAI
{
    npc_ds_md_elementium_boltAI(Creature* creature) : ScriptedAI(creature)
    {
        landed = false;
        slowed = false;
        blastTimer = 0;
        tzTimer = 500;
        destX = destY = destZ = 0.0f;
        baseRate = 1.0f;
    }

    bool landed;
    bool slowed;
    uint32 blastTimer;
    uint32 tzTimer;
    float destX, destY, destZ;
    float baseRate;

    void Reset()
    {
        landed = false;
        slowed = false;
        blastTimer = 0;
        tzTimer = 500;
        me->SetReactState(REACT_PASSIVE);
        me->SetCanFly(true);
        me->SetControlled(false, UNIT_STATE_ROOT);
    }

    // DATA_MD_PLATFORM: platform index, called right after the summon by the controller
    void SetData(uint32 type, uint32 value)
    {
        if (type != DATA_MD_PLATFORM || value >= PLAT_COUNT)
            return;

        // landing spot: somewhere on the platform, away from the exact centre
        destX = Platforms[value].x + frand(-12.0f, 12.0f);
        destY = Platforms[value].y + frand(-12.0f, 12.0f);
        destZ = Platforms[value].z + 1.0f;

        float dx = destX - me->GetPositionX();
        float dy = destY - me->GetPositionY();
        float dz = destZ - me->GetPositionZ();
        float dist = sqrtf(dx * dx + dy * dy + dz * dz);
        float speed = dist / (float(T_BOLT_TRAVEL) / 1000.0f);  // yards per second
        baseRate = speed / 7.0f;                                // base flight speed is 7 yd/s

        me->SetSpeed(MOVE_FLIGHT, baseRate, true);
        me->SetSpeed(MOVE_RUN, baseRate, true);
        me->GetMotionMaster()->MovePoint(1, destX, destY, destZ);
    }

    void MovementInform(uint32 type, uint32 id)
    {
        if (type != POINT_MOTION_TYPE || id != 1)
            return;
        landed = true;
        MdInfo(me->GetMap(), "ELEMENTIUM BOLT LANDED (%s): impact damage dealt, pulses every 5 s until it is destroyed", slowed ? "was slowed by Time Zone" : "no Time Zone");
        Blast(true);
        blastTimer = T_BLAST_TICK;
    }

    // initial = 456300-479700 fire with distance falloff (Wowhead); pulse = 380250-399750 raid-wide every 5 s
    void Blast(bool initial)
    {
        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
        {
            Player* p = itr->getSource();
            if (!IsValidRaider(p))
                continue;
            if (initial)
            {
                uint32 base = urand(456300, 479700);
                // 100% at the impact point down to 20% at 40+ yards
                float d = p->GetDistance(me);
                float scale = 1.0f - 0.8f * std::min(d / 40.0f, 1.0f);
                ScriptedDamage(me, p, uint32(base * scale), SPELL_SCHOOL_MASK_FIRE);
            }
            else
                ScriptedDamage(me, p, urand(380250, 399750), SPELL_SCHOOL_MASK_FIRE);
        }
    }

    void UpdateAI(const uint32 diff)
    {
        if (!landed)
        {
            // Nozdormu's Time Zone: on entering it the Bolt's travel speed drops dramatically
            if (!slowed)
            {
                if (tzTimer <= diff)
                {
                    tzTimer = 500;
                    boss_deathwingAI* boss = GetMdAI(me);
                    if (boss && boss->IsInTimeZone(me))
                    {
                        slowed = true;
                        me->SetSpeed(MOVE_FLIGHT, baseRate * BOLT_TZ_SPEED_FACTOR, true);
                        me->SetSpeed(MOVE_RUN, baseRate * BOLT_TZ_SPEED_FACTOR, true);
                        me->GetMotionMaster()->MovePoint(1, destX, destY, destZ);
                    }
                }
                else
                    tzTimer -= diff;
            }
            return;
        }

        if (blastTimer <= diff)
        {
            Blast(false);
            blastTimer = T_BLAST_TICK;
        }
        else
            blastTimer -= diff;
    }

    void JustDied(Unit* /*killer*/)
    {
        MdInfo(me->GetMap(), "Elementium Bolt destroyed (%s)", landed ? "after landing" : "BEFORE landing");
        landed = false;
        me->DespawnOrUnsummon(2000);
    }
};

class npc_ds_md_elementium_bolt : public CreatureScript
{
public:
    npc_ds_md_elementium_bolt() : CreatureScript("npc_ds_md_elementium_bolt") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_elementium_boltAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Corrupting Parasite NPC (57479, heroic): no threat list, no melee. 10 s Unstable Corruption =
// its REMAINING health (Wowhead) to the whole raid, then it despawns. 15 s inside the Time Zone.
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_corrupting_parasiteAI : public ScriptedAI
{
    npc_ds_md_corrupting_parasiteAI(Creature* creature) : ScriptedAI(creature), cauterizeTicks(0) { }

    EventMap events;
    uint8 cauterizeTicks;       // v15: Alexstrasza's Cauterize ticks left

    void Reset()
    {
        events.Reset();
        me->SetReactState(REACT_PASSIVE);
        SetCombatMovement(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_PARASITE);
        boss_deathwingAI* boss = GetMdAI(me);
        bool tz = boss && boss->IsInTimeZone(me);
        events.ScheduleEvent(EV_UNSTABLE, tz ? T_UNSTABLE_TZ : T_UNSTABLE);
        // v15: Wowhead: "In Heroic Difficulty Alexstrasza Cauterizes the Corrupting Parasite, inflicting 3% Fire damage every 0.5 sec" (while she is on the platform)
        if (boss && boss->IsAspectActive(PLAT_ALEXSTRASZA))
        {
            cauterizeTicks = MD_CAUTERIZE_PARASITE_TICKS;
            events.ScheduleEvent(EV_CAUTERIZE, 500);
            MdInfo(me->GetMap(), "Alexstrasza CAUTERIZES the Corrupting Parasite (%u ticks of 3%% every 0.5 s)", (uint32)cauterizeTicks);
        }
    }

    void UpdateAI(const uint32 diff)
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EV_CAUTERIZE)
            {
                boss_deathwingAI* cb = GetMdAI(me);
                if (cauterizeTicks && me->isAlive() && cb && cb->IsAspectActive(PLAT_ALEXSTRASZA))
                {
                    --cauterizeTicks;
                    uint32 cdmg = me->GetMaxHealth() / 100 * 3;
                    if (me->GetHealth() > cdmg)
                    {
                        Unit* src = cb->GetAspect(PLAT_ALEXSTRASZA);
                        if (!src)
                            src = cb->me;
                        src->DealDamage(me, cdmg, NULL, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, NULL, false);
                    }
                    if (cauterizeTicks)
                        events.ScheduleEvent(EV_CAUTERIZE, 500);
                }
            }
            else if (eventId == EV_UNSTABLE)
            {
                // Wowhead: raid-wide damage equal to the Parasite's REMAINING health (kill it before it explodes)
                MdInfo(me->GetMap(), "Corrupting Parasite EXPLODES for %u raid-wide", me->GetHealth());
                DamageRaid(me, me->GetHealth(), SPELL_SCHOOL_MASK_FIRE);
                me->DespawnOrUnsummon(500);
            }
        }
    }
};

class npc_ds_md_corrupting_parasite : public CreatureScript
{
public:
    npc_ds_md_corrupting_parasite() : CreatureScript("npc_ds_md_corrupting_parasite") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_corrupting_parasiteAI(creature); }
};

// Corrupting Parasite debuff: when it expires or is dispelled the parasite leaves the host:
// Parasitic Backlash (250k fire in 10 yd, host excluded) + the Corrupting Parasite NPC.
class spell_ds_md_corrupting_parasite : public SpellScriptLoader
{
public:
    spell_ds_md_corrupting_parasite() : SpellScriptLoader("spell_ds_md_corrupting_parasite") { }

    class spell_ds_md_corrupting_parasite_AuraScript : public AuraScript
    {
        PrepareAuraScript(spell_ds_md_corrupting_parasite_AuraScript);

        void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            AuraRemoveMode removeMode = GetTargetApplication()->GetRemoveMode();
            // Wowhead: "after the debuff runs out (or the player dies) a Corrupting Parasite spawns"
            if (removeMode != AURA_REMOVE_BY_EXPIRE && removeMode != AURA_REMOVE_BY_ENEMY_SPELL && removeMode != AURA_REMOVE_BY_DEATH)
                return;

            Unit* host = GetTarget();
            Unit* caster = GetCaster();
            if (!host)
                return;

            Unit* owner = caster ? caster : host;

            // Parasitic Backlash
            Map::PlayerList const& pl = host->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr)
            {
                Player* p = itr->getSource();
                if (!IsValidRaider(p) || p == host)
                    continue;
                if (p->GetDistance(host) <= float(PARASITE_BACKLASH_RANGE))
                    ScriptedDamage(owner, p, PARASITE_BACKLASH_DMG, SPELL_SCHOOL_MASK_FIRE);
            }

            MdInfo(host->GetMap(), "Corrupting Parasite left player guid %u (remove mode %u): Backlash + Parasite NPC", (uint32)host->GetGUIDLow(), (uint32)removeMode);
            // the parasite NPC (summoned by Deathwing so it is tracked and cleaned up with the fight)
            owner->SummonCreature(NPC_CORRUPTION_PARASITE, host->GetPositionX(), host->GetPositionY(),
                host->GetPositionZ(), host->GetOrientation(), TEMPSUMMON_TIMED_OR_DEAD_DESPAWN, 60000);
        }

        void Register()
        {
            AfterEffectRemove += AuraEffectRemoveFn(spell_ds_md_corrupting_parasite_AuraScript::HandleRemove, EFFECT_0, SPELL_AURA_ANY, AURA_EFFECT_HANDLE_REAL);
        }
    };

    AuraScript* GetAuraScript() const
    {
        return new spell_ds_md_corrupting_parasite_AuraScript();
    }
};

// ---------------------------------------------------------------------------------------------
// Elementium Fragment (56724): stationary, Shrapnel on random raiders.
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_elementium_fragmentAI : public ScriptedAI
{
    npc_ds_md_elementium_fragmentAI(Creature* creature) : ScriptedAI(creature) { }

    EventMap events;

    void Reset()
    {
        events.Reset();
        SetCombatMovement(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_FRAGMENT);
        me->SetInCombatWithZone();
        events.ScheduleEvent(EV_SHRAPNEL, urand(1000, 2000));      // 7 s cast -> a second Shrapnel at ~15 s if it lives
    }

    void UpdateAI(const uint32 diff)
    {
        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EV_SHRAPNEL)
            {
                if (Player* target = GetRandomRaider(me->GetMap(), 0.0f, 0.0f, 0.0f))
                {
                    int32 bp = MdDmgI(urand(390000, 410000));   // Wowhead: 390000-410000 unresistable physical, 7 s cast
                    me->CastCustomSpell(target, SPELL_SHRAPNEL, &bp, NULL, NULL, false);
                    MdInfo(me->GetMap(), "Elementium Fragment casts SHRAPNEL (7 s) on player guid %u", (uint32)target->GetGUIDLow());
                }
                events.ScheduleEvent(EV_SHRAPNEL, 8000);
            }
        }
    }
};

class npc_ds_md_elementium_fragment : public CreatureScript
{
public:
    npc_ds_md_elementium_fragment() : CreatureScript("npc_ds_md_elementium_fragment") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_elementium_fragmentAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Elementium Terror (56710): tankable, Tetanus comes from the aura in creature_template_addon.
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_elementium_terrorAI : public MdAddAI
{
    npc_ds_md_elementium_terrorAI(Creature* creature) : MdAddAI(creature) { }

    EventMap events;

    void Reset()
    {
        MdAddAI::Reset();
        events.Reset();
        events.ScheduleEvent(EV_BITE, 2000);
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_TERROR);
        me->SetInCombatWithZone();
    }

    void UpdateAI(const uint32 diff)
    {
        if (!UpdateVictim())
            return;

        UpdateTimeZone(diff);
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            if (eventId == EV_BITE)
            {
                // Tetanus: every melee swing adds a stack (swing time includes the Time Zone slow)
                if (me->GetVictim() && me->IsWithinMeleeRange(me->GetVictim()))
                {
                    // Wowhead: 93600-98400 on the hit + 35100-36900 physical every 1 s, stacks
                    ScriptedDamage(me, me->GetVictim(), urand(93600, 98400), SPELL_SCHOOL_MASK_NORMAL);
                    int32 bp = MdDmgI(urand(35100, 36900));
                    me->CastCustomSpell(me->GetVictim(), SPELL_TETANUS, &bp, NULL, NULL, true);
                }
                events.ScheduleEvent(EV_BITE, me->GetAttackTime(BASE_ATTACK));
            }
        }

        DoMeleeAttackIfReady();
    }
};

class npc_ds_md_elementium_terror : public CreatureScript
{
public:
    npc_ds_md_elementium_terror() : CreatureScript("npc_ds_md_elementium_terror") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_elementium_terrorAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Congealing Blood (57798, heroic): crawls towards Deathwing, heals him for 1% max health on contact.
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_congealing_bloodAI : public ScriptedAI
{
    npc_ds_md_congealing_bloodAI(Creature* creature) : ScriptedAI(creature) { }

    EventMap events;

    void Reset()
    {
        events.Reset();
        me->SetReactState(REACT_PASSIVE);
    }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        MdApplyHp(me, HP_CONGEAL);
        // Wowhead: can be slowed but NOT stunned or rooted
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_ROOT, true);
        me->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_STUN, true);

        // untargetable for 2 s while the ground effect plays
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
        events.ScheduleEvent(EV_CONGEAL_SELECTABLE, 2000);
    }

    void UpdateAI(const uint32 diff)
    {
        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EV_CONGEAL_SELECTABLE:
                    me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                    me->SetInCombatWithZone();
                    events.ScheduleEvent(EV_CONGEAL_MOVE, 500);
                    break;
                case EV_CONGEAL_MOVE:
                {
                    Creature* boss = NULL;
                    if (InstanceScript* instance = me->GetInstanceScript())
                        boss = Unit::GetCreature(*me, instance->GetData64(NPC_DEATHWING_1));

                    if (boss && boss->isAlive())
                    {
                        if (me->GetDistance(boss) <= float(CONGEAL_REACH))
                        {
                            uint32 heal = boss->GetMaxHealth() / 100;
                            boss->SetHealth(std::min(boss->GetMaxHealth(), boss->GetHealth() + heal));
                            me->DespawnOrUnsummon();
                            return;
                        }
                        me->GetMotionMaster()->MovePoint(1, boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ());
                    }
                    events.ScheduleEvent(EV_CONGEAL_MOVE, 1000);
                    break;
                }
            }
        }
    }
};

class npc_ds_md_congealing_blood : public CreatureScript
{
public:
    npc_ds_md_congealing_blood() : CreatureScript("npc_ds_md_congealing_blood") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_congealing_bloodAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// v12: Deathwing's head target (entry MD_HEAD_PROXY_ENTRY): a normal, visible NPC that forwards every hit to the Deathwing controller
// ---------------------------------------------------------------------------------------------
struct npc_ds_md_head_proxyAI : public ScriptedAI
{
    npc_ds_md_head_proxyAI(Creature* creature) : ScriptedAI(creature), hits(0) { }

    uint32 hits;        // v17: hits passed on to Deathwing

    void Reset() { }

    void IsSummonedBy(Unit* /*summoner*/)
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetControlled(true, UNIT_STATE_ROOT);
        MD_NO_REGEN(me);
        me->SetObjectScale(MD_P2_PROXY_SCALE);
        me->SetVisible(true);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC);
        MdInfo(me->GetMap(), "Deathwing head target AI IS attached (entry %u, display %u, faction %u, unit_flags 0x%X, react %u)", me->GetEntry(), (uint32)me->GetDisplayId(),
            me->GetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE), me->GetUInt32Value(UNIT_FIELD_FLAGS), (uint32)me->GetReactState());
    }

    void EnterEvadeMode() { }
    void UpdateAI(const uint32 /*diff*/) { }

    void DamageTaken(Unit* attacker, uint32& damage)
    {
        uint32 dmg = damage;
        damage = 0;                                 // the target never loses health by itself: the damage goes to Deathwing, the bar then follows Deathwing
        if (dmg && attacker && !attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            // v32: only PLAYERS (and their pets / guardians / vehicles) may hurt Deathwing through the head. Aspects, adds and every other NPC are ignored.
            static uint32 ignoredLogged = 0;
            if (ignoredLogged < 10)
            {
                ++ignoredLogged;
                MdError(me->GetMap(), "head target: %u damage from NPC entry %u (guid %u) IGNORED - only players may hurt Deathwing", dmg, (uint32)attacker->GetEntry(), (uint32)attacker->GetGUIDLow());
            }
            dmg = 0;
        }
        InstanceScript* inst = me->GetInstanceScript();
        Creature* boss = inst ? Unit::GetCreature(*me, inst->GetData64(NPC_DEATHWING_1)) : NULL;
#if MD_HEAD_SHOW_REAL_HP
        if (boss && boss->isAlive() && boss->GetMaxHealth())
        {
            uint64 v = (uint64)me->GetMaxHealth() * (uint64)boss->GetHealth() / (uint64)boss->GetMaxHealth();
            MdAiSetShown(me, v ? (uint32)v : 1u);
        }
        else
#endif
        if (me->GetHealth() < me->GetMaxHealth())
            MdAiSetShown(me, me->GetMaxHealth());
        if (!dmg)
            return;
        if (!boss || !boss->isAlive())
            return;
        ++hits;
        if (hits <= 3 || (hits % 25) == 0)
            MdInfo(me->GetMap(), "head target hit no. %u by %u for %u: Deathwing %u -> %u HP", hits, attacker ? (uint32)attacker->GetGUIDLow() : 0, dmg, boss->GetHealth(),
                boss->GetHealth() > dmg ? boss->GetHealth() - dmg : 1);
        if (boss->GetHealth() > dmg)
            boss->SetHealth(boss->GetHealth() - dmg);
        else
        {
            boss->SetHealth(1);
            if (attacker)
                attacker->Kill(boss);               // the killing blow: JustDied of the controller = victory
        }
#if MD_HEAD_SHOW_REAL_HP
        if (boss->isAlive() && boss->GetMaxHealth())
        {
            uint64 v = (uint64)me->GetMaxHealth() * (uint64)boss->GetHealth() / (uint64)boss->GetMaxHealth();
            MdAiSetShown(me, v ? (uint32)v : 1u);
        }
#endif
    }
};

class npc_ds_md_head_proxy : public CreatureScript
{
public:
    npc_ds_md_head_proxy() : CreatureScript("npc_ds_md_head_proxy") { }
    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_head_proxyAI(creature); }
};

// ---------------------------------------------------------------------------------------------
// Thrall on Ysera's platform: starts the encounter
// ---------------------------------------------------------------------------------------------
// v7b: may THIS player start the fight with Thrall? Works for a normal player (after `.gm off`) and for a GM.
// MD_REQUIRE_SPINE_DONE 0 = no need to have killed the Spine of Deathwing first (test server). 1 = retail rule (a GM may always start).
#define MD_REQUIRE_SPINE_DONE   0
static bool MdThrallMayStart(Player* player, Creature* thrall)
{
    InstanceScript* instance = thrall ? thrall->GetInstanceScript() : NULL;
    if (!instance || !player)
        return false;

#if MD_REQUIRE_SPINE_DONE
    if (instance->GetBossState(BOSS_SPINE_OF_DEATHWING) != DONE && !player->isGameMaster())
        return false;
#endif

    EncounterState state = instance->GetBossState(BOSS_DEATHWING);

    // v7d: LOG: "BOSS_DEATHWING state 5". 5 = TO_BE_DECIDED = the core's start value of every boss of an instance that has no saved data yet
    // (SetBossNumber). Nothing ever moved it to NOT_STARTED, so Thrall never offered the fight. It means "not killed, not started".
    if (state == TO_BE_DECIDED)
    {
        MdInfo(thrall->GetMap(), "Thrall: boss state of Deathwing is TO_BE_DECIDED (fresh instance) -> treated as NOT_STARTED");
        instance->SetBossState(BOSS_DEATHWING, NOT_STARTED);    // from TO_BE_DECIDED this only stores the value
        return true;
    }

    if (state == NOT_STARTED || state == FAIL)
        return true;

    // boss state stuck on IN_PROGRESS (server restart / crash during a try) while no Deathwing controller exists any more: allow a new start
    if (state == IN_PROGRESS)
    {
        Creature* ctrl = Unit::GetCreature(*thrall, instance->GetData64(NPC_DEATHWING_1));
        if (!ctrl || !ctrl->isAlive())
        {
            MdInfo(thrall->GetMap(), "Thrall: boss state is IN_PROGRESS but no Deathwing controller exists -> a new start is allowed");
            return true;
        }
    }
    MdInfo(thrall->GetMap(), "Thrall: NO start option for player %u (GM %d): BOSS_DEATHWING state %u (0 not started, 1 in progress, 2 fail, 3 DONE, 4 special), controller alive %d",
        (uint32)player->GetGUIDLow(), player->isGameMaster() ? 1 : 0, (uint32)state, state == IN_PROGRESS ? 1 : 0);
    return false;
}

class npc_maelstrom_trall : public CreatureScript
{
public:
    npc_maelstrom_trall() : CreatureScript("npc_maelstrom_trall") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        MdInfo(creature->GetMap(), "Thrall gossip opened by player %u (GM %d) - the script npc_maelstrom_trall IS attached", (uint32)player->GetGUIDLow(), player->isGameMaster() ? 1 : 0);
        if (MdThrallMayStart(player, creature))
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, TRALL_MENU, GOSSIP_SENDER_MAIN, 10);

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 uiAction)
    {
        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        player->PlayerTalkClass->ClearMenus();

        if (uiAction == 10)
        {
            if (creature->GetInstanceScript())
            {
                if (MdThrallMayStart(player, creature))
                {
                    player->CLOSE_GOSSIP_MENU();
                    creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);

                    // the 5 helper units of the original setup (kept untouched)
                    creature->SummonCreature(57694, -11967.1f, 11958.8f, -49.9822f, 2.16421f, TEMPSUMMON_CORPSE_DESPAWN, 6000000);
                    creature->SummonCreature(57686, -11852.1f, 12036.4f, -49.9821f, 2.16421f, TEMPSUMMON_CORPSE_DESPAWN, 6000000);
                    creature->SummonCreature(57696, -11913.8f, 11926.5f, -60.3749f, 2.16421f, TEMPSUMMON_CORPSE_DESPAWN, 6000000);
                    creature->SummonCreature(57695, -11842.2f, 11974.8f, -60.3748f, 2.16421f, TEMPSUMMON_CORPSE_DESPAWN, 6000000);
                    creature->SummonCreature(56844, -11857.0f, 11795.6f, -73.9549f, 2.23402f, TEMPSUMMON_CORPSE_DESPAWN, 6000000);

                    // the controller: it starts the fight by itself 5 s after it appears
                    if (creature->SummonCreature(NPC_DEATHWING_1, -11903.9f, 11989.1f, -113.204f, 2.16421f, TEMPSUMMON_MANUAL_DESPAWN))
                        MdInfo(creature->GetMap(), "Thrall gossip: Deathwing controller summoned by player guid %u, the fight starts in 5 s", (uint32)player->GetGUIDLow());
                    else
                        MdError(creature->GetMap(), "Thrall gossip: SummonCreature(56173 Deathwing) FAILED - creature_template 56173 missing?");
                }
                else
                    player->CLOSE_GOSSIP_MENU();
            }
        }

        return true;
    }
};

// ---------------------------------------------------------------------------------------------
// Platform teleporter (only offered while the fight runs)
// ---------------------------------------------------------------------------------------------
class Teleportation_to_the_platforms : public CreatureScript
{
public:
    Teleportation_to_the_platforms() : CreatureScript("Teleportation_to_the_platforms") { }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        InstanceScript* instance = creature->GetInstanceScript();
        if (instance && instance->GetBossState(BOSS_DEATHWING) == IN_PROGRESS)
        {
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, TELE_MENU_1, GOSSIP_SENDER_MAIN, 20);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, TELE_MENU_2, GOSSIP_SENDER_MAIN, 21);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, TELE_MENU_3, GOSSIP_SENDER_MAIN, 22);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, TELE_MENU_4, GOSSIP_SENDER_MAIN, 23);
        }

        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 sender, uint32 uiAction)
    {
        if (sender == GOSSIP_SENDER_MAIN)
        {
            player->PlayerTalkClass->ClearMenus();
            if (uiAction >= 20 && uiAction <= 23)
            {
                const PlatformData& pd = Platforms[uiAction - 20];
                player->CLOSE_GOSSIP_MENU();
                player->TeleportTo(967, pd.x, pd.y, pd.z, pd.o);
            }
        }
        return true;
    }
};

// ---------------------------------------------------------------------------------------------
// v39: DISPLAY TEST NPC (entry 913030, md_v39_display_test.sql).
// Add it BY HAND where nobody is:  .npc add 913030   (delete it: select it, .npc delete)
// It hovers where you add it and every 20 s (MD_TEST_NPC_MS) it changes display / scale / aura / animation to the next line of g_DispTests, and tells you the number.
// Click it (GM): Next / Previous / Pause + resume / Height +5 / -5 / Bigger / Smaller.
// You tell me the numbers that look right (the head, the wings, the aura) and I build the final NPCs of the Maelstrom from them.
// ---------------------------------------------------------------------------------------------
#define MD_TEST_NPC_MS          20000
#define MD_TEST_SCAN_FROM       0       // 0 = off. e.g. 39340 + MD_TEST_SCAN_TO 39370: after the list the NPC walks through every display id of that range (scale 0.25) - to find wing models
#define MD_TEST_SCAN_TO         0

struct MdDispTest
{
    const char* name;
    uint32 display;
    float scale;
    uint32 aura;        // 0 = none ('?' in the name = the spell id is not verified; the log says if the aura really sits on the NPC)
    uint8 stand;        // 0 stand, 3 sleep, 7 dead, 8 kneel
    uint32 emote;       // emote state: 64 stun, 65 dead, 68 kneel, 12 sleep
};

static const MdDispTest g_DispTests[] =
{
    // ---- head 39355 in several sizes
    { "HEAD 39355 scale 0.10",                     39355, 0.10f, 0,      0, 0 },
    { "HEAD 39355 scale 0.20",                     39355, 0.20f, 0,      0, 0 },
    { "HEAD 39355 scale 0.30",                     39355, 0.30f, 0,      0, 0 },
    { "HEAD 39355 scale 0.50",                     39355, 0.50f, 0,      0, 0 },
    { "HEAD 39355 scale 0.80",                     39355, 0.80f, 0,      0, 0 },
    { "HEAD 39355 scale 1.00",                     39355, 1.00f, 0,      0, 0 },
    // ---- wing 39349 / 39509 and the claw 39354
    { "WING 39349 scale 0.25",                     39349, 0.25f, 0,      0, 0 },
    { "WING 39349 scale 0.50",                     39349, 0.50f, 0,      0, 0 },
    { "WING 39349 scale 1.00",                     39349, 1.00f, 0,      0, 0 },
    { "WING 39349 scale 2.00",                     39349, 2.00f, 0,      0, 0 },
    { "WING 39509 scale 0.50",                     39509, 0.50f, 0,      0, 0 },
    { "WING 39509 scale 1.00",                     39509, 1.00f, 0,      0, 0 },
    { "WING 39509 scale 2.00",                     39509, 2.00f, 0,      0, 0 },
    { "CLAW 39354 scale 0.50",                     39354, 0.50f, 0,      0, 0 },
    { "CLAW 39354 scale 1.00",                     39354, 1.00f, 0,      0, 0 },
    { "CLAW 39354 scale 2.00",                     39354, 2.00f, 0,      0, 0 },
    { "CLAW 39354 scale 4.00",                     39354, 4.00f, 0,      0, 0 },
    // ---- auras on the head (scale 0.25)
    { "HEAD 0.25 + aura 106708",                   39355, 0.25f, 106708, 0, 0 },
    { "HEAD 0.25 + aura 110062",                   39355, 0.25f, 110062, 0, 0 },
    { "HEAD 0.25 + aura 16245 (?)",                39355, 0.25f, 16245,  0, 0 },
    { "HEAD 0.25 + aura 29266 (?)",                39355, 0.25f, 29266,  0, 0 },
    { "HEAD 0.25 + aura 31261 (?)",                39355, 0.25f, 31261,  0, 0 },
    { "HEAD 0.25 + aura 42716 (?)",                39355, 0.25f, 42716,  0, 0 },
    // ---- auras on the wing (scale 0.5)
    { "WING 39349 0.50 + aura 106708",             39349, 0.50f, 106708, 0, 0 },
    { "WING 39349 0.50 + aura 110062",             39349, 0.50f, 110062, 0, 0 },
    // ---- animations on the head (scale 0.25)
    { "HEAD 0.25 + stand state SLEEP (3)",         39355, 0.25f, 0,      3, 0 },
    { "HEAD 0.25 + stand state DEAD (7)",          39355, 0.25f, 0,      7, 0 },
    { "HEAD 0.25 + stand state KNEEL (8)",         39355, 0.25f, 0,      8, 0 },
    { "HEAD 0.25 + emote state STUN (64)",         39355, 0.25f, 0,      0, 64 },
    { "HEAD 0.25 + emote state DEAD (65)",         39355, 0.25f, 0,      0, 65 },
    { "HEAD 0.25 + emote state KNEEL (68)",        39355, 0.25f, 0,      0, 68 },
    { "HEAD 0.25 + emote state SLEEP (12)",        39355, 0.25f, 0,      0, 12 },
    // ---- animations on the wing (scale 0.5)
    { "WING 39349 0.50 + stand state SLEEP (3)",   39349, 0.50f, 0,      3, 0 },
    { "WING 39349 0.50 + emote state STUN (64)",   39349, 0.50f, 0,      0, 64 },
};
#define MD_DISP_TEST_COUNT (sizeof(g_DispTests) / sizeof(g_DispTests[0]))

struct npc_ds_md_display_testAI : public ScriptedAI
{
    npc_ds_md_display_testAI(Creature* creature) : ScriptedAI(creature), idx(0), paused(false), curAura(0), cycleMs(0), holdMs(0), scaleMul(1.0f), zShift(0.0f), hx(0), hy(0), hz(0), ho(0) { }

    uint32 idx;
    bool paused;
    uint32 curAura;
    uint32 cycleMs;
    uint32 holdMs;
    float scaleMul;
    float zShift;
    float hx, hy, hz, ho;       // where you added it

    uint32 Count() const
    {
        uint32 n = (uint32)MD_DISP_TEST_COUNT;
#if MD_TEST_SCAN_FROM
        if (MD_TEST_SCAN_TO >= MD_TEST_SCAN_FROM)
            n += (uint32)(MD_TEST_SCAN_TO - MD_TEST_SCAN_FROM + 1);
#endif
        return n;
    }

    void Reset()
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_GOSSIP);
        me->SetControlled(true, UNIT_STATE_ROOT);
        me->SetCanFly(true);                            // hovers: it must not fall
        me->setActive(true);
        hx = me->GetPositionX();
        hy = me->GetPositionY();
        hz = me->GetPositionZ();
        ho = me->GetOrientation();
        idx = 0;
        paused = false;
        cycleMs = 0;
        holdMs = 0;
        scaleMul = 1.0f;
        zShift = 0.0f;
        curAura = 0;
        Apply(true);
    }

    void EnterEvadeMode() { }
    void EnterCombat(Unit* /*who*/) { }
    void AttackStart(Unit* /*who*/) { }
    void MoveInLineOfSight(Unit* /*who*/) { }

    void Apply(bool announce)
    {
        uint32 display = 0, aura = 0, emote = 0;
        float scale = 1.0f;
        uint8 stand = 0;
        char scanName[64];
        const char* name = "";
        if (idx < (uint32)MD_DISP_TEST_COUNT)
        {
            const MdDispTest& t = g_DispTests[idx];
            display = t.display;
            scale = t.scale;
            aura = t.aura;
            stand = t.stand;
            emote = t.emote;
            name = t.name;
        }
#if MD_TEST_SCAN_FROM
        else
        {
            display = (uint32)MD_TEST_SCAN_FROM + (idx - (uint32)MD_DISP_TEST_COUNT);
            scale = 0.25f;
            snprintf(scanName, sizeof(scanName), "SCAN display %u scale 0.25", display);
            scanName[sizeof(scanName) - 1] = '\0';
            name = scanName;
        }
#endif
        (void)scanName;

        if (curAura)
            me->RemoveAurasDueToSpell(curAura);
        me->SetStandState(0);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
        me->SetNativeDisplayId(display);
        me->SetDisplayId(display);
        me->SetObjectScale(scale * scaleMul);
        if (stand)
            me->SetStandState(stand);
        if (emote)
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, emote);
        if (aura)
            me->CastSpell(me, aura, true);
        curAura = aura;

        MdInfo(me->GetMap(), "DISPLAY-TEST #%u/%u '%s': display %u scale %.2f (x%.2f), aura %u (%s), stand %u, emote %u | height shift %.0f | position %.1f %.1f %.1f", idx + 1, Count(), name, display, scale, scaleMul,
            aura, aura ? (me->HasAura(aura) ? "YES on the NPC" : "NO - not in your DBC or no aura") : "-", (uint32)stand, emote, zShift, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        if (announce)
        {
            char buf[240];
            snprintf(buf, sizeof(buf), "[DISPLAY TEST %u/%u] %s  (scale x%.2f, height %+.0f)  -  if this looks right, tell me the number %u", idx + 1, Count(), name, scaleMul, zShift, idx + 1);
            buf[sizeof(buf) - 1] = '\0';
            MdAnnounce(me->GetMap(), buf);
        }
    }

    void Step(int dir)
    {
        const uint32 n = Count();
        idx = (idx + (dir > 0 ? 1 : n - 1)) % n;
        cycleMs = 0;
        Apply(true);
    }

    void UpdateAI(const uint32 diff)
    {
        holdMs += diff;
        if (holdMs >= 1000)
        {
            holdMs = 0;
            if (me->GetDistance(hx, hy, hz + zShift) > 0.5f)
                me->NearTeleportTo(hx, hy, hz + zShift, ho);
        }
        if (!paused)
        {
            cycleMs += diff;
            if (cycleMs >= MD_TEST_NPC_MS)
            {
                cycleMs = 0;
                Step(+1);
            }
        }
    }
};

class npc_ds_md_display_test : public CreatureScript
{
public:
    npc_ds_md_display_test() : CreatureScript("npc_ds_md_display_test") { }

    CreatureAI* GetAI(Creature* creature) const { return new npc_ds_md_display_testAI(creature); }

    bool OnGossipHello(Player* player, Creature* creature)
    {
        if (player->isGameMaster())
        {
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Next display now", GOSSIP_SENDER_MAIN, 1);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Previous display", GOSSIP_SENDER_MAIN, 2);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Pause / resume the 20 s change", GOSSIP_SENDER_MAIN, 3);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Height + 5 yards", GOSSIP_SENDER_MAIN, 4);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Height - 5 yards", GOSSIP_SENDER_MAIN, 5);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Bigger (x 1.25)", GOSSIP_SENDER_MAIN, 6);
            player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Smaller (x 0.8)", GOSSIP_SENDER_MAIN, 7);
        }
        player->SEND_GOSSIP_MENU(DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 uiAction)
    {
        player->PlayerTalkClass->ClearMenus();
        player->CLOSE_GOSSIP_MENU();
        if (sender != GOSSIP_SENDER_MAIN || !player->isGameMaster())
            return true;
        npc_ds_md_display_testAI* ai = static_cast<npc_ds_md_display_testAI*>(creature->AI());
        if (!ai)
            return true;
        switch (uiAction)
        {
            case 1: ai->Step(+1); break;
            case 2: ai->Step(-1); break;
            case 3:
                ai->paused = !ai->paused;
                ai->cycleMs = 0;
                ChatHandler(player->GetSession()).PSendSysMessage("|cffff8000[Display test]|r the 20 s change is now %s.", ai->paused ? "PAUSED" : "running");
                break;
            case 4: ai->zShift += 5.0f; ai->Apply(true); break;
            case 5: ai->zShift -= 5.0f; ai->Apply(true); break;
            case 6: ai->scaleMul *= 1.25f; ai->Apply(true); break;
            case 7: ai->scaleMul *= 0.8f; ai->Apply(true); break;
            default: break;
        }
        return true;
    }
};

} // namespace

void AddSC_boss_deathwing()
{
    new boss_deathwing();
    new npc_maelstrom_trall();
    new Teleportation_to_the_platforms();
#if MD_TEST_NPC
    new npc_ds_md_display_test();
#endif
    new npc_ds_md_limb();
    new npc_ds_md_mutated_corruption();
    new npc_ds_md_regenerative_blood();
    new npc_ds_md_elementium_bolt();
    new npc_ds_md_corrupting_parasite();
    new npc_ds_md_elementium_fragment();
    new npc_ds_md_elementium_terror();
    new npc_ds_md_congealing_blood();
    new npc_ds_md_head_proxy();
    new spell_ds_md_corrupting_parasite();
}
