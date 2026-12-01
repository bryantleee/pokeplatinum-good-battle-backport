#include "macros/btlcmd.inc"

    CfruAction 144, _010
    PrintMessage BattleStrings_Text_Expansion1517, TAG_NONE
    Wait
    WaitButtonABTime 20
    End
_010:
    PlayBattleAnimation 3, 19
    Wait
    PrintMessage BattleStrings_Text_PokemonsAbilityMadeItRain_Ally, TAG_NICKNAME_ABILITY, 255, 21
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_FIELD_CONDITIONS, 33023
    UpdateVar OPCODE_FLAG_ON, BTLVAR_FIELD_CONDITIONS, 1
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 5
    CheckItemHoldEffect 1, 255, 112, _043
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 8
_043:
    End
