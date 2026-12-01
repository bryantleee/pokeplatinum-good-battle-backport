#ifdef CFRU
#include "platform.h"

#include "creator.h"

typedef struct {
    u16 species, form, label;
} CrFormName;
#include "catalog.inc"
#include "metadata.inc"

#define CR_LENGTH(a) ((int)(sizeof(a) / sizeof((a)[0])))
static const char *const sNatures[] = {
    "Hardy", "Lonely", "Brave", "Adamant", "Naughty", "Bold", "Docile", "Relaxed", "Impish", "Lax", "Timid", "Hasty", "Serious", "Jolly", "Naive", "Modest", "Mild", "Quiet", "Bashful", "Rash", "Calm", "Gentle", "Sassy", "Careful", "Quirky"
};
static const char *const sGenders[] = { "Male", "Female", "Genderless" };
static const u8 sLanguageIds[] = { 1, 2, 3, 4, 5, 7, 8 };
static const char *const sLanguages[] = { "", "Japanese", "English", "French", "Italian", "German", "", "Spanish", "Korean" };
static const u8 sOriginIds[] = { 1, 2, 3, 4, 5, 7, 8, 10, 11, 12, 15 };
static const char *const sOrigins[] = { "", "Sapphire", "Ruby", "Emerald", "FireRed", "LeafGreen", "", "HeartGold", "SoulSilver", "", "Diamond", "Pearl", "Platinum", "", "", "Colosseum / XD" };
static const u8 sStatusIds[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 16, 32, 64, 128 };
static const char *const sSleep[] = { "Healthy", "Sleep (1 turn)", "Sleep (2 turns)", "Sleep (3 turns)", "Sleep (4 turns)", "Sleep (5 turns)", "Sleep (6 turns)", "Sleep (7 turns)" };

static BOOL SpeciesOK(int species)
{
    return (species >= 1 && species <= 493) || (species >= 502 && species <= 913);
}

static int MoveIndex(int move)
{
    if ((unsigned)move < 468) {
        return move;
    }
    if (move >= 768 && move <= 1066) {
        return 468 + move - 768;
    }
    return -1;
}

