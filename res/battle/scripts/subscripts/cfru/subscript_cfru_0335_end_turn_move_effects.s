#include "macros/btlcmd.inc"

    CfruAction 61, _005
    Call 316
_005:
    CfruAction 62, _020
    PrintMessage BattleStrings_Text_Expansion1363, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
_020:
    CfruAction 74, _035
    PrintMessage BattleStrings_Text_Expansion1373, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
_035:
    CfruAction 63, _050
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 23
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 26
    Call 12
_050:
    CfruAction 134, _065
    PrintMessage BattleStrings_Text_Expansion1500, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
_065:
    End
