#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 961, _021
    CompareMonDataToValue OPCODE_NEQ, 1, 0, 728, _030
    CompareMonDataToValue OPCODE_NEQ, 1, 98, 1, _030
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x60000017
_021:
    TryFeint _027
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, -1610612657
_027:
    CalcCrit
    CalcDamage
    End
_030:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
