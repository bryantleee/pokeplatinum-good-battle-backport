#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 1, _013
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 2, _016
    Call 12
    End
_013:
    Call 2
    End
_016:
    Call 22
    End
