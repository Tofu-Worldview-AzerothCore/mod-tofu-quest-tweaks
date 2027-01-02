# mod-tofu-quest-tweaks

Config switches for stock quest scripts whose drop rates, respawns, or credit rules are tedious on a small server. Defaults behave like stock.

<!-- screenshot: An Infra-green Bomber flying its raised route over Icecrown (docs/mod-tofu-quest-tweaks.png) -->

- Nerub'ar Victim and Relief for the Fallen: optional group credit and peon chance.
- Forsaken Banner: faster respawn of the three bannered NPCs.
- Hot and Cold: an Essence of Ice never goes to a scrap that another one was thrown at.
- Icecrown Infra-green Bombers: higher routes, speed, parachute, self-heal, and credit kept after a seat switch.
- A pet bar for controllable quest summons that are not real pets.
- A GM command, `.quest complete all [name]`, that completes every incomplete quest in a character's log.

## Install

Clone into `modules/` of your AzerothCore source, re-run CMake, and rebuild. Copy `conf/mod_tofu_quest_tweaks.conf.dist` to `mod_tofu_quest_tweaks.conf`.

Requires SQL, not yet in this repo, that points the stock creatures and spells at these scripts and adds the bomber routes. The pet bar needs none.

MIT License. Part of [Tofu Worldview](https://github.com/Tofu-Worldview-AzerothCore).
