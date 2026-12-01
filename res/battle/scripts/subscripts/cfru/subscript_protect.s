#include "macros/btlcmd.inc"

    TryProtection _010
    CfruAction 37, _005
_005:
    Call 76
    Call 57
    End
_010:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
