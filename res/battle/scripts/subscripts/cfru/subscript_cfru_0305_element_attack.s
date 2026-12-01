#include "macros/btlcmd.inc"

    PrintAttackMessage
    Wait
    WaitButtonABTime 10
    CompareMonDataToValue OPCODE_EQU, 2, 19, 12, _033
    PlayBattleAnimation 2, 12
    Wait
    UpdateMonData OPCODE_ADD, 2, 19, 1
    UpdateVar OPCODE_SET, BTLVAR_MSG_TEMP, 1
    PrintMessage BattleStrings_Text_PokemonsAbilityRaisedItsStat_Ally, TAG_NICKNAME_ABILITY_STAT, 2, 2, 255
    Wait
    WaitButtonABTime 20
    End
_033:
    PrintMessage BattleStrings_Text_PokemonsAbilityMadeMoveUseless_Ally, TAG_NICKNAME_ABILITY_MOVE, 2, 2, 1
    Wait
    WaitButtonABTime 20
    End
