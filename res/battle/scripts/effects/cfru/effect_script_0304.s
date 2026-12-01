#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 919, _032
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 920, _049
    CompareVarToValue OPCODE_EQU, BTLVAR_CURRENT_MOVE, 921, _066
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x400000, _083
    Call 76
    CfruAction 11, _083
    PrintMessage BattleStrings_Text_Expansion1313, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_032:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x80000, _083
    Call 76
    CfruAction 11, _083
    PrintMessage BattleStrings_Text_Expansion1310, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_049:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x100000, _083
    Call 76
    CfruAction 11, _083
    PrintMessage BattleStrings_Text_Expansion1311, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_066:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 0x200000, _083
    Call 76
    CfruAction 11, _083
    PrintMessage BattleStrings_Text_Expansion1312, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_083:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
