#ifndef POKEPLATINUM_CFRU_ENGINE_H
#define POKEPLATINUM_CFRU_ENGINE_H

#include "constants/battle.h"
#include "constants/heap.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "generated/abilities.h"
#include "constants/cfru_data.h"
#include "constants/narc.h"
#include "system.h"
#include "item.h"
#include "party.h"
#include "pokemon.h"
#include "math_util.h"
#include "move_table.h"
#include "bag.h"

#define GetMonData Pokemon_GetValue
#define SetMonData Pokemon_SetValue
#define GetMonNature Pokemon_GetNature
#define GetMonBaseStat_HandleFormConversion SpeciesData_GetFormValue
#define LCRandom LCRNG_Next
#define ItemIdIsBerry Item_IsBerry
#define PARTY_SIZE MAX_PARTY_SIZE
#define NUM_MOVES (MAX_MOVES - 1)
#define TYPE_NONE 255
#define MOVE_SELF_DESTRUCT MOVE_SELFDESTRUCT
#define MOVE_HIGH_JUMP_KICK MOVE_HI_JUMP_KICK
#define MOVE_EFFECT_OHKO 38
#define HOLD_EFFECT_RING_TARGET 249
#define BATTLE_TYPE_TUTORIAL BATTLE_TYPE_CATCH_TUTORIAL
#define BASE_HP SPECIES_DATA_BASE_HP
#define HEAP_ID_5 HEAP_ID_BATTLE
#define NARC_BATTLE_SKILL_BE_SEQ NARC_INDEX_BATTLE__SKILL__BE_SEQ
#define NARC_BATTLE_SKILL_SUB_SEQ NARC_INDEX_BATTLE__SKILL__SUB_SEQ
#define ITEMATTR_NATURAL_GIFT_TYPE ITEM_PARAM_NATURAL_GIFT_TYPE
#define ITEMATTR_POCKET ITEM_PARAM_FIELD_POCKET
#define Party_GetCount Party_GetCurrentCount
#define Party_GetMonByIndex Party_GetPokemonBySlotIndex
#define MonIsShiny Pokemon_IsShiny
#define GetMonGender Pokemon_GetGender
#define ItemIdIsMail Item_IsMail
#define AcquireMonLock Pokemon_EnterDecryptionContext
#define ReleaseMonLock Pokemon_ExitDecryptionContext
#define Bag_HasItem Bag_CanRemoveItem
#ifndef CFRU_UNBOUND_SNOWBALL
#define CFRU_UNBOUND_SNOWBALL 0
#endif
int Cfru_MemoryType(unsigned item);
int Cfru_AbilityMessage(int species, int ability, int form);
int Cfru_AbilityStorageByte(int message);

#include "battle/cfru/ability_popup.h"
#include "battle/cfru/moves.h"
#include "battle/cfru/mega.h"
#include "battle/cfru/gimmick.h"
#include "battle/cfru/regional.h"
#include "battle/cfru/terrain.h"
#include "battle/cfru/reactive_items.h"
#include "battle/cfru/benjamin.h"
#include "battle/cfru/facility.h"
#include "battle/cfru/trainer_slide.h"
#include "battle/cfru/totem.h"

extern const u32 gCfruBattleContextSize;
MoveTable *Cfru_GetMoveTable(void *ctx);
#endif
