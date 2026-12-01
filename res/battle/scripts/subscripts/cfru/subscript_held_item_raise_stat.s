#include "macros/btlcmd.inc"

    PlayBattleAnimation 255, 10
    Wait
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 14
    UpdateVarFromVar OPCODE_ADD, BTLVAR_SIDE_EFFECT_PARAM, BTLVAR_MSG_TEMP
    CfruAction 120, _015
_015:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_TYPE, 5
    UpdateVarFromVar OPCODE_SET, BTLVAR_SIDE_EFFECT_MON, BTLVAR_MSG_BATTLER_TEMP
    Call 12
    Call 290
    End
