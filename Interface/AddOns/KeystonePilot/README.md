# Keystone Pilot AddOn

Cataclysm 4.3.4 addon skeleton (Interface 40300).

## Install

Copy the `KeystonePilot` directory into
`World of Warcraft/Interface/AddOns/`, then enable it at the character screen.

Use `/keystone` to toggle the tracker.

## Server message contract

The addon intentionally uses ordinary system chat messages for the first pilot
iteration. The server must emit these exact message shapes:

- `[Keystone] START <dungeon name> <level> <timeLimitSeconds>`
- `[Keystone] TICK <elapsedSeconds> <forcesPercent> <deaths> <bossesDone> <bossesTotal>`
- `[Keystone] AFFIX_TIER <0|1|2|3>`
- `[Keystone] STATE <COUNTDOWN|RUNNING|OVERTIME|COMPLETED|FAILED|INTERRUPTED>`
- `[Keystone] END <resultLevel> <COMPLETED|DEPLETED|FAILED>`

The addon is a presentation layer only; it does not start runs, grant rewards, or validate gameplay. The current runtime maps tier 2/3 to the implemented Raging affix. Other affix names remain future work.
