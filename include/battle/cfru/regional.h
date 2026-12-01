#ifndef POKEPLATINUM_CFRU_REGIONAL_H
#define POKEPLATINUM_CFRU_REGIONAL_H


void Cfru_SetPartyForm(Pokemon *mon, int species, int form);
void Cfru_SetMaxArtwork(int battler, int species, int form, u32 personality);
int Cfru_MaxArtwork(int species, u32 personality);
BOOL Cfru_UpdateZenMode(void *context, int battler);
BOOL Cfru_PastelVeil(void *context, int battler);
BOOL Cfru_InheritPartnerAbility(void *context, int fainted);
void Cfru_Mimicry(void *context);
void Cfru_ClearScreens(void *context);
u16 Cfru_HisuiStoneEvolution(int species, int item);
u16 Cfru_HisuiProgressEvolution(int species, int form, int progress);
void Cfru_HisuiRecoil(u8 *ctx, int battler, int damage);
int Cfru_ItemForm(int species, int item);
BOOL Cfru_GenderForm(int species);
int Cfru_FormBeforeMove(void *ctx, int battler, int move);
int Cfru_FormOnEntry(void *ctx, int battler, int ability);
int Cfru_FormEndTurn(void *ctx, int battler, int ability);
void Cfru_FormMoveResult(void *ctx);
BOOL Cfru_FormOnKnockout(void *ctx, int battler);
int Cfru_GulpHit(void *context, int target);
BOOL Cfru_GulpParalysis(void *context);
int Cfru_BlockFormDamage(void *ctx, int battler, int move);
int Cfru_RegionalIndex(int species, int form);
int Cfru_RegionalHidden(int index);
int Cfru_RegionalEvolutionForm(int species, int form, int target);
void Cfru_RegionalEvolutions(int species, int form, struct Evolution *entries);
void Cfru_RecordEvolutionItem(struct Pokemon *mon, int item);
u8 Cfru_TakeEvolutionForm(struct BoxPokemon *mon);

void Cfru_BeginIllusion(void *system, u8 *ctx, int battler, int slot);
BOOL Cfru_BreakIllusion(void *system, u8 *ctx, int battler);
struct Pokemon *Cfru_PresentedMon(void *system, int battler, int slot);
u32 Cfru_IllusionMessageBattler(u8 *ctx, int battler);
void Cfru_IllusionPacket(void *system, int channel, int battler, u8 *packet);
BOOL Cfru_CanMirror(void *ctx);
BOOL Cfru_BeginMirror(void *ctx);
void Cfru_EndMirror(void *ctx);
BOOL Cfru_BlocksMajorStatus(void *ctx, int target, BOOL sleep);
#endif
