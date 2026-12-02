# Complete Fire Red Upgrade for Pokémon Platinum

This fork brings the Diamond backport to the US Pokémon Platinum decompilation. Platinum's battle overlays, field scripts, Pokédex, parties and PC use the expanded data. The roster covers 905 National Pokédex species through Enamorus and the move catalogue includes the 766 ordinary attacks from the pinned CFRU release.

## Build and save

Set up the Platinum build tools and install Pillow in your build Python environment. Run one of these targets from the repository root. [Platinum installation instructions](../INSTALL.md)

| Command | Cartridge |
| --- | --- |
| `make cfru` | `build-cfru/pokeplatinum.us.nds` |
| `make extra-enhanced` | `build-extra-enhanced/pokeplatinum.us.nds` |
| `make cfru-unbound` | `build-cfru-unbound/pokeplatinum.us.nds` |
| `make check` | Builds and verifies the original US Platinum ROM |

Extra Enhanced uses the standard expansion rules, followers and PokéTools. New games start with **Fast** text, which prints up to four characters per frame. An existing save keeps its selection in **Options → Text Speed**. Mid prints one character every two frames. Slow keeps the original pace.

In local battles, HP bars take up to 12 updates and EXP bars up to 16. Hit flashes and automatic message pauses are shorter. Move animations, manual prompts and level-up stat pages still play. Link battles, recordings and the catching tutorial use their original battle presentation timings. In the field, the game checks the party for Waterfall at a waterfall and checks trainer-battle eligibility when a trainer spots you. The Bag builds just the current pocket’s list, and the Bag, party and Pokédex use shorter opening fades.

The optional Unbound profile enables Evaporate, Drill Beak, Grass Dash, Slippery Tail, Portal Power and the freezing Snowball rule. All three enhanced builds use the same save format. To continue an existing US Platinum game, give the enhanced ROM its own copy of the original 512 KiB save. The first full save adds the extra seven PC boxes, expanded Pokédex and Bag records. Keep that copy with the enhanced ROM because the original game only understands its original species, move and item IDs.

## Playing the expansion

| Feature | Controls and availability |
| --- | --- |
| PokéTools | Hold **L** and press **X** in the field. Field Options can swap this shortcut with the standard X menu. |
| Pokémon Creator | Open **PokéTools → Pokémon Creator** to design and add a Pokémon to your party. [Controls and editable fields](creator/README.md) |
| Mega Evolution and Ultra Burst | Carry the required gear, equip the matching item and hold **L** when selecting a move. The Red and Blue Orbs trigger Primal Reversion. |
| Z-Moves | Carry a Z-Ring, give the Pokémon the appropriate crystal and hold **R** when selecting a compatible move. |
| Dynamax and Gigantamax | Carry a Dynamax Band and hold **Select** when choosing a move. Use **R + Select** for an eligible Pokémon with the Gigantamax factor. Max Powder changes the factor. |
| Raids and Totems | Open PokéTools for Regional Dens and their encounter and reward tables, or choose a Totem and fight alongside a second party member. |
| Battle Facility | PokéTools offers Singles, Doubles, Inverse, Sky, Sands, Circus and Mine battles, rental Pokémon, format streaks and BP rewards. |
| Following Pokémon | Your first healthy party Pokémon walks behind you, including indoors. Face it and press **A** for a greeting and cry. Open **PokéTools → Field Options → Following Pokémon** to recall or re-enable it. [Follower art, credits and tests](followers/README.md) |
| DexNav and storage | With the National Dex, choose a target for the Poké Radar. Open the PC from PokéTools or a Pokémon Center to access 25 boxes of 30. |
| Field Options | Set wild or trainer level scaling, wild double encounters, HP bar visibility, Pokédex base stats, wardrobe and trainer back sprite. Travel Partner recruits one of the five Sinnoh partners. |
| Battle Shop and held items | Buy transformation gear, Balls, reusable TMs and other expansion items from PokéTools. Eligible party members also unlock Mega Stones in normal Marts. Choose **Item → Move** from the party menu to move or swap held items. |
| Regional forms and fusion | Select a compatible party member in PokéTools. Fusion stores the partner until you choose the same pair again with an empty party slot. |
| Experience | A held Exp. Share turns on party-wide experience and EV sharing. Healthy nonparticipants receive half the base experience. |
| Fossils and gifts | The Oreburgh museum also revives Cover, Plume, Jaw and Sail Fossils. A non-Egg party lead with Synchronize passes its nature to ordinary scripted gifts, including revivals. |
| Shiny Charm | Carry it in the Bag for two additional shiny rolls on eligible wild encounters and Eggs. A successful wild roll preserves the original nature, gender and ability slot. |

