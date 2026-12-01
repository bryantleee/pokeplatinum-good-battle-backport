#include "macros/btlcmd.inc"

    UpdateMonData OPCODE_SET, 255, 52, 0
    UpdateMonData OPCODE_FLAG_OFF, 255, 53, 0x8000000
    PrintMessage BattleStrings_Text_Expansion1345, TAG_NONE
    Wait
    SetHealthBoxStatusIcon 255, 0
    WaitButtonABTime 20
    End
