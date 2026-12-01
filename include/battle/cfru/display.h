#ifndef POKEPLATINUM_CFRU_BATTLE_DISPLAY_H
#define POKEPLATINUM_CFRU_BATTLE_DISPLAY_H

#include "struct_decls/battle_system.h"
#include "string_gf.h"

void Cfru_RenderTerrain(BattleSystem *battleSys, BOOL force);
void Cfru_HideAnimationBars(BattleSystem *battleSys, void *animation);
void Cfru_RestoreAnimationBars(BattleSystem *battleSys, void *animation);
void Cfru_MenuMatchup(void *system, int attacker, int move, String *label);

#endif
