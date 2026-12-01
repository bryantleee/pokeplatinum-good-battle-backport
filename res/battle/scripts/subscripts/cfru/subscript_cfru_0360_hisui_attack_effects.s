#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1047, _020
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1058, _049
    CfruAction 69, _064
    PrintMessage BattleStrings_Text_Expansion1371, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_020:
    CfruAction 70, _036
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 16
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 19
    Call 12
    End
_036:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 15
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 18
    Call 12
    End
_049:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 23
    Call 12
    CfruAction 71, _064
    PrintMessage BattleStrings_Text_Expansion1372, TAG_NONE
    Wait
    WaitButtonABTime 30
_064:
    End
