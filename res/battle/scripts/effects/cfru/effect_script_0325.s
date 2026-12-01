#include "macros/btlcmd.inc"

    CompareMonDataToValue OPCODE_EQU, 1, 21, 12, _014
    CfruAction 16, _014
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x40000029
    End
_014:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
