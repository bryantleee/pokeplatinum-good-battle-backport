#include "macros/btlcmd.inc"

    CheckBlackOut 2, _173
    TryReplaceFaintedMon 1, 1, _173
    TriggerAbilityOnHit _011
    CallFromVar BTLVAR_SCRIPT_TEMP
_011:
    TriggerHeldItemOnPivotMove _015
    CallFromVar BTLVAR_SCRIPT_TEMP
_015:
    CompareMonDataToValue OPCODE_NEQ, 2, 47, 0, _080
    CompareMonDataToValue OPCODE_FLAG_NOT, 2, 53, 0x2000000, _080
    IfSameSide 1, 2, _080
    CompareMonDataToValue OPCODE_EQU, 1, 47, 0, _080
    PrintMessage BattleStrings_Text_PokemonTookPokemonDownWithIt_AllyAlly, TAG_NICKNAME_NICKNAME, 2, 1
    UpdateMonDataFromVar OPCODE_GET, 1, 47, 32
    UpdateVar OPCODE_MUL, BTLVAR_HP_CALC_TEMP, -1
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PlayFaintAnimation
    Wait
    HealthBoxSlideOut 5
    PrintMessage BattleStrings_Text_PokemonFainted_Ally, TAG_NICKNAME, 5
    Wait
    WaitButtonABTime 20
    IncrementGameRecord 5, 1, 41
    IncrementGameRecord 5, 0, 69
_080:
    UpdateVarFromVar OPCODE_GET, BTLVAR_FAINTED_MON, BTLVAR_LAST_BATTLER_ID
    UpdateVarFromVar OPCODE_SET, BTLVAR_FAINTED_MON, BTLVAR_DEFENDER
    CompareMonDataToValue OPCODE_NEQ, 2, 47, 0, _104
    TryGrudge _104
    PrintMessage BattleStrings_Text_PokemonsMoveLostAllItsPPDueToTheGrudge_Ally, TAG_NICKNAME_MOVE, 1, 255
    Wait
    WaitButtonABTime 20
_104:
    UpdateVarFromVar OPCODE_SET, BTLVAR_FAINTED_MON, BTLVAR_LAST_BATTLER_ID
    GoTo _174
    End
    End
    End
    End
_114:
    UpdateVarFromVar OPCODE_SET, BTLVAR_SWITCHED_MON, BTLVAR_ATTACKER
    PrintMessage BattleStrings_Text_PokemonWentBackToTrainer_Ally, TAG_NICKNAME_TRNAME, 6, 6
    Wait
    WaitButtonABTime 20
    Call 153
    CompareMonDataToValue OPCODE_EQU, 1, 47, 0, _173
    TryRestoreStatusOnSwitch 1, _142
    UpdateMonData OPCODE_SET, 1, 52, 0
_142:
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
_173:
    End
_174:
    CfruAction 125, _178
    End
_178:
    CompareMonDataToValue OPCODE_EQU, 1, 47, 0, _186
    GoTo _114
_186:
    End
