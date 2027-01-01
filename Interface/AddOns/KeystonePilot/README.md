# Keystone Pilot AddOn

Cataclysm 4.3.4 addon (Interface 40300) for the Pars-WoW Keystone tracker.

## Install

Copy the `KeystonePilot` directory into `World of Warcraft/Interface/AddOns/`
and enable it at the character select screen. Use `/keystone` to show or hide
the tracker.

The tracker displays the dungeon and key level, timer, Enemy Forces, boss
progress, deaths, and active affix icons. Hover an affix icon to see its name,
mechanics, exclusions, and a short gameplay tip. Icon textures are mapped
directly in the addon so they do not depend on the local spell-name cache.

## Server message contract

The addon listens to ordinary system chat messages using the `[Keystone]`
prefix. Supported messages are:

- `[Keystone] START <dungeon name> <level> <timeLimitSeconds>`
- `[Keystone] <dungeon name> +<level> has started!` (legacy start format)
- `[Keystone] TICK <elapsedSeconds> <forcesPercent> <deaths> <bossesDone> <bossesTotal>`
- `[Keystone] PROGRESS <elapsedSeconds> <forcesPercent> <deaths> <bossesDone> <bossesTotal>`
- `[Keystone] AFFIX_TIER <0|1|2|3|4>`
- `[Keystone] AFFIXES <AFFIX1>|<AFFIX2>|... `
- `[Keystone] STATE <COUNTDOWN|RUNNING|OVERTIME|COMPLETED|FAILED|INTERRUPTED>`
- `[Keystone] END <resultLevel> <COMPLETED|DEPLETED|FAILED>`
- `[Keystone] RUN_DEPLETED`

Affix identifiers are case-insensitive. The addon recognizes the 20 weekly
affixes (BOLSTERING, TYRANNICAL, BURSTING, FORTIFIED, VOLCANIC, BEGUILING,
AWAKENED, STORMING, PRIDEFUL, INFERNAL, ENCRYPTED, SHROUDED, THUNDERING,
EXPLOSIVE, GRIEVOUS, QUAKING, INSPIRING, NECROTIC, TEEMING, SKITTISH) and
the two legacy affixes RAGING and SANGUINE.

The server should send the `AFFIXES` message whenever a run starts or the
active affix list changes. Send identifiers separated by `|`, for example:
`[Keystone] AFFIXES FORTIFIED|BOLSTERING|RAGING`.

The addon is a presentation layer only; it does not start runs, grant rewards,
or validate gameplay. The server remains authoritative for all mechanics.
