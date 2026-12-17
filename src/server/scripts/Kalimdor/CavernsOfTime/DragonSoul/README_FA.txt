Dragon Soul - Transport Coordinates and Hagara Progression Fix
WoWSource434_V10 / C++ legacy style

FILES
- dragon_soul_teleport_and_transport.cpp: replaces the previous transport/portal file.
- boss_hagara_the_stormbinder.cpp: Hagara event fixes and return portal to Wyrmrest Summit.
- instance_dragon_soul.cpp: fixes swapped Warlord/Yor'sahj GUID storage and portal state bridge.
- boss_ultraxion.cpp: corrects a critical encounter-ID collision (DATA_ULTRAXION = 1 was the Warlord slot; Ultraxion must use BOSS_ULTRAXION = 4), marks the Thrall event complete, and removes incorrect portal spawns.
- world_update.sql: assigns ScriptName values for the transport drakes, portals, and Thrall.

EXACT USER-SUPPLIED LANDING COORDINATES (map 967, phase 1)
Valeera -> Warlord Zon'ozz: -1769.329956, -1916.869995, -226.270996, O=1.291540
Eiendormi -> Yor'sahj:       -1765.660034, -3034.350098, -182.376007, O=3.525560
Nethestrasz -> Summit:       -1791.498657, -2381.522705, 344.819550, O=5.112960

INSTANCE / AREA NOTES
- The route never calls TeleportTo(mapId,...). It ejects the passenger and uses NearTeleportTo on the same map, preserving the current instance context (including the live instance ID).
- The player is set to phase mask 1 at the landing point. Zone and Area are derived by the server from the map's area data; they are not independently set by this script.
- The value 43 is not hard-coded as an instance ID. Instance IDs are runtime-assigned by the server. The route preserves the player's current instance instead of forcing a different instance.

FLIGHT ROUTE
- The drake enables flight and disables gravity.
- It climbs to a fixed high altitude (Z=450), crosses through three horizontal segments, then ejects and places the player at the exact landing coordinate.
- This intentionally avoids linearly interpolating the destination Z through terrain, which caused the previous fall-through.
- The route is a safe scripted approximation, not a claim that it reproduces Blizzard's original spline point-for-point.

PROGRESSION FLOW FIXED
1. After Morchok, Valeera transports to Zon'ozz and Eiendormi to Yor'sahj. Their existing return portals remain the Wyrmrest Base portal (57882).
2. After Morchok + Zon'ozz + Yor'sahj, Nethestrasz transports to the exact Wyrmrest Summit coordinate and spawns portal 57377 to the Eye of Eternity (Hagara).
3. Hagara death spawns portal 57379 back to Wyrmrest Summit.
4. Hagara completion sets DATA_TRALL_VS_ULTRAXION to IN_PROGRESS. Thrall (56667) gossip offers 'We are ready!' and summons Ultraxion, as already implemented in boss_ultraxion.cpp.

HAGARA SCRIPT REVIEW
- Fixed the invalid three-argument ScheduleEvent usage for EVENT_PHASE_3 (the third argument was being interpreted as an event group, not a random upper delay).
- Fixed the initial phase event scheduling call.
- Added the already-declared Ice Tomb and Focused Assault events to phase 1 and cancel them during special phases.
- Changed Hagara main-phase timing to approximately 50 seconds initially and 30 seconds on later cycles; Ice and Lightning intermissions now alternate.
- Corrected the Lightning intermission to summon one Bound Lightning Elemental instead of four repeated elementals.
- Reset now clears the phase shields and DATA_WAVE state.
- Ice-wave cleanup events now run even if the add has no victim.
- Crystal Conductor cast event now repeats instead of firing only once, retaining the original victim-target behavior.
- Replaced the incorrect Skyfire portal on Hagara death with the Wyrmrest Summit return portal.

IMPORTANT LIMITATIONS / TESTING
- The supplied Hagara file itself declares SD%Complete: 50%, contains multiple unused events, and does not include complete retail scripts for every Ice/Lightning mechanic. This patch fixes concrete bugs and progression/portal flow; it does NOT claim a complete retail-perfect Hagara encounter.
- The supplied files do not include the database creature_text/SmartAI dialogue package needed to reproduce the complete Kalecgos/Aspect roleplay text and timing. This patch keeps the existing Thrall gossip action ('We are ready!') and ensures it starts Ultraxion; it does not fabricate dialogue text IDs.
- Spell behavior depends on the world database spell data, creature templates, and spell scripts. No DBC/DBC-derived spell data or database dump was included in the supplied ZIP, so spell target semantics and all phase mechanics cannot be fully validated here.
- The exact C++ APIs must be checked against the user's local WoWSource434_V10 checkout. This patch uses legacy-style syntax, but the previous source README indicates VS2013 Update 4 as the minimum; Visual Studio 2012 compatibility of the whole core is not guaranteed.
- Do not deploy directly to the live raid. First build and test on a copy: Valeera landing, Eiendormi landing, Nethestrasz landing, portal 57377 to Hagara, Hagara death portal 57379, Thrall gossip, Ultraxion summon, and portal 57378 after Ultraxion.

INSTALL
1. Back up the four original C++ files.
2. Replace the four files in the corresponding Dragon Soul script folder.
3. Run world_update.sql on the world database.
4. Rebuild the worldserver scripts and restart worldserver.
5. Test in a fresh Dragon Soul instance.

If compile errors occur, send the first complete compiler error with file and line. Do not apply partial edits from an older patch on top of these files.


ULTRAXION PROGRESSION PATCH (2026-11-01)
- Ultraxion is hidden and non-attackable while not summoned.
- Thrall's start option now requires Morchok, Zon'ozz, Yor'sahj, and Hagara to be DONE.
- Gossip selection revalidates all prerequisites server-side.
- A per-instance DATA_ULTRAXION_SUMMONED guard is set before SummonCreature to prevent repeated clicks from spawning duplicate bosses.
- The guard is cleared when the Ultraxion encounter resets/fails, and Thrall gossip is restored while the event remains active.
- Removed the unconditional 15-second reveal timer from Reset; the summon intro event sequence is responsible for revealing Ultraxion.

NOT IMPLEMENTED IN THIS PATCH
- Twilight Assaulter waves and their AI/spawn definitions are not added. The supplied archive does not include a verified creature-template/SmartAI package, wave spawn coordinates, or a confirmed core/database configuration for those adds. Inventing these would risk broken spawns or script-ID conflicts.
- Existing boss mechanics are retained; this patch does not certify spell data or full retail encounter parity.
- Build/runtime validation requires the matching WoWSource434_V10 core and world database, neither of which is included in this archive.
