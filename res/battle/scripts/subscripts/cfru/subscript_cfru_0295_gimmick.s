#include "macros/btlcmd.inc"

    CfruAction 96, _005
    Call 41
_005:
    HealthBoxSlideOut 255
    Wait
    ChangeForm 255
    Wait
    HealthBoxSlideIn 255
    Wait
    PrintMessage BattleStrings_Text_Expansion1303, TAG_NONE
    Wait
    WaitButtonABTime 20
    End
