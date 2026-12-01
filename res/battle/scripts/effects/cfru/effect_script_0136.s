#include "macros/btlcmd.inc"

    CfruAction 144, _014
    PrintMessage BattleStrings_Text_Expansion1517, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
_014:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 3, _051
    BufferMessage BattleStrings_Text_ItStartedToRain, TAG_NONE
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_FIELD_CONDITIONS, 33023
    UpdateVar OPCODE_FLAG_ON, BTLVAR_FIELD_CONDITIONS, 1
    UpdateVar OPCODE_SET, BTLVAR_WEATHER_TURNS, 5
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x2000005d
    CheckItemHoldEffect 1, 1, 112, _050
    GetItemEffectParam 1, 9
    UpdateVarFromVar OPCODE_ADD, BTLVAR_WEATHER_TURNS, BTLVAR_CALC_TEMP
_050:
    End
_051:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