For map authors, land cell 306 includes an editable three-layer prop placement matching the original Platinum geometry. The layout uses native 20.12 fixed-point coordinates. [Map layout](field/0306_layers.json) Platinum field scripts can configure trainer portraits, battle music, wild opponents and both Great Marsh counters. [Encounter script commands](field/encounter_scripts.md)

## Move animations

All three enhanced builds play expanded move animations during ordinary battles. The animation importer compiles 386 named moves. It installs 201 programs across 270 move IDs and keeps 185 distinct DS programs. The imports replace shared, recolored or stock effects, plus a Max Mindstorm script that stalled the battle. Z-Move variants can share one animation. Turn on **Battle Scene** in Options to see them. [Animation sources, rendering and regeneration](../res/cfru_data/animation_sources/README.md)

## Verification

The tests run the compiled Platinum ARM9 and battle overlay in Unicorn and inspect archives from the built ROM. They require Python with ndspy and Unicorn, plus `arm-none-eabi-nm` on PATH.

Run `make check-first-battle` to build the cartridges and check the Route 201 rival intro, saved rival name, starter abilities and battle music against retail. To use a separate test environment, pass its interpreter as `PYTHON=/path/to/venv/bin/python`.

```sh
python3 tools/cfru/test_battle.py
python3 tools/cfru/test_battle_presentation.py
python3 tools/cfru/test_ai.py
python3 tools/cfru/test_species_data.py build-cfru
python3 tools/cfru/test_storage.py build-cfru
python3 tools/cfru/test_field.py build-cfru
python3 tools/cfru/test_encounter_scripts.py build-cfru
```

To check another profile, pass its build directory to the species, storage and field tests and set `PLATINUM_BUILD` to that directory for the battle tests. After building both the standard and Extra Enhanced cartridges, compare their timing and behavior with these tests.

```sh
python3 tools/cfru/test_extra_text.py
PLATINUM_BUILD=build-extra-enhanced python3 tools/cfru/test_extra_battle_speed.py
python3 tools/cfru/test_extra_engine.py
python3 tools/cfru/test_extra_bag.py
```

The resource notes list numeric IDs, cartridge graphics, language coverage and Pokémon save fields. [Platinum resource notes](../res/cfru_data/README.md)

## Sources and credits

The Platinum implementation builds on pret's decompilation and the Diamond fork. [pret/pokeplatinum](https://github.com/pret/pokeplatinum) · [Diamond engine port](https://github.com/bryantleee/pokediamond-good-battle-backport/commit/b721fc013)

CFRU permits properly credited use and requests express permission for monetization or optional donations. Battle mechanics and data derive from Skeli and the CFRU contributors. Species data, cries, sprites and evolution resources also use the companion Dynamic Pokémon Expansion. [CFRU license and credits](https://github.com/Skeli789/Complete-Fire-Red-Upgrade/tree/b637a27898b14e25dd24d0f69a3e302f0069deb8) · [Dynamic Pokémon Expansion credits](https://github.com/Skeli789/Dynamic-Pokemon-Expansion/tree/cdfc053a56326a13dc5311b24488445e17536b7e)

The additional animations, effects and Bag artwork include work from hg-engine contributors. Modern move compatibility, Pokédex classifications and footprint resources also draw on PokéAPI and pokeemerald-expansion. [hg-engine contributor credits](HG_ENGINE_CREDITS.md) · [hg-engine revision](https://github.com/BluRosie/hg-engine/tree/edbf254b9d54d57d88fe117511144ce2274e86e8) · [PokéAPI revision](https://github.com/PokeAPI/pokeapi/tree/de6760be38b60a3024f1d9054330ff265f0dc619) · [Expansion artwork credits](https://github.com/rh-hideout/pokeemerald-expansion/tree/4a6cb621cced5164604468efd84ab07fe3640f7d)
