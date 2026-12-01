#include "macros/btlcmd.inc"

    CfruAction 60, _028
    CfruAction 52, _045
    CompareMonDataToValue OPCODE_EQU, 2, 27, 2, _020
    CompareMonDataToValue OPCODE_EQU, 2, 28, 2, _020
    CalcCrit
    CalcDamage
_020:
    UpdateMonData OPCODE_FLAG_OFF, 1, 59, 64
    Call 259
    End
_028:
    CfruAction 52, _045
    UpdateMonData OPCODE_FLAG_ON, 1, 59, 64
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x4000000c
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 35
    End
_045:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
