#include "macros/btlcmd.inc"

    CfruAction 78, _016
    Call 76
    CfruAction 17, _010
    Call 2
_010:
    CfruAction 18, _015
    Call 2
_015:
    End
_016:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
