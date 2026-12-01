#include "macros/btlcmd.inc"

    ChangeForm 2
    Wait
    PrintMessage BattleStrings_Text_Expansion1424, TAG_NONE
    Wait
    WaitButtonABTime 20
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    CfruAction 113, _025
    Call 31
    End
_025:
    Call 12
    End
