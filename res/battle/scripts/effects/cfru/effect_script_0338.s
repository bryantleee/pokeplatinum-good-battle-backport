#include "macros/btlcmd.inc"

    CheckIgnoreWeather _013
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 192, _013
    CfruAction 27, _013
    Call 76
    End
_013:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
