#include "macros/btlcmd.inc"

    CfruAction 130, _100
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_MOVE_STATUS_FLAGS, 0x10001, _095
    CompareMonDataToValue OPCODE_EQU, 2, 26, 25, _095
    CompareMonDataToValue OPCODE_EQU, 2, 26, 121, _095
    CompareMonDataToValue OPCODE_EQU, 1, 26, 121, _095
    CompareMonDataToValue OPCODE_EQU, 2, 26, 0, _095
    Call 76
    UpdateVarFromVar OPCODE_SET, BTLVAR_SCRIPT_TEMP, BTLVAR_TOTAL_TURNS
    UpdateVar OPCODE_BITWISE_AND, BTLVAR_SCRIPT_TEMP, 1
    UpdateMonDataFromVar OPCODE_SET, 1, 72, 43
    UpdateMonDataFromVar OPCODE_GET, 2, 26, 43
    UpdateMonDataFromVar OPCODE_SET, 1, 26, 43
    CompareVarToValue OPCODE_NEQ, BTLVAR_SCRIPT_TEMP, 112, _085
    UpdateVarFromVar OPCODE_SET, BTLVAR_SCRIPT_TEMP, BTLVAR_TOTAL_TURNS
    UpdateVar OPCODE_ADD, BTLVAR_SCRIPT_TEMP, 1
    UpdateMonDataFromVar OPCODE_SET, 1, 89, 43
    UpdateMonData OPCODE_SET, 1, 96, 0
    UpdateMonData OPCODE_SET, 1, 97, 0
_085:
    PrintMessage BattleStrings_Text_PokemonCopiedPokemonsAbility_AllyAlly, TAG_NICKNAME_NICKNAME_ABILITY, 1, 2, 2
    Wait
    WaitButtonABTime 20
    End
_095:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_100:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
