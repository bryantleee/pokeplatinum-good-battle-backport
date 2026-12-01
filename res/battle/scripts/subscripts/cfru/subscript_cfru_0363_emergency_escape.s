#include "macros/btlcmd.inc"

    PlaySound 6, 1791
    PrintMessage BattleStrings_Text_Expansion1429, TAG_NONE
    Wait
    WaitButtonABTime 20
    FadeOutBattle
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_RESULT_MASK, 5
    End
