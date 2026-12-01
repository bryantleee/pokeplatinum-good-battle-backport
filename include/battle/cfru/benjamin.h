#ifndef POKEPLATINUM_CFRU_BENJAMIN_H
#define POKEPLATINUM_CFRU_BENJAMIN_H
int Cfru_PreviousBattleStage(int species, int form);
BOOL Cfru_TryDevolve(void *system, u8 *ctx, int battler);
BOOL Cfru_ShowDevolution(u8 *ctx, int nextCommand);
BOOL Cfru_DevolveSelfDestruct(void *system, u8 *ctx);
BOOL Cfru_DevolutionAbility(void *system, u8 *ctx);
#endif
