#include "macros/btlcmd.inc"

    CheckSubstitute 7, _047
    CompareMonDataToValue OPCODE_FLAG_SET, 2, 53, 57344, _047
    PrintBufferedMessage
    Wait
    WaitButtonABTime 20
    Random 1, 4
    CheckItemHoldEffect 1, 1, 113, _025
    UpdateVar OPCODE_SET, BTLVAR_CALC_TEMP, 7
_025:
    UpdateVar OPCODE_LEFT_SHIFT, BTLVAR_CALC_TEMP, 13
    UpdateMonDataFromVar OPCODE_FLAG_ON, 2, 53, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 76, 15
    UpdateMonDataFromVar OPCODE_SET, 2, 94, 24
    CfruAction 84, _047
_047:
    End
