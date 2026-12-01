#include "macros/btlcmd.inc"

    CfruAction 64, _020
    RapidSpin
    CompareMonDataToValue OPCODE_EQU, 1, 47, 0, _020
    UpdateVarFromVar OPCODE_SET, BTLVAR_SIDE_EFFECT_MON, BTLVAR_ATTACKER
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 17
    GoToSubscript 12
_020:
    End
