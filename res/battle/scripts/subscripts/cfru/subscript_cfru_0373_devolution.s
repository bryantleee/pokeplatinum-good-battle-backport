#include "macros/btlcmd.inc"

    HealthBoxSlideOut 255
    Wait
    PlayBattleAnimation 255, 8
    Wait
    ChangeForm 255
    Wait
    HealthBoxSlideIn 255
    Wait
    PrintMessage BattleStrings_Text_Expansion1506, TAG_NICKNAME_POKE, 255, 255
    Wait
    WaitButtonABTime 20
_021:
    CfruAction 140, _026
    GoTo _021
_026:
    End
