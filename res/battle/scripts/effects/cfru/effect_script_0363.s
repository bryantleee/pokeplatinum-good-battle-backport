#include "macros/btlcmd.inc"

    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 2048
    UpdateMonDataFromVar OPCODE_GET, 2, 47, 14
    UpdateVar OPCODE_MUL, BTLVAR_DAMAGE, -3
    DivideVarByValue BTLVAR_DAMAGE, 4
    End
