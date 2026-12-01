/* Run with cc -std=c99 -O2 -o /tmp/test-creator test_editor.c && /tmp/test-creator */
#define CR_HOST
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "editor.c"

typedef struct {
    int labelCount, pictureCount, prepared, levelMovesReads, writes, depositSlot, storage, boxesFull;
} TestGame;
static TestGame game;
static Editor editor;
static u16 topBuffer[W * H + 2], bottomBuffer[W * H + 2];
static u16 *const top = topBuffer + 1, *const bottom = bottomBuffer + 1;

void CrDefaults(void *ctx, CrMon *m)
{
    (void)ctx;
    memset(m, 0, sizeof(*m));
    m->species = 1;
    m->level = 5;
    m->ball = 4;
    m->friendship = 70;
    m->hp = 65535;
    m->moves[0] = 1;
    m->moves[1] = 2;
    memset(m->pp, 255, 4);
    memset(m->iv, 31, 6);
    m->tid = 12345;
    m->sid = 789;
    m->metYear = 26;
    m->metMonth = 12;
    m->metDay = 1;
    m->metLocation = 65535;
    copy(m->otName, "Lucas", sizeof(m->otName));
}

void CrPrepareSpecies(void *ctx, CrMon *m, int species, int form)
{
    TestGame *g = ctx;
    g->prepared++;
    m->species = species;
    m->form = form;
    m->ability = 0;
}

void CrLevelMoves(void *ctx, CrMon *m)
{
    TestGame *game = ctx;
    game->levelMovesReads++;
    m->moves[0] = m->species;
    m->moves[1] = m->level;
    m->moves[2] = m->form + 1;
    m->moves[3] = 0;
    memset(m->ppUps, 0, sizeof(m->ppUps));
    memset(m->pp, 255, sizeof(m->pp));
}

void CrHeldItem(void *ctx, CrMon *m, int item)
{
    (void)ctx;
    m->item = item;
    if (m->species == 487) {
        m->form = item == 112;
    }
}

int CrCount(void *ctx, const CrMon *m, int catalog)
{
    (void)ctx;
    (void)m;
    const int n[] = { 905, 2, 3, 3, 25, 707, 12, 768, 6, 8, 13, 8, 80 };
    return n[catalog];
}

int CrValue(void *ctx, const CrMon *m, int catalog, int i)
{
    (void)ctx;
    (void)m;
    if (catalog == CR_SPECIES) {
        int id = i + 1;
        return id >= 494 ? id + 8 : id;
    }
    return i;
}

void CrLabel(void *ctx, const CrMon *m, int catalog, int val, char *s, int cap)
{
    TestGame *g = ctx;
    g->labelCount++;
    (void)m;
    static const char *const labels[] = { "Species", "Form", "Ability", "Gender", "Nature", "Item", "Ball", "Move", "Partner", "Language", "Origin", "Status", "Ribbon" };
    if (catalog == CR_SPECIES && val == 1) {
        copy(s, "Bulbasaur", cap);
    } else if (catalog == CR_SPECIES && val == 25) {
        copy(s, "Pikachu", cap);
    } else if (catalog == CR_SPECIES && val == 913) {
        copy(s, "Enamorus", cap);
    } else if (catalog == CR_SPECIES && val == 673) {
        copy(s, "Flabébé", cap);
    } else if (catalog == CR_BALL && val == 4) {
        copy(s, "Poké Ball", cap);
    } else if (catalog == CR_NATURE && val == 0) {
        copy(s, "Hardy", cap);
    } else if (catalog == CR_ABILITY && val == 0) {
        copy(s, "Overgrow", cap);
    } else {
        numberText(s, labels[catalog], val, "", cap);
    }
}

int CrMaxPP(void *ctx, int id, int ups)
{
    (void)ctx;
    return id ? 10 + ups * 2 : 0;
}

int CrMaxHP(void *ctx, const CrMon *m)
{
    (void)ctx;
    return m->level + 14;
}

int CrCanGmax(void *ctx, const CrMon *m)
{
    (void)ctx;
    return m->species == 25;
}

int CrAdd(void *ctx, const CrMon *m, int depositSlot)
{
    TestGame *g = ctx;
    (void)m;
    g->writes++;
    g->depositSlot = depositSlot;
    if (g->boxesFull) {
        return CR_FULL_BOXES;
    }
    if (g->storage && depositSlot < 0) {
        return CR_FULL_PARTY;
    }
    return CR_ADDED;
}

