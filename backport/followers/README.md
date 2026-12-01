# Following Pokémon artwork

Platinum's field renderer uses the Pikachu model’s 32 × 32 texture cells. Each of the 905 species has its own walk cycle. The archive also covers regional forms, fusions, Unown letters, weather and plate forms, Mega Evolutions, Primal Reversions, Gigantamax appearances and 97 female sprite overrides. A normal and shiny palette accompany each of the 1,364 lookups.

The source expansion provides six- and eight-pose sheets. The converter preserves distinct east-facing artwork on asymmetric species, mirrors west-facing poses where the source does, and fits the largest species into the field model’s native cell. The separate sprite table in hg-engine supplies 97 additional sheets, including Alcremie sweets, Silvally Memories and capped Pikachu. Four juvenile regional evolution variants share their species’ normal walking art, matching DPE’s assignments.

Surfing Pikachu and Flying Pikachu use the original Pikachu walk poses with DPE’s surfboard or balloons. Zygarde Cell and Core use DPE front and back artwork and their own shiny palettes, with a two-frame vertical bob and mirrored side views. The source manifest identifies each contribution. [Per-variant asset manifest](sources.tsv)

## Build and regeneration

The normal offline build reads `walk_cycles.zip`. It preserves the existing 470 members of `data/mmodel/mmodel.narc`. Normal and shiny members follow in pairs, starting at member 470. The runtime looks up an internal species ID, form and female override in `forms.inc`. The first 905 variant indices follow National Pokédex order.

The included source manifest and walk cycles are the verified assets from Diamond backport commit `6a5431f23`. Platinum packs their eight directional poses into its own Pikachu animation texture dictionary. To verify the packed archive against every original texture, walk cel and palette, run the following command from the checkout after building both profiles.

```sh
python3 backport/followers/test_art.py build/res/graphics/field_sprites/field_sprites.narc build-cfru/res/graphics/field_sprites/field_sprites.narc
```

Directional artwork and palettes come from the contributors to pokeemerald-expansion 1.17.1, hg-engine and Dynamic Pokémon Expansion. [Expansion source and credits](https://github.com/rh-hideout/pokeemerald-expansion/blob/bb1093a7c72d3961d9a37d8e02ad2abc2c866682/CREDITS.md) · [hg-engine source](https://github.com/BluRosie/hg-engine/tree/edbf254b9d54d57d88fe117511144ce2274e86e8) · [DPE artwork and credits](https://github.com/Skeli789/Dynamic-Pokemon-Expansion/tree/cdfc053a56326a13dc5311b24488445e17536b7e)

## Playing and testing

Walking through Sinnoh shows the first conscious, non-Egg party Pokémon by default. Face it and press **A** to hear its cry and see a nickname greeting based on status, HP or friendship. Open **L + X → Field Options → Following Pokémon** to choose **Walk together** or **Stay in Poké Ball**. This setting persists in the save. The companion waits in the Poké Ball on the bicycle, while surfing, in the Great Marsh, during partner travel and in maps with their own multiplayer or scripted followers.

For a repeatable field test, boot a stock Platinum build without a save, advance to the title screen, and dump its 4 MiB main RAM. The fixture generator reads that boot’s initialized save tables and makes a separate Sandgem Center save with one healthy Pokémon. It accepts an alternate internal species ID and nickname, for example `--species 913 --name Enamorus`. It does not need a player’s save.

```sh
python3 backport/followers/field_fixture.py build/main.nef title.ram sandgem-test.sav
```

Load the test save in the enhanced build, choose **Continue**, walk right, turn left and press **A**. The default fixture displays “Turtwig presses close to you.” After choosing **Stay in Poké Ball** in Field Options, the sprite disappears. Choosing **Walk together** restores it.
