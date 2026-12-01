#ifndef POKEPLATINUM_CFRU_REACTIVE_ITEMS_H
#define POKEPLATINUM_CFRU_REACTIVE_ITEMS_H

int Cfru_GemPower(void *ctx, int move, int power, int type, int user);
BOOL Cfru_BeginGemHit(void *ctx);
BOOL Cfru_RoseliApplies(void *ctx);
int Cfru_ReactiveHitItem(void *ctx, int item, int battler);
void Cfru_RecordMoveItem(void *ctx);
void Cfru_RecordIntimidateItem(void *ctx, int battler);
int Cfru_ReadyReactiveItem(void *ctx, int battler);
#endif
