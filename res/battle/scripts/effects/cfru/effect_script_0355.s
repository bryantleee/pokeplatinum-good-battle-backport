#include "macros/btlcmd.inc"

    CfruAction 49, _006
    CalcCrit
    CalcDamage
    End
_006:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
