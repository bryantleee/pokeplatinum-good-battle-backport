#ifndef POKEPLATINUM_CFRU_ENCOUNTER_SCRIPTS_H
#define POKEPLATINUM_CFRU_ENCOUNTER_SCRIPTS_H

#include "field_battle_data_transfer.h"
#include "field_script_context.h"

u16 Cfru_ReadEncounterOperand(ScriptContext *ctx);
BOOL ScrCmd_CfruBattleMusic(ScriptContext *ctx);
BOOL ScrCmd_CfruWildPreset(ScriptContext *ctx);
BOOL ScrCmd_CfruMarshCounter(ScriptContext *ctx);
int Cfru_BattleMusic(int stock, const FieldBattleDTO *dto);
void Cfru_ApplyWildPresets(FieldBattleDTO *dto);

#endif
