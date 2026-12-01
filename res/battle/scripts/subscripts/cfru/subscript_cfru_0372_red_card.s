#include "macros/btlcmd.inc"

    PrintMessage BattleStrings_Text_Expansion1491, TAG_NONE
    Wait
    WaitButtonABTime 20
    RemoveItem 255
    CfruAction 126, _065
    TryRestoreStatusOnSwitch 2, _019
    UpdateMonData OPCODE_SET, 2, 52, 0
_019:
    DeletePokemon 2
    Wait
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_BATTLE_TYPE, 1, _056
    HealthBoxSlideOut 2
    Wait
    SwitchAndUpdateMon 18
    Wait
    PokemonSendOut 2
    Wait
    HealthBoxSlideIn 2
    Wait
    PrintMessage BattleStrings_Text_PokemonWasDraggedOut_Ally, TAG_NICKNAME, 2
    Wait
    WaitButtonABTime 20
    UpdateVarFromVar OPCODE_SET, BTLVAR_SWITCHED_MON, BTLVAR_DEFENDER
    Call 99
    CfruAction 127, _065
    End
_056:
    FadeOutBattle
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_RESULT_MASK, 5
    CfruAction 127, _065
_065:
    End
