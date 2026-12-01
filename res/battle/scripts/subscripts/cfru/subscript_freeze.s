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
    CheckIgnorableAbility 0, 7, 40, _158
    CheckIgnoreWeather _041
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 48, _125
_041:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 2, _051
    CheckIgnorableAbility 0, 7, 19, _125
_051:
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _058
    PrintAttackMessage
    Wait
_058:
    CheckSubstitute 7, _125
    CompareMonDataToValue OPCODE_FLAG_SET, 7, 52, 32, _136
    CompareMonDataToValue OPCODE_EQU, 7, 27, 15, _145
    CompareMonDataToValue OPCODE_EQU, 7, 28, 15, _145
    CompareMonDataToValue OPCODE_NEQ, 7, 52, 0, _125
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _125
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_EFFECT_MON, 8, _169
    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _103
    PlayMoveAnimation 1
    Wait
_103:
    PlayBattleAnimation 7, 4
    Wait
    UpdateMonData OPCODE_FLAG_ON, 7, 52, 32
    UnlockMoveChoice 7
    PrintMessage BattleStrings_Text_PokemonWasFrozenSolid_Ally, TAG_NICKNAME, 7
    Wait
    SetHealthBoxStatusIcon 7, 4
    WaitButtonABTime 20
    End
_125:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _187
    WaitButtonABTime 20
    Call 75
    GoTo _187
_136:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _187
    WaitButtonABTime 20
    GoTo _180
_145:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _187
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    GoTo _180
_158:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _187
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    GoTo _180
_169:
    CompareVarToValue OPCODE_EQU, BTLVAR_SIDE_EFFECT_TYPE, 2, _187
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsProtectedBySafeguard_Ally, TAG_NICKNAME, 7
_180:
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_187:
    End
