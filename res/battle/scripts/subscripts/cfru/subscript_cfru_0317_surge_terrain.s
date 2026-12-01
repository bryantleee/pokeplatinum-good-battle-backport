#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x80000, _022
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x100000, _029
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x200000, _036
    PrintMessage BattleStrings_Text_Expansion1313, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_022:
    PrintMessage BattleStrings_Text_Expansion1310, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_029:
    PrintMessage BattleStrings_Text_Expansion1311, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_036:
    PrintMessage BattleStrings_Text_Expansion1312, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
