#include "macros/btlcmd.inc"

    TryFeint _006
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x2000004f
_006:
    CalcCrit
    CalcDamage
    End
