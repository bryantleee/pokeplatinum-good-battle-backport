#ifndef POKEPLATINUM_CFRU_CRY_H
#define POKEPLATINUM_CFRU_CRY_H

#include "constants/cfru_data.h"
#include "constants/species.h"

// Original Platinum instruments occupy IDs through 770, including banks used by music.
#define CFRU_FIRST_CRY_BANK 1024
#define CFRU_LAST_CRY_BANK  (CFRU_FIRST_CRY_BANK + SPECIES_ENAMORUS - SPECIES_VICTINI)

enum {
    CFRU_CRY_ETERNATUS_ADPCM = CFRU_LAST_CRY_BANK + 1,
    CFRU_CRY_GLASTRIER_ADPCM,
    CFRU_CRY_ENAMORUS_ADPCM,
};

#define CFRU_CRY_FIRST_SLOT 495
#define CFRU_CRY_SLOT_COUNT 4

int CfruCry_ResolveBank(int bank);

static inline int CfruCry_GetBank(int species)
{
    if (species >= SPECIES_VICTINI && species <= SPECIES_ENAMORUS) {
        return CFRU_FIRST_CRY_BANK + species - SPECIES_VICTINI;
    }
    if ((species > SPECIES_NONE && species <= SPECIES_ARCEUS) || species == 494
        || (species >= CFRU_FIRST_CRY_BANK && species <= CFRU_LAST_CRY_BANK)) {
        return species;
    }
    return SPECIES_BULBASAUR;
}

static inline int CfruCry_GetPlaybackBank(int species)
{
    int bank = CfruCry_GetBank(species);
    switch (bank) {
    case CFRU_FIRST_CRY_BANK + SPECIES_ETERNATUS - SPECIES_VICTINI:
        return CFRU_CRY_ETERNATUS_ADPCM;
    case CFRU_FIRST_CRY_BANK + SPECIES_GLASTRIER - SPECIES_VICTINI:
        return CFRU_CRY_GLASTRIER_ADPCM;
    case CFRU_FIRST_CRY_BANK + SPECIES_ENAMORUS - SPECIES_VICTINI:
        return CFRU_CRY_ENAMORUS_ADPCM;
    }
    return bank;
}

#endif
