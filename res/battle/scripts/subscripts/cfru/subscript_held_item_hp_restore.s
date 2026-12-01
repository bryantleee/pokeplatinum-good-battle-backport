#include "macros/btlcmd.inc"

    CfruAction 120, _003
_003:
    PlayBattleAnimation 255, 10
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PrintMessage BattleStrings_Text_PokemonRestoredItsHealthUsingItsItem_Ally, TAG_NICKNAME_ITEM, 255, 255
    Wait
    WaitButtonABTime 20
    Call 290
    End
