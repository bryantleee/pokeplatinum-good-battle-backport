#include "macros/btlcmd.inc"

    SetMultiHit 3, 221
    UpdateVar OPCODE_SET, BTLVAR_AFTER_MOVE_MESSAGE_TYPE, 1
    UpdateVar OPCODE_ADD, BTLVAR_MOVE_POWER, 20
    CalcCrit
    CalcDamage
    End
