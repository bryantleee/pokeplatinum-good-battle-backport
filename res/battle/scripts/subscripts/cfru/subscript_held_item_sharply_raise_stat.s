#include "macros/btlcmd.inc"

    PlayBattleAnimation 255, 10
    Wait
    WaitButtonABTime 10
    PlayBattleAnimation 255, 12
    Wait
    PrintMessage BattleStrings_Text_TheItemSharplyRaisedPokemonsStat_Ally, TAG_NICKNAME_ITEM_STAT, 255, 255, 255
    Wait
    WaitButtonABTime 20
    UpdateVar OPCODE_SET, BTLVAR_SCRIPT_TEMP, 18
    UpdateVarFromVar OPCODE_ADD, BTLVAR_SCRIPT_TEMP, BTLVAR_MSG_TEMP
    CfruAction 120, _030
_030:
    UpdateMonData OPCODE_ADD, 255, 100, 2
    CompareMonDataToValue OPCODE_LTE, 255, 100, 12, _046
    UpdateMonData OPCODE_SET, 255, 100, 12
_046:
    Call 290
    End
