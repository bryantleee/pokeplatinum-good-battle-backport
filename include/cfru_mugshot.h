#ifndef POKEPLATINUM_CFRU_MUGSHOT_H
#define POKEPLATINUM_CFRU_MUGSHOT_H

#include "constants/string.h"

#include "charcode.h"
#include "field_script_context.h"

enum CfruMugshotStyle {
    CFRU_MUGSHOT_DEFAULT,
    CFRU_MUGSHOT_PORTRAIT,
    CFRU_MUGSHOT_VERSUS,
    CFRU_MUGSHOT_STOCK
};

typedef struct {
    int style;
    int color;
    int trainerClass;
    int trainerID;
    charcode_t trainerName[TRAINER_NAME_LEN + 1];
} CfruMugshot;

const CfruMugshot *CfruMugshot_Active(void);
BOOL ScrCmd_CfruMugshot(ScriptContext *ctx);

#endif
