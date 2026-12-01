#include "macros/btlcmd.inc"

    CfruAction 129, _022
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _013
    PrintAttackMessage
    Wait
    PlayMoveAnimation 1
    Wait
_013:
    CfruAction 122, _022
    Call 12
    CfruAction 123, _021
_021:
    End
_022:
    ChangeStatStage _064, _082, _083
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _033
    PrintAttackMessage
    Wait
_033:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _041
    PlayMoveAnimation 1
    Wait
_041:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS_2, 2, _059
    PlayBattleAnimationFromVar 7, BTLVAR_SCRIPT_TEMP
    Wait
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_BATTLE_CTX_STATUS_2, 128, _059
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS_2, 2
_059:
    GoTo _088
    End
    End
    End
_064:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _071
    PrintAttackMessage
    Wait
_071:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, 0x200000, _082
    WaitButtonABTime 20
    PrintBufferedMessage
    Wait
    WaitButtonABTime 20
_082:
    End
_083:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_088:
    PrintBufferedMessage
    Wait
    WaitButtonABTime 20
    CfruAction 97, _100
    Call 12
    CfruAction 98, _100
_100:
    End
