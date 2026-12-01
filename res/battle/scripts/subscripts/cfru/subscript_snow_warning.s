#include "macros/btlcmd.inc"

    PlayBattleAnimation 3, 20
    Wait
    WaitButtonABTime 10
    PrintMessage BattleStrings_Text_PokemonsAbilityWhippedUpAHailstorm_Ally, TAG_NICKNAME_ABILITY, 255, 21
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_FIELD_CONDITIONS, 33023
    UpdateVar OPCODE_FLAG_ON, BTLVAR_FIELD_CONDITIONS, 64
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 5
    CheckItemHoldEffect 1, 255, 109, _035
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 8
_035:
    End
