// Phase / situation rules for the bots: "Boss names # when # do # roles # text"
//  when : hp<N ; hp>N ; bossaura=A,B ; bosscast=A,B ; selfaura=A ; allyaura=A ; add=Name ; noadd=Name     (all that are given must hold)
//  do   : away=N (stay N yards from the boss) ; hide (break line of sight) ; noattack (do not hit the boss) ;
//         spread=N (N yards to the others) ; stack (stand with the tank) ; raid (raid wide damage: healer cooldowns) ; kill=A,B
//  roles: T tank, H healer, M melee, R ranged, D = M+R ; empty = everybody
// Spell names are looked up in Spell.dbc, every spell of that name counts. More rules can be added without recompiling in
// playerbot_rules.txt (same format, one rule per line).

static char const* const s_bossRules[] =
{
    // ---- dungeons ----
    "Slabhide # bosscast=Crystal Storm # hide # THMR # Hide behind the rock formations while Slabhide casts Crystal Storm.",
    "Helix Gearbreaker # selfaura=Chest Bomb # spread=10 # THMR # Chest Bomb: run away from the others.",
    "High Priestess Azil # bossaura=Energy Shield # noattack # D # Do not hit the shield, kill the followers.",
    "Akil'zon # # spread=9 # HMR # Spread out: Static Disruption / Electrical Storm.",
    "Murozond # selfaura=Distortion Bomb # spread=11 # THMR # Distortion Bomb: leave the group.",
    "Lady Naz'jar # bosscast=Waterspout # raid # H # Heal through the Waterspouts.",
    "Ozumat # hp<50 # raid # H # Phase three: heavy raid damage.",

    // ---- Baradin Hold ----
    "Argaloth # bosscast=Meteor Slash # stack # MR # Stack in the cone of Meteor Slash to share the damage.",
    "Argaloth # bosscast=Fel Firestorm # raid # H # Fel Firestorm: raid wide damage.",
    "Alizabal # bosscast=Seething Hate # spread=8 # MRH # Seething Hate: do not stand in the others.",

    // ---- Blackwing Descent ----
    "Toxitron # add=Poison Bomb # kill=Poison Bomb # D # Kill the Poison Bombs before they reach the group.",
    "Electron # selfaura=Lightning Conductor # spread=11 # THMR # Lightning Conductor hurts everybody close to you.",
    "Chimaeron # hp<20 # raid # H # Mortality: everything into healing.",
    "Chimaeron # bosscast=Massacre # raid # H # Massacre: use healer cooldowns.",
    "Maloriak # bosscast=Arcane Storm # raid # H # Arcane Storm hits the whole raid.",
    "Nefarian # bosscast=Shadowflame Breath # raid # H # Shadowflame Breath: raid wide damage.",

    // ---- The Bastion of Twilight ----
    "Feludius # bosscast=Glaciate # raid # H # Glaciate: raid wide damage.",
    "Arion # bosscast=Thundershock # raid # H # Thundershock: raid wide damage.",
    "Terrastra # bosscast=Quake # raid # H # Quake: raid wide damage.",
    "Sinestra # add=Twilight Whelp # kill=Twilight Whelp # D # Kill the whelps first.",
    "Sinestra # hp<30 # raid # H # Last phase: heavy raid damage.",
    "Cho'gall # bosscast=Conversion # raid # H # Conversion: heal the group.",

    // ---- Throne of the Four Winds ----
    "Al'Akir # selfaura=Lightning Rod # spread=11 # THMR # Lightning Rod: move away from the group.",
    "Al'Akir # bosscast=Wind Burst # raid # H # Wind Burst: raid wide damage.",
    "Al'Akir # hp<25 # raid # H # Phase three: heavy raid damage.",

    // ---- Firelands ----
    "Beth'tilac # bosscast=Smoldering Devastation # raid # H # Smoldering Devastation: use healer cooldowns.",
    "Ragnaros # hp<20 # raid # H # Last phase: heavy raid damage.",
    "Baleroc # selfaura=Shards of Torment # spread=9 # MRH # Shards of Torment: do not stand in the others.",

    // ---- Dragon Soul ----
    "Morchok # hp<20 # raid # H # Blood Rage: heavy raid damage.",
    "Ultraxion # bosscast=Hour of Twilight # raid # H # Hour of Twilight: use healer cooldowns.",
    "Ultraxion # bosscast=Twilight Burst # raid # H # Twilight Burst: raid wide damage.",
    "Warmaster Blackhorn # bosscast=Twilight Onslaught # raid # H # Twilight Onslaught: raid wide damage.",
    "Madness of Deathwing # bosscast=Cataclysm # raid # H # Cataclysm: raid wide damage.",
    NULL
};
