#include <nitro.h>
#include <string.h>
#include "pokemon.h"
#include "party.h"
#include "pc_boxes.h"
#include "pokedex.h"
#include "save_player.h"
#include "savedata/save_table.h"
#include "field_overworld_state.h"
#include "map_header.h"
#include "rtc.h"
#include "math_util.h"
#include "constants/cfru_data.h"
#include "battle/cfru/gimmick.h"

int Cfru_HiddenAbility(int species, int form);
int Cfru_AbilityMessage(int species, int ability, int form);
BOOL Cfru_SetHiddenAbility(BoxPokemon *mon);
BOOL Cfru_GenderForm(int species);
#define CR_GAME 12
#define CrParty SaveData_GetParty
#define CrCountParty Party_GetCurrentCount
#define CrGetPartyMon Party_GetPokemonBySlotIndex
#define CrAddParty Party_AddPokemon
#define CrReplaceParty Party_AddPokemonBySlotIndex
#define CrStore(ctx, box) PCBoxes_TryStoreBoxMon(SaveData_GetPCBoxes(ctx), box)
#define CrCaught(ctx, mon) Pokedex_Capture(SaveData_GetPokedex(ctx), mon)
#define CrProfile SaveData_GetTrainerInfo
#define CrNameOT TrainerInfo_Name
#define CrIdOT TrainerInfo_ID
#define CrSexOT TrainerInfo_Gender
#define CrLang TrainerInfo_Language
#define CrDate GetCurrentDate
#define CrRoll LCRNG_Next
#define CrPersonal SpeciesData_GetFormValue
#define CrRatio SPECIES_DATA_GENDER_RATIO
#define CrFriend SPECIES_DATA_BASE_FRIENDSHIP
#define CrAbility1 SPECIES_DATA_ABILITY_1
#define CrAbility2 SPECIES_DATA_ABILITY_2
#define CrHPBase SPECIES_DATA_BASE_HP
#define CrCreate(mon,sp,lv,pid,ot) Pokemon_InitWith(mon,sp,lv,0,TRUE,pid,OTID_SET,ot)
#define CrSet Pokemon_SetValue
#define CrGet Pokemon_GetValue
#define CrCaptureData(mon,p,ball,loc,terrain) Pokemon_UpdateAfterCatch(mon,p,ball,loc,terrain,HEAP_ID_JOURNAL)
#define CrRecalc Pokemon_CalcLevelAndStats
#define CrLearnset Pokemon_LoadLevelUpMovesOf
#define CrNickname MON_DATA_NICKNAME_AND_FLAG
#define CrBoxLock Pokemon_EnterDecryptionContext
#define CrBoxUnlock Pokemon_ExitDecryptionContext
#define CrMap(ctx) MapHeader_GetMapLabelTextID(FieldOverworldState_GetPlayerLocation(SaveData_GetFieldOverworldState(ctx))->mapHeaderID)
#define CrSaveChanged() SaveData_SetFullSaveRequired()

#include "generated/items.h"
#include "generated/species.h"
#include "cfru_species.h"
