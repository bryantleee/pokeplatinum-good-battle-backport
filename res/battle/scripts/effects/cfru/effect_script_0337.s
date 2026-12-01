#include "macros/btlcmd.inc"

    CfruAction 26, _012
    Call 76
    PrintMessage BattleStrings_Text_Expansion1319, TAG_NONE
    Wait
    WaitButtonABTime 30
    End
_012:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
