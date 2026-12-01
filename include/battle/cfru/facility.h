#ifndef POKEPLATINUM_CFRU_FACILITY_H
#define POKEPLATINUM_CFRU_FACILITY_H

enum CfruFacility {
    FACILITY_NONE, FACILITY_SINGLES, FACILITY_DOUBLES, FACILITY_INVERSE, FACILITY_SKY,
    FACILITY_SANDS, FACILITY_CIRCUS, FACILITY_MINE
};

enum CfruFacility Cfru_FacilityMode(void);
int Cfru_FacilityGimmick(void);
enum CfruMineRule { MINE_STANDARD, MINE_CAMOMONS, MINE_SCALEMONS, MINE_350_CUP, MINE_AVERAGE,
    MINE_BENJAMIN, MINE_LITTLE, MINE_LITTLE_CAMO, MINE_UBER, MINE_UBER_CAMO };
typedef struct {
    u16 species,item,moves[4];
    u8 form,ability;
} CfruMineEntry;
typedef struct {
    u8 rule,level,size,doubles,rental,inverse,dynamax;
} CfruMineRound;
int Cfru_MineDynamax(void);
BOOL Cfru_MineCamo(int rule);
BOOL Cfru_MinePowerDoubles(int species);
int Cfru_MineBaseStat(int rule,int species,int stat,int base,int hp,int total);
void Cfru_ApplyMineTypes(u8 *ctx,u8 *mon);
BOOL Cfru_MineAllows(const CfruMineEntry *entry,int rule,BOOL doubles);
BOOL Cfru_MineGroupAllows(const CfruMineEntry *entry,int group);
void Cfru_RollMineRound(int group,int streak,CfruMineRound *round);
int Cfru_MineRosterPool(int rule,u32 roll);
BOOL Cfru_MineRosterAllows(const CfruMineEntry *entry,int rule,int pool);
enum CfruMineRule Cfru_MineRule(void);
u32 Cfru_CircusFlags(void);
BOOL Cfru_CircusMagnetism(void *context, int battler);
int Cfru_BadThoughts(u8 *ctx, int battler);
void Cfru_SandsReplacement(void *system,u8 *ctx,int battler,int forced,int partyMode,int slot);
BOOL Cfru_SandsSelect(void *system, u8 *ctx, int battler);
BOOL Cfru_FacilityInverse(void);
BOOL Cfru_FrontierWelcome(void *system, u8 *ctx);
void Cfru_ApplyMineStats(Pokemon *mon, enum CfruMineRule rule);
void Cfru_RefreshCircus(u8 *ctx);
void Cfru_ApplyFacilityRules(void *system, u8 *ctx, int battler);
u16 Cfru_FacilityStreak(unsigned int format, BOOL finish, BOOL win);
#endif
