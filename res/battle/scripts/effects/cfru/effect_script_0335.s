#include "macros/btlcmd.inc"

    CompareMonDataToValue OPCODE_FLAG_SET, 1, 53, 4096, _022
    CheckItemHoldEffect 0, 1, 98, _020
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x4000000c
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 35
    End
_020:
    Call 217
_022:
    Call 259
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x4000003b
    End
