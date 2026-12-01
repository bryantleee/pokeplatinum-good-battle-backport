#include "macros/btlcmd.inc"

    CfruAction 114, _006
    Call 352
    End
_006:
    CfruAction 13, _029
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _028
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_Expansion1316, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_028:
    End
_029:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 4, _080
    CheckAbility 0, 7, 15, _227
    CheckAbility 0, 7, 72, _227
    CheckIgnoreWeather _056
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _056
    CheckAbility 0, 7, 102, _227
_056:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 7, _299
    CheckAbility 0, 7, 43, _072
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 3840, _317
_072:
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _262
    GoTo _172
_080:
    CheckIgnorableAbility 0, 7, 15, _227
    CheckIgnorableAbility 0, 7, 72, _227
    CheckIgnoreWeather _102
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _102
    CheckIgnorableAbility 0, 7, 102, _227
_102:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _112
    CheckIgnorableAbility 0, 7, 19, _262
_112:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _119
    PrintAttackMessage
    Wait
_119:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _127
    CheckSubstitute 7, _262
_127:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 7, _299
    CheckAbility 0, 7, 43, _143
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 3840, _317
_143:
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _262
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _172
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _262
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _344
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _172
    PlayMoveAnimation 1
    Wait
_172:
    PlayBattleAnimation 7, 1
    Wait
    Random 3, 2
    UpdateMonDataFromVar OPCODE_FLAG_ON, 7, 52, 9
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _195
    PrintMessage BattleStrings_Text_PokemonFellAsleep_Ally, TAG_NICKNAME, 7
    GoTo _201
_195:
    PrintMessage BattleStrings_Text_PokemonsAbilityMadePokemonFallAsleep_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME, 255, 21, 7
_201:
    Wait
    WaitButtonABTime 20
    SetHealthBoxStatusIcon 7, 1
    Wait
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 59, 0x200400c0, _218
    UnlockMoveChoice 7
    GoTo _226
_218:
    UnlockMoveChoice 7
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_SIDE_EFFECT_MON
    Call 287
_226:
    End
_227:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _362
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _362
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _246
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
_246:
    PrintMessage BattleStrings_Text_PokemonStayedAwakeBecauseOfItsAbility_Ally, TAG_NICKNAME_ABILITY, 7, 7
    GoTo _355
    PrintMessage BattleStrings_Text_PokemonsAbilitySuppressedPokemonsAbility_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME_ABILITY, 7, 7, 255, 21
    GoTo _355
_262:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _362
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _362
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _362
    WaitButtonABTime 20
    GetCurrentMoveData 7
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 4, _295
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 8, _295
    Call 75
    GoTo _362
_295:
    Call 176
    GoTo _362
_299:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _362
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _362
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsAlreadyAsleep_Ally, TAG_NICKNAME, 7
    GoTo _355
_317:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _362
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 53, 112, _336
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ButTheUproarKeptPokemonAwake_Ally, TAG_NICKNAME, 7
    GoTo _355
_336:
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ButPokemonCantSleepInAnUproar_Ally, TAG_NICKNAME, 7
    GoTo _355
_344:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _362
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_355:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_362:
    End
