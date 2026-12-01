#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _010
    PrintAttackMessage
    Wait
    PlayMoveAnimation 1
    Wait
_010:
    PrintBufferedMessage
    Wait
    WaitButtonABTime 20
    CompareVarToValue OPCODE_NEQ, BTLVAR_CURRENT_MOVE, 433, _044
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 0x70000, _044
    CfruAction 80, _029
    Call 341
_029:
    CfruAction 81, _034
    Call 341
_034:
    CfruAction 82, _039
    Call 341
_039:
    CfruAction 83, _044
    Call 341
_044:
    End
