#include "macros/btlcmd.inc"

    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, 0x780000, _012
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, 0x6000003b
    CalcCrit
    CalcDamage
    End
_012:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, 64
    End
