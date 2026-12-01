#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 934, _010
_005:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, -1610612677
    End
_010:
    CfruAction 0, _015
    GoTo _005
_015:
    CalcCrit
    CalcDamage
    End
