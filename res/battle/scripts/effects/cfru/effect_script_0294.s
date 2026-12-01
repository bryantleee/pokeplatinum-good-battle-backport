#include "macros/btlcmd.inc"

    CompareMonDataToVar OPCODE_NEQ, 1, 88, 25, _009
    CalcCrit
    CalcDamage
    End
_009:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