void CrPortrait(void *ctx, const CrMon *m, u16 *pixels)
{
    TestGame *g = ctx;
    g->pictureCount++;
    (void)m;
    memset(pixels, 0, 80 * 80 * sizeof(*pixels));
    for (int yy = 26; yy < 59; yy++) {
        for (int xx = 20; xx < 60; xx++) {
            pixels[yy * 80 + xx] = MINT;
        }
    }
}

static void draw(void)
{
    CrUiDraw(&editor, top, bottom);
    assert(topBuffer[0] == 0x5911 && topBuffer[W * H + 1] == 0x5911);
    assert(bottomBuffer[0] == 0x5911 && bottomBuffer[W * H + 1] == 0x5911);
    for (int i = 0; i < W * H; i++) {
        assert(top[i] & 0x8000);
        assert(bottom[i] & 0x8000);
    }
}

static int press(int k)
{
    int ret = CrUiInput(&editor, k, 0, -1, -1);
    if (ret == 1) {
        draw();
    }
    return ret;
}

static int tap(int x, int y)
{
    CrUiInput(&editor, 0, 1, x, y);
    int ret = CrUiInput(&editor, 0, 0, -1, -1);
    if (ret == 1) {
        draw();
    }
    return ret;
}

static void idle(void)
{
    for (int i = 0; i < 135; i++) {
        CrUiInput(&editor, 0, 0, -1, -1);
    }
}

static void enter(const char *s)
{
    assert(editor.mode == KEYBOARD);
    while (*s) {
        int c = readCodepoint(&s);
        Key keys[36];
        int n = keyboardLayout(&editor, keys), which = -1;
        for (int i = 0; i < n; i++) {
            if (keys[i].code == c) {
                which = i;
            }
        }
        if (which < 0) {
            if (c >= 'A' && c <= 'Z') {
                tap(20, 143);
            } else {
                tap(60, 143);
            }
            n = keyboardLayout(&editor, keys);
            for (int i = 0; i < n; i++) {
                if (keys[i].code == c) {
                    which = i;
                }
            }
        }
        assert(which >= 0);
        tap(keys[which].x + 3, keys[which].y + 3);
    }
    press(START);
}

static void enterNumber(int value)
{
    char s[12];
    formatNumber(value, s);
    const int keys[] = { 13, 0, 1, 2, 4, 5, 6, 8, 9, 10 };
    assert(editor.mode == NUMBER);
    for (int i = 0; s[i]; i++) {
        int k = keys[s[i] - '0'];
        tap(14 + 61 * (k % 4), 63 + 28 * (k / 4));
    }
    press(START);
}

static void selectSpecies(void)
{
    tap(80, 49);
    assert(editor.mode == CATALOG);
    assert(editor.indexedCount <= 12);
    int calls = game.labelCount;
    CrUiInput(&editor, 0, 0, 0, 0);
    assert(game.labelCount - calls <= 8);
    idle();
    tap(55, 38);
    enter("905");
    assert(editor.matchCount > 0);
    assert(editor.ids[editor.matches[0]] == 913);
    press(A);
    assert(editor.mon.species == 913 && game.prepared == 1);
    tap(55, 48);
    tap(55, 38);
    enter("flabebe");
    assert(editor.matchCount == 1);
    press(B);
    assert(editor.mon.species == 913);
    int snapshots = game.pictureCount;
    draw();
    draw();
    assert(game.pictureCount == snapshots);
}

static void stylusNavigation(void)
{
    CrUiInit(&editor, &game);
    tap(80, 49);
    idle();
    int original = editor.mon.species;
    int topY = catalogTop(&editor);
    int bottomY = topY + catalogRows(&editor) * 21 - 1;

    // Jump to the end of the complete list and lift without selecting the last row.
    CrUiInput(&editor, 0, 1, 242, topY);
    CrUiInput(&editor, 0, 1, 242, bottomY);
    CrUiInput(&editor, 0, 0, -1, -1);
    assert(editor.mode == CATALOG && editor.mon.species == original);
    assert(editor.firstVisibleMatch == 900);

    // Drag the list back two rows. Jitter on a subsequent tap still chooses the row.
    CrUiInput(&editor, 0, 1, 70, topY + 5);
    CrUiInput(&editor, 0, 1, 73, topY + 49);
    CrUiInput(&editor, 0, 0, -1, -1);
    assert(editor.mode == CATALOG && editor.firstVisibleMatch == 898);
    int species = editor.ids[editor.matches[898]];
    CrUiInput(&editor, 0, 1, 78, topY + 4);
    CrUiInput(&editor, 0, 1, 80, topY + 6);
    CrUiInput(&editor, 0, 0, -1, -1);
    assert(editor.mode == EDIT && editor.mon.species == species);

    tap(230, 12);
    tap(20, 177);
    assert(editor.mode == CONFIRM && editor.dialog == KEEP_DRAFT);
    assert(tap(180, 138) == 2);
}

