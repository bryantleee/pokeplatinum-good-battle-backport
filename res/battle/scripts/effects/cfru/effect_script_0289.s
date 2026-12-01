#include "macros/btlcmd.inc"

    SetMultiHit 3, 253
    UpdateVar OPCODE_SET, BTLVAR_AFTER_MOVE_MESSAGE_TYPE, 1
    UpdateVar OPCODE_ADD, BTLVAR_CRITICAL_BOOSTS, 3
    CalcCrit
    CalcDamage
    End
