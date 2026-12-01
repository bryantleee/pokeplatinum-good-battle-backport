#include "macros/btlcmd.inc"

    CheckAbility 0, 1, 213, _157
    PrintAttackMessage
    Wait
    CheckAbility 0, 1, 15, _104
    CheckAbility 0, 1, 72, _104
    CompareMonDataToValue OPCODE_FLAG_SET, 1, 52, 7, _113
    CheckAbility 0, 1, 43, _033
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 3840, _121
_033:
    UpdateMonDataFromVar OPCODE_GET, 1, 48, 32
    CompareMonDataToVar OPCODE_EQU, 1, 47, 32, _143
    PlayMoveAnimation 1
    Wait
    CompareMonDataToValue OPCODE_FLAG_SET, 1, 52, -8, _059
    PrintMessage BattleStrings_Text_PokemonWentToSleep_Ally, TAG_NICKNAME, 1
    GoTo _071
_059:
    SetHealthBoxStatusIcon 1, 0
    UpdateMonData OPCODE_FLAG_OFF, 1, 52, -8
    PrintMessage BattleStrings_Text_PokemonSleptAndBecameHealthy_Ally, TAG_NICKNAME, 1
_071:
    Wait
    WaitButtonABTime 20
    UpdateMonData OPCODE_FLAG_ON, 1, 52, 3
    SetHealthBoxStatusIcon 1, 1
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    CompareMonDataToValue OPCODE_FLAG_SET, 1, 52, -8, _059
    PrintMessage BattleStrings_Text_PokemonRegainedHealth_Ally, TAG_NICKNAME, 1
    GoTo _153
_104:
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonStayedAwakeBecauseOfItsAbility_Ally, TAG_NICKNAME_ABILITY, 1, 1
    GoTo _149
_113:
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonIsAlreadyAsleep_Ally, TAG_NICKNAME, 1
    GoTo _149
_121:
    CompareMonDataToValue OPCODE_FLAG_SET, 1, 53, 112, _135
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ButTheUproarKeptPokemonAwake_Ally, TAG_NICKNAME, 1
    GoTo _149
_135:
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ButPokemonCantSleepInAnUproar_Ally, TAG_NICKNAME, 1
    GoTo _149
_143:
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_PokemonsHPIsFull_Ally, TAG_NICKNAME, 1
_149:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_153:
    Wait
    WaitButtonABTime 20
    End
_157:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
