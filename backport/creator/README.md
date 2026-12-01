# Pokémon Creator

Open **PokéTools → Pokémon Creator** in the field. Hold **L** and press **X** to open PokéTools with the default controls. The top screen previews the Pokémon. The touch screen edits a draft. You can browse with the D-pad and use **A** and **B**, or tap the controls directly.

![A shiny level 77 Therian Forme Enamorus and its EV spread in the DS editor](preview.png)

| Tab | What you can change |
| --- | --- |
| **Build** | Search 905 species by name or National Dex number. Choose a form, level, nature, ability slot, gender, shiny appearance, held item, Ball, friendship and eligible Gigantamax factor. |
| **Stats** | Set individual IVs and EVs, or use a preset. The editor shows the running EV total and enforces the 510-point limit and 252-point per-stat limit. |
| **Moves** | Search the ordinary move catalogue for any slot. Edit current PP and PP Ups, refill PP, or use **Level-up moves** to load moves for the current species, form and level. |
| **Trainer** | Change the nickname, original trainer, Trainer ID, Secret ID and language. Advanced pages cover health and status, Pokérus, origin and egg details, contest stats, markings and ribbons. |
| **Review** | Choose **Add to party** and confirm. With a full party, select the member to send to the PC and confirm **Move and add**. If storage is full you can return to editing. |

Tap a tab or use **L/R** to switch. In a list, drag the rows to scroll, or drag the right-hand scrollbar to jump through hundreds of entries. Tap a row to choose it. Tap the search field or press **X** to bring up the keyboard. All editing and confirmation controls work with the stylus. To discard a draft, choose **Review → Exit**.

The editor asks for confirmation before replacing a custom moveset, discarding a draft or moving a party member. After adding a Pokémon, choose **Finish** to return to the field or **Create another** to start a new draft. Save through the game's regular Save menu to keep your party changes.

Run `make check-poketools` to exercise button and touchscreen input, the creator's portrait and party data, and PC storage on all three enhanced builds. The cartridge checks use a Python environment with ndspy and Unicorn and require `arm-none-eabi-nm` on PATH.
