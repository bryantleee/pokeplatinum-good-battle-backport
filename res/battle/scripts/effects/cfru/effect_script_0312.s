#include "macros/btlcmd.inc"

    SetMultiHit 0, 253
    UpdateVar OPCODE_SET, BTLVAR_AFTER_MOVE_MESSAGE_TYPE, 1
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    CalcCrit
    CalcDamage
    End
