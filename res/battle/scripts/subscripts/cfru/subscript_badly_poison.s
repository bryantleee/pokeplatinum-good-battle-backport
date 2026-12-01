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
    CheckAbility 0, 7, 17, _287
    CheckIgnoreWeather _159
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _159
    CheckAbility 0, 7, 102, _287
    GoTo _159
_061:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 5, _132
    CheckAbility 0, 7, 17, _286
    CheckIgnoreWeather _083
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _083
    CheckAbility 0, 7, 102, _286
_083:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 8, _286
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 128, _286
    CompareMonDataToValue OPCODE_EQU, 7, 27, 3, _286
    CompareMonDataToValue OPCODE_EQU, 7, 28, 3, _286
    CompareMonDataToValue OPCODE_EQU, 7, 27, 8, _286
    CompareMonDataToValue OPCODE_EQU, 7, 28, 8, _286
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _286
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _286
    GoTo _229
_132:
    CheckIgnorableAbility 0, 7, 17, _287
    CheckIgnoreWeather _149
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _149
    CheckIgnorableAbility 0, 7, 102, _287
_149:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _159
    CheckIgnorableAbility 0, 7, 19, _313
_159:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _166
    PrintAttackMessage
    Wait
_166:
    CheckSubstitute 7, _313
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 8, _334
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 128, _334
    CompareMonDataToValue OPCODE_EQU, 7, 27, 3, _352
    CompareMonDataToValue OPCODE_EQU, 7, 28, 3, _352
    CompareMonDataToValue OPCODE_EQU, 7, 27, 8, _352
    CompareMonDataToValue OPCODE_EQU, 7, 28, 8, _352
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _313
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _313
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _370
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _229
    PlayMoveAnimation 1
    Wait
_229:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 5, _240
    PlayBattleAnimation 7, 10
    Wait
    WaitButtonABTime 10
_240:
    PlayBattleAnimation 7, 2
    Wait
    UpdateMonData OPCODE_FLAG_ON, 7, 52, 128
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 5, _260
    PrintMessage BattleStrings_Text_PokemonWasBadlyPoisoned_Ally, TAG_NICKNAME, 7
    GoTo _265
_260:
    PrintMessage BattleStrings_Text_PokemonWasBadlyPoisonedByTheItem_Ally, TAG_NICKNAME_ITEM, 7, 255
_265:
    Wait
    SetHealthBoxStatusIcon 7, 2
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, 128, _282
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 128
    GoTo _286
_282:
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 128
_286:
    End
_287:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _393
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _304
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _304
    PrintAttackMessage
    Wait
_304:
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsAbilityPreventsPoisoning_Ally, TAG_NICKNAME_ABILITY, 7, 7
    GoTo _386
_313:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _393
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 4, _393
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _393
    WaitButtonABTime 20
    Call 75
    GoTo _393
_334:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _393
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _393
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsAlreadyPoisoned_Ally, TAG_NICKNAME, 7
    GoTo _386
_352:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _393
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _393
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    GoTo _386
_370:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _393
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 6, _393
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_386:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_393:
    End
