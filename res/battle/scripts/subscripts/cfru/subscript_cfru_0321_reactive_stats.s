#include "macros/btlcmd.inc"

    CheckAbility 0, 2, 243, _022
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_TYPE, 1
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_TYPE, 3
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 41
    Call 12
    End
_022:
    Call 12
    Call 12
    Call 12
    End
