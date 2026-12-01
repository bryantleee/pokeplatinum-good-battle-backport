#include "macros/btlcmd.inc"

    CfruAction 12, _023
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _022
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_Expansion1316, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_022:
    End
_023:
    CheckIgnorableAbility 0, 7, 20, _142
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _077
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _043
    CheckIgnorableAbility 0, 7, 19, _102
_043:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _050
    PrintAttackMessage
    Wait
_050:
    CheckSubstitute 7, _102
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 53, 7, _129
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _102
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _168
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _077
    PlayMoveAnimation 1
    Wait
_077:
    PlayBattleAnimation 7, 6
    Wait
    Random 3, 2
    UpdateMonDataFromVar OPCODE_FLAG_ON, 7, 53, 9
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _186
    PrintMessage BattleStrings_Text_PokemonBecameConfused_Ally, TAG_NICKNAME, 7
    Wait
    WaitButtonABTime 20
    End
_102:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _186
    WaitButtonABTime 20
    GetCurrentMoveData 7
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 4, _125
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 8, _125
    Call 75
    GoTo _186
_125:
    Call 176
    GoTo _186
_129:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _186
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsAlreadyConfused_Ally, TAG_NICKNAME, 7
    GoTo _179
_142:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _186
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 5, _186
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _186
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsAbilityPreventsConfusion_Ally, TAG_NICKNAME_ABILITY, 7, 7
    GoTo _179
_168:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _186
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_179:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_186:
    End
