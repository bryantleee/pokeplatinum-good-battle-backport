#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 990, _012
_005:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    CalcCrit
    CalcDamage
    End
_012:
    CfruAction 67, _005
    GoTo _005
