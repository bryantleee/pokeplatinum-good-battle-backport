#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 849, _077
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 872, _077
    CompareMonDataToValue OPCODE_NEQ, 7, 19, 0, _022
    CompareMonDataToValue OPCODE_EQU, 7, 20, 0, _061
_022:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _056
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS_2, 128
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 22
    Call 12
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 0x200000
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 23
    Call 12
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS_2, 2
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS_2, 128
    End
_056:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_061:
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsStatsWontGoAnyLower_Ally, TAG_NICKNAME, 7
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
    End
_077:
    CompareMonDataToValue OPCODE_NEQ, 7, 19, 0, _089
    CompareMonDataToValue OPCODE_EQU, 7, 22, 0, _128
_089:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _123
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS_2, 128
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 22
    Call 12
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 0x200000
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 25
    Call 12
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS_2, 2
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS_2, 128
    End
_123:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_128:
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsStatsWontGoAnyLower_Ally, TAG_NICKNAME, 7
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
    End
