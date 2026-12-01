#include "macros/btlcmd.inc"

    CfruAction 120, _003
_003:
    CompareMonDataToValue OPCODE_EQU, 2, 47, 0, _013
    PlayBattleAnimation 2, 10
    Wait
_013:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    Call 2
    PrintMessage BattleStrings_Text_PokemonIsHurtByPokemonsItem_AllyAlly, TAG_NICKNAME_NICKNAME_ITEM, 1, 2, 2
    Wait
    WaitButtonABTime 20
    RemoveItem 2
    End
