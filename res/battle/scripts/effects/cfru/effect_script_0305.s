#include "macros/btlcmd.inc"

    CompareMonDataToValue OPCODE_EQU, 2, 55, 0, _009
    CalcCrit
    CalcDamage
    End
_009:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
