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
    CompareMonDataToValue OPCODE_EQU, 7, 27, 13, _261
    CompareMonDataToValue OPCODE_EQU, 7, 28, 13, _261
    CheckIgnorableAbility 0, 7, 7, _212
    CheckIgnoreWeather _058
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 48, _058
    CheckIgnorableAbility 0, 7, 102, _212
_058:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _068
    CheckIgnorableAbility 0, 7, 19, _165
_068:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _075
    PrintAttackMessage
    Wait
_075:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _083
    CheckSubstitute 7, _165
_083:
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 64, _181
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _165
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _118
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _165
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _242
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _118
    PlayMoveAnimation 1
    Wait
_118:
    PlayBattleAnimation 7, 5
    Wait
    UpdateMonData OPCODE_FLAG_ON, 7, 52, 64
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _138
    PrintMessage BattleStrings_Text_PokemonIsParalyzedItMayBeUnableToMove_Ally, TAG_NICKNAME, 7
    GoTo _144
_138:
    PrintMessage BattleStrings_Text_PokemonsAbilityParalyzedPokemon_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME, 255, 21, 7
_144:
    Wait
    SetHealthBoxStatusIcon 7, 5
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, 128, _160
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 128
    End
_160:
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 128
    End
_165:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _260
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _260
    WaitButtonABTime 20
    Call 75
    GoTo _260
_181:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _260
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _260
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsAlreadyParalyzed_Ally, TAG_NICKNAME, 7
    GoTo _253
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _260
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    GoTo _253
_212:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _260
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 3, _260
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsAbilityPreventsParalysis_Ally, TAG_NICKNAME_ABILITY, 7, 7
    GoTo _253
    PrintMessage BattleStrings_Text_PokemonsAbilitySuppressedPokemonsAbility_AllyAlly, TAG_NICKNAME_ABILITY_NICKNAME_ABILITY, 7, 7, 255, 21
    GoTo _253
_242:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _260
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_253:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_260:
    End
_261:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _281
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_281:
    End
