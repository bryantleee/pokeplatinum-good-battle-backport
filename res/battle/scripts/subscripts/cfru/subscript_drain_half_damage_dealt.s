#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 826, _102
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 844, _102
    UpdateVarFromVar OPCODE_SET, BTLVAR_HP_CALC_TEMP, BTLVAR_HIT_DAMAGE
    CompareVarToValue OPCODE_EQU, BTLVAR_HP_CALC_TEMP, 0, _022
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 2
_022:
    CheckItemHoldEffect 1, 1, 123, _042
    GetItemEffectParam 1, 9
    UpdateVar OPCODE_ADD, BTLVAR_CALC_TEMP, 100
    UpdateVarFromVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, BTLVAR_CALC_TEMP
    UpdateVar OPCODE_DIV, BTLVAR_HP_CALC_TEMP, 100
_042:
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    CheckAbility 0, 2, 64, _088
    CompareMonDataToValue OPCODE_NEQ, 1, 80, 0, _075
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    Call 2
    PrintMessage BattleStrings_Text_PokemonHadItsEnergyDrained_Ally, TAG_NICKNAME, 2
    Wait
    WaitButtonABTime 20
    End
_075:
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 377
    PrintMessage BattleStrings_Text_PokemonWasPreventedFromHealingDueToMove_Ally, TAG_NICKNAME_MOVE, 1, 255
    Wait
    WaitButtonABTime 20
    End
_088:
    CheckAbility 0, 1, 98, _101
    Call 2
    PrintMessage BattleStrings_Text_ItSuckedUpTheLiquidOoze, TAG_NONE
    Wait
    WaitButtonABTime 20
_101:
    End
_102:
    UpdateVarFromVar OPCODE_SET, BTLVAR_HP_CALC_TEMP, BTLVAR_HIT_DAMAGE
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, 3
    CompareVarToValue OPCODE_EQU, BTLVAR_HP_CALC_TEMP, 0, _118
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 4
_118:
    CheckItemHoldEffect 1, 1, 123, _138
    GetItemEffectParam 1, 9
    UpdateVar OPCODE_ADD, BTLVAR_CALC_TEMP, 100
    UpdateVarFromVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, BTLVAR_CALC_TEMP
    UpdateVar OPCODE_DIV, BTLVAR_HP_CALC_TEMP, 100
_138:
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    CheckAbility 0, 2, 64, _184
    CompareMonDataToValue OPCODE_NEQ, 1, 80, 0, _171
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    Call 2
    PrintMessage BattleStrings_Text_PokemonHadItsEnergyDrained_Ally, TAG_NICKNAME, 2
    Wait
    WaitButtonABTime 20
    End
_171:
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 377
    PrintMessage BattleStrings_Text_PokemonWasPreventedFromHealingDueToMove_Ally, TAG_NICKNAME_MOVE, 1, 255
    Wait
    WaitButtonABTime 20
    End
_184:
    CheckAbility 0, 1, 98, _197
    Call 2
    PrintMessage BattleStrings_Text_ItSuckedUpTheLiquidOoze, TAG_NONE
    Wait
    WaitButtonABTime 20
_197:
    End
