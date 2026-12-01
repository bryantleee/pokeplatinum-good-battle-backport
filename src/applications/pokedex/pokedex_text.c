#include "applications/pokedex/pokedex_text.h"

#include "constants/heap.h"
#include "constants/narc.h"
#include "constants/species.h"

#include "message.h"
#include "message_util.h"
#include "pokedex_language.h"
#include "string_gf.h"

enum LangIndex {
    LI_JAPANESE,
    LI_ENGLISH,
    LI_FRENCH,
    LI_GERMAN,
    LI_ITALIAN,
    LI_SPANISH
};

static const u8 messageBankLanguageOrder[NUM_LANGUAGES] = {
    LI_ENGLISH,
    LI_FRENCH,
    LI_GERMAN,
    LI_ITALIAN,
    LI_SPANISH,
    LI_JAPANESE
};

static inline int LanguageIndex_Guarded(int languageIndex);
static inline BOOL ValidLanguage(int species, int languageIndex);
static String *LoadMessage(int bankID, int entryID, enum HeapID heapID);
static void GetLanguageIndex(int species, int language, int *dexNum, int *languageIndexUnguarded, int *languageIndex);

void PokedexText_Free(String *string)
{
    String_Free(string);
}

int PokedexText_ForeignLanguage(int languageIndex)
{
    return PokedexLanguage_IndexToLanguage(messageBankLanguageOrder[languageIndex + 1]);
}

String *PokedexText_NameNumber(int species, int language, enum HeapID heapID)
{
    int dexNum;
    int languageIndex_unguarded;
    int index;
    int bankID;

    GetLanguageIndex(species, language, &dexNum, &languageIndex_unguarded, &index);

    if (index == NUM_LANGUAGES) {
        return MessageUtil_SpeciesName(species, heapID);
    } else {
        const int nameNumberBanks[] = {
            TEXT_BANK_SPECIES_NAME_WITH_NATDEX_NUMBER_JP,
            TEXT_BANK_SPECIES_NAME_WITH_NATDEX_NUMBER_EN,
            TEXT_BANK_SPECIES_NAME_WITH_NATDEX_NUMBER_FR,
            TEXT_BANK_SPECIES_NAME_WITH_NATDEX_NUMBER_DE,
            TEXT_BANK_SPECIES_NAME_WITH_NATDEX_NUMBER_IT,
            TEXT_BANK_SPECIES_NAME_WITH_NATDEX_NUMBER_ES
        };
        bankID = nameNumberBanks[index];
        index = dexNum;
    }

    return LoadMessage(bankID, index, heapID);
}

String *PokedexText_Category(int species, int language, enum HeapID heapID)
{
    int dexNum;
    int languageIndex_unguarded;
    int index;
    int bankID;

    GetLanguageIndex(species, language, &dexNum, &languageIndex_unguarded, &index);

    if (index == NUM_LANGUAGES) {
        index = species;
        bankID = TEXT_BANK_SPECIES_CATEGORY;
    } else {
        const int categoryBanks[] = {
            TEXT_BANK_SPECIES_CATEGORY_JP,
            TEXT_BANK_SPECIES_CATEGORY_EN,
            TEXT_BANK_SPECIES_CATEGORY_FR,
            TEXT_BANK_SPECIES_CATEGORY_DE,
            TEXT_BANK_SPECIES_CATEGORY_IT,
            TEXT_BANK_SPECIES_CATEGORY_ES
        };
        bankID = categoryBanks[index];
        index = dexNum;
    }

    return LoadMessage(bankID, index, heapID);
}

