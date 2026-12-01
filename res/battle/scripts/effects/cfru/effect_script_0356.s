#include "macros/btlcmd.inc"

    CfruAction 50, _006
    Call 76
    End
_006:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
