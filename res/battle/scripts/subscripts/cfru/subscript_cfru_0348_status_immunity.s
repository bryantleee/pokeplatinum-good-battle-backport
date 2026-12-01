#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_NEQ, BTLVAR_SIDE_EFFECT_TYPE, 1, _020
    PrintAttackMessage
    Wait
    WaitButtonABTime 20
    PrintMessage BattleStrings_Text_ItDoesntAffectPokemon_Ally, TAG_NICKNAME, 7
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, -2147483648
_020:
    End
