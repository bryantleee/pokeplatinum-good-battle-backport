#ifndef POKEPLATINUM_CFRU_MUGSHOT_H
#define POKEPLATINUM_CFRU_MUGSHOT_H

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
} CfruMugshot;

const CfruMugshot *CfruMugshot_Active(void);
BOOL ScrCmd_CfruMugshot(ScriptContext *ctx);

#endif
