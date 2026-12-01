#ifndef POKEPLATINUM_CFRU_GIMMICK_H
#define POKEPLATINUM_CFRU_GIMMICK_H

typedef struct {
    u16 species;
    u8 baseForm, battleForm, type;
    u16 move;
} GmaxForm;
const GmaxForm *Cfru_GmaxForm(int species, int form, BOOL transformed);
struct Pokemon;
BOOL Cfru_UseMaxPowder(struct Pokemon *mon, BOOL apply);

void Cfru_GimmickInput(u8 *ctx, int battler, int menu, u32 buttons);
BOOL Cfru_PrepareGimmick(void *system, u8 *ctx);
void Cfru_SyncPrimalWeather(void *ctx, int entered);
int Cfru_PrimalImmunity(void *ctx, int type);
int Cfru_FormDamage(void *ctx, int attacker, int target, int damage, int type);
void Cfru_GimmickOnLoad(void *system, u8 *ctx, int battler);
u32 Cfru_ConvertMove(u8 *ctx, int battler, u32 move);
BOOL Cfru_CanGiveHeldItem(void *ctx, int giver, int receiver);
BOOL Cfru_GiveHeldItem(void *system, void *ctx, int giver, int receiver);
void Cfru_Symbiosis(void *system, u8 *ctx, int receiver);
BOOL Cfru_IsCopiedDance(u8 *ctx);
BOOL Cfru_TryDancer(void *system, u8 *ctx);
BOOL Cfru_Magician(void *system, u8 *ctx);
int Cfru_ItemLocked(u8 *ctx, int battler);
BOOL Cfru_SteelsurgeDamage(u8 *ctx, int battler);
void Cfru_GmaxRandomStatus(u8 *ctx,int move);
void Cfru_RaidDamage(u8 *ctx);
void Cfru_GimmickPartyHP(u8 *ctx, int battler, u8 *packet);
struct Pokemon;
u16 Cfru_SelectRaidDen(int stars, unsigned seed, BOOL reroll);
void Cfru_ConfigureRaidPokemon(struct Pokemon *mon);
BOOL Cfru_RaidWantsGmax(void);
void Cfru_SnapshotRaid(struct Pokemon *mon, u8 stars);
void Cfru_RaidOutcome(int outcome);
BOOL Cfru_RaidCatchBlocked(void *ctx);
void Cfru_SetPendingRaid(u16 species, u8 stars);
u8 Cfru_TakePendingRaid(u16 species);
#endif
