#include "macros/btlcmd.inc"

    CfruAction 9, _011
    CfruAction 7, _011
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x40000022
    End
_011:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
