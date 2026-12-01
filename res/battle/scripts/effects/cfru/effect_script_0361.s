#include "macros/btlcmd.inc"

    CfruAction 58, _010
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x40000011
    CalcCrit
    CalcDamage
    End
_010:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
