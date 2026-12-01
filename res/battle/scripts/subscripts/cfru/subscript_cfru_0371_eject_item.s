#include "macros/btlcmd.inc"

    CfruAction 128, _008
    PrintMessage BattleStrings_Text_Expansion1493, TAG_NONE
    GoTo _011
_008:
    PrintMessage BattleStrings_Text_Expansion1492, TAG_NONE
_011:
    Wait
    WaitButtonABTime 20
    RemoveItem 255
    GoToSubscript 366
