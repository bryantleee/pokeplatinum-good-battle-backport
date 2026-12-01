#include "macros/btlcmd.inc"

    CfruAction 120, _003
_003:
    PlayBattleAnimation 255, 10
    Wait
    PrintMessage BattleStrings_Text_PokemonRestoredMovesPPUsingItsItem_Ally, TAG_NICKNAME_ITEM_MOVE, 255, 255, 255
    Wait
    WaitButtonABTime 20
    Call 290
    End
