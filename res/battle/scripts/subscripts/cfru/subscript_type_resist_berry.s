#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, 34816, _268
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 32, _268
    CfruAction 220, _015
    GoTo _251
_015:
    CheckAbility 1, 1, 96, _026
    UpdateVar OPCODE_SET, BTLVAR_CALC_TEMP, 0
    GoTo _039
_026:
    CompareVarToValue OPCODE_EQU, BTLVAR_MOVE_TYPE, 0, _037
    UpdateVarFromVar OPCODE_GET, BTLVAR_MOVE_TYPE, BTLVAR_CALC_TEMP
    GoTo _039
_037:
    GetCurrentMoveData 3
_039:
    GetItemHoldEffect 2, 43
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 34, _134
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 2, _268
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 18, _141
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 19, _148
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 20, _155
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 21, _162
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 22, _169
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 23, _176
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 24, _183
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 25, _190
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 26, _197
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 27, _204
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 28, _211
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 29, _218
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 30, _225
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 31, _232
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 32, _239
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 33, _246
    GoTo _268
_134:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 0, _251
    GoTo _268
_141:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 10, _251
    GoTo _268
_148:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 11, _251
    GoTo _268
_155:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 13, _251
    GoTo _268
_162:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 12, _251
    GoTo _268
_169:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 15, _251
    GoTo _268
_176:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 1, _251
    GoTo _268
_183:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 3, _251
    GoTo _268
_190:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 4, _251
    GoTo _268
_197:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 2, _251
    GoTo _268
_204:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 14, _251
    GoTo _268
_211:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 6, _251
    GoTo _268
_218:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 5, _251
    GoTo _268
_225:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 7, _251
    GoTo _268
_232:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 16, _251
    GoTo _268
_239:
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 17, _251
    GoTo _268
_246:
    CompareVarToValue OPCODE_NEQ, BTLVAR_CALC_TEMP, 8, _268
_251:
    PlayBattleAnimation 2, 10
    Wait
    CfruAction 120, _258
_258:
    PrintMessage BattleStrings_Text_TheItemWeakenedMovesPower, TAG_ITEM_MOVE, 2, 1
    Wait
    WaitButtonABTime 20
    RemoveItem 2
_268:
    End
