#include "macros/btlcmd.inc"

    RemoveItem 255
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 0, _009
    CallFromVar BTLVAR_SCRIPT_TEMP
_009:
    End
