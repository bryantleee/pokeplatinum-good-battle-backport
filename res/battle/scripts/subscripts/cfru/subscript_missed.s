#include "macros/btlcmd.inc"

    CfruAction 38, _005
    Call 329
_005:
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 0x20000, _017
    PrintBufferedMessage
    GoTo _145
_017:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 0x10000, _024
    GoTo _123
_024:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 32768, _035
    PrintMessage BattleStrings_Text_PokemonProtectedItself_Ally, TAG_NICKNAME, 2
    GoTo _145
_035:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 2048, _047
    PrintMessage BattleStrings_Text_PokemonMakesGroundMovesMissByUsingAbility_Ally, TAG_NICKNAME_ABILITY, 2, 2
    GoTo _145
_047:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 0x100000, _063
    UpdateVar OPCODE_SET, BTLVAR_MSG_MOVE_TEMP, 393
    PrintMessage BattleStrings_Text_PokemonEvadesGroundMovesWithAbility_Ally, TAG_NICKNAME_MOVE, 2, 255
    GoTo _145
_063:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 64, _073
    PrintMessage BattleStrings_Text_ButItFailed, TAG_NONE
    GoTo _145
_073:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 0x40000, _085
    PrintMessage BattleStrings_Text_PokemonAvoidedDamageByUsingAbility_Ally, TAG_NICKNAME_ABILITY, 2, 2
    GoTo _145
_085:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 8, _100
    IncrementGameRecord 1, 0, 68
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 2
    GoTo _145
_100:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 0x80000, _112
    PrintMessage BattleStrings_Text_PokemonWasProtectedByAbility_Ally, TAG_NICKNAME_ABILITY, 2, 2
    GoTo _145
_112:
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_MOVE_STATUS_FLAGS, 4096, _123
    PrintMessage BattleStrings_Text_PokemonIsUnaffected_Ally, TAG_NICKNAME, 2
    GoTo _145
_123:
    GetCurrentMoveData 7
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 4, _141
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 8, _141
    PrintMessage BattleStrings_Text_PokemonsAttackMissed_Ally, TAG_NICKNAME, 1
    GoTo _145
_141:
    PrintMessage BattleStrings_Text_PokemonAvoidedTheAttack_Ally, TAG_NICKNAME, 2
_145:
    Wait
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_BATTLE_CTX_STATUS, 0x40000, _155
    Call 57
_155:
    UnlockMoveChoice 1
    Call 61
    End
