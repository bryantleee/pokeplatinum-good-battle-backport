#include "macros/btlcmd.inc"

    CfruAction 44, _023
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 1026, _014
    BufferMessage BattleStrings_Text_PokemonBecameTheCenterOfAttention_Ally, TAG_NICKNAME, 1
    GoTo _018
_014:
    BufferMessage BattleStrings_Text_PokemonBecameTheCenterOfAttention_Ally, TAG_NICKNAME, 2
_018:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x2000005a
    End
_023:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
