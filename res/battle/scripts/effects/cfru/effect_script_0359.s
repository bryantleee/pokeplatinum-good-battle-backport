#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1041, _023
    CfruAction 53, _046
    Call 76
    Call 331
    UpdateVarFromVar OPCODE_SET, BTLVAR_SIDE_EFFECT_MON, BTLVAR_ATTACKER
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 40
    Call 12
    End
_023:
    Call 76
    CfruAction 54, _030
    Call 331
_030:
    CfruAction 55, _035
    Call 331
_035:
    CfruAction 56, _040
    Call 331
_040:
    CfruAction 57, _045
    Call 331
_045:
    End
_046:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
