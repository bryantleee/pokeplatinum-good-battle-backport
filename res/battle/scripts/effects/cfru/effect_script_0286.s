#include "macros/btlcmd.inc"

    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 2048
    UpdateMonDataFromVar OPCODE_GET, 1, 47, 14
    UpdateVar OPCODE_MUL, BTLVAR_DAMAGE, -1
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    End
