#include "macros/btlcmd.inc"

    CfruAction 64, _003
_003:
    CheckSideCondition 2, 1, 0, _045
    CheckSideCondition 2, 1, 1, _045
    CheckSideCondition 2, 1, 2, _045
    CheckSideCondition 2, 1, 3, _045
    CheckSideCondition 2, 1, 4, _045
    CheckSideCondition 2, 1, 5, _045
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_SIDE_CONDITIONS_DEFENDER, 128, _045
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 32768, _045
    GoTo _047
_045:
    Call 76
_047:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 28
    Call 12
    CheckSideCondition 2, 0, 0, _069
    CheckSideCondition 2, 2, 0, _069
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 115
    Call 172
_069:
    CheckSideCondition 2, 0, 1, _085
    CheckSideCondition 2, 2, 1, _085
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 113
    Call 172
_085:
    CheckSideCondition 2, 0, 2, _101
    CheckSideCondition 2, 2, 2, _101
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 54
    Call 172
_101:
    CheckSideCondition 2, 0, 3, _117
    CheckSideCondition 2, 2, 3, _117
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 219
    Call 172
_117:
    CheckSideCondition 2, 0, 4, _137
    CheckSideCondition 2, 2, 4, _137
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_SIDE_CONDITIONS_DEFENDER, 4
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 191
    Call 172
_137:
    CheckSideCondition 2, 0, 5, _153
    CheckSideCondition 2, 2, 5, _153
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 390
    Call 172
_153:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_SIDE_CONDITIONS_DEFENDER, 128, _168
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_SIDE_CONDITIONS_DEFENDER, 128
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 446
    Call 172
_168:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 32768, _185
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_FIELD_CONDITIONS, 32768
    PrintMessage BattleStrings_Text_PokemonBlewAwayTheDeepFogWithMove_Ally, TAG_NICKNAME_MOVE, 1, 1
    Wait
    WaitButtonABTime 20
_185:
    End
