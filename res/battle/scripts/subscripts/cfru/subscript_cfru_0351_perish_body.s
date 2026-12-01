#include "macros/btlcmd.inc"

    CompareMonDataToValue OPCODE_FLAG_SET, 1, 59, 32, _016
    UpdateMonData OPCODE_FLAG_ON, 1, 59, 32
    UpdateMonData OPCODE_SET, 1, 66, 3
_016:
    CompareMonDataToValue OPCODE_FLAG_SET, 2, 59, 32, _032
    UpdateMonData OPCODE_FLAG_ON, 2, 59, 32
    UpdateMonData OPCODE_SET, 2, 66, 3
_032:
    PrintMessage BattleStrings_Text_Expansion1426, TAG_NONE
    Wait
    WaitButtonABTime 20
    End
