#include "macros/btlcmd.inc"

    CfruAction 9, _034
    UpdateMonDataFromVar OPCODE_GET, 1, 48, 32
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 3
    CompareMonDataToVar OPCODE_LTE, 1, 47, 32, _034
    Call 76
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    Call 2
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x40000022
    End
_034:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
