#ifndef POKEPLATINUM_CFRU_FIELD_H
#define POKEPLATINUM_CFRU_FIELD_H
#include "savedata.h"

enum CfruFieldOption {
    CFRU_TOOLS_FIRST, CFRU_DEX_STATS, CFRU_WILD_DOUBLES, CFRU_TRAINER_SCALE,
    CFRU_WILD_SCALE, CFRU_HIDE_HP_BARS, CFRU_FIXED_BLACKOUT,
#ifdef CFRU_FOLLOWERS
    CFRU_HIDE_FOLLOWER
#endif
};
int CfruField_Wardrobe(SaveData *save);
int CfruField_Appearance(SaveData *save);
int CfruField_Partner(SaveData *save);
void CfruField_SetOption(SaveData *save, enum CfruFieldOption option, BOOL enabled);
BOOL CfruField_Option(SaveData *save, enum CfruFieldOption option);
#ifdef CFRU_FOLLOWERS
BOOL CfruField_FollowingEnabled(SaveData *save);
void CfruField_SetFollowing(SaveData *save, BOOL enabled);
#endif
int Cfru_ActiveFacilityMode(void);
int Cfru_ActiveFacilityTier(void);
int CfruField_ScaledLevel(SaveData *save, enum CfruFieldOption option, int original);
u32 Cfru_CircusFlags(void);
#endif
