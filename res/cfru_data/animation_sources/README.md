# Expanded move animation sources

The catalogue maps the 386 named animations in the enhanced Platinum move bank to their DS move IDs, previous DS program, source label, and source revision. Physical and special variants of a Z-Move can share a named animation. The importer follows calls, fallthrough, conditional jumps, and two-turn selectors from each entry, and preserves named sprite, task, sound and background references. It expands assembly macros including repeated effects. Only regeneration requires the upstream checkouts.

The animation sources are credited to the RHH expansion and Complete FireRed Upgrade contributors, as well as the individual move animation authors identified in the catalogue. The source projects document their original contributors and asset credits. [RHH credits](https://github.com/rh-hideout/pokeemerald-expansion/blob/bb1093a7c72d3961d9a37d8e02ad2abc2c866682/CREDITS.md) · [CFRU credits](https://github.com/Skeli789/Complete-Fire-Red-Upgrade/blob/b637a27898b14e25dd24d0f69a3e302f0069deb8/README.md)

* 329 entries come directly from the RHH move table. Steely Hit adds one further route to RHH Iron Tail, identified from the donor pointer and FireRed symbol map. [RHH animation scripts](https://github.com/rh-hideout/pokeemerald-expansion/blob/bb1093a7c72d3961d9a37d8e02ad2abc2c866682/data/battle_anim_scripts.s)
* 56 entries use CFRU scripts, including Leech Fang, Shell Side Arm, Court Change, Decorate, and its Max and Gigantamax attacks. The final entry is the Steely Hit alias above. The catalogue records each route individually. [CFRU animation table](https://github.com/Skeli789/Complete-Fire-Red-Upgrade/blob/b637a27898b14e25dd24d0f69a3e302f0069deb8/assembly/data/attack_anim_table.s)
* The source graph contains 932 blocks and 79 CFRU-specific sprite templates. Original FireRed addresses resolve to symbolic resources. `unsupported.json` lists external references the importer could not resolve. The DS rendering report from `compile_animations.py` separately records callbacks and graphics transformations that use native approximations.
* `sounds.json` maps 129 GBA sound operands to 117 Platinum sequences across 1,866 static source references. 113 matched a shared sound label. The other 16 have documented native equivalents, including a malformed sound operand in Phantom Force. Every mapped sound uses an existing instrument bank available in battle. [RHH sound names](https://github.com/rh-hideout/pokeemerald-expansion/blob/bb1093a7c72d3961d9a37d8e02ad2abc2c866682/include/constants/songs.h)

## How Platinum plays them

Build with `make extra-enhanced`, `make cfru` or `make cfru-unbound`. Each build compiles the complete catalogue offline. Shared or stock effects are replaced as a group, including scripts that previously added a type-colored flash. Distinct inherited DS animations keep their existing artwork and timing when they pass playback testing. For Max Mindstorm the compiler recognizes the inherited program that stalls at the final wait and substitutes the CFRU script for both move IDs. A single generated script serves every ID recorded for a named move.

The compiler resolves script calls and branches, converts OBJ artwork to Nitro particle textures, and packs backgrounds, tilemaps, timed sound, camera effects and battler transformations for the Platinum animation interpreter. Where a source sprite callback can be replayed independently, the importer samples both attack directions and two target positions. Platinum interpolates the resulting movement, visibility, rotation and scale against the battlers' actual positions. SPL uses a single animated scale for a particle, so the area of an asymmetrically stretched OBJ is preserved. Stateful callbacks use DS effects. The sound table records which cues use a Platinum equivalent.

The bundled motion library contains 2,890 sampled source sprite calls. Every installed script resolves its commands, sounds, backgrounds and visual tasks. Of the 201 imported moves, 99 use a DS approximation for at least one sprite callback.

Every build writes `res/battle_animations.zip` inside its build directory. Its `index.json` lists installed programs and DS move IDs. Its `coverage.json` reports the implementation for each move, including sampled cues, approximations and unresolved operations. This command displays the entry for Stone Axe.

```sh
unzip -p build-extra-enhanced/res/battle_animations.zip coverage.json | python3 -c 'import json,sys; print(json.dumps(json.load(sys.stdin)["STONE_AXE"], indent=2))'
```

Run `make check-animations` to verify all three built cartridges. The tests require ndspy, Unicorn and `arm-none-eabi-nm`. Pass `PYTHON=/path/to/venv/bin/python` to select the interpreter. The optional melonDS sweep exercises each import in both directions, checks cleanup and records timings. Pass `--include-retained` to play the entire 386-move catalogue. [melonDS sweep instructions](../../../tools/cfru/melonds/README.md)

## Regeneration

Check out RHH `bb1093a7c72d3961d9a37d8e02ad2abc2c866682` and CFRU `b637a27898b14e25dd24d0f69a3e302f0069deb8`. Save the following two FireRed reference files in a common directory as `pokefirered.sym` and `fr_songs.h`. The importer checks the SHA-256 of every consumed reference. [FireRed US symbol map](https://raw.githubusercontent.com/pret/pokefirered/3b401eaf14f193946899eb7c056d5ac02a470126/pokefirered.sym) · [FireRed sound definitions](https://raw.githubusercontent.com/pret/pokefirered/ce6406d8c2eaf46d543c8a2606de0c3cb1951982/include/constants/songs.h)

```sh
python3 tools/cfru/animation_import.py --rhh /path/to/rhh --cfru /path/to/cfru --firered-symbols /path/to/pokefirered.sym
python3 tools/cfru/animation_sounds.py --rhh /path/to/rhh
```

Append `--check` to verify the checked-in files. With ndspy installed, pass `--rom path/to/pokeplatinum.us.nds` to the sound check to verify native sequence names, instrument banks and event data in a built cartridge.


Regenerate the art and motion libraries after updating the scripts or their dependencies. The graphics converters use Pillow and ndspy. To record motion, build the pinned RHH checkout with its documented default configuration, then use an interpreter with Unicorn and put `arm-none-eabi-nm` on PATH. The sampler reads both `pokeemerald.elf` and its adjacent `pokeemerald.gba`. [RHH build instructions](https://github.com/rh-hideout/pokeemerald-expansion/blob/bb1093a7c72d3961d9a37d8e02ad2abc2c866682/INSTALL.md)

```sh
python3 tools/cfru/animation_render.py /path/to/rhh /path/to/cfru
python3 tools/cfru/animation_textures.py /path/to/rhh /path/to/cfru
python3 tools/cfru/animation_backgrounds.py /path/to/rhh
python3 tools/cfru/animation_motion.py /path/to/rhh/pokeemerald.elf --jobs 4
```

If the base Platinum animation catalogue changes, compare its entries against the stock cartridge before rebuilding the enhanced profiles.

```sh
python3 tools/cfru/compile_animations.py res/cfru_data/animation_sources/retail_equivalents.json --retail-narc build/res/moves/anim_scripts.narc
make extra-enhanced
```

## Runtime movement and sound

The DS compiler keeps the source actor, direction, delay, repeat count and separate attack or return phase for the supported movements. A battler can keep its position between source cues. The final restore uses the sprite's original position, scale, rotation and opacity. The dedicated Max growth track doubles the displayed sprite over 32 frames, holds for 32, and returns to its original scale in 8. Source color changes for named OBJ palettes are applied to each matching DS texture in VBlank.

Selected callbacks use Platinum artwork and hardware effects. Jungle Healing and Take Heart use the two layers of Platinum's Refresh particles. Scary Face uses Platinum's animated eye sprites. Mystical Power uses Platinum's three-phase Extrasensory distortion. Metallic Shine uses the original grayscale arithmetic and a timed palette sheen. The DS renderer reports these choices per move. The donor uses a per-scanline mask for the moving metallic highlight. [Original battler movement](https://github.com/rh-hideout/pokeemerald-expansion/blob/bb1093a7c72d3961d9a37d8e02ad2abc2c866682/src/battle_anim_mon_movement.c) · [Original Max growth](https://github.com/Skeli789/Complete-Fire-Red-Upgrade/blob/b637a27898b14e25dd24d0f69a3e302f0069deb8/src/battle_anims.c)

To run cartridge-level movement, tagging, cleanup and palette tests, install ndspy, Unicorn, and arm-none-eabi-nm, then run `python3 tools/cfru/test_animation_motion.py build-cfru`. Substitute `build-cfru-unbound` or `build-extra-enhanced` to check those cartridges.
