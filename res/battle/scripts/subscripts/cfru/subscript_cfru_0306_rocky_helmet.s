#include "macros/btlcmd.inc"

    CompareMonDataToValue OPCODE_EQU, 2, 47, 0, _010
    PlayBattleAnimation 2, 10
    Wait
_010:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    Call 2
    PrintMessage BattleStrings_Text_PokemonIsHurtByPokemonsItem_AllyAlly, TAG_NICKNAME_NICKNAME_ITEM, 1, 2, 2
    Wait
    WaitButtonABTime 20
    End
