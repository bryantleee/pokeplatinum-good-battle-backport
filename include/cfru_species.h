#ifndef POKEPLATINUM_CFRU_SPECIES_H
#define POKEPLATINUM_CFRU_SPECIES_H
#include "constants/cfru_data.h"
#include "pokemon.h"

BOOL Cfru_HasExpandedSpecies(int species);
int Cfru_RegionalIndex(int species, int form);
int Cfru_PersonalIndex(int species, int form);
int Cfru_FormSpriteIndex(int species, int form);
int Cfru_HiddenAbility(int species, int form);
BOOL Cfru_SetHiddenAbility(BoxPokemon *mon);
BOOL Cfru_UseAbilityMedicine(Pokemon *mon, u16 item, BOOL apply);
int Cfru_AppendTutors(int species, int form, u16 *moves, int count, const u16 *known);
int Cfru_EggMoves(int species, int form, u16 *moves);
u8 Cfru_EvolutionForm(int species, int form, int target);
int Cfru_AbilityMessage(int species, int ability, int form);
int Cfru_AbilityStorageByte(int message);
u16 Cfru_LearnNextMove(Pokemon *mon, int *index, u16 *moveID, BOOL evolution);
int Cfru_BallGraphic(int item);
int Cfru_StoredBall(Pokemon *mon);
int Cfru_MemoryType(unsigned item);
void Cfru_SetPartyForm(Pokemon *mon, int species, int form);
int Cfru_ItemForm(int species, int item);
BOOL Cfru_GenderForm(int species);
void Cfru_SetMaxArtwork(int battler, int species, int form, u32 personality);
int Cfru_MaxArtwork(int species, u32 personality);
#endif
