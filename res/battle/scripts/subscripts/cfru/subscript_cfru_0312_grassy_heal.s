#include "macros/btlcmd.inc"

    PrintMessage BattleStrings_Text_Expansion1315, TAG_NONE
    Wait
    WaitButtonABTime 30
    UpdateMonDataFromVar OPCODE_GET, 255, 48, 32
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 16
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    End
