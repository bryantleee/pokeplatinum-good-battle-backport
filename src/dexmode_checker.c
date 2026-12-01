#include "dexmode_checker.h"

#include <nitro.h>
#include <string.h>

#include "pokedex.h"
#include "pokemon.h"
#include "savedata.h"

u32 SaveData_GetDexMode(SaveData *saveData)
{
    Pokedex *dex = SaveData_GetPokedex(saveData);
    return IsNationalDexObtained(dex);
}

u32 IsNationalDexObtained(const Pokedex *dex)
{
    BOOL isNationalDexObtained = Pokedex_IsNationalDexObtained(dex);

    return isNationalDexObtained == 1;
}

u32 GetDexNumber(u32 isNationalDexObtained, u32 monSpecies)
{
#ifdef CFRU
    if (isNationalDexObtained && monSpecies >= CFRU_FIRST_SPECIES && monSpecies <= CFRU_LAST_BASE_SPECIES) return monSpecies - 8;
#endif
    return isNationalDexObtained == 0 ? Pokemon_SinnohDexNumber(monSpecies) : monSpecies;
}
