#include "macros/btlcmd.inc"

    CheckAbility 0, 1, 69, _042
    CheckAbility 0, 1, 98, _042
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateVarFromVar OPCODE_SET, BTLVAR_HP_CALC_TEMP, BTLVAR_HIT_DAMAGE
    CompareVarToValue OPCODE_EQU, BTLVAR_HP_CALC_TEMP, 0, _026
    DivideVarByValue BTLVAR_HP_CALC_TEMP, 3
_026:
    CfruAction 135, _029
_029:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, 64
    Call 2
    PrintMessage BattleStrings_Text_PokemonIsHitWithRecoil_Ally, TAG_NICKNAME, 1
    Wait
    WaitButtonABTime 20
_042:
    End
