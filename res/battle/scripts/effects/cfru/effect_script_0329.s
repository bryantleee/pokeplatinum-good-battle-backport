#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 978, _021
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 979, _016
    Call 76
    CfruAction 19, _028
    End
_016:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, -1879048133
    End
_021:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    CalcCrit
    CalcDamage
    End
_028:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
