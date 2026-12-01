#include "macros/btlcmd.inc"

    Call 76
    CfruAction 51, _014
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 0, _012
    GoToMoveScript 1
_012:
    GoToMoveScript 0
_014:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
