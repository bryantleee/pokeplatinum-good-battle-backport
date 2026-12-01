#include "macros/btlcmd.inc"

    CfruAction 114, _006
    Call 352
    End
_006:
    CfruAction 110, _014
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
    End
_014:
    CfruAction 12, _037
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _036
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_Expansion1316, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_036:
    End
_037:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 6, _061
    CheckAbility 0, 7, 17, _215
    CheckIgnoreWeather _088
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _088
    CheckAbility 0, 7, 102, _215
    GoTo _088
_061:
    CheckIgnorableAbility 0, 7, 17, _215
    CheckIgnoreWeather _078
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _078
    CheckIgnorableAbility 0, 7, 102, _215
_078:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _088
    CheckIgnorableAbility 0, 7, 19, _255
_088:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _095
    PrintAttackMessage
    Wait
_095:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _103
    CheckSubstitute 7, _255
_103:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 8, _281
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 128, _281
    CompareMonDataToValue OPCODE_EQU, 7, 27, 3, _304
    CompareMonDataToValue OPCODE_EQU, 7, 28, 3, _304
    CompareMonDataToValue OPCODE_EQU, 7, 27, 8, _304
    CompareMonDataToValue OPCODE_EQU, 7, 28, 8, _304
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _255
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _168
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _255
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _332
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _168
    PlayMoveAnimation 1
    Wait
_168:
    PlayBattleAnimation 7, 2
    Wait
    UpdateMonData OPCODE_FLAG_ON, 7, 52, 8
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _188
    PrintMessage BattleStrings_Text_PokemonWasPoisoned_Ally, TAG_NICKNAME, 7
    GoTo _194
_188:
    PrintMessage BattleStrings_Text_PokemonsAbilityPoisonedPokemon_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME, 255, 21, 7
_194:
    Wait
    SetHealthBoxStatusIcon 7, 2
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, 128, _210
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 128
    End
_210:
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 128
    End
_215:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _239
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _239
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
_239:
    PrintMessage BattleStrings_Text_PokemonsAbilityPreventsPoisoning_Ally, TAG_NICKNAME_ABILITY, 7, 7
    GoTo _353
    PrintMessage BattleStrings_Text_PokemonsAbilitySuppressedPokemonsAbility_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME_ABILITY, 7, 7, 255, 21
    GoTo _353
_255:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _360
    WaitButtonABTime 20
    Call 75
    GoTo _360
_281:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _360
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsAlreadyPoisoned_Ally, TAG_NICKNAME, 7
    GoTo _353
_304:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _360
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    GoTo _353
_332:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _360
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _360
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_353:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_360:
    End