static void chooseGearForm(void)
{
    CrMon saved = editor.mon;
    editor.mon.species = 487;
    editor.mon.form = 0;
    editor.mon.hp = 500;
    draw();
    int oldPictures = game.pictureCount;
    openField(&editor, F_ITEM, EDIT);
    idle();
    press(X);
    enter("112");
    press(A);
    assert(editor.mode == EDIT && editor.mon.item == 112 && editor.mon.form == 1);
    assert(editor.mon.hp == CrMaxHP(&game, &editor.mon) && game.pictureCount > oldPictures);
    setFieldValue(&editor, F_ITEM, 0);
    assert(editor.mon.form == 0);
    editor.mon = saved;
    editor.labelCacheCount = editor.nextLabelSlot = 0;
}

static void buildStatsAndMoves(void)
{
    tap(67, 9);
    tap(119, 40);
    assert(editor.evView);
    tap(190, 40);
    tap(65, 72);
    assert(totalEV(&editor.mon) == 508);
    tap(20, 59 + 17 * 5 + 4);
    enterNumber(250);
    assert(editor.mon.ev[5] == 2 && totalEV(&editor.mon) == 510);
    tap(60, 40);
    tap(20, 62);
    enterNumber(240);
    assert(editor.mon.iv[0] == 31);
    tap(130, 9);
    tap(20, 75);
    assert(editor.mode == MOVE_DETAIL && editor.moveSlot == 1);
    tap(60, 50);
    idle();
    tap(60, 36);
    enter("9");
    assert(editor.ids[editor.matches[0]] == 9);
    press(A);
    assert(editor.mon.moves[1] == 9 && editor.mon.pp[1] == 255);
    tap(70, 111);
    enterNumber(3);
    assert(editor.mon.ppUps[1] == 3);
    tap(70, 79);
    enterNumber(14);
    assert(editor.mon.pp[1] == 14);
    tap(70, 111);
    enterNumber(0);
    assert(editor.mon.pp[1] == 10);
    tap(70, 139);
    assert(editor.mon.pp[1] == 255);
    tap(60, 50);
    idle();
    for (int i = 0; i < editor.matchCount; i++) {
        assert(editor.ids[editor.matches[i]] != 1);
    }
    press(B);
    press(B);
    assert(editor.mode == EDIT);
}

static void confirmLearnset(void)
{
    assert(editor.tab == MOVES && editor.mode == EDIT);
    u16 customMoves[4];
    u8 customPP[4], customUps[4];
    editor.mon.pp[1] = 4;
    editor.mon.ppUps[1] = 2;
    memcpy(customMoves, editor.mon.moves, sizeof(customMoves));
    memcpy(customPP, editor.mon.pp, sizeof(customPP));
    memcpy(customUps, editor.mon.ppUps, sizeof(customUps));
    tap(70, 173);
    assert(editor.mode == CONFIRM && editor.dialog == RESTORE_LEVEL_MOVES);
    press(A);
    assert(editor.mode == EDIT && !game.levelMovesReads);
    assert(!memcmp(customMoves, editor.mon.moves, sizeof(customMoves)));
    assert(!memcmp(customPP, editor.mon.pp, sizeof(customPP)));
    assert(!memcmp(customUps, editor.mon.ppUps, sizeof(customUps)));
    press(Y);
    press(B);
    assert(editor.mode == EDIT && !game.levelMovesReads);
    press(Y);
    tap(175, 141);
    assert(editor.mode == EDIT && game.levelMovesReads == 1 && !game.writes);
    assert(editor.mon.moves[0] == editor.mon.species && editor.mon.moves[1] == editor.mon.level);
    assert(editor.mon.moves[2] == editor.mon.form + 1 && !editor.mon.moves[3]);
    assert(editor.mon.pp[1] == 255 && !editor.mon.ppUps[1]);
}

