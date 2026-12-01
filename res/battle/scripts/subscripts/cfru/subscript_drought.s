#include "macros/btlcmd.inc"

    PlayBattleAnimation 3, 22
    Wait
    PrintMessage BattleStrings_Text_PokemonsAbilityIntensifiedTheSunsRays_Ally, TAG_NICKNAME_ABILITY, 255, 21
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_FIELD_CONDITIONS, 33023
    UpdateVar OPCODE_FLAG_ON, BTLVAR_FIELD_CONDITIONS, 16
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 5
    CheckItemHoldEffect 1, 255, 111, _033
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 8
_033:
    End
