#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 874, _091
    CheckSubstitute 2, _189
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 915, _194
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 916, _217
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 917, _276
    CompareMonDataToValue OPCODE_EQU, 2, 26, 121, _189
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 875, _120
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 842, _132
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 876, _062
    CompareMonDataToValue OPCODE_EQU, 2, 27, 12, _189
    CompareMonDataToValue OPCODE_EQU, 2, 28, 12, _189
    UpdateVar OPCODE_SET, BTLVAR_CALC_TEMP, 14
    GoTo _066
_062:
    UpdateVar OPCODE_SET, BTLVAR_CALC_TEMP, 11
_066:
    CompareMonDataToVar OPCODE_NEQ, 2, 27, 9, _078
    CompareMonDataToVar OPCODE_EQU, 2, 28, 9, _189
_078:
    Call 76
    UpdateMonDataFromVar OPCODE_SET, 2, 27, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 28, 9
    End
_091:
    CompareMonDataToValue OPCODE_EQU, 1, 26, 121, _189
    Call 76
    UpdateMonDataFromVar OPCODE_GET, 2, 27, 9
    UpdateMonDataFromVar OPCODE_SET, 1, 27, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 28, 9
    UpdateMonDataFromVar OPCODE_SET, 1, 28, 9
    End
_120:
    CompareMonDataToValue OPCODE_EQU, 2, 26, 54, _189
    UpdateVar OPCODE_SET, BTLVAR_CALC_TEMP, 86
    GoTo _167
_132:
    CompareMonDataToValue OPCODE_EQU, 1, 26, 0, _189
    CompareMonDataToValue OPCODE_EQU, 1, 26, 36, _189
    CompareMonDataToValue OPCODE_EQU, 1, 26, 59, _189
    CompareMonDataToValue OPCODE_EQU, 1, 26, 122, _189
    CompareMonDataToValue OPCODE_EQU, 2, 26, 54, _189
    UpdateMonDataFromVar OPCODE_GET, 1, 26, 9
_167:
    CompareMonDataToVar OPCODE_EQU, 2, 26, 9, _189
    Call 76
    UpdateMonDataFromVar OPCODE_SET, 2, 26, 9
    PrintMessage BattleStrings_Text_PokemonAcquiredAbility_Ally, TAG_NICKNAME_MOVE, 2, 2
    Wait
    WaitButtonABTime 30
    End
_189:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_194:
    Call 76
    UpdateMonDataFromVar OPCODE_GET, 1, 3, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 3, 32
    UpdateMonDataFromVar OPCODE_SET, 1, 3, 32
    UpdateMonDataFromVar OPCODE_SET, 2, 3, 9
    End
_217:
    Call 76
    UpdateMonDataFromVar OPCODE_GET, 1, 2, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 2, 32
    UpdateVarFromVar OPCODE_ADD, BTLVAR_CALC_TEMP, BTLVAR_HP_CALC_TEMP
    UpdateVar OPCODE_DIV, BTLVAR_CALC_TEMP, 2
    UpdateMonDataFromVar OPCODE_SET, 1, 2, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 2, 9
    UpdateMonDataFromVar OPCODE_GET, 1, 5, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 5, 32
    UpdateVarFromVar OPCODE_ADD, BTLVAR_CALC_TEMP, BTLVAR_HP_CALC_TEMP
    UpdateVar OPCODE_DIV, BTLVAR_CALC_TEMP, 2
    UpdateMonDataFromVar OPCODE_SET, 1, 5, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 5, 9
    End
_276:
    Call 76
    UpdateMonDataFromVar OPCODE_GET, 1, 1, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 1, 32
    UpdateVarFromVar OPCODE_ADD, BTLVAR_CALC_TEMP, BTLVAR_HP_CALC_TEMP
    UpdateVar OPCODE_DIV, BTLVAR_CALC_TEMP, 2
    UpdateMonDataFromVar OPCODE_SET, 1, 1, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 1, 9
    UpdateMonDataFromVar OPCODE_GET, 1, 4, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 4, 32
    UpdateVarFromVar OPCODE_ADD, BTLVAR_CALC_TEMP, BTLVAR_HP_CALC_TEMP
    UpdateVar OPCODE_DIV, BTLVAR_CALC_TEMP, 2
    UpdateMonDataFromVar OPCODE_SET, 1, 4, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 4, 9
    End
