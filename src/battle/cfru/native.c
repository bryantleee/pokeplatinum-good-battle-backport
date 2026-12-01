#ifdef CFRU
#include "battle/cfru/engine.h"
#include "battle/battle_context.h"
#include <stddef.h>
#include "battle/battle_lib.h"
#include "battle/cfru/battle.h"

// The battle algorithms share the retail DS battle-mon layout and selected
// positions in the interpreter. Fail at compile time if either ABI changes.
#define CFRU_VERIFY_OFFSET(field, offset) typedef char CfruOffset_##field[(offsetof(BattleContext, field) == offset) ? 1 : -1]
CFRU_VERIFY_OFFSET(attacker, 0x64);
CFRU_VERIFY_OFFSET(defender, 0x6C);
CFRU_VERIFY_OFFSET(scriptCursor, 0xB4);
CFRU_VERIFY_OFFSET(totalTurns, 0x150);
CFRU_VERIFY_OFFSET(fieldConditionsMask, 0x180);
CFRU_VERIFY_OFFSET(battleStatusMask, 0x213C);
CFRU_VERIFY_OFFSET(battleScript, 0x2700);
CFRU_VERIFY_OFFSET(battleMons, 0x2D40);
CFRU_VERIFY_OFFSET(moveCur, 0x3044);
CFRU_VERIFY_OFFSET(selectedPartySlot, 0x219C);
CFRU_VERIFY_OFFSET(aiSwitchedPartySlot, 0x21A4);
#define CFRU_VERIFY_AI(field, offset) typedef char CfruAI_##field[(offsetof(BattleContext, aiContext) + offsetof(AIContext, field) == offset) ? 1 : -1]
CFRU_VERIFY_AI(moveScore, 0x358);
CFRU_VERIFY_AI(battlerMoves, 0x370);
CFRU_VERIFY_AI(battlerAbilities, 0x390);
CFRU_VERIFY_AI(battlerHeldItems, 0x394);
CFRU_VERIFY_AI(defender, 0x3D0);
CFRU_VERIFY_OFFSET(cfruMoves, 0x3158);
typedef char CfruBattleMonSize[(sizeof(BattleMon) == 0xC0) ? 1 : -1];

const u32 gCfruBattleContextSize = sizeof(BattleContext);

MoveTable *Cfru_GetMoveTable(void *ctx)
{
    return ((BattleContext *)ctx)->aiContext.moveTable;
}

int Cfru_Subscript(int script)
{
    return script >= 293 ? script + 4 : script;
}

void Cfru_LoadScript(void *ctx, int narc, int script)
{
    BattleSystem_LoadScript(ctx, narc, narc == NARC_INDEX_BATTLE__SKILL__SUB_SEQ ? Cfru_Subscript(script) : script);
}

void Cfru_CallScript(void *ctx, int narc, int script)
{
    BattleSystem_CallScript(ctx, narc, narc == NARC_INDEX_BATTLE__SKILL__SUB_SEQ ? Cfru_Subscript(script) : script);
}

u16 Cfru_ModifyStatByNature(u8 nature, u16 stat, u8 index);
u16 Cfru_ModifyStatByNature(u8 nature, u16 stat, u8 index)
{
    int affinity = Pokemon_GetStatAffinityOf(nature, index);
    return stat * (100 + 10 * affinity) / 100;
}
#endif
