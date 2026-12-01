#include "macros/btlcmd.inc"

    CfruAction 131, _153
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _148
    CompareMonDataToValue OPCODE_EQU, 1, 26, 25, _148
    CompareMonDataToValue OPCODE_EQU, 2, 26, 25, _148
    CompareMonDataToValue OPCODE_EQU, 1, 26, 121, _148
    CompareMonDataToValue OPCODE_EQU, 2, 26, 121, _148
    CompareMonDataToValue OPCODE_NEQ, 1, 26, 0, _044
    CompareMonDataToValue OPCODE_EQU, 2, 26, 0, _148
_044:
    Call 76
    UpdateVarFromVar OPCODE_SET, BTLVAR_SCRIPT_TEMP, BTLVAR_TOTAL_TURNS
    UpdateVar OPCODE_BITWISE_AND, BTLVAR_SCRIPT_TEMP, 1
    UpdateMonDataFromVar OPCODE_SET, 1, 72, 43
    UpdateMonDataFromVar OPCODE_SET, 2, 72, 43
    UpdateMonDataFromVar OPCODE_GET, 1, 26, 9
    UpdateMonDataFromVar OPCODE_GET, 2, 26, 43
    UpdateMonDataFromVar OPCODE_SET, 1, 26, 43
    UpdateMonDataFromVar OPCODE_SET, 2, 26, 9
    CompareVarToValue OPCODE_NEQ, BTLVAR_SCRIPT_TEMP, 112, _112
    UpdateVarFromVar OPCODE_SET, BTLVAR_SCRIPT_TEMP, BTLVAR_TOTAL_TURNS
    UpdateVar OPCODE_ADD, BTLVAR_SCRIPT_TEMP, 1
    UpdateMonDataFromVar OPCODE_SET, 1, 89, 43
    UpdateMonData OPCODE_SET, 1, 96, 0
    UpdateMonData OPCODE_SET, 1, 97, 0
_112:
    CompareVarToValue OPCODE_NEQ, BTLVAR_CALC_TEMP, 112, _140
    UpdateVarFromVar OPCODE_SET, BTLVAR_SCRIPT_TEMP, BTLVAR_TOTAL_TURNS
    UpdateVar OPCODE_ADD, BTLVAR_SCRIPT_TEMP, 1
    UpdateMonDataFromVar OPCODE_SET, 2, 89, 43
    UpdateMonData OPCODE_SET, 2, 96, 0
    UpdateMonData OPCODE_SET, 2, 97, 0
_140:
    PrintMessage BattleStrings_Text_PokemonSwappedAbilitiesWithItsTarget_Ally, TAG_NICKNAME, 1
    Wait
    WaitButtonABTime 20
    End
_148:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_153:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
