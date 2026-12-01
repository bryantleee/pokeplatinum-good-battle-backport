#ifdef CFRU
#include "battle/cfru/engine.h"

static const GmaxForm sGmaxForms[] = {
#define GMAX_FORM(species, base, form, type, move) { species, base, form, type, move },
#include "gmax.inc"
#undef GMAX_FORM
};

const GmaxForm *Cfru_GmaxForm(int species, int form, BOOL transformed) {
    int i;
    for (i = 0; i < NELEMS(sGmaxForms); i++) {
        const GmaxForm *entry = &sGmaxForms[i];
        if (entry->species == species && (form == (transformed ? entry->battleForm : entry->baseForm) ||
            (!transformed && ((species == SPECIES_ALCREMIE && form <= 6) || (species == SPECIES_PIKACHU && form <= 15)))))
            return entry;
    }
    return NULL;
}

static const CfruMegaForm sMegaForms[] = {
#define MEGA_FORM(species, item, form, a, d, s, sa, sd, t1, t2, ability) \
    { species, item, form, { a, d, s, sa, sd }, { t1, t2 }, ability },
#include "forms.inc"
#undef MEGA_FORM
};

int Cfru_StockMegaStones(u16 *stock, int count, int capacity, const Party *party, Bag *bag)
{
    if (count < capacity && !Bag_HasItem(bag, ITEM_KEY_STONE, 1, HEAP_ID_FIELD1)) {
        stock[count++] = ITEM_KEY_STONE;
    }
    for (int i = 0; i < NELEMS(sMegaForms) && count < capacity; i++) {
        if (sMegaForms[i].stone && Party_HasSpecies(party, sMegaForms[i].species)) {
            stock[count++] = sMegaForms[i].stone;
        }
    }
    return count;
}

static const CfruMegaForm sFusions[] = {
#define MEGA_FORM(species, item, form, a, d, s, sa, sd, t1, t2, ability) \
    { species, item, form, { a, d, s, sa, sd }, { t1, t2 }, ability },
#include "fusion.inc"
#undef MEGA_FORM
};

const CfruMegaForm *Cfru_FusedForm(int species, int form) {
    int i;
    if (!form) return NULL;
    for (i = 0; i < NELEMS(sFusions); i++)
        if (sFusions[i].species == species && sFusions[i].form == form)
            return &sFusions[i];
    return NULL;
}

const CfruMegaForm *Cfru_MegaFormForStone(u16 species, u16 stone, const u16 moves[4]) {
    int i, slot;
    for (i = 0; i < NELEMS(sMegaForms); i++) {
        const CfruMegaForm *form = &sMegaForms[i];
        if (form->species != species)
            continue;
        if (form->stone) {
            if (form->stone == stone)
                return form;
        } else {
            if (Cfru_FacilityMode()==FACILITY_MINE && Cfru_MineRule()!=MINE_SCALEMONS) return NULL;
            if (stone>=ITEM_NORMALIUM_Z && stone<=ITEM_LUNALIUM_Z && stone!=ITEM_DYNAMAX_BAND)
                continue; // A held Z-Crystal precludes Rayquaza's Dragon Ascent Mega.
            for (slot = 0; slot < 4; slot++)
                if (moves[slot] == MOVE_DRAGON_ASCENT)
                    return form;
        }
    }
    return NULL;
}


#endif
