#ifndef POKEPLATINUM_CFRU_CREATOR_H
#define POKEPLATINUM_CFRU_CREATOR_H

#include "overlay_manager.h"

BOOL PokemonCreator_Init(ApplicationManager *app, int *state);
BOOL PokemonCreator_Main(ApplicationManager *app, int *state);
BOOL PokemonCreator_Exit(ApplicationManager *app, int *state);

#endif
