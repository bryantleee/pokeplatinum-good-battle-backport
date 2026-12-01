#ifndef POKEPLATINUM_CFRU_ABILITY_POPUP_H
#define POKEPLATINUM_CFRU_ABILITY_POPUP_H


typedef struct {
    u16 name[11];
    u16 ability;
    u16 species;
    u8 battler;
} CfruAbilityNotice;

typedef struct {
    CfruAbilityNotice entries[4];
    CfruAbilityNotice active;
    u16 background[16 * 4];
    u8 count, frames, cooldown, x, y, width;
} CfruAbilityPopup;

void Cfru_QueueAbilityPopup(void *ctx, int battler, int ability);
void Cfru_QueueScriptAbility(void *ctx, int archive, int script);
int Cfru_RawBattleAbility(void *ctx, int battler);
int Cfru_BattleAbilityName(void *ctx, int battler, int ability);
void Cfru_UpdateAbilityPopup(void *system, void *ctx);

#endif
