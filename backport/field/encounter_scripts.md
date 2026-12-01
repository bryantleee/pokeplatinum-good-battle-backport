# Scripting Platinum encounters

The CFRU build adds four field script commands. Include the usual Platinum script macros. Inputs accept immediate values or field variables. The Great Marsh result must be a writable field variable.

| Command | Arguments and behavior |
| --- | --- |
| `CfruMugshot` (842) | Select the next local trainer introduction. Style 0 chooses automatically, 1 shows a single portrait, 2 uses a versus screen and 3 uses Platinum's original transition. Color 0 chooses automatically, or use 1–5 for green, amber, orange, purple or blue. Portrait 0 uses the opponent, or use a Platinum trainer class ID plus one. |
| `CfruBattleMusic` (843) | Pass a Platinum BGM sequence ID for the next local battle. Pass 0 to clear it. Link battles preserve the pending choice. Galactic opponents and Frontier Brains use their class tracks, including when they occupy the second opponent slot. Reshiram, Zekrom, Kyurem, Xerneas, Yveltal, Zygarde, Solgaleo, Lunala, Necrozma, Zacian, Zamazenta, Eternatus and Calyrex use the Dialga/Palkia theme in ordinary wild encounters. |
| `CfruWildPreset` (844) | Pass opponent slot 0 or 1, a held item, flags and four moves. A value of 0 clears an item or move. 0xFFFF preserves it. Flag 1 requests a hidden ability. Flag 2 requests the Gigantamax factor for an eligible species/form. Set both flags with 3. Set each opponent separately before a wild encounter. A slot of 0xFFFF clears pending presets. Local wild encounters consume the pending settings. Trainer, link, catching tutorial and Pal Park encounters preserve them. |
| `CfruMarshCounter` (845) | Pass 0 for Safari Balls or 1 for remaining steps. Operation 0 reads the counter, 1 sets it, 2 adds and 3 subtracts. The next two operands specify the amount and the result variable. The result is zero outside an active Safari Game. An admission starts with 30 Balls and 600 steps. The operation saturates at 65,535 Balls or 600 steps. |

For example, these instructions give the wild lead Moonblast and its hidden ability, play the rival theme and read remaining Safari Balls.

```asm
#include "constants/cfru_data.h"

    CfruWildPreset 0, 0xFFFF, 1, MOVE_MOONBLAST
    CfruBattleMusic BATTLE_RIVAL_sseq
    CfruMarshCounter 0, 0, 0, VAR_RESULT
```
