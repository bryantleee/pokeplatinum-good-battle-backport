#ifndef POKEPLATINUM_CFRU_TERRAIN_H
#define POKEPLATINUM_CFRU_TERRAIN_H


BOOL Cfru_SetTerrain(void *context, int type, int turns);
BOOL Cfru_TickTerrain(void *context);
BOOL Cfru_TerrainBlocksStatus(void *context, int battler, BOOL sleep);
BOOL Cfru_GrassyRecovery(void *context, int battler);
BOOL Cfru_PsychicTerrainBlocks(void *context, int attacker, int target, int priority);
int Cfru_TerrainMovePower(void *context, int move, int power, int type, int attacker, int defender);

#endif
