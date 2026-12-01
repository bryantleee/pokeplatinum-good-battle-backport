#include "macros/btlcmd.inc"

    TryReplaceFaintedMon 6, 1, _023
    PrintRecallMessage 6
    Wait
    RecallPokemon 6
    Wait
    HealthBoxSlideOut 6
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS_2, 16
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, 128
    GoToSubscript 10
_023:
    End
