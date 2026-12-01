#include "macros/btlcmd.inc"

    CfruAction 65, _074
    TryReplaceFaintedMon 1, 1, _069
    Call 76
    UpdateVarFromVar OPCODE_SET, BTLVAR_SWITCHED_MON, BTLVAR_ATTACKER
    PrintMessage BattleStrings_Text_PokemonWentBackToTrainer_Ally, TAG_NICKNAME_TRNAME, 6, 6
    Wait
    WaitButtonABTime 20
    Call 153
    CompareMonDataToValue OPCODE_EQU, 1, 47, 0, _068
    TryRestoreStatusOnSwitch 1, _037
    UpdateMonData OPCODE_SET, 1, 52, 0
_037:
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
_068:
    End
_069:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_074:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_TYPE, 1, _084
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, 0x20000065
    End
_084:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
