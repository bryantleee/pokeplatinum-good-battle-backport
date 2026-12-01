/* Shared Diamond/Platinum Pokémon creator. Both screens use linear 256x192 RGB555 bitmaps. */
#ifdef CR_HOST
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
#else
#include <nitro/types.h>
#endif
#include <string.h>

#include "creator.h"

#define W            256
#define H            192
#define ROWS         5
#define INDEX_MAX    1024
#define NAME_SIZE    32
#define RGB(r, g, b) (0x8000 | ((r) >> 3) | (((g) >> 3) << 5) | (((b) >> 3) << 10))
enum {
    INK = RGB(23, 46, 54),
    DEEP = RGB(19, 42, 55),
    TEAL = RGB(0, 102, 96),
    SEA = RGB(0, 125, 110),
    MINT = RGB(137, 234, 196),
    PALE = RGB(216, 243, 227),
    ICE = RGB(237, 248, 250),
    WHITE = RGB(255, 255, 250),
    PAPER = RGB(244, 246, 238),
    RULE = RGB(201, 214, 209),
    GRAY = RGB(82, 101, 103),
    SUN = RGB(255, 203, 111),
    GOLD = RGB(130, 80, 20),
    CREAM = RGB(255, 237, 191),
    RED = RGB(155, 62, 52),
    BLUSH = RGB(255, 232, 217),
    NIGHT = RGB(27, 60, 74),
    NIGHTLINE = RGB(46, 82, 90),
    SKY = RGB(165, 214, 220)
};
enum {
    A = 1,
    B = 2,
    SELECT = 4,
    START = 8,
    RIGHT = 16,
    LEFT = 32,
    UP = 64,
    DOWN = 128,
    R = 256,
    L = 512,
    X = 1024,
    Y = 2048
};
enum {
    BUILD,
    STATS,
    MOVES,
    TRAINER,
    REVIEW,
    NUM_TABS
};
enum {
    EDIT,
    CATALOG,
    KEYBOARD,
    NUMBER,
    MOVE_DETAIL,
    PRESETS,
    CONFIRM,
    COMPLETE,
    NOTICE,
    ADVANCED
};
enum {
    KEEP_DRAFT,
    ADD_DRAFT,
    SWAP_DRAFT,
    RESTORE_LEVEL_MOVES
};
enum {
    F_SPECIES,
    F_FORM,
    F_LEVEL,
    F_NATURE,
    F_ABILITY,
    F_GENDER,
    F_SHINY,
    F_ITEM,
    F_BALL,
    F_FRIEND,
    F_GMAX,
    F_NICK,
    F_OT,
    F_TID,
    F_SID,
    F_OT_GENDER,
    F_LANG,
    F_STRAIN,
    F_DAYS,
    F_IV,
    F_EV,
    F_MOVE,
    F_PP,
    F_UPS,
    F_PARTY,
    F_ADV,
    F_HP,
    F_STATUS,
    F_MARK_1,
    F_MARK_2,
    F_MARK_3,
    F_MARK_4,
    F_MARK_5,
    F_MARK_6,
    F_ORIGIN,
    F_EGG,
    F_FATEFUL,
    F_METLV,
    F_METMAP,
    F_TERRAIN,
    F_YEAR,
    F_MONTH,
    F_DAY,
    F_EGGMAP,
    F_EGGYEAR,
    F_EGGMONTH,
    F_EGGDAY,
    F_COOL,
    F_BEAUTY,
    F_CUTE,
    F_SMART,
    F_TOUGH,
    F_SHEEN,
    F_RIBBONS
};
enum {
    NICKNAME_KEYBOARD,
    TRAINER_KEYBOARD,
    SEARCH_KEYBOARD
};
enum {
    K_BACK = 0x10000,
    K_SHIFT,
    K_MODE,
    K_SPACE,
    K_DONE
};

static const char *const tabs[] = { "Build", "Stats", "Moves", "Trainer", "Review" };
static const char *const statNames[] = { "HP", "Attack", "Defense", "Speed", "Sp. Atk", "Sp. Def" };
static const char *const fieldNames[] = { "Species", "Form", "Level", "Nature", "Ability", "Gender", "Shiny", "Held item", "Poké Ball", "Friendship", "Gigantamax", "Nickname", "OT name", "Trainer ID", "Secret ID", "OT gender", "Language", "Pokérus strain", "Pokérus days", "IV", "EV", "Move", "Current PP", "PP Ups", "Party member", "Advanced fields", "Current HP", "Status", "Circle mark", "Triangle mark", "Square mark", "Heart mark", "Star mark", "Diamond mark", "Origin game", "Egg", "Fateful encounter", "Met level", "Met location", "Met terrain", "Met year", "Met month", "Met day", "Egg location", "Egg year", "Egg month", "Egg day", "Cool", "Beauty", "Cute", "Smart", "Tough", "Sheen", "Ribbons" };
static const u8 buildFields[] = { F_SPECIES, F_FORM, F_LEVEL, F_NATURE, F_ABILITY, F_GENDER, F_SHINY, F_ITEM, F_BALL, F_FRIEND, F_GMAX };
static const u8 trainerFields[] = { F_NICK, F_OT, F_TID, F_SID, F_OT_GENDER, F_LANG, F_STRAIN, F_DAYS, F_ADV };
static int catalogForField(int field)
{
    switch (field) {
    case F_SPECIES:
        return CR_SPECIES;
    case F_FORM:
        return CR_FORM;
    case F_NATURE:
        return CR_NATURE;
    case F_ABILITY:
        return CR_ABILITY;
    case F_GENDER:
        return CR_GENDER;
    case F_ITEM:
        return CR_ITEM;
    case F_BALL:
        return CR_BALL;
    case F_LANG:
        return CR_LANGUAGE;
    case F_MOVE:
        return CR_MOVE;
    case F_PARTY:
        return CR_PARTY;
    case F_ORIGIN:
        return CR_ORIGIN;
    case F_STATUS:
        return CR_STATUS;
    case F_RIBBONS:
        return CR_RIBBON;
    default:
        return -1;
    }
}

static const u8 advancedFields[][13] = {
    { F_HP, F_STATUS, F_MARK_1, F_MARK_2, F_MARK_3, F_MARK_4, F_MARK_5, F_MARK_6 },
    { F_ORIGIN, F_EGG, F_FATEFUL, F_METLV, F_METMAP, F_TERRAIN, F_YEAR, F_MONTH, F_DAY, F_EGGMAP, F_EGGYEAR, F_EGGMONTH, F_EGGDAY },
    { F_RIBBONS, F_COOL, F_BEAUTY, F_CUTE, F_SMART, F_TOUGH, F_SHEEN }
};
static const u8 advancedCounts[] = { 8, 13, 7 };
static int isToggleField(int field)
{
    return field == F_SHINY || field == F_GMAX || field == F_OT_GENDER || field == F_EGG || field == F_FATEFUL || (field >= F_MARK_1 && field <= F_MARK_6);
}

typedef struct {
    int catalog, id;
    char text[NAME_SIZE];
} CachedLabel;
typedef struct {
    void *context;
    CrMon mon;
    int tab, mode, field, moveSlot, moveDetailRow, evView;
    int cursor[NUM_TABS], offset[NUM_TABS];
    int advanced, advancedRow, advancedOffset, numberReturn;
    int catalog, indexedCatalog, count, indexedCount, matchCount, selectedMatch, firstVisibleMatch, catalogReturn;
    int keyTarget, keyReturn, keyLayer, keyFocus, numberFocus, numberLimit, replaceNumber;
    int number, dialog, choice, partySlot, error, preset, portraitKey;
    int nextLabelSlot, labelCacheCount;
    int touchDown, touchMoved, touchX, touchY, touchFirstRow, touchRow;
    char text[48], query[32];
    CachedLabel labelCache[32];
    u16 ids[INDEX_MAX], matches[INDEX_MAX];
    char names[INDEX_MAX][NAME_SIZE];
    u16 portrait[80 * 80];
} Editor;

static int clamp(int v, int lo, int hi)
{
    if (v < lo) {
        return lo;
    }
    return v > hi ? hi : v;
}

static int minInt(int a, int b)
{
    return a < b ? a : b;
}

static int maxInt(int a, int b)
{
    return a > b ? a : b;
}

static int hit(int x, int y, int a, int b, int w, int h)
{
    return x >= a && y >= b && x < a + w && y < b + h;
}

