#include "macros/btlcmd.inc"

    Transform
    ChangeForm 1
    Wait
    PrintMessage BattleStrings_Text_PokemonTransformedIntoPokemon_AllyAlly, TAG_NICKNAME_POKE, 1, 2
    Wait
    WaitButtonABTime 20
    CfruAction 115, _015
_015:
    End
