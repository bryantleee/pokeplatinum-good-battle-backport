#include "macros/btlcmd.inc"

    CfruAction 114, _006
    Call 352
    End
_006:
    CfruAction 12, _029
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
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 5, _041
    CheckIgnorableAbility 0, 7, 199, _311
    GoTo _046
_041:
    CheckAbility 0, 7, 199, _258
_046:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 5, _099
    CheckAbility 0, 7, 41, _258
    CheckIgnoreWeather _068
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _068
    CheckAbility 0, 7, 102, _258
_068:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 16, _258
    CompareMonDataToValue OPCODE_EQU, 7, 27, 10, _258
    CompareMonDataToValue OPCODE_EQU, 7, 28, 10, _258
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _258
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _258
    GoTo _188
_099:
    CheckIgnorableAbility 0, 7, 41, _311
    CheckIgnoreWeather _116
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _116
    CheckIgnorableAbility 0, 7, 102, _311
_116:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _126
    CheckIgnorableAbility 0, 7, 19, _259
_126:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _133
    PrintAttackMessage
    Wait
_133:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _141
    CheckSubstitute 7, _259
_141:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 16, _275
    CompareMonDataToValue OPCODE_EQU, 7, 27, 10, _293
    CompareMonDataToValue OPCODE_EQU, 7, 28, 10, _293
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _259
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _188
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _259
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _341
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _188
    PlayMoveAnimation 1
    Wait
_188:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 5, _199
    PlayBattleAnimation 7, 10
    Wait
    WaitButtonABTime 10
_199:
    PlayBattleAnimation 7, 3
    Wait
    UpdateMonData OPCODE_FLAG_ON, 7, 52, 16
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _224
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 5, _232
    PrintMessage BattleStrings_Text_PokemonWasBurned_Ally, TAG_NICKNAME, 7
    GoTo _237
_224:
    PrintMessage BattleStrings_Text_PokemonsAbilityBurnedPokemon_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME, 255, 21, 7
    GoTo _237
_232:
    PrintMessage BattleStrings_Text_PokemonGotABurnFromTheItem_Ally, TAG_NICKNAME_ITEM, 7, 255
_237:
    Wait
    SetHealthBoxStatusIcon 7, 3
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, 128, _254
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 128
    GoTo _258
_254:
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 128
_258:
    End
_259:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _359
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _359
    WaitButtonABTime 20
    Call 75
    GoTo _359
_275:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _359
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _359
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonAlreadyHasABurn_Ally, TAG_NICKNAME, 7
    GoTo _352
_293:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _359
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _359
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    GoTo _352
_311:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _359
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _359
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsAbilityPreventsBurns_Ally, TAG_NICKNAME_ABILITY, 7, 7
    GoTo _352
    PrintMessage BattleStrings_Text_PokemonsAbilitySuppressedPokemonsAbility_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME_ABILITY, 7, 7, 255, 21
    GoTo _352
_341:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _359
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_352:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_359:
    End
