#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_GT, BTLVAR_CURRENT_MOVE, 1042, _381
    CompareVarToValue OPCODE_GT, BTLVAR_CURRENT_MOVE, 985, _378
    CompareVarToValue OPCODE_GT, BTLVAR_CURRENT_MOVE, 957, _378
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 927, _140
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 954, _140
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 930, _154
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 932, _173
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 957, _196
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 925, _200
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 931, _210
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 940, _216
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 938, _241
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 946, _250
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 955, _263
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 939, _276
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 936, _283
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 943, _289
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 950, _346
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 949, _362
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 937, _108
    CfruAction 2, _372
    PrintAttackMessage
    Wait
    Call 111
    End
_108:
    CompareMonDataToValue OPCODE_EQU, 2, 19, 0, _372
    CfruAction 2, _372
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 22
    Call 12
    CfruAction 77, _137
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    End
_137:
    Call 111
    End
_140:
    CfruAction 1, _148
    Call 76
    RemoveItem 2
    End
_148:
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 954, _372
    End
_154:
    CompareMonDataToValue OPCODE_NEQ, 2, 47, 0, _377
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 39
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 15
    Call 12
    End
_173:
    CompareMonDataToValue OPCODE_NEQ, 1, 27, 10, _184
    UpdateMonData OPCODE_SET, 1, 27, 9
_184:
    CompareMonDataToValue OPCODE_NEQ, 1, 28, 10, _377
    UpdateMonData OPCODE_SET, 1, 28, 9
    End
_196:
    CfruAction 5, _377
    End
_200:
    CfruAction 3, _377
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    End
_210:
    CfruAction 4, _372
    Call 76
    End
_216:
    CompareMonDataToValue OPCODE_FLAG_NOT, 2, 52, 136, _372
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 22
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 25
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 24
    Call 12
    End
_241:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 24
    Call 12
    Call 22
    End
_250:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 39
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 42
    Call 12
    End
_263:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 15
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 16
    Call 12
    End
_276:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 19
    Call 12
    End
_283:
    UpdateMonData OPCODE_FLAG_OFF, 2, 52, 16
    End
_289:
    CompareMonDataToValue OPCODE_EQU, 1, 27, 7, _377
    CompareMonDataToValue OPCODE_EQU, 1, 28, 7, _377
    CompareMonDataToValue OPCODE_EQU, 2, 27, 7, _377
    CompareMonDataToValue OPCODE_EQU, 2, 28, 7, _377
    CompareMonDataToValue OPCODE_FLAG_SET, 1, 53, 0x4000000, _377
    CompareMonDataToValue OPCODE_FLAG_SET, 2, 53, 0x4000000, _377
    UpdateMonData OPCODE_FLAG_ON, 1, 53, 0x4000000
    UpdateMonDataFromVar OPCODE_SET, 1, 77, 16
    UpdateMonData OPCODE_FLAG_ON, 2, 53, 0x4000000
    UpdateMonDataFromVar OPCODE_SET, 2, 77, 15
    End
_346:
    CfruAction 10, _377
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 23
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 17
    Call 12
    End
_362:
    CfruAction 76, _377
    PrintMessage BattleStrings_Text_Expansion1314, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_372:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_377:
    End
_378:
    Call 320
    End
_381:
    GoToSubscript 364
