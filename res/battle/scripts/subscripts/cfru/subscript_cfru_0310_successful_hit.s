#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 818, _046
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 833, _088
    CompareMonDataToValue OPCODE_EQU, 2, 27, 7, _045
    CompareMonDataToValue OPCODE_EQU, 2, 28, 7, _045
    CompareMonDataToValue OPCODE_FLAG_SET, 2, 53, 0x4000000, _045
    UpdateMonData OPCODE_FLAG_ON, 2, 53, 0x4000000
    UpdateMonDataFromVar OPCODE_SET, 2, 77, 15
    PrintMessage BattleStrings_Text_PokemonCanNoLongerEscape_Ally, TAG_NICKNAME, 2
    Wait
    WaitButtonABTime 30
_045:
    End
_046:
    UpdateMonData OPCODE_SET, 2, 19, 6
    UpdateMonData OPCODE_SET, 2, 20, 6
    UpdateMonData OPCODE_SET, 2, 21, 6
    UpdateMonData OPCODE_SET, 2, 22, 6
    UpdateMonData OPCODE_SET, 2, 23, 6
    UpdateMonData OPCODE_SET, 2, 24, 6
    UpdateMonData OPCODE_SET, 2, 25, 6
    PrintMessage BattleStrings_Text_AllStatChangesWereEliminated, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_088:
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateMonDataFromVar OPCODE_GET, 1, 47, 32
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    Call 2
    End