static int FindForm(int species, int form)
{
    int left = 0, right = CR_LENGTH(sForms);
    while (left < right) {
        int mid = (left + right) / 2;
        const CrFormName *r = &sForms[mid];
        if (r->species < species || (r->species == species && r->form < form)) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left;
}

static BOOL FormOK(int species, int form)
{
    if (!SpeciesOK(species)) {
        return FALSE;
    }
    if (form == 0) {
        return TRUE;
    }
    int i = FindForm(species, form);
    return i < CR_LENGTH(sForms) && sForms[i].species == species && sForms[i].form == form;
}

typedef struct {
    u16 species, form;
    u8 ratio, baseHP, friendship, abilities[3];
} CreatorPersonal;
static const CreatorPersonal *Personal(int species, int form)
{
    // Immutable per-cartridge species data. Repeated UI draws stay off NitroFS.
    static CreatorPersonal cached;
    if (cached.species == species && cached.form == form) {
        return &cached;
    }
    cached.ratio = CrPersonal(species, 0, CrRatio);
    cached.baseHP = CrPersonal(species, form, CrHPBase);
    cached.friendship = CrPersonal(species, form, CrFriend);
    cached.abilities[0] = CrPersonal(species, form, CrAbility1);
    cached.abilities[1] = CrPersonal(species, form, CrAbility2);
    cached.abilities[2] = Cfru_HiddenAbility(species, form);
    cached.species = species;
    cached.form = form;
    return &cached;
}

static int SexForPID(int ratio, unsigned pid)
{
    if (ratio == 255) {
        return 2;
    }
    if (ratio == 254) {
        return 1;
    }
    return (pid & 255) < ratio;
}

static BOOL SexOK(const CrMon *m, int sex)
{
    if (Cfru_GenderForm(m->species)) {
        return sex == (m->form == 1);
    }
    int ratio = Personal(m->species, m->form)->ratio;
    if (ratio == 255) {
        return sex == 2;
    }
    if (ratio == 254) {
        return sex == 1;
    }
    if (ratio == 0) {
        return sex == 0;
    }
    return sex == 0 || sex == 1;
}

static BOOL AbilityOK(const CrMon *m, int slot)
{
    if ((unsigned)slot >= 3) {
        return FALSE;
    }
    const u8 *a = Personal(m->species, m->form)->abilities;
    return a[slot] && (slot != 1 || a[1] != a[0]);
}

int CrCanGmax(void *context, const CrMon *m)
{
    (void)context;
    return m && FormOK(m->species, m->form) && Cfru_GmaxForm(m->species, m->form, FALSE) != NULL;
}

int CrMaxHP(void *context, const CrMon *m)
{
    (void)context;
    if (!m || !FormOK(m->species, m->form)) {
        return 0;
    }
    if (m->species == 292) {
        return 1; // Shedinja
    }
    int level = m->isEgg ? 1 : m->level;
    return (2 * Personal(m->species, m->form)->baseHP + m->iv[0] + m->ev[0] / 4) * level / 100 + level + 10;
}

int CrMaxPP(void *context, int move, int ups)
{
    int i = MoveIndex(move);
    (void)context;
    if (!move || i < 0 || (unsigned)ups > 3) {
        return 0;
    }
    int base = sOrdinaryPP[i];
    return base + base * ups / 5;
}

int CrCount(void *context, const CrMon *m, int catalog)
{
    int n = 0;
    switch (catalog) {
    case CR_SPECIES:
        return 905;
    case CR_MOVE:
        return CR_LENGTH(sMoveName);
    case CR_FORM:
        for (int i = FindForm(m->species, 1); i < CR_LENGTH(sForms) && sForms[i].species == m->species; i++) {
            n++;
        }
        return 1 + n;
    case CR_GENDER:
    case CR_ABILITY:
        for (int i = 0; i < 3; i++) {
            n += catalog == CR_GENDER ? SexOK(m, i) : AbilityOK(m, i);
        }
        return n;
    case CR_ITEM:
        return CR_LENGTH(sHeldItems);
    case CR_BALL:
        return CR_LENGTH(sBalls);
    case CR_PARTY:
        return context ? CrCountParty(CrParty(context)) : 0;
    case CR_NATURE:
        return CR_LENGTH(sNatures);
    case CR_LANGUAGE:
        return CR_LENGTH(sLanguageIds);
    case CR_ORIGIN:
        return CR_LENGTH(sOriginIds);
    case CR_STATUS:
        return CR_LENGTH(sStatusIds);
    case CR_RIBBON:
        return CR_LENGTH(sRibbonParam);
    default:
        return 0;
    }
}

int CrValue(void *context, const CrMon *m, int catalog, int idx)
{
    if ((unsigned)idx >= CrCount(context, m, catalog)) {
        return -1;
    }
    switch (catalog) {
    case CR_SPECIES:
        return idx < 493 ? idx + 1 : idx + 9;
    case CR_MOVE:
        return idx < 468 ? idx : idx - 468 + 768;
    case CR_FORM:
        return idx ? sForms[FindForm(m->species, 1) + idx - 1].form : 0;
    case CR_ITEM:
        return sHeldItems[idx];
    case CR_BALL:
        return sBalls[idx];
    case CR_LANGUAGE:
        return sLanguageIds[idx];
    case CR_ORIGIN:
        return sOriginIds[idx];
    case CR_STATUS:
        return sStatusIds[idx];
    case CR_ABILITY:
    case CR_GENDER:
        for (int i = 0; i < 3; i++) {
            if (catalog == CR_GENDER ? SexOK(m, i) : AbilityOK(m, i)) {
                if (idx-- == 0) {
                    return i;
                }
            }
        }
        return -1;
    default:
        return idx;
    }
}

static int WriteGlyph(char *out, int cap, unsigned c)
{
    int size = c < 128 ? 1 : c < 2048 ? 2
                                      : 3;
    if (size >= cap) {
        return 0;
    }
    if (size == 1) {
        out[0] = (char)c;
    } else if (size == 2) {
        out[0] = (char)(192 | (c >> 6));
        out[1] = (char)(128 | (c & 63));
    } else {
        out[0] = (char)(224 | (c >> 12));
        out[1] = (char)(128 | ((c >> 6) & 63));
        out[2] = (char)(128 | (c & 63));
    }
    return size;
}

static void NativeName(const u16 *name, int count, char *dst, int cap)
{
    int pos = 0;
    for (int i = 0; i < count && name[i] != 0xffff && name[i]; i++) {
        unsigned c = name[i] < CR_LENGTH(sGlyphUnicode) ? sGlyphUnicode[name[i]] : 0;
        int written = WriteGlyph(dst + pos, cap - pos, c ? c : '?');
        if (!written) {
            break;
        }
        pos += written;
    }
    dst[pos] = 0;
}

static BOOL ReadName(const char *src, int bytes, u16 *out, int max)
{
    int i = 0, n = 0;
    while (i < bytes && src[i]) {
        unsigned first = (u8)src[i++], c = first;
        int following = 0;
        if (first >= 0xe0 && first < 0xf0) {
            c = first & 15;
            following = 2;
        } else if (first >= 0xc2 && first < 0xe0) {
            c = first & 31;
            following = 1;
        } else if (first >= 128) {
            return FALSE;
        }
        for (int j = 0; j < following; j++) {
            if (i == bytes || ((u8)src[i] & 0xc0) != 0x80) {
                return FALSE;
            }
            c = (c << 6) | ((u8)src[i++] & 63);
        }
        if (n == max || (following == 2 && c < 2048)) {
            return FALSE;
        }
        int glyph = 0;
        for (int k = 1; k < CR_LENGTH(sGlyphUnicode); k++) {
            if (sGlyphUnicode[k] == c) {
                glyph = k;
                break;
            }
        }
        if (!glyph) {
            return FALSE;
        }
        out[n++] = (u16)glyph;
    }
    out[n] = 0xffff;
    return i < bytes;
}

static void CopyLabel(char *dst, int cap, const char *src)
{
    int n = 0;
    while (n + 1 < cap && src[n]) {
        n++;
    }
    while (((u8)src[n] & 0xc0) == 0x80 && n) {
        n--;
    }
    memcpy(dst, src, n);
    dst[n] = 0;
}

void CrLabel(void *context, const CrMon *m, int catalog, int value, char *dst, int cap)
{
    if (!dst || cap <= 0) {
        return;
    }
    const char *s = "";
    switch (catalog) {
    case CR_SPECIES:
        if (SpeciesOK(value)) {
            s = sNames + sSpeciesName[value];
        }
        break;
    case CR_FORM: {
        int i = FindForm(m->species, value);
        if (i < CR_LENGTH(sForms) && sForms[i].species == m->species && sForms[i].form == value) {
            s = sNames + sForms[i].label;
        } else if (!value) {
            s = "Standard";
        }
        break;
    }
    case CR_MOVE: {
        int i = MoveIndex(value);
        if (i >= 0) {
            s = sNames + sMoveName[i];
        }
        break;
    }
    case CR_ITEM:
    case CR_BALL:
        if ((unsigned)value < CR_LENGTH(sItemName)) {
            s = sNames + sItemName[value];
        }
        break;
    case CR_ABILITY:
        if (AbilityOK(m, value)) {
            int a = Cfru_AbilityMessage(m->species, Personal(m->species, m->form)->abilities[value], m->form);
            if ((unsigned)a < CR_LENGTH(sAbilityName)) {
                s = sNames + sAbilityName[a];
            }
        }
        break;
    case CR_NATURE:
        if ((unsigned)value < CR_LENGTH(sNatures)) {
            s = sNatures[value];
        }
        break;
    case CR_GENDER:
        if ((unsigned)value < 3) {
            s = sGenders[value];
        }
        break;
    case CR_LANGUAGE:
        if ((unsigned)value < CR_LENGTH(sLanguages)) {
            s = sLanguages[value];
        }
        break;
    case CR_ORIGIN:
        if ((unsigned)value < CR_LENGTH(sOrigins)) {
            s = sOrigins[value];
        }
        break;
    case CR_STATUS:
        if ((unsigned)value < 8) {
            s = sSleep[value];
        } else if (value == 8) {
            s = "Poison";
        } else if (value == 16) {
            s = "Burn";
        } else if (value == 32) {
            s = "Freeze";
        } else if (value == 64) {
            s = "Paralysis";
        } else if (value == 128) {
            s = "Bad poison";
        }
        break;
    case CR_RIBBON:
        if ((unsigned)value < CR_LENGTH(sRibbonName)) {
            s = sRibbonName[value];
        }
        break;
    case CR_PARTY:
        if ((unsigned)value < CrCount(context, m, CR_PARTY)) {
            u16 nick[11];
            CrGet(CrGetPartyMon(CrParty(context), value), MON_DATA_NICKNAME, nick);
            NativeName(nick, 10, dst, cap);
            return;
        }
        break;
    }
    CopyLabel(dst, cap, s);
}

// These species carry their selected form in both the held item and the PK4 form field.
static int HeldForm(int species, int item)
{
    return species == SPECIES_SILVALLY ? Cfru_MemoryType(item) : Cfru_ItemForm(species, item);
}

static void EquipForForm(CrMon *m)
{
    int existing = HeldForm(m->species, m->item);
    if (existing < 0 || existing == m->form) {
        return;
    }
    // Removing the previous required gear restores the ordinary form.
    if (m->form == 0) {
        m->item = 0;
        return;
    }
    for (int i = 1; i < CR_LENGTH(sHeldItems); i++) {
        if (HeldForm(m->species, sHeldItems[i]) == m->form) {
            m->item = sHeldItems[i];
            return;
        }
    }
}

void CrHeldItem(void *context, CrMon *m, int item)
{
    (void)context;
    if (!m || !FormOK(m->species, m->form)) {
        return;
    }
    m->item = item;
    int form = HeldForm(m->species, item);
    if (form < 0 || form == m->form || !FormOK(m->species, form)) {
        return;
    }
    m->form = form;
    if (!AbilityOK(m, m->ability)) {
        m->ability = 0;
    }
    if (m->hp != 65535 && m->hp > CrMaxHP(context, m)) {
        m->hp = CrMaxHP(context, m);
    }
}

void CrPrepareSpecies(void *context, CrMon *m, int species, int form)
{
    if (!m || !FormOK(species, form)) {
        return;
    }
    m->species = species;
    m->form = form;
    EquipForForm(m);
    m->ability = 0;
    m->gender = CrValue(context, m, CR_GENDER, 0);
    m->friendship = Personal(species, form)->friendship;
    if (!CrCanGmax(context, m)) {
        m->gmax = 0;
    }
    CrLevelMoves(context, m);
}

void CrLevelMoves(void *context, CrMon *m)
{
    (void)context;
    if (!m || !FormOK(m->species, m->form)) {
        return;
    }
    LevelUpEntry learn[51];
    CrLearnset(m->species, m->form, learn);
    memset(m->moves, 0, sizeof(m->moves));
    memset(m->ppUps, 0, sizeof(m->ppUps));
    memset(m->pp, 255, sizeof(m->pp));
    int count = 0;
    for (int i = 0; i < 50 && learn[i] != 65535; i++) {
        unsigned move = learn[i] & 65535, lv = learn[i] >> 16;
        if (!lv || lv > m->level || !move || MoveIndex(move) < 0) {
            continue;
        }
        int j = 0;
        while (j < count && m->moves[j] != move) {
            j++;
        }
        if (j < count) {
            continue;
        }
        if (count == 4) {
            for (j = 0; j < 3; j++) {
                m->moves[j] = m->moves[j + 1];
            }
            count--;
        }
        m->moves[count++] = move;
    }
    // Some event and evolved species have only level-zero/evolution moves.
    if (!count) {
        for (int i = 0; i < 50 && learn[i] != 65535; i++) {
            int move = learn[i] & 65535;
            if (move && MoveIndex(move) >= 0) {
                m->moves[0] = move;
                break;
            }
        }
    }
}

void CrDefaults(void *context, CrMon *m)
{
    memset(m, 0, sizeof(*m));
    m->level = 5;
    m->metLevel = 5;
    m->hp = 65535;
    m->metLocation = 65535;
    m->origin = CR_GAME;
    m->ball = 4;
    m->language = 2;
    memset(m->iv, 31, sizeof(m->iv));
    if (context) {
        u32 ot = CrIdOT(CrProfile(context));
        m->tid = ot;
        m->sid = ot >> 16;
        m->otGender = CrSexOT(CrProfile(context));
        m->language = CrLang(CrProfile(context));
        NativeName(CrNameOT(CrProfile(context)), 7, m->otName, sizeof(m->otName));
    }
    RTCDate today;
    CrDate(&today);
    m->metYear = today.year;
    m->metMonth = today.month;
    m->metDay = today.day;
    CrPrepareSpecies(context, m, 387, 0);
}

static BOOL Listed(void *context, const CrMon *m, int catalog, int value)
{
    int count = CrCount(context, m, catalog);
    int left = 0, right = count;
    while (left < right) {
        int mid = (left + right) / 2, entry = CrValue(context, m, catalog, mid);
        if (entry < value) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left < count && CrValue(context, m, catalog, left) == value;
}

static BOOL DateOK(unsigned year, unsigned month, unsigned day)
{
    static const u8 lengths[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (year > 99 || !month || month > 12 || !day) {
        return FALSE;
    }
    return day <= lengths[month - 1] + (month == 2 && year % 4 == 0);
}

static BOOL Valid(void *context, const CrMon *m)
{
    if (!m || !FormOK(m->species, m->form) || m->level < 1 || m->level > 100 || m->nature >= 25 || !AbilityOK(m, m->ability) || !SexOK(m, m->gender) || m->shiny > 1 || m->otGender > 1 || m->gmax > 1 || (m->gmax && !CrCanGmax(context, m)) || m->isEgg > 1 || m->fateful > 1 || m->markings > 63 || m->metLevel > 100 || m->metTerrain > 24 || !DateOK(m->metYear, m->metMonth, m->metDay)) {
        return FALSE;
    }
    if ((m->eggYear || m->eggMonth || m->eggDay) && !DateOK(m->eggYear, m->eggMonth, m->eggDay)) {
        return FALSE;
    }
    if (!Listed(context, m, CR_LANGUAGE, m->language) || !Listed(context, m, CR_ORIGIN, m->origin) || !Listed(context, m, CR_BALL, m->ball) || !Listed(context, m, CR_ITEM, m->item) || !Listed(context, m, CR_STATUS, m->status)) {
        return FALSE;
    }
    int gearForm = HeldForm(m->species, m->item);
    if (gearForm >= 0 && gearForm != m->form) {
        return FALSE;
    }
    if (m->pokerus && (!(m->pokerus >> 4) || (m->pokerus & 15) > 4)) {
        return FALSE;
    }
    int total = 0;
    for (int i = 0; i < 6; i++) {
        if (m->iv[i] > 31 || m->ev[i] > 252) {
            return FALSE;
        }
        total += m->ev[i];
    }
    if (total > 510 || (!m->isEgg && m->hp != 65535 && m->hp > CrMaxHP(context, m))) {
        return FALSE;
    }
    for (int i = 0; i < 4; i++) {
        if (MoveIndex(m->moves[i]) < 0 || m->ppUps[i] > 3) {
            return FALSE;
        }
        if (!m->moves[i]) {
            if (m->ppUps[i] || (m->pp[i] && m->pp[i] != 255)) {
                return FALSE;
            }
            continue;
        }
        if ((i && !m->moves[i - 1]) || (m->pp[i] != 255 && m->pp[i] > CrMaxPP(context, m->moves[i], m->ppUps[i]))) {
            return FALSE;
        }
        for (int j = 0; j < i; j++) {
            if (m->moves[j] == m->moves[i]) {
                return FALSE;
            }
        }
    }
    if (!m->moves[0] && !m->isEgg) {
        return FALSE;
    }
    return TRUE;
}

static BOOL MakePID(const CrMon *m, u32 *result)
{
    const int ratio = Personal(m->species, m->form)->ratio;
    unsigned start = CrRoll(), highSeed = CrRoll();
    // Choose a valid low half first. The low byte fixes gender and bit zero
    // selects the native ability slot. For shinies the high half is the XOR
    // of the low half, both trainer IDs, and one of eight shiny values.
    for (unsigned step = 0; step < 65536; step++) {
        unsigned low = (start + step) & 65535;
        if (m->ability != 2 && (low & 1) != m->ability) {
            continue;
        }
        if (SexForPID(ratio, low) != m->gender) {
            continue;
        }
        if (m->shiny) {
            for (unsigned d = 0; d < 8; d++) {
                unsigned high = m->tid ^ m->sid ^ low ^ ((highSeed + d) & 7);
                u32 pid = (high << 16) | low;
                if (pid % 25 == m->nature) {
                    *result = pid;
                    return TRUE;
                }
            }
        } else {
            // 65536 mod 25 = 11; its multiplicative inverse is 16.
            unsigned high = (highSeed % 2620) * 25 + (((25 + m->nature - low % 25) * 16) % 25);
            if ((high ^ low ^ m->tid ^ m->sid) < 8) {
                high += 25;
            }
            *result = (high << 16) | low;
            return TRUE;
        }
    }
    return FALSE;
}

static void SetNumber(Pokemon *mon, int key, u32 value)
{
    CrSet(mon, key, &value);
}

int CrAdd(void *context, const CrMon *m, int depositSlot)
{
    if (!context || !Valid(context, m)) {
        return CR_INVALID;
    }
    int count = CrCountParty(CrParty(context));
    if (count >= 6 && (unsigned)depositSlot >= 6) {
        return CR_FULL_PARTY;
    }
    if (count < 6 && depositSlot >= 0) {
        return CR_INVALID;
    }
    u16 nickname[11] = { 0 }, owner[8] = { 0 };
    if (!ReadName(m->nickname, sizeof(m->nickname), nickname, 10) || !ReadName(m->otName, sizeof(m->otName), owner, 7) || !m->otName[0]) {
        return CR_INVALID;
    }
    u32 pid;
    if (!MakePID(m, &pid)) {
        return CR_INVALID;
    }

    Pokemon candidate;
    int level = m->isEgg ? 1 : m->level;
    u32 ot = m->tid | ((u32)m->sid << 16);
    u16 location = m->metLocation == 65535 ? CrMap(context) : m->metLocation;
    CrCreate(&candidate, m->species, level, pid, ot);
    CrCaptureData(&candidate, CrProfile(context), m->ball, location, m->metTerrain);
    BOOL lock = CrBoxLock(&candidate);
    SetNumber(&candidate, MON_DATA_FORM, m->form);
    SetNumber(&candidate, MON_DATA_OT_ID, ot);
    CrSet(&candidate, MON_DATA_OT_NAME, owner);
    SetNumber(&candidate, MON_DATA_OT_GENDER, m->otGender);
    SetNumber(&candidate, MON_DATA_LANGUAGE, m->language);
    SetNumber(&candidate, MON_DATA_MET_GAME, m->origin);
    SetNumber(&candidate, MON_DATA_HELD_ITEM, m->item);
    SetNumber(&candidate, MON_DATA_FRIENDSHIP, m->friendship);
    SetNumber(&candidate, MON_DATA_POKERUS, m->pokerus);
    SetNumber(&candidate, MON_DATA_MARKINGS, m->markings);
    SetNumber(&candidate, MON_DATA_FATEFUL_ENCOUNTER, m->fateful);
    SetNumber(&candidate, MON_DATA_MET_LEVEL, m->isEgg ? 0 : m->metLevel);
    SetNumber(&candidate, MON_DATA_MET_LOCATION, location);
    SetNumber(&candidate, MON_DATA_MET_YEAR, m->metYear);
    SetNumber(&candidate, MON_DATA_MET_MONTH, m->metMonth);
    SetNumber(&candidate, MON_DATA_MET_DAY, m->metDay);
    if (m->eggMonth || m->isEgg || m->eggLocation) {
        SetNumber(&candidate, MON_DATA_EGG_LOCATION, m->isEgg && !m->eggLocation ? location : m->eggLocation);
        SetNumber(&candidate, MON_DATA_EGG_YEAR, m->eggMonth ? m->eggYear : m->metYear);
        SetNumber(&candidate, MON_DATA_EGG_MONTH, m->eggMonth ? m->eggMonth : m->metMonth);
        SetNumber(&candidate, MON_DATA_EGG_DAY, m->eggMonth ? m->eggDay : m->metDay);
    }
    SetNumber(&candidate, MON_DATA_IS_EGG, m->isEgg);
    if (m->nickname[0]) {
        CrSet(&candidate, CrNickname, nickname);
    } else if (m->isEgg) {
        ReadName("Egg", 4, nickname, 10);
        CrSet(&candidate, CrNickname, nickname);
    }
    for (int i = 0; i < 6; i++) {
        SetNumber(&candidate, MON_DATA_HP_IV + i, m->iv[i]);
        SetNumber(&candidate, MON_DATA_HP_EV + i, m->ev[i]);
        SetNumber(&candidate, MON_DATA_COOL + i, m->contest[i]);
    }
    for (int i = 0; i < 4; i++) {
        int pp = m->pp[i] == 255 ? CrMaxPP(context, m->moves[i], m->ppUps[i]) : m->pp[i];
        SetNumber(&candidate, MON_DATA_MOVE1 + i, m->moves[i]);
        SetNumber(&candidate, MON_DATA_MOVE1_PP + i, pp);
        SetNumber(&candidate, MON_DATA_MOVE1_PP_UPS + i, m->ppUps[i]);
    }
    for (int i = 0; i < CR_LENGTH(sRibbonParam); i++) {
        if (m->ribbons[i / 8] & (1 << (i % 8))) {
            SetNumber(&candidate, sRibbonParam[i], 1);
        }
    }
    candidate.box.gigantamax = m->gmax;
    if (m->ability == 2) {
        if (!Cfru_SetHiddenAbility(&candidate.box)) {
            return CR_INVALID;
        }
    } else {
        SetNumber(&candidate, MON_DATA_ABILITY, Personal(m->species, m->form)->abilities[m->ability]);
    }
    CrBoxUnlock(&candidate, lock);
    CrRecalc(&candidate);
    u32 maxHP = CrGet(&candidate, MON_DATA_MAX_HP, NULL);
    if (!m->isEgg && m->hp != 65535 && m->hp > maxHP) {
        return CR_INVALID;
    }
    SetNumber(&candidate, MON_DATA_HP, m->isEgg || m->hp == 65535 ? maxHP : m->hp);
    SetNumber(&candidate, MON_DATA_STATUS, m->isEgg ? 0 : m->status);
    if (count < 6) {
        if (!CrAddParty(CrParty(context), &candidate)) {
            return CR_FULL_PARTY;
        }
    } else {
        // Native PC storage restores PP on the object it is handed, including
        // unsuccessful attempts; a copy keeps the live party intact on failure.
        BoxPokemon previous = CrGetPartyMon(CrParty(context), depositSlot)->box;
        if (!CrStore(context, &previous)) {
            return CR_FULL_BOXES;
        }
        CrReplaceParty(CrParty(context), depositSlot, &candidate);
    }
    if (!m->isEgg) {
        CrCaught(context, &candidate);
    }
    CrSaveChanged();
    return CR_ADDED;
}
#endif
