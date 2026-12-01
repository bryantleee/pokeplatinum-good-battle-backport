#include "macros/btlcmd.inc"

    PrintAttackMessage
    Wait
    PrintMessage BattleStrings_Text_Expansion1360, TAG_NONE
    Wait
    WaitButtonABTime 20
    CompareVarToValue OPCODE_EQU, BTLVAR_HP_CALC_TEMP, 0, _019
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
_019:
    End
