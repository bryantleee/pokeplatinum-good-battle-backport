#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 932, _022
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 930, _041
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 925, _048
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, -2113929157
    CalcCrit
    CalcDamage
    End
_022:
    CompareMonDataToValue OPCODE_EQU, 1, 27, 10, _034
    CompareMonDataToValue OPCODE_NEQ, 1, 28, 10, _055
_034:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    CalcCrit
    CalcDamage
    End
_041:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    CalcCrit
    CalcDamage
    End
_048:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x2000003b
    CalcCrit
    CalcDamage
    End
_055:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
