#include "macros/btlcmd.inc"

    CfruAction 24, _003
_003:
    IncrementGameRecord 5, 1, 41
    IncrementGameRecord 5, 0, 69
    PlayFaintAnimation
    Wait
    HealthBoxSlideOut 5
    PrintMessage BattleStrings_Text_PokemonFainted_Ally, TAG_NICKNAME, 5
    Wait
    WaitButtonABTime 20
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS_2, 1, _027
_027:
    CfruAction 111, _032
    Call 349
_032:
    CfruAction 112, _037
    Call 350
_037:
    CfruAction 90, _042
    Call 12
_042:
    CfruAction 91, _047
    Call 12
_047:
    CfruAction 92, _052
    Call 12
_052:
    CfruAction 93, _057
    Call 12
_057:
    CfruAction 95, _062
    Call 41
_062:
    End
