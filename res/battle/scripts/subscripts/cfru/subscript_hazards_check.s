#include "macros/btlcmd.inc"

    CheckItemHoldEffect 0, 6, 562, _151
    CfruAction 101, _024
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_SWITCHED_MON
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PrintMessage BattleStrings_Text_Expansion1333, TAG_NONE
    Wait
    WaitButtonABTime 20
_024:
    CfruAction 36, _029
    Call 12
_029:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 28672, _045
    CompareMonDataToValue OPCODE_FLAG_SET, 6, 59, 1024, _045
    CheckItemHoldEffect 0, 6, 561, _131
_045:
    CheckAbility 0, 6, 98, _151
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, 28672, _083
    CheckItemHoldEffect 0, 6, 105, _083
    CheckAbility 0, 6, 26, _131
    CompareMonDataToValue OPCODE_EQU, 6, 27, 2, _131
    CompareMonDataToValue OPCODE_EQU, 6, 28, 2, _131
    CompareMonDataToValue OPCODE_FLAG_SET, 6, 59, 0x8000000, _131
_083:
    CheckToxicSpikes 6, _111
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 2, _109
    CompareVarToValue OPCODE_EQU, BTLVAR_CALC_TEMP, 1, _105
    PrintMessage BattleStrings_Text_ThePoisonSpikesDisappearedFromAroundYourTeamsFeet, TAG_NONE_SIDE_CONSCIOUS, 6
    Wait
    WaitButtonABTime 20
    GoTo _111
_105:
    Call 22
    GoTo _111
_109:
    Call 47
_111:
    CheckSpikes 6, _131
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_SWITCHED_MON
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PrintMessage BattleStrings_Text_PokemonIsHurtByTheSpikes_Ally, TAG_NICKNAME, 6
    Wait
    WaitButtonABTime 20
_131:
    CheckStealthRock 6, _151
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_SWITCHED_MON
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PrintMessage BattleStrings_Text_PointedStonesDugIntoPokemon_Ally, TAG_NICKNAME, 6
    Wait
    WaitButtonABTime 20
_151:
    End