static void copy(char *dst, const char *src, int cap)
{
    int i = 0;
    if (cap <= 0) {
        return;
    }
    while (i + 1 < cap && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static void append(char *dst, const char *src, int cap)
{
    int used = (int)strlen(dst);
    if (used < cap) {
        copy(dst + used, src, cap - used);
    }
}

static void formatNumber(int n, char *out)
{
    char reverse[12];
    int i = 0;
    do {
        reverse[i++] = (char)('0' + n % 10);
        n /= 10;
    } while (n);
    while (i) {
        *out++ = reverse[--i];
    }
    *out = 0;
}

static void numberText(char *dst, const char *before, int n, const char *after, int cap)
{
    char temp[12];
    formatNumber(n, temp);
    copy(dst, before, cap);
    append(dst, temp, cap);
    append(dst, after, cap);
}

static int nationalDexNumber(int id)
{
    return id >= 502 ? id - 8 : id;
}

static int readCodepoint(const char **input)
{
    const unsigned char *s = (const unsigned char *)*input;
    int c = *s++;
    if (!c) {
        return 0;
    }
    if (c >= 0xc0 && c < 0xe0 && (s[0] & 0xc0) == 0x80) {
        c = ((c & 31) << 6) | (s[0] & 63);
        s++;
    } else if (c >= 0xe0 && c < 0xf0 && (s[0] & 0xc0) == 0x80 && (s[1] & 0xc0) == 0x80) {
        c = ((c & 15) << 12) | ((s[0] & 63) << 6) | (s[1] & 63);
        s += 2;
    }
    *input = (const char *)s;
    return c;
}

static int foldSearchCharacter(int c)
{
    if (c >= 'a' && c <= 'z') {
        return c - 32;
    }
    if (c == 0xe9 || c == 0xc9 || c == 0xe8) {
        return 'E';
    }
    if (c == 0x2019 || c == 0x2018) {
        return 39;
    }
    if (c == 0x2640) {
        return 'F';
    }
    if (c == 0x2642) {
        return 'M';
    }
    return c;
}

static int characterCount(const char *s)
{
    int n = 0;
    while (*s) {
        readCodepoint(&s);
        n++;
    }
    return n;
}

static void backspace(char *s)
{
    int i = (int)strlen(s);
    if (!i) {
        return;
    }
    i--;
    while (i > 0 && ((unsigned char)s[i] & 0xc0) == 0x80) {
        i--;
    }
    s[i] = 0;
}

static void appendCodepoint(char *s, int c, int maxCharacters, int capacity)
{
    int i = (int)strlen(s);
    int bytes = c < 128 ? 1 : (c < 2048 ? 2 : 3);
    if (i + bytes >= capacity || characterCount(s) >= maxCharacters) {
        return;
    }
    if (c < 128) {
        s[i++] = (char)c;
    } else if (c < 2048) {
        s[i++] = (char)(0xc0 | (c >> 6));
        s[i++] = (char)(0x80 | (c & 63));
    } else {
        s[i++] = (char)(0xe0 | (c >> 12));
        s[i++] = (char)(0x80 | ((c >> 6) & 63));
        s[i++] = (char)(0x80 | (c & 63));
    }
    s[i] = 0;
}

static int totalEV(const CrMon *m)
{
    int sum = 0;
    for (int i = 0; i < 6; i++) {
        sum += m->ev[i];
    }
    return sum;
}

static void rect(u16 *screen, int x, int y, int w, int h, u16 col)
{
    int right = minInt(W, x + w), bottom = minInt(H, y + h);
    x = maxInt(0, x);
    y = maxInt(0, y);
    for (int j = y; j < bottom; j++) {
        u16 *p = screen + j * W + x;
        for (int i = x; i < right; i++) {
            *p++ = col;
        }
    }
}

static void roundRect(u16 *p, int x, int y, int w, int h, u16 col)
{
    rect(p, x + 2, y, w - 4, 1, col);
    rect(p, x + 1, y + 1, w - 2, 1, col);
    rect(p, x, y + 2, w, h - 4, col);
    rect(p, x + 1, y + h - 2, w - 2, 1, col);
    rect(p, x + 2, y + h - 1, w - 4, 1, col);
}
/* Rows are five-bit native pixels, from the top of each seven-pixel glyph. */
static const u8 glyphs[][7] = {
    /* space ! " # $ % & ' */ { 0, 0, 0, 0, 0, 0, 0 }, { 4, 4, 4, 4, 4, 0, 4 }, { 10, 10, 0, 0, 0, 0, 0 }, { 10, 31, 10, 10, 31, 10, 0 }, { 4, 15, 20, 14, 5, 30, 4 }, { 17, 2, 4, 8, 17, 0, 0 }, { 12, 18, 20, 8, 21, 18, 13 }, { 4, 4, 0, 0, 0, 0, 0 },
    /* ( ) * + , - . / */ { 2, 4, 8, 8, 8, 4, 2 },
    { 8, 4, 2, 2, 2, 4, 8 },
    { 0, 4, 21, 14, 21, 4, 0 },
    { 0, 4, 4, 31, 4, 4, 0 },
    { 0, 0, 0, 0, 0, 4, 8 },
    { 0, 0, 0, 14, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 4 },
    { 1, 2, 2, 4, 8, 8, 16 },
    /* 0..9 */ { 14, 17, 19, 21, 25, 17, 14 },
    { 4, 12, 4, 4, 4, 4, 14 },
    { 14, 17, 1, 2, 4, 8, 31 },
    { 30, 1, 1, 14, 1, 1, 30 },
    { 2, 6, 10, 18, 31, 2, 2 },
    { 31, 16, 16, 30, 1, 1, 30 },
    { 6, 8, 16, 30, 17, 17, 14 },
    { 31, 1, 2, 4, 8, 8, 8 },
    { 14, 17, 17, 14, 17, 17, 14 },
    { 14, 17, 17, 15, 1, 2, 12 },
    /* : ; < = > ? @ */ { 0, 0, 4, 0, 0, 4, 0 },
    { 0, 0, 4, 0, 0, 4, 8 },
    { 1, 2, 4, 8, 4, 2, 1 },
    { 0, 0, 31, 0, 31, 0, 0 },
    { 16, 8, 4, 2, 4, 8, 16 },
    { 14, 17, 1, 2, 4, 0, 4 },
    { 14, 17, 23, 21, 23, 16, 14 },
    /* A..Z */ { 14, 17, 17, 31, 17, 17, 17 },
    { 30, 17, 17, 30, 17, 17, 30 },
    { 14, 17, 16, 16, 16, 17, 14 },
    { 28, 18, 17, 17, 17, 18, 28 },
    { 31, 16, 16, 30, 16, 16, 31 },
    { 31, 16, 16, 30, 16, 16, 16 },
    { 14, 17, 16, 23, 17, 17, 15 },
    { 17, 17, 17, 31, 17, 17, 17 },
    { 14, 4, 4, 4, 4, 4, 14 },
    { 7, 2, 2, 2, 2, 18, 12 },
    { 17, 18, 20, 24, 20, 18, 17 },
    { 16, 16, 16, 16, 16, 16, 31 },
    { 17, 27, 21, 21, 17, 17, 17 },
    { 17, 25, 25, 21, 19, 19, 17 },
    { 14, 17, 17, 17, 17, 17, 14 },
    { 30, 17, 17, 30, 16, 16, 16 },
    { 14, 17, 17, 17, 21, 18, 13 },
    { 30, 17, 17, 30, 20, 18, 17 },
    { 15, 16, 16, 14, 1, 1, 30 },
    { 31, 4, 4, 4, 4, 4, 4 },
    { 17, 17, 17, 17, 17, 17, 14 },
    { 17, 17, 17, 17, 17, 10, 4 },
    { 17, 17, 17, 21, 21, 21, 10 },
    { 17, 17, 10, 4, 10, 17, 17 },
    { 17, 17, 10, 4, 4, 4, 4 },
    { 31, 1, 2, 4, 8, 16, 31 },
    /* [ \ ] ^ _ ` */ { 14, 8, 8, 8, 8, 8, 14 },
    { 16, 8, 8, 4, 2, 2, 1 },
    { 14, 2, 2, 2, 2, 2, 14 },
    { 4, 10, 17, 0, 0, 0, 0 },
    { 0, 0, 0, 0, 0, 0, 31 },
    { 4, 2, 0, 0, 0, 0, 0 },
    /* a..z */ { 0, 0, 14, 1, 15, 17, 15 },
    { 16, 16, 22, 25, 17, 17, 30 },
    { 0, 0, 14, 17, 16, 17, 14 },
    { 1, 1, 13, 19, 17, 17, 15 },
    { 0, 0, 14, 17, 31, 16, 14 },
    { 6, 9, 8, 28, 8, 8, 8 },
    { 0, 0, 15, 17, 15, 1, 14 },
    { 16, 16, 22, 25, 17, 17, 17 },
    { 4, 0, 12, 4, 4, 4, 14 },
    { 2, 0, 6, 2, 2, 18, 12 },
    { 16, 16, 18, 20, 24, 20, 18 },
    { 12, 4, 4, 4, 4, 4, 14 },
    { 0, 0, 26, 21, 21, 21, 21 },
    { 0, 0, 22, 25, 17, 17, 17 },
    { 0, 0, 14, 17, 17, 17, 14 },
    { 0, 0, 30, 17, 30, 16, 16 },
    { 0, 0, 15, 17, 15, 1, 1 },
    { 0, 0, 22, 25, 16, 16, 16 },
    { 0, 0, 15, 16, 14, 1, 30 },
    { 8, 8, 28, 8, 8, 9, 6 },
    { 0, 0, 17, 17, 17, 19, 13 },
    { 0, 0, 17, 17, 17, 10, 4 },
    { 0, 0, 17, 17, 21, 21, 10 },
    { 0, 0, 17, 10, 4, 10, 17 },
    { 0, 0, 17, 17, 15, 1, 14 },
    { 0, 0, 31, 2, 4, 8, 31 },
    /* { | } ~ */ { 2, 4, 4, 8, 4, 4, 2 },
    { 4, 4, 4, 4, 4, 4, 4 },
    { 8, 4, 4, 2, 4, 4, 8 },
    { 0, 0, 9, 22, 0, 0, 0 }
};
static const u8 femaleIcon[7] = { 4, 10, 10, 4, 4, 14, 4 }, maleIcon[7] = { 7, 3, 5, 10, 17, 17, 14 }, eAcute[7] = { 2, 4, 14, 17, 31, 16, 14 };
static const u8 *glyph(int c)
{
    if (c == 0x2640) {
        return femaleIcon;
    }
    if (c == 0x2642) {
        return maleIcon;
    }
    if (c == 0xe9) {
        return eAcute;
    }
    if (c >= 127) {
        c = foldSearchCharacter(c);
    }
    if (c < 32 || c > 126) {
        c = '?';
    }
    return glyphs[c - 32];
}

static int widthChar(int c)
{
    return c == ' ' ? 4 : 6;
}

static int width(const char *s, int scale)
{
    int w = 0;
    while (*s) {
        w += scale * widthChar(readCodepoint(&s));
    }
    return w;
}

static void textAt(u16 *p, int x, int y, const char *s, u16 color, int scale, int limit)
{
    int end = x + limit;
    while (*s) {
        int c = readCodepoint(&s);
        int advance = widthChar(c) * scale;
        if (x + advance - 1 > end) {
            break;
        }
        const u8 *g = glyph(c);
        for (int j = 0; j < 7; j++) {
            for (int i = 0; i < 5; i++) {
                if (g[j] & (16 >> i)) {
                    rect(p, x + i * scale, y + j * scale, scale, scale, color);
                }
            }
        }
        x += advance;
    }
}

static void text1(u16 *p, int x, int y, const char *s, u16 c)
{
    textAt(p, x, y, s, c, 1, W - x);
}

static void center(u16 *p, int x, int y, int w, const char *s, u16 color)
{
    textAt(p, x + maxInt(0, (w - width(s, 1)) / 2), y, s, color, 1, w);
}

static void button(u16 *p, int x, int y, int w, int h, const char *s, int active)
{
    roundRect(p, x, y, w, h, active ? TEAL : WHITE);
    center(p, x, y + (h - 7) / 2, w, s, active ? WHITE : INK);
}

static void pill(u16 *p, int x, int y, const char *s, u16 bg, u16 fg)
{
    int w = width(s, 1) + 12;
    roundRect(p, x, y, w, 15, bg);
    text1(p, x + 6, y + 4, s, fg);
}

static void ball(u16 *p, int x, int y, u16 col)
{
    static const u8 shape[9] = { 28, 34, 65, 65, 127, 73, 65, 34, 28 };
    for (int j = 0; j < 9; j++) {
        for (int i = 0; i < 7; i++) {
            if (shape[j] & (64 >> i)) {
                rect(p, x + i, y + j, 1, 1, col);
            }
        }
    }
}

static const char *label(Editor *editor, int catalog, int id)
{
    for (int i = 0; i < editor->labelCacheCount; i++) {
        if (editor->labelCache[i].catalog == catalog && editor->labelCache[i].id == id) {
            return editor->labelCache[i].text;
        }
    }
    CachedLabel *n = &editor->labelCache[editor->nextLabelSlot];
    n->catalog = catalog;
    n->id = id;
    n->text[0] = 0;
    CrLabel(editor->context, &editor->mon, catalog, id, n->text, sizeof(n->text));
    n->text[NAME_SIZE - 1] = 0;
    if (!n->text[0]) {
        copy(n->text, "None", NAME_SIZE);
    }
    editor->nextLabelSlot = (editor->nextLabelSlot + 1) % 32;
    if (editor->labelCacheCount < 32) {
        editor->labelCacheCount++;
    }
    return n->text;
}

static int daysInMonth(int year, int month)
{
    const u8 days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) {
        return 31;
    }
    return days[month - 1] + (month == 2 && year % 4 == 0);
}

static int getFieldValue(Editor *editor, int field)
{
    CrMon *m = &editor->mon;
    if (field >= F_MARK_1 && field <= F_MARK_6) {
        return (m->markings >> (field - F_MARK_1)) & 1;
    }
    if (field >= F_COOL && field <= F_SHEEN) {
        return m->contest[field - F_COOL];
    }
    switch (field) {
    case F_HP:
        return m->hp;
    case F_STATUS:
        return m->status;
    case F_ORIGIN:
        return m->origin;
    case F_EGG:
        return m->isEgg;
    case F_FATEFUL:
        return m->fateful;
    case F_METLV:
        return m->metLevel;
    case F_METMAP:
        return m->metLocation;
    case F_TERRAIN:
        return m->metTerrain;
    case F_YEAR:
        return m->metYear;
    case F_MONTH:
        return m->metMonth;
    case F_DAY:
        return m->metDay;
    case F_EGGMAP:
        return m->eggLocation;
    case F_EGGYEAR:
        return m->eggYear;
    case F_EGGMONTH:
        return m->eggMonth;
    case F_EGGDAY:
        return m->eggDay;
    case F_SPECIES:
        return m->species;
    case F_FORM:
        return m->form;
    case F_LEVEL:
        return m->level;
    case F_NATURE:
        return m->nature;
    case F_ABILITY:
        return m->ability;
    case F_GENDER:
        return m->gender;
    case F_SHINY:
        return m->shiny;
    case F_ITEM:
        return m->item;
    case F_BALL:
        return m->ball;
    case F_FRIEND:
        return m->friendship;
    case F_GMAX:
        return m->gmax;
    case F_TID:
        return m->tid;
    case F_SID:
        return m->sid;
    case F_OT_GENDER:
        return m->otGender;
    case F_LANG:
        return m->language;
    case F_STRAIN:
        return m->pokerus >> 4;
    case F_DAYS:
        return m->pokerus & 15;
    case F_IV:
        return m->iv[editor->cursor[STATS]];
    case F_EV:
        return m->ev[editor->cursor[STATS]];
    case F_MOVE:
        return m->moves[editor->moveSlot];
    case F_PP:
        return m->pp[editor->moveSlot] == 255 ? CrMaxPP(editor->context, m->moves[editor->moveSlot], m->ppUps[editor->moveSlot]) : m->pp[editor->moveSlot];
    case F_UPS:
        return m->ppUps[editor->moveSlot];
    case F_PARTY:
        return editor->partySlot;
    default:
        return 0;
    }
}

static int minimum(int field)
{
    return field == F_LEVEL || field == F_MONTH || field == F_DAY;
}

static int limit(Editor *editor, int field)
{
    switch (field) {
    case F_HP:
        return CrMaxHP(editor->context, &editor->mon);
    case F_METMAP:
    case F_EGGMAP:
        return 65535;
    case F_TERRAIN:
        return 24;
    case F_YEAR:
    case F_EGGYEAR:
        return 99;
    case F_MONTH:
    case F_EGGMONTH:
        return 12;
    case F_DAY:
        return daysInMonth(editor->mon.metYear, editor->mon.metMonth);
    case F_EGGDAY:
        return daysInMonth(editor->mon.eggYear, editor->mon.eggMonth);
    case F_METLV:
    case F_LEVEL:
        return 100;
    case F_COOL:
    case F_BEAUTY:
    case F_CUTE:
    case F_SMART:
    case F_TOUGH:
    case F_SHEEN:
        return 255;
    case F_TID:
    case F_SID:
        return 65535;
    case F_FRIEND:
        return 255;
    case F_STRAIN:
        return 15;
    case F_DAYS:
        return editor->mon.pokerus >> 4 ? 4 : 0;
    case F_IV:
        return 31;
    case F_EV:
        return minInt(252, 510 - totalEV(&editor->mon) + getFieldValue(editor, F_EV));
    case F_PP:
        return editor->mon.moves[editor->moveSlot] ? CrMaxPP(editor->context, editor->mon.moves[editor->moveSlot], editor->mon.ppUps[editor->moveSlot]) : 0;
    case F_UPS:
        return editor->mon.moves[editor->moveSlot] ? 3 : 0;
    default:
        return 1;
    }
}

static void setFieldValue(Editor *editor, int field, int value)
{
    CrMon *m = &editor->mon;
    int changesMaxHP = field == F_SPECIES || field == F_FORM || field == F_LEVEL || field == F_IV || field == F_EV;
    if (field >= F_MARK_1 && field <= F_MARK_6) {
        int bit = 1 << (field - F_MARK_1);
        m->markings = (m->markings & ~bit) | (value ? bit : 0);
        return;
    }
    if (field >= F_COOL && field <= F_SHEEN) {
        m->contest[field - F_COOL] = value;
        return;
    }
    switch (field) {
    case F_HP:
        m->hp = value;
        break;
    case F_STATUS:
        m->status = value;
        break;
    case F_ORIGIN:
        m->origin = value;
        break;
    case F_EGG:
        m->isEgg = value;
        break;
    case F_FATEFUL:
        m->fateful = value;
        break;
    case F_METLV:
        m->metLevel = value;
        break;
    case F_METMAP:
        m->metLocation = value;
        break;
    case F_TERRAIN:
        m->metTerrain = value;
        break;
    case F_YEAR:
        m->metYear = value;
        m->metDay = minInt(m->metDay, daysInMonth(value, m->metMonth));
        break;
    case F_MONTH:
        m->metMonth = value;
        m->metDay = clamp(m->metDay, 1, daysInMonth(m->metYear, value));
        break;
    case F_DAY:
        m->metDay = value;
        break;
    case F_EGGMAP:
        m->eggLocation = value;
        break;
    case F_EGGYEAR:
        m->eggYear = value;
        if (!m->eggMonth) {
            m->eggMonth = 1;
        }
        m->eggDay = clamp(m->eggDay, 1, daysInMonth(value, m->eggMonth));
        break;
    case F_EGGMONTH:
        m->eggMonth = value;
        if (!value) {
            m->eggYear = 0;
        }
        m->eggDay = value ? clamp(m->eggDay, 1, daysInMonth(m->eggYear, value)) : 0;
        break;
    case F_EGGDAY:
        m->eggDay = value;
        if (value && !m->eggMonth) {
            m->eggMonth = 1;
        }
        if (!value) {
            m->eggMonth = 0;
            m->eggYear = 0;
        }
        break;
    case F_SPECIES:
    case F_FORM:
        if (getFieldValue(editor, field) != value) {
            int species = field == F_SPECIES ? value : m->species, form = field == F_FORM ? value : 0;
            CrPrepareSpecies(editor->context, m, species, form);
            editor->labelCacheCount = editor->nextLabelSlot = 0;
            editor->portraitKey = -1;
        }
        break;
    case F_LEVEL:
        m->level = value;
        break;
    case F_NATURE:
        m->nature = value;
        break;
    case F_ABILITY:
        m->ability = value;
        break;
    case F_GENDER:
        m->gender = value;
        break;
    case F_SHINY:
        m->shiny = value;
        break;
    case F_ITEM: {
        if (m->item != value) {
            int oldForm = m->form;
            CrHeldItem(editor->context, m, value);
            if (m->form != oldForm) {
                editor->nextLabelSlot = 0;
                editor->labelCacheCount = 0;
                changesMaxHP = 1;
            }
        }
        break;
    }
    case F_BALL:
        m->ball = value;
        break;
    case F_FRIEND:
        m->friendship = value;
        break;
    case F_GMAX:
        m->gmax = value && CrCanGmax(editor->context, m);
        break;
    case F_TID:
        m->tid = value;
        break;
    case F_SID:
        m->sid = value;
        break;
    case F_OT_GENDER:
        m->otGender = value;
        break;
    case F_LANG:
        m->language = value;
        break;
    case F_STRAIN:
        m->pokerus = value ? (value << 4) | (m->pokerus & 15) : 0;
        break;
    case F_DAYS:
        m->pokerus = (m->pokerus & 0xf0) | value;
        break;
    case F_IV:
        m->iv[editor->cursor[STATS]] = value;
        break;
    case F_EV:
        m->ev[editor->cursor[STATS]] = value;
        break;
    case F_MOVE:
        if (m->moves[editor->moveSlot] == value) {
            break;
        }
        if (!value) {
            /* A native moveset ends at its first empty slot. Preserve each
             * remaining move's PP and PP Ups when removing an earlier move. */
            for (int i = editor->moveSlot; i < 3; i++) {
                m->moves[i] = m->moves[i + 1];
                m->pp[i] = m->pp[i + 1];
                m->ppUps[i] = m->ppUps[i + 1];
            }
            m->moves[3] = 0;
            m->pp[3] = 255;
            m->ppUps[3] = 0;
        } else {
            int moveSlot = editor->moveSlot;
            for (int i = 0; i < moveSlot; i++) {
                if (!m->moves[i]) {
                    moveSlot = i;
                    break;
                }
            }
            editor->moveSlot = moveSlot;
            editor->cursor[MOVES] = moveSlot;
            m->moves[moveSlot] = value;
            m->ppUps[moveSlot] = 0;
            m->pp[moveSlot] = 255;
        }
        break;
    case F_PP:
        m->pp[editor->moveSlot] = value;
        break;
    case F_UPS:
        m->ppUps[editor->moveSlot] = value;
        if (m->pp[editor->moveSlot] != 255 && m->pp[editor->moveSlot] > limit(editor, F_PP)) {
            m->pp[editor->moveSlot] = limit(editor, F_PP);
        }
        break;
    }
    if (changesMaxHP && m->hp != 65535) {
        m->hp = minInt(m->hp, CrMaxHP(editor->context, m));
    }
}

static int isCatalogField(int field)
{
    return catalogForField(field) >= 0;
}

static void formatFieldValue(Editor *editor, int field, char *s, int cap)
{
    int value = getFieldValue(editor, field);
    if (field == F_GMAX && !CrCanGmax(editor->context, &editor->mon)) {
        copy(s, "Unavailable", cap);
        return;
    }
    if (field == F_ADV) {
        copy(s, "Open", cap);
        return;
    }
    if (field == F_HP && value == 65535) {
        copy(s, "Full", cap);
        return;
    }
    if (field == F_METMAP && value == 65535) {
        copy(s, "Current map", cap);
        return;
    }
    if (field == F_RIBBONS) {
        int n = 0;
        for (int i = 0; i < 96; i++) {
            n += (editor->mon.ribbons[i / 8] >> (i % 8)) & 1;
        }
        numberText(s, "", n, " set", cap);
        return;
    }
    if (field == F_YEAR || field == F_EGGYEAR) {
        formatNumber(2000 + value, s);
        return;
    }
    if (isCatalogField(field)) {
        if (field == F_MOVE && !value) {
            copy(s, "Empty", cap);
        } else if (field == F_ITEM && !value) {
            copy(s, "None", cap);
        } else {
            copy(s, label(editor, catalogForField(field), value), cap);
        }
    } else if (field != F_OT_GENDER && isToggleField(field)) {
        copy(s, value ? "On" : "Off", cap);
    } else if (field == F_OT_GENDER) {
        copy(s, value ? "Female" : "Male", cap);
    } else if (field == F_NICK) {
        copy(s, editor->mon.nickname[0] ? editor->mon.nickname : "Species name", cap);
    } else if (field == F_OT) {
        copy(s, editor->mon.otName[0] ? editor->mon.otName : "Player name", cap);
    } else if (field == F_STRAIN && !value) {
        copy(s, "None", cap);
    } else if (field == F_DAYS && !value) {
        copy(s, editor->mon.pokerus ? "Cured" : "None", cap);
    } else {
        formatNumber(value, s);
    }
}

static int startsWith(const char *name, const char *prefix)
{
    while (*prefix) {
        if (*name++ != *prefix++) {
            return 0;
        }
    }
    return 1;
}

static int searchMatch(Editor *editor, int index)
{
    const char *q = editor->query, *name = editor->names[index];
    if (!*q) {
        return 1;
    }
    int numeric = 1;
    for (const char *t = q; *t; t++) {
        if (*t < '0' || *t > '9') {
            numeric = 0;
        }
    }
    if (numeric) {
        char id[12];
        int val = editor->ids[index];
        formatNumber(val, id);
        int nativeMatch = !strcmp(q, id);
        int partial = startsWith(id, q);
        if (editor->catalog == CR_SPECIES) {
            formatNumber(nationalDexNumber(val), id);
            if (!strcmp(q, id)) {
                return 3;
            }
            partial |= startsWith(id, q);
        }
        return nativeMatch ? 2 : partial;
    }
    while (*name) {
        const char *a = name, *b = q;
        while (*a && *b) {
            int c = foldSearchCharacter(readCodepoint(&a)), d = foldSearchCharacter(readCodepoint(&b));
            if (c != d) {
                break;
            }
            if (!*b) {
                return 1;
            }
        }
        readCodepoint(&name);
    }
    return 0;
}

static int isCatalogEntryAllowed(Editor *editor, int id)
{
    if (editor->catalog != CR_MOVE) {
        return 1;
    }
    if (!id) {
        return !editor->mon.moves[editor->moveSlot] || editor->moveSlot != 0 || editor->mon.moves[1] || editor->mon.isEgg;
    }
    for (int i = 0; i < 4; i++) {
        if (i != editor->moveSlot && editor->mon.moves[i] == id) {
            return 0;
        }
    }
    return 1;
}

static void rebuildMatches(Editor *editor)
{
    editor->matchCount = 0;
    for (int score = 3; score >= 1; score--) {
        for (int i = 0; i < editor->indexedCount; i++) {
            if (isCatalogEntryAllowed(editor, editor->ids[i]) && searchMatch(editor, i) == score) {
                editor->matches[editor->matchCount++] = i;
            }
        }
    }
    editor->selectedMatch = 0;
    editor->firstVisibleMatch = 0;
}

static int indexCatalogBatch(Editor *editor, int batch)
{
    int start = editor->indexedCount, limitCount = minInt(start + batch, editor->count), before = editor->matchCount;
    while (editor->indexedCount < limitCount) {
        int i = editor->indexedCount++;
        int id = CrValue(editor->context, &editor->mon, editor->catalog, i);
        editor->ids[i] = id;
        CrLabel(editor->context, &editor->mon, editor->catalog, id, editor->names[i], NAME_SIZE);
        editor->names[i][NAME_SIZE - 1] = 0;
        if (isCatalogEntryAllowed(editor, id)) {
            int score = searchMatch(editor, i);
            if (score >= 2) {
                int insert = 0;
                while (insert < editor->matchCount && searchMatch(editor, editor->matches[insert]) >= score) {
                    insert++;
                }
                memmove(editor->matches + insert + 1, editor->matches + insert, (editor->matchCount - insert) * sizeof(editor->matches[0]));
                editor->matches[insert] = i;
                editor->matchCount++;
            } else if (score) {
                editor->matches[editor->matchCount++] = i;
            }
        }
    }
    return editor->indexedCount > start && (before < 6 || editor->indexedCount == editor->count || editor->indexedCount / 64 != start / 64);
}

static void openCatalog(Editor *editor, int field, int from)
{
    int catalog = catalogForField(field);
    editor->field = field;
    editor->catalogReturn = from;
    editor->mode = CATALOG;
    editor->selectedMatch = editor->firstVisibleMatch = 0;
    editor->query[0] = 0;
    int stable = catalog == CR_SPECIES || catalog == CR_ITEM || catalog == CR_MOVE;
    editor->catalog = catalog;
    if (editor->indexedCatalog != catalog || !stable) {
        editor->indexedCatalog = catalog;
        editor->count = clamp(CrCount(editor->context, &editor->mon, catalog), 0, INDEX_MAX);
        editor->indexedCount = editor->matchCount = 0;
    }
    rebuildMatches(editor);
    indexCatalogBatch(editor, 12);
    if (catalog != CR_PARTY) {
        for (int i = 0; i < editor->matchCount; i++) {
            if (editor->ids[editor->matches[i]] == getFieldValue(editor, field)) {
                editor->selectedMatch = i;
                editor->firstVisibleMatch = maxInt(0, i - 2);
                break;
            }
        }
    }
}

static void openKeyboard(Editor *editor, int target, int previous)
{
    editor->keyTarget = target;
    editor->keyReturn = previous;
    editor->mode = KEYBOARD;
    editor->keyLayer = target == SEARCH_KEYBOARD ? 1 : 0;
    editor->keyFocus = 0;
    const char *initialText = editor->query;
    if (target == NICKNAME_KEYBOARD) {
        initialText = editor->mon.nickname;
    } else if (target == TRAINER_KEYBOARD) {
        initialText = editor->mon.otName;
    }
    copy(editor->text, initialText, sizeof(editor->text));
}

static void openField(Editor *editor, int field, int from)
{
    editor->field = field;
    editor->numberReturn = from;
    if (field == F_ADV) {
        editor->advanced = editor->advancedRow = editor->advancedOffset = 0;
        editor->mode = ADVANCED;
        return;
    }
    if (isCatalogField(field)) {
        openCatalog(editor, field, from);
        return;
    }
    if (field == F_NICK || field == F_OT) {
        openKeyboard(editor, field == F_NICK ? NICKNAME_KEYBOARD : TRAINER_KEYBOARD, from);
        return;
    }
    if (isToggleField(field)) {
        setFieldValue(editor, field, !getFieldValue(editor, field));
        return;
    }
    editor->mode = NUMBER;
    editor->number = getFieldValue(editor, field);
    editor->numberLimit = limit(editor, field);
    if (field == F_YEAR || field == F_EGGYEAR) {
        editor->number += 2000;
        editor->numberLimit += 2000;
    }
    editor->replaceNumber = 1;
    editor->numberFocus = 0;
}

static int pageRows(int tab)
{
    const int n[] = { 11, 6, 4, 9, 1 };
    return n[tab];
}

static void adjustScroll(int *row, int *offset, int count, int visible, int delta)
{
    if (delta >= visible || delta <= -visible) {
        int relative = *row - *offset;
        *offset = clamp(*offset + delta, 0, maxInt(0, count - visible));
        *row = clamp(*offset + relative, 0, maxInt(0, count - 1));
        return;
    }
    *row = clamp(*row + delta, 0, maxInt(0, count - 1));
    *offset = clamp(*offset, maxInt(0, *row - visible + 1), *row);
    *offset = minInt(*offset, maxInt(0, count - visible));
}

static void dialog(Editor *editor, int kind)
{
    editor->mode = CONFIRM;
    editor->dialog = kind;
    editor->choice = 0;
}

static void submit(Editor *editor, int depositSlot)
{
    int result = CrAdd(editor->context, &editor->mon, depositSlot);
    if (result == CR_ADDED) {
        editor->mode = COMPLETE;
        editor->choice = 0;
        return;
    }
    if (result == CR_FULL_PARTY) {
        openCatalog(editor, F_PARTY, EDIT);
        return;
    }
    editor->error = result;
    editor->mode = NOTICE;
}

static void newDraft(Editor *editor)
{
    CrDefaults(editor->context, &editor->mon);
    editor->mode = EDIT;
    editor->tab = BUILD;
    editor->portraitKey = -1;
    editor->labelCacheCount = editor->nextLabelSlot = 0;
    memset(editor->cursor, 0, sizeof(editor->cursor));
    memset(editor->offset, 0, sizeof(editor->offset));
    editor->evView = 0;
    editor->preset = 0;
    editor->partySlot = -1;
}

unsigned CrUiSize(void)
{
    return sizeof(Editor);
}

void CrUiInit(void *state, void *context)
{
    Editor *editor = state;
    memset(editor, 0, sizeof(*editor));
    editor->context = context;
    editor->indexedCatalog = -1;
    newDraft(editor);
}

static void adjustField(Editor *editor, int field, int direction)
{
    if (isToggleField(field)) {
        setFieldValue(editor, field, direction > 0);
        return;
    }
    if (!isCatalogField(field) && field != F_NICK && field != F_OT && field != F_ADV) {
        setFieldValue(editor, field, clamp(getFieldValue(editor, field) + direction, minimum(field), limit(editor, field)));
        return;
    }
    openField(editor, field, EDIT);
}

static void selectEdit(Editor *editor)
{
    int row = editor->cursor[editor->tab];
    switch (editor->tab) {
    case BUILD:
        openField(editor, buildFields[row], EDIT);
        break;
    case TRAINER:
        openField(editor, trainerFields[row], EDIT);
        break;
    case STATS:
        openField(editor, editor->evView ? F_EV : F_IV, EDIT);
        break;
    case MOVES:
        editor->moveSlot = row;
        editor->moveDetailRow = 0;
        editor->mode = MOVE_DETAIL;
        break;
    case REVIEW:
        dialog(editor, ADD_DRAFT);
        break;
    }
}

static void applyPreset(Editor *editor)
{
    if (editor->evView) {
        static const u8 evs[5][6] = { { 0, 0, 0, 0, 0, 0 }, { 4, 252, 0, 252, 0, 0 }, { 4, 0, 0, 252, 252, 0 }, { 252, 4, 252, 0, 0, 0 }, { 252, 0, 0, 0, 4, 252 } };
        memcpy(editor->mon.ev, evs[editor->preset], 6);
    } else {
        memset(editor->mon.iv, editor->preset == 1 ? 0 : 31, 6);
        if (editor->preset == 2) {
            editor->mon.iv[1] = 0;
        }
        if (editor->preset == 3) {
            editor->mon.iv[3] = 0;
        }
        if (editor->preset == 4) {
            editor->mon.iv[1] = 0;
            editor->mon.iv[3] = 0;
        }
    }
    if (editor->mon.hp != 65535) {
        editor->mon.hp = minInt(editor->mon.hp, CrMaxHP(editor->context, &editor->mon));
    }
    editor->mode = EDIT;
}

static const char *const ivPresets[] = { "All 31", "All 0", "0 Attack", "0 Speed", "0 Attack and Speed" };
static const char *const evPresets[] = { "Clear all", "Physical attacker", "Special attacker", "Physical defense", "Special defense" };
static void chooseCatalog(Editor *editor)
{
    if (!editor->matchCount) {
        return;
    }
    int id = editor->ids[editor->matches[editor->selectedMatch]];
    if (editor->field == F_RIBBONS) {
        if (id >= 0 && id < 96) {
            editor->mon.ribbons[id / 8] ^= 1 << (id % 8);
        }
        return;
    }
    if (editor->field == F_PARTY) {
        editor->partySlot = id;
        dialog(editor, SWAP_DRAFT);
        return;
    }
    setFieldValue(editor, editor->field, id);
    editor->mode = editor->catalogReturn;
}
typedef struct {
    int x, y, w, h, code;
    const char *name;
} Key;
static int keyboardLayout(Editor *editor, Key *keys)
{
    static const char *const rows[3][3] = { { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM" }, { "qwertyuiop", "asdfghjkl", "zxcvbnm" }, { "1234567890", "-.'!?/+:,", "é♀♂()&#" } };
    int n = 0;
    for (int j = 0; j < 3; j++) {
        const char *s = rows[editor->keyLayer][j];
        int off = (256 - characterCount(s) * 24) / 2;
        while (*s) {
            Key *k = &keys[n++];
            k->x = off;
            k->y = 56 + 25 * j;
            k->w = 22;
            k->h = 23;
            k->code = readCodepoint(&s);
            k->name = NULL;
            off += 24;
        }
    }
    const int widths[] = { 43, 40, 51, 38, 58 }, commands[] = { K_SHIFT, K_MODE, K_SPACE, K_BACK, K_DONE };
    const char *names[] = { editor->keyLayer == 0 ? "Lower" : "Upper", editor->keyLayer == 2 ? "ABC" : "123", "Space", "Del", "Done" };
    int x = 6;
    for (int i = 0; i < 5; i++) {
        Key *k = &keys[n++];
        k->x = x;
        k->y = 135;
        k->w = widths[i];
        k->h = 26;
        k->code = commands[i];
        k->name = names[i];
        x += widths[i] + 3;
    }
    return n;
}

static int navigateKeys(const Key *keys, int n, int focus, int dx, int dy)
{
    int best = focus, distance = 0x7fff;
    int cx = keys[focus].x + keys[focus].w / 2, cy = keys[focus].y + keys[focus].h / 2;
    for (int i = 0; i < n; i++) {
        int rx = keys[i].x + keys[i].w / 2 - cx, ry = keys[i].y + keys[i].h / 2 - cy;
        if (dx ? (rx * dx <= 0 || ry != 0) : ry * dy <= 0) {
            continue;
        }
        int cost = dx ? rx * dx : ry * dy * 10 + (rx > 0 ? rx : -rx);
        if (cost < distance) {
            distance = cost;
            best = i;
        }
    }
    return best;
}

static void selectAdvancedGroup(Editor *editor, int n)
{
    editor->advanced = clamp(n, 0, 2);
    editor->advancedRow = editor->advancedOffset = 0;
}

static int catalogRows(Editor *editor)
{
    return editor->field == F_PARTY ? 6 : 5;
}

static int catalogTop(Editor *editor)
{
    return editor->field == F_PARTY ? 40 : 54;
}

static void pressKeyboardKey(Editor *editor, int code)
{
    if (code == K_DONE) {
        if (editor->keyTarget == SEARCH_KEYBOARD) {
            copy(editor->query, editor->text, sizeof(editor->query));
            rebuildMatches(editor);
        } else if (editor->keyTarget == NICKNAME_KEYBOARD) {
            copy(editor->mon.nickname, editor->text, sizeof(editor->mon.nickname));
        } else {
            copy(editor->mon.otName, editor->text, sizeof(editor->mon.otName));
        }
        editor->mode = editor->keyReturn;
        return;
    }
    if (code == K_SHIFT) {
        editor->keyLayer = editor->keyLayer == 0 ? 1 : 0;
    } else if (code == K_MODE) {
        editor->keyLayer = editor->keyLayer == 2 ? 1 : 2;
    } else if (code == K_BACK) {
        backspace(editor->text);
    } else {
        int maxCharacters = editor->keyTarget == TRAINER_KEYBOARD ? 7 : 10;
        int capacity = sizeof(editor->text);
        if (editor->keyTarget == SEARCH_KEYBOARD) {
            capacity = sizeof(editor->query);
            maxCharacters = capacity - 1;
        }
        appendCodepoint(editor->text, code == K_SPACE ? ' ' : code, maxCharacters, capacity);
    }
}

static void pressNumberKey(Editor *editor, int key)
{
    static const int code[16] = { 1, 2, 3, 10, 4, 5, 6, 11, 7, 8, 9, 12, 13, 0, 14, 15 };
    int n = code[key];
    if (n <= 9) {
        int value = editor->replaceNumber ? n : editor->number * 10 + n;
        editor->number = clamp(value, 0, editor->numberLimit);
        editor->replaceNumber = 0;
        return;
    }
    if (n == 15) {
        int value = clamp(editor->number, minimum(editor->field), editor->numberLimit);
        if (editor->field == F_YEAR || editor->field == F_EGGYEAR) {
            value = value < 100 ? value : clamp(value - 2000, 0, 99);
        }
        if (editor->field == F_HP && editor->number == 65535) {
            value = 65535;
        }
        setFieldValue(editor, editor->field, value);
        editor->mode = editor->numberReturn;
        return;
    }
    if (editor->number == 65535 && editor->field == F_HP) {
        editor->number = editor->numberLimit;
    }
    if (n == 10) {
        editor->number = editor->field == F_HP ? 65535 : editor->numberLimit;
    }
    if (n == 11) {
        editor->number = (editor->field == F_YEAR || editor->field == F_EGGYEAR) ? 2000 : minimum(editor->field);
    }
    if (n == 12) {
        editor->number /= 10;
    }
    if (n == 13) {
        editor->number = maxInt(minimum(editor->field), editor->number - 1);
    }
    if (n == 14) {
        editor->number = minInt(editor->numberLimit, editor->number + 1);
    }
    editor->replaceNumber = n != 12;
}

static int handleDialog(Editor *editor, u32 k, int touch, int x, int y)
{
    if (k & B) {
        editor->mode = editor->dialog == SWAP_DRAFT ? CATALOG : EDIT;
        return 1;
    }
    if (k & (UP | DOWN | LEFT | RIGHT)) {
        editor->choice ^= 1;
        return 1;
    }
    int act = (k & A) != 0;
    if (touch && hit(x, y, 8, 123, 240, 37)) {
        editor->choice = x >= 128;
        act = 1;
    }
    if (act) {
        if (!editor->choice) {
            editor->mode = editor->dialog == SWAP_DRAFT ? CATALOG : EDIT;
            return 1;
        }
        if (editor->dialog == KEEP_DRAFT) {
            return 2;
        }
        if (editor->dialog == RESTORE_LEVEL_MOVES) {
            CrLevelMoves(editor->context, &editor->mon);
            editor->mode = EDIT;
            return 1;
        }
        submit(editor, editor->dialog == SWAP_DRAFT ? editor->partySlot : -1);
        return 1;
    }
    return 0;
}

// Dispatch a tap on release so a drag across a row never chooses a Pokémon.
// Keep the initial row under the pen stable even as the catalog finishes indexing.
static int readStylus(Editor *editor, int held, int *x, int *y, int *redraw)
{
    if (!held) {
        int tap = editor->touchDown && !editor->touchMoved;
        if (editor->touchDown && editor->touchMoved && editor->mode == CATALOG) {
            *redraw = 1;
        }
        editor->touchDown = 0;
        *x = editor->touchX;
        *y = editor->touchY;
        return tap;
    }

    int catalog = editor->mode == CATALOG;
    int top = catalogTop(editor), rows = catalogRows(editor);
    if (!editor->touchDown) {
        editor->touchDown = 1;
        editor->touchMoved = 0;
        editor->touchX = *x;
        editor->touchY = *y;
        editor->touchFirstRow = editor->firstVisibleMatch;
        editor->touchRow = clamp((*y - top) / 21, 0, rows - 1);
    }
    int dx = *x - editor->touchX, dy = *y - editor->touchY;
    if (dx > 6 || dx < -6 || dy > 6 || dy < -6) {
        editor->touchMoved = 1;
    }
    if (!catalog || !hit(editor->touchX, editor->touchY, 5, top, 251, rows * 21)
        || editor->matchCount <= rows) {
        return 0;
    }

    int last = editor->matchCount - rows;
    int first = editor->touchFirstRow;
    if (editor->touchX >= 232) {
        // The full track is touchable, including its endpoints.
        int span = rows * 21 - 1;
        first = (clamp(*y - top, 0, span) * last + span / 2) / span;
        editor->touchMoved = 1;
    } else if (editor->touchMoved) {
        first = clamp(first - dy / 21, 0, last);
    } else {
        return 0;
    }
    if (editor->firstVisibleMatch != first) {
        editor->firstVisibleMatch = first;
        editor->selectedMatch = first + editor->touchRow;
        *redraw = 1;
    }
    return 0;
}

int CrUiInput(void *state, u32 k, int touch, int x, int y)
{
    Editor *editor = state;
    int redraw = 0, dx = !!(k & RIGHT) - !!(k & LEFT), dy = !!(k & DOWN) - !!(k & UP);
    if (editor->mode == CATALOG || (editor->mode == KEYBOARD && editor->keyTarget == SEARCH_KEYBOARD)) {
        redraw = indexCatalogBatch(editor, 8);
    }
    touch = readStylus(editor, touch, &x, &y, &redraw);
    if (!touch && !k) {
        return redraw;
    }
    if (editor->mode == CONFIRM) {
        return handleDialog(editor, k, touch, x, y);
    }
    if (editor->mode == COMPLETE) {
        if (k & B) {
            return 2;
        }
        if (k & (LEFT | RIGHT | UP | DOWN)) {
            editor->choice ^= 1;
            return 1;
        }
        if (touch && hit(x, y, 8, 123, 240, 37)) {
            editor->choice = x >= 128;
            k |= A;
        }
        if (k & A) {
            if (!editor->choice) {
                return 2;
            }
            newDraft(editor);
            return 1;
        }
        return 0;
    }
    if (editor->mode == NOTICE) {
        if (k & (A | B) || (touch && hit(x, y, 8, 123, 240, 37))) {
            editor->mode = EDIT;
            return 1;
        }
        return 0;
    }
    if (editor->mode == KEYBOARD) {
        if ((k & B) || (touch && hit(x, y, 0, 0, 33, 24))) {
            editor->mode = editor->keyReturn;
            return 1;
        }
        Key keys[36];
        int n = keyboardLayout(editor, keys);
        if (dx || dy) {
            editor->keyFocus = navigateKeys(keys, n, editor->keyFocus, dx, dy);
        } else if (k & START) {
            pressKeyboardKey(editor, K_DONE);
        } else if (k & X) {
            pressKeyboardKey(editor, K_BACK);
        } else if (k & Y) {
            pressKeyboardKey(editor, K_MODE);
        } else if (k & A) {
            pressKeyboardKey(editor, keys[editor->keyFocus].code);
        } else if (touch) {
            for (int i = 0; i < n; i++) {
                if (hit(x, y, keys[i].x, keys[i].y, keys[i].w, keys[i].h)) {
                    editor->keyFocus = i;
                    pressKeyboardKey(editor, keys[i].code);
                    break;
                }
            }
        }
        return 1;
    }
    if (editor->mode == NUMBER) {
        if ((k & B) || (touch && hit(x, y, 0, 0, 33, 24))) {
            editor->mode = editor->numberReturn;
            return 1;
        }
        if (dx || dy) {
            editor->numberFocus = clamp(editor->numberFocus % 4 + dx, 0, 3) + 4 * clamp(editor->numberFocus / 4 + dy, 0, 3);
        } else if (k & START) {
            pressNumberKey(editor, 15);
        } else if (k & A) {
            pressNumberKey(editor, editor->numberFocus);
        } else if (k & X) {
            pressNumberKey(editor, 11);
        } else if (touch && hit(x, y, 6, 56, 244, 111)) {
            int i = (x - 6) / 61 + 4 * ((y - 56) / 28);
            if (i < 16) {
                editor->numberFocus = i;
                pressNumberKey(editor, i);
            }
        }
        return 1;
    }
    if (editor->mode == CATALOG) {
        int rows = catalogRows(editor), top = catalogTop(editor);
        if ((k & B) || (touch && hit(x, y, 0, 0, 32, 24))) {
            editor->mode = editor->catalogReturn;
            return 1;
        }
        if (editor->field != F_PARTY && ((k & X) || (touch && hit(x, y, 8, 26, 240, 24)))) {
            openKeyboard(editor, SEARCH_KEYBOARD, CATALOG);
            return 1;
        }
        if (k & Y) {
            editor->query[0] = 0;
            rebuildMatches(editor);
            return 1;
        }
        if (editor->field == F_RIBBONS && (k & START)) {
            editor->mode = editor->catalogReturn;
            return 1;
        }
        if (touch && hit(x, y, 0, 167, 256, 25)) {
            if (x < 56) {
                dy = -rows;
            } else if (x >= 200) {
                dy = rows;
            } else if (editor->field == F_RIBBONS) {
                editor->mode = editor->catalogReturn;
            }
        }
        if (k & (L | LEFT)) {
            dy = -rows;
        }
        if (k & (R | RIGHT)) {
            dy = rows;
        }
        if (dy) {
            adjustScroll(&editor->selectedMatch, &editor->firstVisibleMatch, editor->matchCount, rows, dy);
            return 1;
        }
        if (touch && hit(x, y, 5, top, 246, rows * 21)) {
            int pick = editor->firstVisibleMatch + (y - top) / 21;
            if (pick < editor->matchCount) {
                editor->selectedMatch = pick;
                chooseCatalog(editor);
            }
            return 1;
        }
        if (k & A) {
            chooseCatalog(editor);
        }
        return 1;
    }
    if (editor->mode == MOVE_DETAIL) {
        if ((k & B) || (touch && hit(x, y, 0, 0, 32, 24))) {
            editor->mode = EDIT;
            return 1;
        }
        editor->moveDetailRow = clamp(editor->moveDetailRow + dy, 0, 3);
        if (touch && hit(x, y, 6, 39, 244, 120)) {
            editor->moveDetailRow = (y - 39) / 30;
            k |= A;
        }
        if (k & A) {
            if (editor->moveDetailRow == 3) {
                editor->mon.pp[editor->moveSlot] = 255;
            } else if (editor->moveDetailRow == 0 || editor->mon.moves[editor->moveSlot]) {
                static const u8 editableMoveFields[] = { F_MOVE, F_PP, F_UPS };
                openField(editor, editableMoveFields[editor->moveDetailRow], MOVE_DETAIL);
            }
        }
        return 1;
    }
    if (editor->mode == PRESETS) {
        if ((k & B) || (touch && hit(x, y, 0, 0, 32, 24))) {
            editor->mode = EDIT;
            return 1;
        }
        editor->preset = clamp(editor->preset + dy, 0, 4);
        if (touch && hit(x, y, 5, 38, 246, 125)) {
            editor->preset = (y - 38) / 25;
            k |= A;
        }
        if (k & A) {
            applyPreset(editor);
        }
        return 1;
    }
    if (editor->mode == ADVANCED) {
        if ((k & B) || (touch && hit(x, y, 0, 0, 32, 24))) {
            editor->mode = EDIT;
            return 1;
        }
        if (k & (L | R)) {
            selectAdvancedGroup(editor, (editor->advanced + ((k & R) ? 1 : 2)) % 3);
            return 1;
        }
        if (touch && hit(x, y, 4, 27, 248, 23)) {
            selectAdvancedGroup(editor, minInt(2, (x - 4) / 83));
            return 1;
        }
        if (touch && hit(x, y, 0, 166, 256, 26)) {
            dy = x < 128 ? -ROWS : ROWS;
        }
        adjustScroll(&editor->advancedRow, &editor->advancedOffset, advancedCounts[editor->advanced], ROWS, dy);
        if (touch && hit(x, y, 5, 55, 246, 105)) {
            int pick = editor->advancedOffset + (y - 55) / 21;
            if (pick < advancedCounts[editor->advanced]) {
                editor->advancedRow = pick;
                k |= A;
            }
        }
        if (k & A) {
            openField(editor, advancedFields[editor->advanced][editor->advancedRow], ADVANCED);
        }
        return 1;
    }
    if (k & B) {
        dialog(editor, KEEP_DRAFT);
        return 1;
    }
    if (k & START) {
        editor->tab = REVIEW;
        return 1;
    }
    if (k & (L | R)) {
        editor->tab = (editor->tab + ((k & R) ? 1 : NUM_TABS - 1)) % NUM_TABS;
        return 1;
    }
    if (touch && y >= 0 && y < 28 && x >= 0 && x < W) {
        editor->tab = minInt(NUM_TABS - 1, x / 51);
        return 1;
    }
    int t = editor->tab, row = editor->cursor[t], n = pageRows(t);
    if (t == MOVES && ((k & Y) || (touch && hit(x, y, 8, 164, 240, 26)))) {
        dialog(editor, RESTORE_LEVEL_MOVES);
        return 1;
    }
    if (t == STATS) {
        if ((k & X) || (touch && hit(x, y, 7, 32, 148, 23))) {
            editor->evView = touch ? x >= 79 : !editor->evView;
            return 1;
        }
        if ((k & Y) || (touch && hit(x, y, 165, 32, 84, 23))) {
            editor->mode = PRESETS;
            editor->preset = 0;
            return 1;
        }
        if (touch && hit(x, y, 5, 59, 246, 102)) {
            editor->cursor[t] = (y - 59) / 17;
            k |= A;
        }
        if (dx) {
            adjustField(editor, editor->evView ? F_EV : F_IV, dx);
            return 1;
        }
        editor->cursor[t] = clamp(editor->cursor[t] + dy, 0, 5);
    } else if (t == REVIEW) {
        if (touch && hit(x, y, 0, 166, 64, 26)) {
            dialog(editor, KEEP_DRAFT);
            return 1;
        }
        if (touch && hit(x, y, 8, 124, 240, 36)) {
            k |= A;
        }
    } else {
        int height = t == MOVES ? 31 : 24, top = t == MOVES ? 36 : 40, visible = t == MOVES ? 4 : ROWS;
        if (touch && hit(x, y, 0, 164, 256, 28)) {
            dy = x < 128 ? -visible : visible;
        }
        adjustScroll(&editor->cursor[t], &editor->offset[t], n, visible, dy);
        if (touch && hit(x, y, 5, top, 246, visible * height)) {
            int pick = editor->offset[t] + (y - top) / height;
            if (pick < n) {
                editor->cursor[t] = pick;
                k |= A;
            }
        }
        if (dx && t != MOVES) {
            adjustField(editor, t == BUILD ? buildFields[row] : trainerFields[row], dx);
            return 1;
        }
    }
    if (k & A) {
        selectEdit(editor);
    }
    return 1;
}

static void drawPreview(Editor *editor, u16 *p)
{
    CrMon view = editor->mon;
    int preview = 0;
    if (editor->mode == CATALOG && editor->matchCount && (editor->field == F_SPECIES || editor->field == F_FORM)) {
        int id = editor->ids[editor->matches[editor->selectedMatch]];
        if (editor->field == F_SPECIES && view.species != id) {
            view.species = id;
            view.form = 0;
            view.nickname[0] = 0;
            preview = 1;
        }
        if (editor->field == F_FORM && view.form != id) {
            view.form = id;
            preview = 1;
        }
    }
    if (preview) {
        // Some retail species have art only for their legal gender. Preview the
        // same gender that selecting this species or form will put in the draft.
        view.gender = CrValue(editor->context, &view, CR_GENDER, 0);
    }
    int key = view.species | (view.form << 10) | (view.shiny << 18) | (view.gender << 19);
    if (key != editor->portraitKey) {
        memset(editor->portrait, 0, sizeof(editor->portrait));
        CrPortrait(editor->context, &view, editor->portrait);
        editor->portraitKey = key;
    }
    rect(p, 0, 0, W, H, DEEP);
    rect(p, 0, 27, W, 1, NIGHTLINE);
    ball(p, 9, 9, MINT);
    text1(p, 22, 10, "POKÉMON CREATOR", WHITE);
    pill(p, 198, 6, editor->mode == COMPLETE ? "ADDED" : preview ? "VIEW"
                                                                 : "DRAFT",
        NIGHT,
        MINT);
    roundRect(p, 8, 36, 94, 100, NIGHT);
    rect(p, 15, 42, 12, 1, SKY);
    rect(p, 14, 42, 1, 11, SKY);
    rect(p, 83, 129, 12, 1, SKY);
    rect(p, 95, 119, 1, 11, SKY);
    for (int j = 0; j < 8; j++) {
        for (int i = 0; i < 9; i++) {
            rect(p, 19 + i * 9, 50 + j * 10, 1, 1, NIGHTLINE);
        }
    }
    for (int j = 0; j < 80; j++) {
        for (int i = 0; i < 80; i++) {
            u16 pixel = editor->portrait[j * 80 + i];
            if (pixel & 0x8000) {
                p[(45 + j) * W + 15 + i] = pixel;
            }
        }
    }
    char n[40];
    numberText(n, "No. ", nationalDexNumber(view.species), "", sizeof(n));
    text1(p, 111, 40, n, MINT);
    if (view.shiny) {
        pill(p, 192, 35, "Shiny", GOLD, CREAM);
    }
    const char *species = label(editor, CR_SPECIES, view.species);
    const char *name = view.nickname[0] ? view.nickname : species;
    int scale = width(name, 2) <= 137 ? 2 : 1;
    textAt(p, 111, 54, name, WHITE, scale, 137);
    if (view.nickname[0]) {
        textAt(p, 111, 77, species, SKY, 1, 138);
    } else if (view.form && !preview) {
        textAt(p, 111, 77, label(editor, CR_FORM, view.form), SKY, 1, 138);
    } else {
        textAt(p, 111, 77, view.form ? "Alternate form" : "Base form", SKY, 1, 138);
    }
    numberText(n, "Lv. ", view.level, "", sizeof(n));
    pill(p, 110, 93, n, MINT, DEEP);
    pill(p, 176, 93, view.gender == 0 ? "Male" : view.gender == 1 ? "Female"
                                                                  : "Neutral",
        NIGHT,
        WHITE);
    if (view.isEgg) {
        text1(p, 111, 119, "Egg", SUN);
    } else if (view.gmax) {
        text1(p, 111, 119, "Gigantamax factor", SUN);
    } else {
        textAt(p, 111, 119, label(editor, CR_BALL, view.ball), SKY, 1, 137);
    }
    rect(p, 8, 144, 240, 1, NIGHTLINE);
    text1(p, 10, 154, "NATURE", MINT);
    textAt(p, 64, 154, label(editor, CR_NATURE, view.nature), WHITE, 1, 181);
    text1(p, 10, 172, "ABILITY", MINT);
    if (preview) {
        textAt(p, 64, 172, "Select to update", SKY, 1, 181);
    } else {
        textAt(p, 64, 172, label(editor, CR_ABILITY, view.ability), WHITE, 1, 181);
    }
}

static void drawTabs(Editor *editor, u16 *p)
{
    rect(p, 0, 0, W, 27, WHITE);
    for (int i = 0; i < NUM_TABS; i++) {
        int w = i == 4 ? 52 : 51;
        center(p, i * 51, 10, w, tabs[i], editor->tab == i ? TEAL : GRAY);
        if (i == editor->tab) {
            rect(p, i * 51 + 5, 23, w - 10, 3, SEA);
        }
    }
    rect(p, 0, 26, W, 1, RULE);
}

static void drawTitleBar(u16 *p, const char *s)
{
    rect(p, 0, 0, W, 26, TEAL);
    text1(p, 10, 9, "<", MINT);
    textAt(p, 32, 9, s, WHITE, 1, 218);
}

static void footer(u16 *p, const char *a, const char *b, const char *c)
{
    rect(p, 0, 168, W, 24, WHITE);
    rect(p, 0, 167, W, 1, RULE);
    textAt(p, 8, 178, a, TEAL, 1, 59);
    center(p, 55, 178, 146, b, GRAY);
    int w = width(c, 1);
    textAt(p, maxInt(197, 248 - w), 178, c, TEAL, 1, 51);
}

static void row(u16 *p, int y, int h, const char *a, const char *b, int active)
{
    roundRect(p, 6, y, 244, h - 2, active ? PALE : WHITE);
    if (active) {
        rect(p, 7, y + 3, 3, h - 8, SEA);
    }
    int ty = y + (h - 8) / 2, labelEnd = b[0] ? 108 : 217;
    textAt(p, 14, ty, a, INK, 1, labelEnd);
    if (b[0]) {
        int space = 116, x = 242 - minInt(width(b, 1), space);
        textAt(p, x, ty, b, active ? TEAL : GRAY, 1, space);
    }
}

static void progressBar(u16 *p, int x, int y, int w, int v, int max, u16 bg, u16 fg)
{
    rect(p, x, y, w, 4, bg);
    if (v && max) {
        rect(p, x, y, maxInt(1, minInt(w, w * v / max)), 4, fg);
    }
}

static void drawEditPage(Editor *editor, u16 *p)
{
    char value[48], info[48];
    drawTabs(editor, p);
    if (editor->tab == BUILD || editor->tab == TRAINER) {
        int n = pageRows(editor->tab), start = editor->offset[editor->tab];
        const u8 *fields = editor->tab == BUILD ? buildFields : trainerFields;
        numberText(info, "", editor->cursor[editor->tab] + 1, " / ", sizeof(info));
        formatNumber(n, value);
        append(info, value, sizeof(info));
        text1(p, 10, 30, editor->tab == BUILD ? "Pokémon details" : "Trainer & history", GRAY);
        textAt(p, 207, 30, info, TEAL, 1, 45);
        for (int i = 0; i < ROWS && start + i < n; i++) {
            int field = fields[start + i];
            formatFieldValue(editor, field, value, sizeof(value));
            row(p, 40 + 24 * i, 24, fieldNames[field], value, start + i == editor->cursor[editor->tab]);
        }
        footer(p, "< Page", "A Edit   B Exit", "Page >");
    } else if (editor->tab == STATS) {
        button(p, 7, 32, 69, 22, "IVs", !editor->evView);
        button(p, 79, 32, 69, 22, "EVs", editor->evView);
        button(p, 165, 32, 84, 22, "Presets", 0);
        int sum = totalEV(&editor->mon);
        for (int i = 0; i < 6; i++) {
            int y = 59 + i * 17, active = i == editor->cursor[STATS];
            roundRect(p, 6, y, 244, 16, active ? PALE : WHITE);
            text1(p, 12, y + 4, statNames[i], INK);
            int v = editor->evView ? editor->mon.ev[i] : editor->mon.iv[i], cap = editor->evView ? 252 : 31;
            progressBar(p, 86, y + 6, 110, v, cap, RULE, active ? SEA : SKY);
            formatNumber(v, value);
            textAt(p, 240 - width(value, 1), y + 4, value, TEAL, 1, 29);
        }
        if (editor->evView) {
            numberText(info, "", sum, " / 510 EVs", sizeof(info));
            footer(p, "X IV/EV", info, "Y Preset");
        } else {
            footer(p, "X IV/EV", "A Set     < > Adjust", "Y Preset");
        }
    } else if (editor->tab == MOVES) {
        for (int i = 0; i < 4; i++) {
            int y = 36 + i * 31, active = i == editor->cursor[MOVES], id = editor->mon.moves[i];
            roundRect(p, 6, y, 244, 29, active ? PALE : WHITE);
            char ix[3];
            formatNumber(i + 1, ix);
            roundRect(p, 12, y + 6, 17, 17, active ? TEAL : RULE);
            center(p, 12, y + 11, 17, ix, active ? WHITE : GRAY);
            textAt(p, 38, y + 5, id ? label(editor, CR_MOVE, id) : "Empty move slot", INK, 1, 197);
            if (id) {
                int cap = CrMaxPP(editor->context, id, editor->mon.ppUps[i]);
                numberText(info, "PP ", editor->mon.pp[i] == 255 ? cap : editor->mon.pp[i], "/", sizeof(info));
                formatNumber(cap, value);
                append(info, value, sizeof(info));
                append(info, "    PP Ups ", sizeof(info));
                formatNumber(editor->mon.ppUps[i], value);
                append(info, value, sizeof(info));
                textAt(p, 38, y + 17, info, GRAY, 1, 207);
            }
        }
        button(p, 8, 164, 240, 24, "Y  Level-up moves", 0);
    } else {
        text1(p, 10, 35, "Party preview", GRAY);
        roundRect(p, 7, 49, 242, 65, WHITE);
        text1(p, 14, 58, "Pokémon", GRAY);
        textAt(p, 84, 58, label(editor, CR_SPECIES, editor->mon.species), INK, 1, 158);
        text1(p, 14, 77, "Held item", GRAY);
        formatFieldValue(editor, F_ITEM, value, sizeof(value));
        textAt(p, 84, 77, value, INK, 1, 158);
        text1(p, 14, 96, "Trainer", GRAY);
        formatFieldValue(editor, F_OT, value, sizeof(value));
        textAt(p, 84, 96, value, INK, 1, 158);
        button(p, 8, 124, 240, 35, "Add to party", 1);
        footer(p, "Exit", "Tap to add or exit", "");
    }
}

static void drawCatalogPage(Editor *editor, u16 *p)
{
    drawTitleBar(p, editor->field == F_PARTY ? "Choose who goes to the PC" : fieldNames[editor->field]);
    int top = catalogTop(editor), rows = catalogRows(editor);
    if (editor->field == F_PARTY) {
        text1(p, 10, 30, "Your party is full.", GRAY);
    } else {
        roundRect(p, 7, 29, 242, 21, WHITE);
        text1(p, 13, 36, editor->query[0] ? editor->query : "Search name or number", editor->query[0] ? INK : GRAY);
        text1(p, 230, 36, "X", TEAL);
    }
    if (!editor->matchCount) {
        text1(p, 14, top + 12, editor->indexedCount < editor->count ? "Searching..." : "No matches", GRAY);
    }
    int right = editor->matchCount > rows ? 227 : 250;
    for (int i = 0; i < rows && editor->firstVisibleMatch + i < editor->matchCount; i++) {
        int pos = editor->firstVisibleMatch + i, idx = editor->matches[pos], id = editor->ids[idx];
        char tail[20];
        tail[0] = 0;
        if (editor->field == F_RIBBONS) {
            copy(tail, (id >= 0 && id < 96 && (editor->mon.ribbons[id / 8] & (1 << (id % 8)))) ? "On" : "Off", sizeof(tail));
        } else if (editor->catalog == CR_SPECIES || editor->catalog == CR_MOVE || editor->catalog == CR_ITEM) {
            numberText(tail, "#", editor->catalog == CR_SPECIES ? nationalDexNumber(id) : id, "", sizeof(tail));
        }
        int y = top + i * 21, active = pos == editor->selectedMatch;
        roundRect(p, 6, y, right - 6, 19, active ? PALE : WHITE);
        if (active) {
            rect(p, 7, y + 3, 3, 13, SEA);
        }
        int w = width(tail, 1);
        textAt(p, 14, y + 6, editor->names[idx], INK, 1, right - 29 - w);
        textAt(p, right - 8 - w, y + 6, tail, TEAL, 1, w + 1);
    }
    if (editor->matchCount > rows) {
        int track = rows * 21 - 2;
        int thumb = maxInt(12, track * rows / editor->matchCount);
        int pos = (track - thumb) * editor->firstVisibleMatch / (editor->matchCount - rows);
        roundRect(p, 237, top, 9, track, RULE);
        roundRect(p, 234, top + pos, 15, thumb, TEAL);
    }
    char info[36];
    if (editor->field == F_RIBBONS) {
        copy(info, "A Toggle  START Done", sizeof(info));
    } else if (editor->indexedCount < editor->count) {
        copy(info, "Loading names...", sizeof(info));
    } else {
        numberText(info, "", editor->matchCount, editor->matchCount == 1 ? " result" : " results", sizeof(info));
    }
    footer(p, "< Page", info, "Page >");
}

static void drawKeyboardPage(Editor *editor, u16 *p)
{
    drawTitleBar(p, editor->keyTarget == SEARCH_KEYBOARD ? "Search catalog" : editor->keyTarget == NICKNAME_KEYBOARD ? "Edit nickname"
                                                                                                                     : "Edit trainer name");
    roundRect(p, 7, 30, 242, 20, WHITE);
    textAt(p, 13, 37, editor->text, INK, 1, 224);
    rect(p, minInt(235, 14 + width(editor->text, 1)), 36, 2, 9, SEA);
    Key keys[36];
    int n = keyboardLayout(editor, keys);
    for (int i = 0; i < n; i++) {
        Key *k = &keys[i];
        char name[6] = { 0 };
        if (!k->name) {
            appendCodepoint(name, k->code, 1, sizeof(name));
        }
        button(p, k->x, k->y, k->w, k->h, k->name ? k->name : name, i == editor->keyFocus);
    }
    footer(p, "B Cancel", editor->keyTarget == SEARCH_KEYBOARD ? "Name or numeric ID" : "X Delete", "START OK");
}

static void drawNumberPage(Editor *editor, u16 *p)
{
    char n[30], title[34];
    copy(title, fieldNames[editor->field], sizeof(title));
    if (editor->field == F_IV || editor->field == F_EV) {
        append(title, " / ", sizeof(title));
        append(title, statNames[editor->cursor[STATS]], sizeof(title));
    }
    drawTitleBar(p, title);
    roundRect(p, 7, 30, 242, 20, WHITE);
    if (editor->field == F_HP && editor->number == 65535) {
        copy(n, "Full HP", sizeof(n));
    } else if (editor->field == F_METMAP && editor->number == 65535) {
        copy(n, "Current map", sizeof(n));
    } else if (editor->field == F_YEAR || editor->field == F_EGGYEAR) {
        formatNumber(editor->number, n);
    } else {
        formatNumber(editor->number, n);
    }
    text1(p, 14, 37, n, INK);
    numberText(n, "Max ", editor->numberLimit, "", sizeof(n));
    textAt(p, 241 - width(n, 1), 37, n, GRAY, 1, 78);
    static const char *const labels[] = { "1", "2", "3", "Max", "4", "5", "6", "Min", "7", "8", "9", "Del", "-1", "0", "+1", "OK" };
    for (int i = 0; i < 16; i++) {
        button(p, 7 + (i % 4) * 61, 56 + (i / 4) * 28, 58, 25, labels[i], editor->numberFocus == i);
    }
    footer(p, "B Cancel", "A Enter", "START OK");
}

static void drawMovePage(Editor *editor, u16 *p)
{
    char s[48], n[22];
    numberText(n, "Move slot ", editor->moveSlot + 1, "", sizeof(n));
    drawTitleBar(p, n);
    const char *const names[] = { "Move", "Current PP", "PP Ups", "Refill PP" };
    for (int i = 0; i < 4; i++) {
        if (i < 3) {
            formatFieldValue(editor, i == 0 ? F_MOVE : i == 1 ? F_PP
                                                              : F_UPS,
                s,
                sizeof(s));
        } else {
            copy(s, "Full", sizeof(s));
        }
        row(p, 39 + i * 30, 30, names[i], s, i == editor->moveDetailRow);
    }
    footer(p, "B Back", "A Edit", "");
}

static void drawAdvancedPage(Editor *editor, u16 *p)
{
    const char *const groups[] = { "Condition", "Origin", "Awards" };
    drawTitleBar(p, "Advanced fields");
    for (int i = 0; i < 3; i++) {
        button(p, 5 + 83 * i, 29, 80, 21, groups[i], editor->advanced == i);
    }
    for (int i = 0; i < ROWS && editor->advancedOffset + i < advancedCounts[editor->advanced]; i++) {
        int field = advancedFields[editor->advanced][editor->advancedOffset + i];
        char s[40];
        formatFieldValue(editor, field, s, sizeof(s));
        row(p, 55 + i * 21, 21, fieldNames[field], s, editor->advancedRow == editor->advancedOffset + i);
    }
    footer(p, "< Page", "L/R Groups   A Edit", "Page >");
}

static void drawDialog(Editor *editor, u16 *p)
{
    const char *heading, *line1, *line2 = "", *no = "Back", *yes = NULL;
    if (editor->mode == NOTICE) {
        heading = "Could not add Pokémon";
        line1 = editor->error == CR_FULL_BOXES ? "All PC boxes are full." : "Check this Pokémon's settings.";
        line2 = editor->error == CR_FULL_BOXES ? "Free a PC slot and try again." : "Edit the draft and try again.";
        no = "Return to editor";
    } else if (editor->mode == COMPLETE) {
        heading = "Pokémon added";
        line1 = "Your new Pokémon is in the party.";
        line2 = "Save the game to keep your changes.";
        no = "Finish";
        yes = "Create another";
    } else if (editor->dialog == KEEP_DRAFT) {
        heading = "Discard this draft?";
        line1 = "Your unsaved edits will be lost.";
        no = "Keep editing";
        yes = "Discard";
    } else if (editor->dialog == RESTORE_LEVEL_MOVES) {
        heading = "Use level-up moves?";
        line1 = "Replace moves with this form's";
        line2 = "level-up set and reset PP and PP Ups.";
        no = "Keep moves";
        yes = "Use learnset";
    } else if (editor->dialog == ADD_DRAFT) {
        heading = "Add this Pokémon?";
        line1 = editor->mon.nickname[0] ? editor->mon.nickname : label(editor, CR_SPECIES, editor->mon.species);
        line2 = "will join your party.";
        yes = "Add to party";
    } else {
        heading = "Move this Pokémon to the PC?";
        line1 = label(editor, CR_PARTY, editor->partySlot);
        line2 = "will go to a free box slot.";
        yes = "Move and add";
    }
    drawTitleBar(p, editor->mode == COMPLETE ? "Complete" : editor->mode == NOTICE ? "Party storage"
                                                                                   : "Confirm");
    roundRect(p, 8, 38, 240, 78, WHITE);
    textAt(p, 16, 48, heading, INK, 1, 226);
    rect(p, 16, 62, 222, 1, RULE);
    textAt(p, 16, 74, line1, TEAL, 1, 225);
    textAt(p, 16, 91, line2, GRAY, 1, 225);
    if (yes) {
        button(p, 8, 124, 116, 34, no, editor->choice == 0);
        button(p, 130, 124, 118, 34, yes, editor->choice != 0);
    } else {
        button(p, 8, 124, 240, 34, no, 1);
    }
    footer(p, "", "A Choose", "");
}

void CrUiDraw(void *state, u16 *top, u16 *bottom)
{
    Editor *editor = state;
    // Keep the previous preview while the list is moving. Read the selected
    // portrait from the cartridge once the stylus lifts.
    if (!(editor->mode == CATALOG && editor->touchDown && editor->touchMoved)) {
        drawPreview(editor, top);
    }
    rect(bottom, 0, 0, W, H, PAPER);
    switch (editor->mode) {
    case EDIT:
        drawEditPage(editor, bottom);
        break;
    case CATALOG:
        drawCatalogPage(editor, bottom);
        break;
    case KEYBOARD:
        drawKeyboardPage(editor, bottom);
        break;
    case NUMBER:
        drawNumberPage(editor, bottom);
        break;
    case MOVE_DETAIL:
        drawMovePage(editor, bottom);
        break;
    case PRESETS:
        drawTitleBar(bottom, editor->evView ? "EV presets" : "IV presets");
        for (int i = 0; i < 5; i++) {
            row(bottom, 38 + i * 25, 25, (editor->evView ? evPresets : ivPresets)[i], "", i == editor->preset);
        }
        footer(bottom, "B Back", "A Apply preset", "");
        break;
    case ADVANCED:
        drawAdvancedPage(editor, bottom);
        break;
    default:
        drawDialog(editor, bottom);
        break;
    }
}