#ifdef CFRU
#include "constants/charcode.h"
#include "cfru_field.h"
#include "pokemon.h"
static String *DexBaseStats(u16 species, enum HeapID heap)
{
    static const u16 labels[][5] = {
        {CHAR_H, CHAR_P, CHAR_EOS}, {CHAR_A, CHAR_t, CHAR_k, CHAR_EOS},
        {CHAR_D, CHAR_e, CHAR_f, CHAR_EOS}, {CHAR_S, CHAR_p, CHAR_d, CHAR_EOS},
        {CHAR_S, CHAR_p, CHAR_A, CHAR_EOS}, {CHAR_S, CHAR_p, CHAR_D, CHAR_EOS}
    };
    /* Pair HP/Atk, Def/SpA, SpD/Speed within the entry's three text rows. */
    static const u8 order[] = {0, 1, 2, 4, 5, 3};
    String *text = String_Init(80, heap);
    if (!text) return NULL;
    SpeciesData *stats = SpeciesData_FromMonSpecies(species, heap);
    const u8 *values = &stats->baseStats.hp;
    for (int i = 0; i < 6; ++i) {
        int id = order[i];
        for (int j = 0; labels[id][j] != CHAR_EOS; ++j) String_AppendChar(text, labels[id][j]);
        String_AppendChar(text, CHAR_SPACE);
        int value = values[id];
        if (value >= 100) String_AppendChar(text, (u16)(CHAR_0 + value / 100));
        if (value >= 10) String_AppendChar(text, (u16)(CHAR_0 + (value / 10) % 10));
        String_AppendChar(text, (u16)(CHAR_0 + value % 10));
        if (i % 2 == 0) {
            String_AppendChar(text, CHAR_SPACE);
            String_AppendChar(text, CHAR_SPACE);
            String_AppendChar(text, CHAR_SPACE);
        } else if (i != 5) String_AppendChar(text, CHAR_CR);
    }
    SpeciesData_Free(stats);
    return text;
}
#endif

String *PokedexText_DexEntry(int species, int language, int entryOffset, enum HeapID heapID)
{
#ifdef CFRU
    if (CfruField_Option(SaveData_Ptr(), CFRU_DEX_STATS)) return DexBaseStats(species,heapID);
#endif
    int dexNum;
    int languageIndex_unguarded;
    int index;
    int bankID;

    GetLanguageIndex(species, language, &dexNum, &languageIndex_unguarded, &index);

    if (index == NUM_LANGUAGES) {
        GF_ASSERT(entryOffset < 1);
        index = species + entryOffset;
        bankID = TEXT_BANK_SPECIES_POKEDEX_ENTRY_EN;
    } else {
        const int dexEntryBanks[] = {
            TEXT_BANK_SPECIES_POKEDEX_ENTRY_JP,
            TEXT_BANK_SPECIES_POKEDEX_ENTRY_UNUSED,
            TEXT_BANK_SPECIES_POKEDEX_ENTRY_FR,
            TEXT_BANK_SPECIES_POKEDEX_ENTRY_DE,
            TEXT_BANK_SPECIES_POKEDEX_ENTRY_IT,
            TEXT_BANK_SPECIES_POKEDEX_ENTRY_ES
        };
        GF_ASSERT(entryOffset < 1);
        bankID = dexEntryBanks[index];
        index = dexNum + entryOffset;
    }

    return LoadMessage(bankID, index, heapID);
}

static inline BOOL ValidLanguage(int species, int languageIndex)
{
#ifdef CFRU
    if ((species > CFRU_LAST_BASE_SPECIES)
#else
    if ((species > NATIONAL_DEX_COUNT)
#endif
        && (languageIndex != NUM_LANGUAGES)) {
        return FALSE;
    }

    return TRUE;
}

static String *LoadMessage(int bankID, int entryID, enum HeapID heapID)
{
    MessageLoader *messageLoader = MessageLoader_Init(MSG_LOADER_LOAD_ON_DEMAND, NARC_INDEX_MSGDATA__PL_MSG, bankID, heapID);

    if (messageLoader) {
        String *string = String_Init(256, heapID);

        if (string) {
            MessageLoader_GetString(messageLoader, entryID, string);
        }

        MessageLoader_Free(messageLoader);
        return string;
    }

    return NULL;
}

static void GetLanguageIndex(int species, int language, int *dexNum, int *languageIndexUnguarded, int *languageIndex)
{
    *languageIndexUnguarded = PokedexLanguage_LanguageToIndex(language);

    GF_ASSERT(*languageIndexUnguarded < NUM_LANGUAGES);

    *dexNum = species;
    *languageIndex = LanguageIndex_Guarded(*languageIndexUnguarded);

    GF_ASSERT(ValidLanguage(*dexNum, *languageIndex));
}

static inline int LanguageIndex_Guarded(int languageIndex)
{
    GF_ASSERT(languageIndex < NUM_LANGUAGES);
    return (languageIndex == LI_ENGLISH) ? NUM_LANGUAGES : languageIndex;
}
