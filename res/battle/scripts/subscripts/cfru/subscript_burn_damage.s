#include "macros/btlcmd.inc"

    CheckAbility 0, 255, 98, _042
    UpdateMonDataFromVar OPCODE_GET, 255, 48, 32
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 16
    CheckAbility 1, 255, 85, _021
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 2
_021:
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    PrintMessage BattleStrings_Text_PokemonIsHurtByItsBurn_Ally, TAG_NICKNAME, 255
    Wait
    WaitButtonABTime 20
    PlayBattleAnimation 255, 3
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    GoToSubscript 2
_042:
    End
