#ifdef CFRU
#include "cfru_field.h"
#endif
#include "field_overworld_state.h"

#include <nitro.h>
#include <string.h>

#include "struct_defs/player_data.h"

#include "field/field_system.h"

#include "location.h"
#include "map_object.h"
#include "overworld_map_history.h"
#include "player_avatar.h"
#include "savedata.h"
#include "spawn_locations.h"

int FieldOverworldState_Size(void)
{
    return sizeof(FieldOverworldState);
}

int FieldOverworldSave_Size(void)
{
    return sizeof(FieldOverworldSave);
}

void FieldOverworldSave_Init(FieldOverworldSave *fieldSave)
{
    MI_CpuClear32(fieldSave, sizeof(FieldOverworldSave));
}

void FieldOverworldState_Init(FieldOverworldState *fieldState)
{
    memset(fieldState, 0, sizeof(FieldOverworldState));

    OverworldMapHistory_Clear(&fieldState->mapHistory);
    PlayerData_Init(&fieldState->playerData);

    fieldState->blackOutWarpId = FieldOverworldState_GetDefaultWarpID();
}

Location *FieldOverworldState_GetPlayerLocation(FieldOverworldState *fieldState)
{
    return &fieldState->player;
}

Location *FieldOverworldState_GetEntranceLocation(FieldOverworldState *fieldState)
{
    return &fieldState->entrance;
}

Location *FieldOverworldState_GetPrevLocation(FieldOverworldState *fieldState)
{
    return &fieldState->previous;
}

Location *FieldOverworldState_GetExitLocation(FieldOverworldState *fieldState)
{
    return &fieldState->exit;
}

Location *FieldOverworldState_GetSpecialLocation(FieldOverworldState *fieldState)
{
    return &fieldState->special;
}

void FieldOverworldState_SetSpecialLocation(FieldOverworldState *fieldState, Location *location)
{
    fieldState->special = *location;
    return;
}

u16 *FieldOverworldState_GetSpecialBGM(FieldOverworldState *fieldState)
{
    return &fieldState->bgm;
}

u16 FieldOverworldState_GetWeather(const FieldOverworldState *fieldState)
{
    return fieldState->weather;
}

void FieldOverworldState_SetWeather(FieldOverworldState *fieldState, u16 weather)
{
    fieldState->weather = weather;
}

u16 FieldOverworldState_GetBlackOutWarpId(const FieldOverworldState *fieldState)
{
#ifdef CFRU
    if (fieldState->padding_9A[0] & (1 << CFRU_FIXED_BLACKOUT))
        return fieldState->padding_9A[3] | (fieldState->padding_9A[4] << 8);
#endif
    return fieldState->blackOutWarpId;
}

void FieldOverworldState_SetBlackOutWarpId(FieldOverworldState *fieldState, u16 blackOutWarpId)
{
    fieldState->blackOutWarpId = blackOutWarpId;
}

OverworldMapHistory *FieldOverworldState_GetMapHistory(FieldOverworldState *fieldState)
{
    return &fieldState->mapHistory;
}

int FieldOverworldState_GetCameraType(const FieldOverworldState *fieldState)
{
    return fieldState->cameraType;
}

void FieldOverworldState_SetCameraType(FieldOverworldState *fieldState, int type)
{
    fieldState->cameraType = type;
}

PlayerData *FieldOverworldState_GetPlayerData(FieldOverworldState *fieldState)
{
    return &fieldState->playerData;
}

u16 *FieldOverworldState_GetSafariBallCount(FieldOverworldState *fieldState)
{
    return &fieldState->safariBalls;
}

u16 *FieldOverworldState_GetSafariStepCount(FieldOverworldState *fieldState)
{
    return &fieldState->safariSteps;
}

u16 *FieldOverworldState_GetPoisonStepCount(FieldOverworldState *fieldState)
{
    return &fieldState->poisonSteps;
}

FieldOverworldState *SaveData_GetFieldOverworldState(SaveData *saveData)
{
    return SaveData_SaveTable(saveData, SAVE_TABLE_ENTRY_FIELD_PLAYER_STATE);
}

FieldOverworldSave *SaveData_GetFieldOverworldSave(SaveData *saveData)
{
    return SaveData_SaveTable(saveData, SAVE_TABLE_ENTRY_FIELD_OVERWORLD_STATE);
}

void FieldSystem_SaveObjects(FieldSystem *fieldSystem)
{
    MapObjectSave *mapObjSave = ((FieldOverworldSave *)SaveData_GetFieldOverworldSave(fieldSystem->saveData))->unk_00;
    MapObjectMan_SaveAll(fieldSystem, fieldSystem->mapObjMan, mapObjSave, 64);
}

void FieldSystem_LoadObjects(FieldSystem *fieldSystem)
{
    MapObjectSave *mapObjSave = ((FieldOverworldSave *)SaveData_GetFieldOverworldSave(fieldSystem->saveData))->unk_00;
    MapObjectMan_LoadAllObjects(fieldSystem->mapObjMan, mapObjSave, 64);
}

#ifdef CFRU

BOOL CfruField_Option(SaveData *save, enum CfruFieldOption option)
{
    return (SaveData_GetFieldOverworldState(save)->padding_9A[0] & (1 << option)) != 0;
}
int CfruField_Wardrobe(SaveData *save) { return SaveData_GetFieldOverworldState(save)->padding_9A[1] & 15; }
int CfruField_Appearance(SaveData *save) { return SaveData_GetFieldOverworldState(save)->padding_9A[1] >> 4; }
int CfruField_Partner(SaveData *save) { return SaveData_GetFieldOverworldState(save)->padding_9A[2]; }
void CfruField_SetOption(SaveData *save, enum CfruFieldOption option, BOOL enabled)
{
    u8 *settings = SaveData_GetFieldOverworldState(save)->padding_9A;
    if (enabled) settings[0] |= 1 << option;
    else settings[0] &= ~(1 << option);
}
#ifdef CFRU_FOLLOWERS
BOOL CfruField_FollowingEnabled(SaveData *save) { return !CfruField_Option(save, CFRU_HIDE_FOLLOWER); }
void CfruField_SetFollowing(SaveData *save, BOOL enabled) { CfruField_SetOption(save, CFRU_HIDE_FOLLOWER, !enabled); }
#endif
#include "party.h"
#include "pokemon.h"
int CfruField_ScaledLevel(SaveData *save, enum CfruFieldOption option, int original)
{
    if (!CfruField_Option(save, option)) return original;
    Party *party = SaveData_GetParty(save);
    int level = 0;
    for (int slot = 0; slot < Party_GetCurrentCount(party); ++slot) {
        Pokemon *mon = Party_GetPokemonBySlotIndex(party, slot);
        if (Pokemon_GetValue(mon, MON_DATA_IS_EGG, NULL)) continue;
        int candidate = Pokemon_GetValue(mon, MON_DATA_LEVEL, NULL);
        if (!level || (option == CFRU_WILD_SCALE ? level > candidate : level < candidate)) level = candidate;
    }
    return level ? level : original;
}
#endif
