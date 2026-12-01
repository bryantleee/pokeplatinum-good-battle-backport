#include "macros/btlcmd.inc"

    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x6000003b
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, -2147483647
    CalcCrit
    CalcDamage
    End
