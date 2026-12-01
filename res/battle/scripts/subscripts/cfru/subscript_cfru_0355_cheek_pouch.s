#include "macros/btlcmd.inc"

    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PrintMessage BattleStrings_Text_Expansion1427, TAG_NONE
    Wait
    WaitButtonABTime 20
    End
