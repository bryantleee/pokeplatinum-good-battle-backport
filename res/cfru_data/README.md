# Platinum resource notes

The enhanced builds combine Platinum's native archives with the additions exported from the Diamond engine port. Building the cartridge uses the checked-in catalog. Refreshing the catalog requires a built Diamond source tree at the pinned revision. The importer also converts move-script opcodes and translates Diamond item IDs into Platinum's inventory numbering. [Catalog importer](import_catalog.py) · [Platinum packer](resources.py) · [Pinned Diamond source and credits](https://github.com/bryantleee/pokediamond-good-battle-backport/tree/b721fc013889965a797233225409db13a2194a83/backport)

## Artwork and text

The catalog includes front and back battle sprites and normal and shiny palettes for 412 added base species, plus battle art for 306 alternate forms. Platinum uses its own battle art for its original Rotom, Shaymin and Giratina forms. The type badge on the Pokédex page uses CFRU's Fairy lettering in Platinum's native icon cells. [Pokédex badge importer](import_dex_badge.py) · [Artwork and data sources](../../backport/README.md#sources-and-credits)

Electric, Grassy, Misty and Psychic Terrain use CFRU's four landscape sheets. Platinum draws its encounter platforms above each landscape and restores the original background when the terrain ends. [Upstream artwork](https://github.com/Skeli789/Complete-Fire-Red-Upgrade/tree/b637a27898b14e25dd24d0f69a3e302f0069deb8/graphics/Backgrounds/Battle_Terrain) · [Platinum packer](terrain.py)

Roseli, Kee and Maranga have their own Bag icons, tag text and growth data. Their Berry Tag illustrations and overworld trees reuse the Chilan, Jaboca and Rowap artwork respectively. The expanded species' English Pokédex descriptions, categories and names also appear on their foreign-language pages. The added entries have no separate translations. [Berry Tag rendering](../../src/applications/berry_tag.c) · [Tree graphics](../../src/overlay005/object_event_gfx_data.c) · [Text packing](resources.py)

## IDs and saves

| Resource | Platinum convention |
| --- | --- |
| Added species | National numbers 494–905 use internal species IDs 502–913. Personal records 914–1108 hold alternate forms. The six displaced Platinum Shaymin and Rotom records use 1109–1114. |
| Added moves | Ordinary moves use 768–1066. The battle-only Z, Max and signature moves use 1100–1255. Enhanced level-up records store the move and level in separate 16-bit fields. |
| Added items | Diamond-added IDs shift by three to preserve Platinum's three story items. The original Platinum Griseous Orb remains item 112. TM93–100 use inventory IDs 701–708 and compatibility bits 100–107. |
| Expanded Pokédex | Separate save data holds the extra seen/caught, gender and language records. The original Platinum save block retains its size. |
| Captured Pokémon | A modern Ball's original inventory ID occupies the unused 16-bit field 114 in encrypted Pokémon block B. The standard ball byte stores its native animation equivalent. Met terrain remains in its original field. Hidden ability, switched ability slot, Gigantamax factor and Hisui evolution progress use the reserved Pokémon header bits. |

The cartridge tests call the linked ARM9 routines and examine the packed NitroFS members. They cover the two ends of the expanded National Dex, persistent capture-ball identity, regional evolution and inheritance. [Species and data tests](../../tools/cfru/test_species_data.py) · [Save tests](../../tools/cfru/test_storage.py)
