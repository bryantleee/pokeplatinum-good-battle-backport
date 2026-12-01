#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1022, _011
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1021, _102
    End
_011:
    CfruAction 46, _097
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 22
    Call 12
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_PARAM, 25
    Call 12
    CfruAction 66, _097
    CfruAction 125, _033
    End
_033:
    TryReplaceFaintedMon 1, 1, _105
    UpdateVarFromVar OPCODE_SET, BTLVAR_SWITCHED_MON, BTLVAR_ATTACKER
    PrintMessage BattleStrings_Text_PokemonWentBackToTrainer_Ally, TAG_NICKNAME_TRNAME, 6, 6
    Wait
    WaitButtonABTime 20
    Call 153
    CompareMonDataToValue OPCODE_EQU, 1, 47, 0, _096
    TryRestoreStatusOnSwitch 1, _065
    UpdateMonData OPCODE_SET, 1, 52, 0
_065:
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 16384
    UpdateVar OPCODE_SET, BTLVAR_MOVE_EFFECT_CHANCE, 1
    PlayMoveAnimation 1
    Wait
    DeletePokemon 1
    Wait
    HealthBoxSlideOut 1
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS_2, 16
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 128
    UpdateVar OPCODE_SET, BTLVAR_ATTACKER_SELF_TURN_STATUS_FLAGS, 0
    GoToSubscript 10
_096:
    End
_097:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_102:
    CfruAction 45, _105
_105:
    End