static void compactMovesAndDates(void)
{
    editor.moveSlot = 0;
    editor.mon.pp[1] = 7;
    editor.mon.ppUps[1] = 2;
    setFieldValue(&editor, F_MOVE, 0);
    assert(editor.mon.moves[0] == editor.mon.level);
    assert(editor.mon.pp[0] == 7 && editor.mon.ppUps[0] == 2);
    editor.moveSlot = 3;
    setFieldValue(&editor, F_MOVE, 123);
    assert(editor.moveSlot == 2 && editor.mon.moves[2] == 123 && !editor.mon.moves[3]);

    setFieldValue(&editor, F_YEAR, 24);
    setFieldValue(&editor, F_MONTH, 2);
    setFieldValue(&editor, F_DAY, 29);
    openField(&editor, F_YEAR, EDIT);
    enterNumber(2025);
    assert(editor.mon.metYear == 25 && editor.mon.metMonth == 2 && editor.mon.metDay == 28);
    openField(&editor, F_YEAR, EDIT);
    enterNumber(24);
    assert(editor.mon.metYear == 24 && limit(&editor, F_DAY) == 29);
}

static void identitiesAndAwards(void)
{
    tap(175, 9);
    tap(20, 50);
    assert(editor.mode == KEYBOARD);
    enter("JOY");
    assert(!strcmp(editor.mon.nickname, "JOY"));
    tap(30, 97);
    enterNumber(65535);
    assert(editor.mon.tid == 65535);
    tap(226, 179);
    tap(20, 40 + 4 * 24 + 3);
    assert(editor.mode == ADVANCED);
    tap(20, 58);
    enterNumber(500);
    assert(editor.mon.hp == CrMaxHP(&game, &editor.mon));
    tap(20, 58);
    tap(207, 65);
    press(START);
    assert(editor.mon.hp == 65535);
    tap(20, 55 + 2 * 21 + 3);
    assert(editor.mon.markings & 1);
    tap(200, 37);
    tap(20, 58);
    assert(editor.mode == CATALOG && editor.catalog == CR_RIBBON);
    tap(55, 63);
    assert(editor.mon.ribbons[0] & 1);
    press(START);
    assert(editor.mode == ADVANCED);
    tap(20, 55 + 21 + 3);
    enterNumber(204);
    assert(editor.mon.contest[0] == 204);
    press(B);
}

static void confirmation(void)
{
    press(B);
    assert(editor.mode == CONFIRM);
    press(A);
    assert(editor.mode == EDIT && game.writes == 0);
    press(START);
    press(A);
    press(A);
    assert(editor.mode == EDIT && game.writes == 0);
    game.storage = 1;
    press(A);
    press(RIGHT);
    press(A);
    assert(editor.mode == CATALOG && editor.catalog == CR_PARTY);
    tap(55, 40 + 3 * 21 + 5);
    press(B);
    assert(editor.mode == CATALOG && game.writes == 1);
    tap(55, 40 + 2 * 21 + 5);
    tap(170, 138);
    assert(game.depositSlot == 2 && editor.mode == COMPLETE);
    assert(press(A) == 2);
    tap(180, 138);
    assert(editor.mode == EDIT && !editor.mon.nickname[0]);
    game.boxesFull = 1;
    press(START);
    press(A);
    tap(180, 139);
    assert(editor.mode == NOTICE);
    press(B);
    assert(editor.mode == EDIT);
    press(B);
    tap(180, 139);
}
int main(void)
{
    topBuffer[0] = topBuffer[W * H + 1] = bottomBuffer[0] = bottomBuffer[W * H + 1] = 0x5911;
    assert(CrUiSize() == sizeof(editor));
    CrUiInit(&editor, &game);
    draw();
    selectSpecies();
    chooseGearForm();
    buildStatsAndMoves();
    confirmLearnset();
    compactMovesAndDates();
    identitiesAndAwards();
    confirmation();
    stylusNavigation();
    printf("Passed creator input, matching, rendering, stat, identity, move, storage and cancellation tests (%u byte state).\n", CrUiSize());
    return 0;
}
