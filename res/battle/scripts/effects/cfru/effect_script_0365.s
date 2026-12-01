#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1045, _092
    CfruAction 73, _104
    Call 76
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1057, _043
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1052, _056
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1065, _075
    UpdateMonData OPCODE_FLAG_OFF, 1, 52, 4056
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 18
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 19
    Call 12
    End
_043:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 16
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 17
    Call 12
    End
_056:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 15
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 16
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 17
    Call 12
    End
_075:
    UpdateMonData OPCODE_SET, 1, 52, 0
    CfruAction 75, _085
    Call 111
_085:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 21
    Call 12
    End
_092:
    Call 76
    CfruAction 72, _104
    PrintMessage BattleStrings_Text_Expansion1370, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_104:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
