#include "macros/btlcmd.inc"

    Call 12
    CheckItemHoldEffect 1, 255, 604, _013
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 42
    Call 12
_013:
    RemoveItem 255
    End
