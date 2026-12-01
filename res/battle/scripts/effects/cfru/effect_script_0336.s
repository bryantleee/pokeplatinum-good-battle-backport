#include "macros/btlcmd.inc"

    CompareMonDataToValue OPCODE_FLAG_SET, 1, 53, 4096, _031
    CheckItemHoldEffect 0, 1, 98, _024
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x4000000c
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x40000012
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 35
    End
_024:
    Call 292
    CompareVarToValue OPCODE_EQU, BTLVAR_DEFENDER, 255, _033
_031:
    CalcCrit
    CalcDamage
_033:
    Call 259
    End
