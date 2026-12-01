#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_GT, BTLVAR_CURRENT_MOVE, 985, _111
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 970, _039
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 976, _067
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 980, _088
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 973, _098
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 965, _102
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 966, _102
    CfruAction 19, _106
    End
_039:
    CompareMonDataToValue OPCODE_EQU, 2, 52, 0, _106
    Call 76
    UpdateMonData OPCODE_SET, 2, 52, 0
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateMonDataFromVar OPCODE_GET, 1, 48, 32
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 2
    Call 111
    End
_067:
    CfruAction 20, _106
    Call 76
    UpdateMonDataFromVar OPCODE_GET, 1, 55, 9
    UpdateMonDataFromVar OPCODE_SET, 2, 55, 9
    UpdateMonData OPCODE_SET, 1, 55, 0
    End
_088:
    CfruAction 21, _106
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 24
    Call 12
    End
_098:
    CfruAction 22, _105
    End
_102:
    CfruAction 23, _105
_105:
    End
_106:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_111:
    Call 328
    End
