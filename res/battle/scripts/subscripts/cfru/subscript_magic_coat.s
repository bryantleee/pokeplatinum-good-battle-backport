#include "macros/btlcmd.inc"

    CheckAbility 0, 2, 156, _023
    PrintAttackMessage
    Wait
    WaitButtonABTime 10
    PrintMessage BattleStrings_Text_PokemonsMoveWasBouncedBackByMagicCoat_Ally, TAG_NICKNAME_MOVE, 1, 1
    Wait
    WaitButtonABTime 20
    MagicCoat
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 16384
    End
_023:
    PrintAttackMessage
    Wait
    WaitButtonABTime 10
    PrintMessage BattleStrings_Text_Expansion1320, TAG_NONE
    Wait
    WaitButtonABTime 20
    MagicCoat
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 16384
    End
