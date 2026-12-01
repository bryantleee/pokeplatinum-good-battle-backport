#ifndef POKEPLATINUM_CFRU_MEGA_H
#define POKEPLATINUM_CFRU_MEGA_H


typedef struct {
    u16 species;
    u16 stone;
    u8 form;
    u8 baseStats[5];
    u8 types[2];
    u8 ability;
} CfruMegaForm;

typedef struct {
    struct Party *owner;
    struct Pokemon *mon;
    const CfruMegaForm *form;
} CfruMegaUser;

typedef struct {
    u32 pid;
    u16 species;
    u8 form, gender, shiny, slot, ball;
} CfruIllusion;

typedef struct {
    CfruMegaUser used[4];
    void *system;
    u8 request;
    u8 checkEntryAbilities;
    u8 zRequest;
    u8 maxRequest;
    u8 gmaxRequest;
    u8 activeZ;
    u8 raidStars;
    u8 primalWeather;
    u8 primalOwner;
    u8 shieldHits;
    u8 shieldWaves;
    u8 raidNotice;
    u8 raidEnded;
    u8 replacementHeal;
    u8 endMaxMask;
    u8 pendingItem[4];
    u16 gemMove[4], consumedGem[4];
    u8 maxGuard;
    u8 chipTurns[2];
    u8 chipType[2];
    u8 steelHazard;
    u8 goldrushUses;
    u8 facilityWelcome;
    u32 announcedCircus;
    u32 chipStamp[4];
    u8 maxTurns[4];
    u8 hpMultiplier[4];
    u16 formHpBonus[4];
    struct { struct Pokemon *mon; u16 trueHp; u16 savedHp; u8 form; } persistentForm[PARTY_SIZE * 4];
    u8 originalForm[4];
    u8 mimicryMask, pendingForm, iceHail, gulpForm;
    struct Pokemon *iceBroken[PARTY_SIZE * 4];
    u8 mimicryTypes[4][2];
    struct Party *zUsed[4];
    struct Party *maxUsed[4];
    struct { struct Pokemon *mon; u16 original; } tradedItems[PARTY_SIZE * 4];
    struct { u8 pending, originalUser, originalTarget; u16 move; u32 battleStatus, battleStatus2, result; } dance;
    u8 mirrorSource, mirrorDefender, mirrorStatTarget;
    CfruIllusion illusion[4];
    u8 illusionNotice;
    u8 trainerSlides, gasStage;
    u8 devolutionPending, devolutionOldAttacker, devolutionOldTarget;
    u32 devolutionOldTemp;
    u8 statResponse;
    u8 savedStatEffect, savedStatChange;
    u8 previousAbilityAttacker, previousAbilityTarget;
    u8 cheekPouch, firstBallFailed, emergencyExit;
    u8 emergencySlot[4];
    u16 copiedAbility[4];
    u8 copiedAbilityByte[4];
    u8 switchItemMask, switchItemHolder, switchItemAttacker, switchItemTarget;
    u8 switchItemSource[4], switchItemSlot[4], switchItemSourceSlot[4];
    u16 failedBall;
    u8 moodyLower;
    u8 disguiseNotice;
    struct Pokemon *brokenDisguises[PARTY_SIZE * 4];
    CfruAbilityPopup abilityPopup;
} CfruMegaState;

void Cfru_RestoreDisguise(void *context, int battler, struct Pokemon *mon);
const CfruMegaForm *Cfru_FusedForm(int species, int form);
void Cfru_FusionPersonal(int species, int form, struct BaseStats *personal);
const CfruMegaForm *Cfru_MegaFormForStone(u16 species, u16 stone, const u16 moves[4]);
BOOL Cfru_DrawMega(struct SomeDrawPokemonStruct *draw, int species, int facing, int shiny, int form);

#endif
