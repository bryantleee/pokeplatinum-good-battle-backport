#include "macros/btlcmd.inc"

    PlayMoveAnimation 1
    Wait
    CompareMonDataToValue OPCODE_FLAG_NOT, 1, 59, 0x200400c0, _012
    ToggleVanish 1, 1
_012:
    PrintBufferedMessage
    Wait
    WaitButtonABTime 20
    UpdateVarFromVar OPCODE_SET, BTLVAR_SIDE_EFFECT_MON, BTLVAR_ATTACKER
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1015, _031
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 16
    GoTo _035
_031:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 18
_035:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_TYPE, 2
    Call 12
    PlayBattleAnimation 1, 10
    Wait
    PrintMessage BattleStrings_Text_PokemonBecameFullyChargedDueToItsItem_Ally, TAG_NICKNAME_ITEM, 1, 1
    Wait
    WaitButtonABTime 20
    RemoveItem 1
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 16384
    End
