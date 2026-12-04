/* The season lines of the Setup Game screen (#39, then 0.6.0 slice 13, then menu B of Max's play test).
 *
 * The Setup Game screen (build 0x81bab0, input 0x81bd70) fills 9 of the 25 menu items on its stack and calls
 * the menu builder 0x5ed300 (0x81bcc5) with (110, 145, 780, 535, 2 columns, 6 rows, font 3, count 9, items,
 * 0, 0). Menu B (Max chose it from mockups after he played the 0.6.0 preview):
 * - the top row, where the sub-heading "Setup Game" was (0x803f80 at 0x81bb5f, which the wrap leaves out):
 *   two buttons in the grid's style (option 2, Max, 2026-10-21). The left one shows the season of the next
 *   new game large and its database under it; a click opens the Choose Season screen (season_screen.c). The
 *   right one shows "Changing rules" and On or Off under it; a click turns the switch of the next new game
 *   over (the option changing_rules keeps the default). They take the place of the Choose Season item and
 *   the "Changing rules" item of 0.6.0 slice 13;
 * - a grid of 2 columns and 5 rows: items 0 to 5 of the original (Start New Game to Game Settings), then
 *   ui_text("Gold Edition Options", "Opzioni Gold Edition"), ui_text("Extras", "Extra"), and ui_text("Import players", "Importa giocatori") in place of items 6 to 8;
 * - Extras: a screen of the runtime with the original's items 6 to 8, Hall Of Fame, Game Credits and Web
 *   Sites. A click on one goes to the original input 0x81bd70 with the same ids (7, 8, 9), so each opens as
 *   it did from Setup Game.
 * The rows are 80 pixels high from y 145: rows 0 to 2 still hold the click points of the original's rows of
 * 65 pixels (y 177, 242 and 307), so the test scripts of the start of a game do not change.
 * Item layout: +0x00 s16 font (-1 = default), +0x02 s16 text colour (0 = default), +0x04 text,
 * +0xcc id, +0xd0 data (docs/research/2026-10-13-screen-stack-inventory.md section 6a).
 *
 * At each build the season of the next new game comes again from the options database and season
 * (season_screen_year), so an old settings file with database = 3.9.60, 3.9.65 or folder:<name> starts that
 * data set, in the season of that data. The test variable RECOMP_START_SEASON (season.c) wins over them.
 *
 * The lines change no game state: a saved game loads with its own season and data set. The top row's items,
 * the Extras items and their texts are in runtime memory (win_static_alloc), not in the game's heap.
 *
 * The red title of the start screens: the original formats "Championship Manager 2001/02" (0xa80288) into
 * 0xdd70a8 and passes it to the heading 0x803f30 (0x81bb24..0x81bb30 on Setup Game, 0x81d0b8..0x81d0e9 on
 * the new game screens). The heading wrap shows "Championship Manager: Gold Edition" in its place (Max's
 * play test of 0.6.0). The title is a text, not a picture. The widget keeps its text in the widget record
 * (+0x80), so the longer text takes no game memory. */
#include "win.h"
#include "ui_strings.h"
#include "youth_club_screen.h"
#include "draw.h"
#include "options.h"

#include "dbfolders.h"
#include "season.h"
#include "season_dates.h"
#include "season_screen.h"
#include "seasons_db.h"
#include "player_import_screen.h"
#include "start_date.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const uint32_t rt_site_setup_menu, rt_site_setup_subheading;

#define WIDGETS 0xb77c94u + 0xba95eu   /* the widgets of screen manager 0 (names.c) */
#define WIDGET_SIZE 0x18cu
#define MAX_WIDGETS 1200
#define ITEM_SIZE 0xd4u
#define ITEM_TEXT_SIZE 0xc8u
#define SEASON_ID 0x7d39         /* the action id of the item; the original uses no such id */
#define OPTIONS_ID 0x7d3d        /* the item that opens the Gold Edition Options box (options_screen.c) */
#define EXTRAS_ID 0x7d3f         /* the item that opens Extras */
#define UPDATES_ID 0x7d42
#define IMPORT_ID 0x7d40         /* explicit, persistent historical-player import */
#define FIRST_EXTRA 6            /* items 6 to 8 of the original: Hall Of Fame, Game Credits, Web Sites (ids 7 to 9) */
#define EXTRAS 3

#define SCREENS 0xb74450u        /* the screen stack S */
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define NODE_PREV 0x1f4u
#define NODE_TITLE 0x1fcu
#define PUSH 0x7fe600u           /* thiscall on S (build, input, flag, leave, exit), ret 0x14 */
#define SET_PICTURE 0x41c0d0u    /* cdecl (path): background_set_picture */
#define HEADING 0x803f30u        /* thiscall on S (bar colour, text colour, text) */
#define SUB_HEADING 0x803f80u    /* thiscall on S (text, unused) */
#define SIDE_BAR 0x75db00u       /* cdecl (mode, arg) */
#define MENU 0x5ed300u           /* cdecl, 11 args: the menu builder */
#define TEXT_WIDTH 0x5e5ad0u     /* cdecl (font, text): the width in screen pixels */
#define TEXT_YELLOW 0xaebdecu
#define NO_DRAW 0xaebe0cu        /* not 0: the draw functions of the original draw nothing */
#define DRAW_SURFACE 0xaebde4u   /* the surface that the draw functions of the original draw on */
#define BACK_BAR 0x5edcc0u       /* cdecl (back, next) */
#define CANNOT_GO_BACK 0x7fec60u /* thiscall on S (any): 0 when there is a screen to go back to */
#define SIDE_BAR_INPUT 0x7615d0u /* cdecl (widget): 0 when it does not handle the click */
#define GAME_INPUT 0x7643d0u     /* cdecl (widget): the game's own actions, Back among them */
#define TEXT_LIGHT 0xae3184u   /* u16 colours of the original (include/gui_utils.h) */
#define HEADING_RED 0xae31a8u

#define MENU_Y 145               /* the grid: the original's top, rows of ROW_H pixels (classic numbers) */
#define ROW_H 80
#define TOP_Y1 78                /* the top row, where the sub-heading was (100, 80)-(790, 125) */
#define TOP_Y2 140
#define MIDDLE_X 445             /* the edge between the grid's columns (110..780 in two) */
#define RULES_ID 0x7d3e          /* the changing rules button (the id of the slice 13 item) */
#define BOX_TEXT 0x803fd0u       /* thiscall on S, 11 args: a text widget with its own rect */
#define WIDGET_CREATE 0x55f990u  /* thiscall on a Display, 18 args */
#define DISPLAYS 0xb74c4cu       /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au    /* s16: the player slot that has the turn */
#define WIDGETS_OF_DISPLAY 0xba95eu   /* Display + this: widget 0 */
#define SETUP_BUILD 0x81bab0u    /* the build function of Setup Game (screen node +0) */

/* Runtime memory for the top row's items and texts and the Extras items (made at the first Setup Game build). */
static uint32_t top_items, top_text, extras_items;
/* The values of the right button: the widgets of "On" and "Off", and the button's pixels before them. */
static struct { int box, on_label, off_label; } rules_px = {-1, -1, -1};
#define VALUE_BOX 0x0008u        /* RGB565 (0, 0, 64): the box of the value, as the list's dark number boxes */
#define EXTRAS_TEXT 0x100u      /* the text buffer of the Extras build */

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

/* Test only: RECOMP_SETUP_TEXT names an older Setup Game. "0.5.0" and "0.6.0-preview" have the original's title
 * and sub-heading; "menu-b" is the season strip of batch S (a96c282), with this build's title. */
static const char *setup_text(void) { const char *v = getenv("RECOMP_SETUP_TEXT"); return v && *v ? v : NULL; }
static int setup_legacy(void)
{
    const char *v = setup_text();
    return v && (!strcmp(v, "0.5.0") || !strcmp(v, "0.6.0-preview"));
}
static int setup_menu_b(void) { return setup_text() && !strcmp(setup_text(), "menu-b"); }

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static void fill_item(uint32_t item, const char *text, uint32_t id)
{
    wr16(g_mem, item, 0xffff);
    wr16(g_mem, item + 2, 0);
    win_put_str(item + 4, text, ITEM_TEXT_SIZE);
    wr32(g_mem, item + 0xcc, id);
    wr32(g_mem, item + 0xd0, 0);
}

#define TITLE_ORIGINAL "Championship Manager 2001/02"
#define TITLE_GOLD "Championship Manager: Gold Edition"
/* Return address of the native Setup Game heading call at 0x0081bb30. */
#define SETUP_HEADING_RETURN 0x0081bb35u

void o_00803f30(void);

/* The heading, thiscall on S (bar colour, text colour, text), ret 0xc. */
RT_WRAP(00803f30, heading)
{
    static uint32_t title;
    uint32_t at = rt_arg(2);
    int start_screen = rd32(g_mem, cpu.esp) == SETUP_HEADING_RETURN;
    if (start_screen && !setup_legacy()) {
        if (!title) {
            title = win_static_alloc(sizeof TITLE_GOLD);
            win_put_str(title, TITLE_GOLD, sizeof TITLE_GOLD);
        }
        /* Use the same text widget and font as Gold Edition Options.
         * Keep the original heading rectangle and its red background. */
        uint32_t widget = call_this(BOX_TEXT, cpu.ecx, 11,
            (uint32_t[]){100, 10, 790, 70, 0x30, rd16(g_mem, HEADING_RED),
                         0xc, 4, 0xffff, title, 1});
        if (!rt_unwinding) rt_ret_stdcall(widget, 3);
        return;
    }
    if (at && !setup_legacy() && !strcmp(win_str(at), TITLE_ORIGINAL)) {
        if (!title) {
            title = win_static_alloc(sizeof TITLE_GOLD);
            win_put_str(title, TITLE_GOLD, sizeof TITLE_GOLD);
        }
        wr32(g_mem, cpu.esp + 4 + 4 * 2, title);
    }
    extern uint32_t player_actions_heading(uint32_t);
    wr32(g_mem,cpu.esp+12,player_actions_heading(youth_club_heading(rt_arg(2))));
    o_00803f30();
}

void o_005ed300(void);

/* The sub-heading, thiscall on S (text, unused), ret 8. Setup Game's "Setup Game" makes way for the top row. */
void o_00803f80(void);
RT_WRAP(00803f80, sub_heading)
{
    if (rd32(g_mem, cpu.esp) == rt_site_setup_subheading && !setup_legacy()) {
        rt_ret_stdcall(0xffffffffu, 2);
        return;
    }
    o_00803f80();
}

/* ---- Test only (RECOMP_SETUP_TEXT=menu-b): the season strip of batch S, a96c282, as it was ---- */
#define STRIP_Y1 78
#define STRIP_Y2 137
#define TEXT_WIDTH 0x5e5ad0u     /* cdecl (font, text): the width in screen pixels */
static uint32_t strip_item, measure;
static struct { int set, full, x[2], w[2]; } strip_frame;

static void strip_prefix(char *text, size_t room)
{
    int year = season_start_year();
    char db[DBFOLDER_NAME];
    season_screen_database_text(db, dbfolders_label_room(rt_screen_w));
    snprintf(text, room, "Season %d/%02d \xb7 %s", year, (year + 1) % 100, db);
    const char *opt = options_string(OPT_DATABASE);
    char path[1100];
    int shift;
    int unchecked = season_code_on() && year != SEASON_FIRST_YEAR && !strncmp(opt, "folder:", 7) &&
                    dbfolders_path(win_databases_root(), opt + 7, path, sizeof path) && !seasons_db_identify(path) &&
                    !season_dates_custom_check(path, &shift);
    if (unchecked) snprintf(text + strlen(text), room - strlen(text), " \xb7 Ages not checked");
}

#define RULES_TEXT "Changing rules:   "

static uint32_t text_width(uint32_t at, const char *s)
{
    win_put_str(at, s, ITEM_TEXT_SIZE);
    return call(TEXT_WIDTH, 2, (uint32_t[2]){3, at});
}

static void make_strip(void)
{
    if (!strip_item) strip_item = win_static_alloc(ITEM_SIZE);
    if (!measure) measure = win_static_alloc(ITEM_TEXT_SIZE);
    char first[ITEM_TEXT_SIZE], text[ITEM_TEXT_SIZE];
    strip_prefix(first, sizeof first);
    snprintf(text, sizeof text, "%s\n" RULES_TEXT "On   Off", first);
    fill_item(strip_item, text, SEASON_ID);
    call(MENU, 11, (uint32_t[11]){110, STRIP_Y1, 780, STRIP_Y2, 1, 1, 3, 1, strip_item, 1, 0});
    const char *prefix = RULES_TEXT, *before_off = RULES_TEXT "On   ";
    int full = (int)text_width(measure, RULES_TEXT "On   Off"), on_x = (int)text_width(measure, prefix);
    int off_x = (int)text_width(measure, before_off), on_w = (int)text_width(measure, "On");
    int off_w = (int)text_width(measure, "Off");
    strip_frame.full = full;
    strip_frame.x[1] = on_x;
    strip_frame.w[1] = on_w;
    strip_frame.x[0] = off_x;
    strip_frame.w[0] = off_w;
    strip_frame.set = 1;
}

static void strip_widget_drawn(uint32_t w)
{
    if (!strip_frame.set || (int16_t)rd16(g_mem, w + 8) != SEASON_ID || rd32(g_mem, NO_DRAW)) return;
    uint32_t surface = rd32(g_mem, DRAW_SURFACE);
    if (!surface) return;
    DrawTarget t = {g_mem + rd32(g_mem, surface + 0x14), rd32(g_mem, surface + 0x10),
                    (int)rd32(g_mem, surface + 8), (int)rd32(g_mem, surface + 0xc)};
    int x1 = (int32_t)rd32(g_mem, w + 0x10), y1 = (int32_t)rd32(g_mem, w + 0x14);
    int x2 = (int32_t)rd32(g_mem, w + 0x18), y2 = (int32_t)rd32(g_mem, w + 0x1c);
    int v = season_code_on() && season_screen_rules_on();
    int start = x1 + (x2 - x1 + 1 - strip_frame.full) / 2, cy = (y1 + y2) / 2 + 10;
    int fx1 = start + strip_frame.x[v] - 5, fx2 = start + strip_frame.x[v] + strip_frame.w[v] + 4;
    int fy1 = cy - 11, fy2 = cy + 10;
    uint16_t c = rd16(g_mem, TEXT_YELLOW);
    draw_line(&t, fx1, fy1, fx2, fy1, c);
    draw_line(&t, fx2, fy1, fx2, fy2, c);
    draw_line(&t, fx2, fy2, fx1, fy2, c);
    draw_line(&t, fx1, fy2, fx1, fy1, c);
}

/* A text over the top row, a widget of its own rect (classic numbers), centred: 0x803fd0 as the season
 * screen's labels. */
static void top_label(int x1, int y1, int x2, int y2, uint32_t font, uint32_t colour, const char *text)
{
    win_put_str(top_text, text, ITEM_TEXT_SIZE);
    call_this(BOX_TEXT, SCREENS, 11,
              (uint32_t[11]){(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, 1, 0, 0xc, font, colour,
                             top_text, 1});
}

/* A word under "Changing rules": a text widget of the game (flags 1), returns its index. */
static int word_label(int x1, int y1, int x2, int y2, uint32_t colour, const char *text)
{
    win_put_str(top_text, text, ITEM_TEXT_SIZE);
    uint32_t a[18] = {1, (uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, 0, 0, 1, 0, 0, 0xc, 5, colour,
                      top_text, 0, 0, 0, 0xffffffffu};
    return (int16_t)call_this(WIDGET_CREATE, display(), 18, a);
}

/* The top row: two buttons of the menu builder in the grid's style (2 columns, 1 row, font 3, no highlight),
 * their texts as labels over them (the game draws widgets in the order they are made). */
static void make_top_row(void)
{
    if (!top_items) top_items = win_static_alloc(2 * ITEM_SIZE);
    if (!top_text) top_text = win_static_alloc(ITEM_TEXT_SIZE);
    fill_item(top_items, "", SEASON_ID);
    fill_item(top_items + ITEM_SIZE, "", RULES_ID);
    call(MENU, 11, (uint32_t[11]){110, TOP_Y1, 780, TOP_Y2, 2, 1, 3, 2, top_items, 0, 0});

    int year = season_start_year();
    char season[16], db[DBFOLDER_NAME + 32];
    snprintf(season, sizeof season, "%d/%02d", year, (year + 1) % 100);
    season_screen_database_text(db, dbfolders_label_room(rt_screen_w));
    /* Slice 11b: a Custom database in another season whose dates could not be checked keeps its dates. */
    const char *opt = options_string(OPT_DATABASE);
    char path[1100];
    int shift;
    if (season_code_on() && year != SEASON_FIRST_YEAR && !strncmp(opt, "folder:", 7) &&
        dbfolders_path(win_databases_root(), opt + 7, path, sizeof path) && !seasons_db_identify(path) &&
        !season_dates_custom_check(path, &shift))
        snprintf(db + strlen(db), sizeof db - strlen(db), "%s", ui_text(" (ages not checked)", " (et\xe0 non verificate)"));
    uint32_t yellow = rd16(g_mem, TEXT_YELLOW), light = rd16(g_mem, TEXT_LIGHT);
    int mid = (TOP_Y1 + TOP_Y2) / 2;
    top_label(112, TOP_Y1 + 4, MIDDLE_X - 2, mid + 6, 5, yellow, season);
    top_label(112, mid + 6, MIDDLE_X - 2, TOP_Y2 - 4, 1, light, db);
    top_label(MIDDLE_X + 2, TOP_Y1 + 4, 778, mid, 3, light, ui_text("Changing rules", "Regole variabili"));
    /* A box of one colour, then both values in it, the same in both states; setup_widget_drawn shows the one
     * of the next new game. */
    int q = (MIDDLE_X + 780) / 2, bx1 = q - 60, bx2 = q + 60;
    uint32_t box[18] = {1, (uint32_t)bx1, (uint32_t)mid + 1, (uint32_t)bx2, (uint32_t)TOP_Y2 - 5, 0, 0, 0x10, VALUE_BOX,
                        VALUE_BOX, 0xc, 1, 0, top_text, 0, 0, 0, 0xffffffffu};
    win_put_str(top_text, "", ITEM_TEXT_SIZE);
    rules_px.box = (int16_t)call_this(WIDGET_CREATE, display(), 18, box);
    rules_px.on_label = word_label(bx1, mid, q, TOP_Y2 - 4, yellow, ui_text("On", "S\xec"));
    rules_px.off_label = word_label(q, mid, bx2, TOP_Y2 - 4, yellow, ui_text("Off", "No"));
}

/* After the game draws a widget (names.c, through views_widget_drawn). The right button of the top row: the
 * game draws a box of one colour and in it "On" and "Off", the same in both states, and the runtime shows only
 * the value of the next new game: when "Off" is drawn it fills the box with its colour again and paints the
 * pixels of the right word in the middle of the box, in one yellow. It draws on the game's draw surface, so
 * the screen dumps hold it too.
 *
 * Same game (Q152), from heap traces with changing rules on and off: a text that changed with the state moved
 * the original's text engine's glyph memory ("On" and "Off" differ), and the screen's colours count too: the
 * fade 0x5e30e0 makes a brightness table for each colour it meets on the screen. So the game's widgets are the
 * same in both states, and the box and the one yellow give the same set of colours in both. */
void setup_widget_drawn(uint32_t w)
{
    if (setup_menu_b()) {
        strip_widget_drawn(w);
        return;
    }
    uint32_t node = rd32(g_mem, TOP_NODE);
    if (rd32(g_mem, NO_DRAW) || !node || rd32(g_mem, node) != SETUP_BUILD) return;   /* Setup Game on top only */
    uint32_t surface = rd32(g_mem, DRAW_SURFACE), first = display() + WIDGETS_OF_DISPLAY;
    if (!surface || w < first || (w - first) % WIDGET_SIZE) return;
    if ((int)((w - first) / WIDGET_SIZE) != rules_px.off_label || rules_px.box < 0) return;
    uint8_t *px = g_mem + rd32(g_mem, surface + 0x14);
    int pitch = (int)rd32(g_mem, surface + 0x10), sw = (int)rd32(g_mem, surface + 8), sh = (int)rd32(g_mem, surface + 0xc);
    uint32_t b = first + (uint32_t)rules_px.box * WIDGET_SIZE;
    uint32_t lw = first + (uint32_t)(season_code_on() && season_screen_rules_on() ? rules_px.on_label
                                                                                 : rules_px.off_label) * WIDGET_SIZE;
    int x1 = (int32_t)rd32(g_mem, b + 0x10), y1 = (int32_t)rd32(g_mem, b + 0x14);
    int x2 = (int32_t)rd32(g_mem, b + 0x18), y2 = (int32_t)rd32(g_mem, b + 0x1c);
    if (x1 < 0 || y1 < 0 || x2 >= sw || y2 >= sh || x2 <= x1 || y2 <= y1) return;
    uint16_t fill = rd16(g_mem, b + 0x72), yellow = rd16(g_mem, TEXT_YELLOW);
    int wx1 = (int32_t)rd32(g_mem, lw + 0x10), wx2 = (int32_t)rd32(g_mem, lw + 0x18);
    if (wx1 < x1) wx1 = x1;
    if (wx2 > x2) wx2 = x2;
    /* The word's pixels in the box: those that are not the box's colour. */
    int bw = x2 - x1 + 1, bh = y2 - y1 + 1, left = bw, right = -1;
    uint8_t *mask = calloc((size_t)bw * (size_t)bh, 1);
    if (!mask) return;
    for (int y = y1; y <= y2; y++)
        for (int x = wx1; x <= wx2; x++) {
            uint16_t c;
            memcpy(&c, px + y * pitch + x * 2, 2);
            if (c != fill) {
                mask[(y - y1) * bw + (x - x1)] = 1;
                if (x - x1 < left) left = x - x1;
                if (x - x1 > right) right = x - x1;
            }
        }
    for (int y = y1; y <= y2; y++)
        for (int x = x1; x <= x2; x++) memcpy(px + y * pitch + x * 2, &fill, 2);
    if (right >= left) {
        int shift = (bw - 1) / 2 - (left + right) / 2;
        for (int y = 0; y < bh; y++)
            for (int x = left; x <= right; x++)
                if (mask[y * bw + x] && x + shift >= 0 && x + shift < bw)
                    memcpy(px + (y1 + y) * pitch + (x1 + x + shift) * 2, &yellow, 2);
    }
    free(mask);
}

/* The menu builder, cdecl (x1, y1, x2, y2, columns, rows, font, count, items, highlight bits, sort). */
RT_WRAP(005ed300, menu_build)
{
    if (rd32(g_mem, cpu.esp) == rt_site_setup_menu && rt_arg(7) == 9) {
        if (season_code_on() && (!getenv("RECOMP_START_SEASON") || !*getenv("RECOMP_START_SEASON")))
            season_set_new_game(season_screen_year(), season_screen_rules_choice());
        uint32_t item = rt_arg(8);
        const char *old = getenv("RECOMP_SETUP_TEXT");
        if (old && !strcmp(old, "0.5.0")) {
            /* Test only (Q342): the Setup Game text of 0.5.0, the Database button and the options item, so a
             * run shows that only this text moves memory against the 0.5.0 build. */
            const char *d = options_string(OPT_DATABASE);
            char text[ITEM_TEXT_SIZE];
            snprintf(text, sizeof text, "Database: %s", !strcmp(d, "3.9.60") ? "2001/02 (3.9.60)"
                                                        : !strcmp(d, "3.9.65") ? "2001/02 Dec (3.9.65)"
                                                                               : "2002/03 (3.9.68)");
            fill_item(item + 9 * ITEM_SIZE, text, SEASON_ID);
            fill_item(item + 10 * ITEM_SIZE, ui_text("Gold Edition Options", "Opzioni Gold Edition"), OPTIONS_ID);
            wr32(g_mem, cpu.esp + 4 + 4 * 7, 11);
            o_005ed300();
            return;
        }
        if (old && !strcmp(old, "0.6.0-preview")) {
            /* Test only: the Setup Game of 0.6.0 slice 13 (the 0.6.0 preview, c3cb6ab): the Choose Season item,
             * the options item and the Changing rules item in a grid of 2 x 6, with the original's title and
             * sub-heading. A run with it shows that only Setup Game moves memory against the preview build. */
            int year = season_start_year();
            char db[DBFOLDER_NAME], text[ITEM_TEXT_SIZE];
            season_screen_database_text(db, dbfolders_label_room(rt_screen_w));
            snprintf(text, sizeof text, "Choose Season: %d/%02d\n%s", year, (year + 1) % 100, db);
            fill_item(item + 9 * ITEM_SIZE, text, SEASON_ID);
            fill_item(item + 10 * ITEM_SIZE, ui_text("Gold Edition Options", "Opzioni Gold Edition"), OPTIONS_ID);
            fill_item(item + 11 * ITEM_SIZE,
                      season_code_on() && season_screen_rules_on() ? "Changing rules: On" : "Changing rules: Off", 0);
            wr32(g_mem, cpu.esp + 4 + 4 * 7, 12);
            o_005ed300();
            return;
        }
        /* Keep the original's items 6 to 8 for Extras, then put Options and Extras in their cells. */
        if (!extras_items) extras_items = win_static_alloc(EXTRAS * ITEM_SIZE);
        for (uint32_t i = 0; i < EXTRAS * ITEM_SIZE; i++)
            g_mem[extras_items + i] = g_mem[item + FIRST_EXTRA * ITEM_SIZE + i];
        static uint32_t menu_items;
        if(!menu_items)menu_items=win_static_alloc(10*ITEM_SIZE);
        memcpy(g_mem+menu_items,g_mem+item,9*ITEM_SIZE);item=menu_items;
        wr32(g_mem,cpu.esp+4+4*8,item);
        fill_item(item + 9 * ITEM_SIZE,ui_text("Updates", "Aggiornamenti"),UPDATES_ID);
        fill_item(item + 6 * ITEM_SIZE, ui_text("Gold Edition Options", "Opzioni Gold Edition"), OPTIONS_ID);
        fill_item(item + 7 * ITEM_SIZE, ui_text("Extras", "Extra"), EXTRAS_ID);
        fill_item(item + 8 * ITEM_SIZE, ui_text("Import players", "Importa giocatori"), IMPORT_ID);
        /* Year/date selection lives in the new-game date dialog. No season
         * or Changing rules strip is drawn on the initial screen. */
        memset(&rules_px,0,sizeof rules_px);memset(&strip_frame,0,sizeof strip_frame);
        wr32(g_mem, cpu.esp + 4 + 4 * 3, 535);                   /* y2 */
        wr32(g_mem, cpu.esp + 4 + 4 * 5, 5);                     /* rows */
        wr32(g_mem, cpu.esp + 4 + 4 * 7, 10);                    /* count */
    }
    o_005ed300();
}

/* ---- Extras: Hall Of Fame, Game Credits and Web Sites ---- */

static uint32_t extras_text(const char *s)
{
    static uint32_t at;
    if (!at) at = win_static_alloc(EXTRAS_TEXT);
    win_put_str(at, s, EXTRAS_TEXT);
    return at;
}

static void extras_build(void)
{
    /* The frame of the start screen 0x81bab0: its picture (the node title of Setup Game), heading, side bar. */
    uint32_t node = rd32(g_mem, TOP_NODE), prev = node ? rd32(g_mem, node + NODE_PREV) : 0;
    char title[260] = "";
    if (prev) snprintf(title, sizeof title, "%.259s", win_str(prev + NODE_TITLE));
    call(SET_PICTURE, 1, (uint32_t[1]){extras_text(title)});
    call_this(HEADING, SCREENS, 3,
              (uint32_t[3]){rd16(g_mem, HEADING_RED), rd16(g_mem, TEXT_LIGHT), extras_text(TITLE_GOLD)});
    call(SIDE_BAR, 2, (uint32_t[2]){4, 0});
    call_this(SUB_HEADING, SCREENS, 2, (uint32_t[2]){extras_text(ui_text("Extras", "Extra")), 0});
    call(MENU, 11, (uint32_t[11]){110, MENU_Y, 780, MENU_Y + 2 * ROW_H, 2, 2, 3, EXTRAS, extras_items, 0, 0});
    uint32_t back = call_this(CANNOT_GO_BACK, SCREENS, 1, (uint32_t[1]){0}) == 0;
    call(BACK_BAR, 2, (uint32_t[2]){back, 0});
    fprintf(stderr, "recomp: extras built\n");
    rt_ret_cdecl(0);
}

void o_0081bd70(void);

static void extras_input(void)
{
    int clicked = (int16_t)rt_arg(0);
    int id = clicked >= 0 && clicked < MAX_WIDGETS ? (int16_t)rd16(g_mem, WIDGETS + WIDGET_SIZE * (uint32_t)clicked + 8)
                                                   : 0;
    if (id >= FIRST_EXTRA + 1 && id <= FIRST_EXTRA + EXTRAS) {
        o_0081bd70();       /* the original's own action for ids 7 to 9; it returns for this call */
        return;
    }
    uint32_t a[1] = {rt_arg(0)};
    uint32_t r = call(SIDE_BAR_INPUT, 1, a);
    if (!r) r = call(GAME_INPUT, 1, a);
    rt_ret_cdecl(r);
}

static uint32_t extras_build_fn(void) { return rt_host_fn("extras_build", extras_build); }
uint32_t setup_extras_build_fn(void) { return extras_build_fn(); }

static void extras_open(void)
{
    uint32_t p[5] = {extras_build_fn(), rt_host_fn("extras_input", extras_input), 0, 0, 0};
    call_this(PUSH, SCREENS, 5, p);
    fprintf(stderr, "recomp: extras opened\n");
}

static void updates_build(void)
{
    uint32_t node=rd32(g_mem,TOP_NODE),prev=node?rd32(g_mem,node+NODE_PREV):0;
    char title[260]="";if(prev)snprintf(title,sizeof title,"%.259s",win_str(prev+NODE_TITLE));
    call(SET_PICTURE,1,(uint32_t[]){extras_text(title)});
    call_this(HEADING,SCREENS,3,(uint32_t[]){rd16(g_mem,HEADING_RED),rd16(g_mem,TEXT_LIGHT),extras_text(TITLE_GOLD)});
    call(SIDE_BAR,2,(uint32_t[]){4,0});
    call_this(SUB_HEADING,SCREENS,2,(uint32_t[]){extras_text(ui_text("Updates - Gold Edition " CM0102_VERSION, "Aggiornamenti - Gold Edition " CM0102_VERSION)),0});
    const char *lines[]={
        CM0102_VERSION " - La lingua di tutte le impostazioni e di tutto il gioco",
        ui_text("2.6 Integrated the full installer, historical catalog, clubs and Gold startup banner.", "Agg. 2.6 Integrati installer completo, catalogo storico, club e banner iniziale Gold."),
        ui_text("2.5.2 Integrated r4 career start dates and documented career endings.", "Agg. 2.5.2 Integrate date iniziali delle carriere r4 e fine carriera documentata."),
        ui_text("2.5 Updated the full installer and shared Gold and match commentary speed.", "Agg. 2.5 Aggiornati installer completo e velocita commento condivisa tra Gold e match."),
        ui_text("2.24 Updated club offers, loans and player table limits.", "Agg. 2.24 Aggiornati offerte ai club, prestiti e limiti delle tabelle giocatori."),
        ui_text("2.23 Updated historical profiles and injury event coverage.", "Agg. 2.23 Aggiornati profili storici e popolazione per gli eventi infortuni."),
        ui_text("2.22 Updated players, historical retirements, invalid CA, Antonioli duplicates and startup.", "Agg. 2.22 Aggiornati giocatori, ritiri storici, CA non valide, duplicati Antonioli e avvio dal setup."),
        ui_text("2.21 Updated the 2.10 title style, historical Super Cup and player visibility in 1900.", "Agg. 2.21 Aggiornati titolo stile 2.10, Supercoppa storica e visibilita giocatori nel 1900."),
        ui_text("2.20 Updated careers, Legends profiles and 1,000 historical players.", "Agg. 2.20 Aggiornati carriere, profili Leggende e 1000 giocatori storici."),
        ui_text("2.19 Made the startup title legible and fixed Load All Players for new games.", "Agg. 2.19 Aggiornato titolo iniziale: testo leggibile; corretta creazione con Carica tutti i giocatori."),
        ui_text("2.18 Updated historical clubs: missing squads without competitions and assigned players.", "Agg. 2.18 Aggiornati club storici: squadre mancanti senza competizioni e giocatori assegnati."),
        ui_text("2.17 Updated 1900-1950 players with World Cup, Olympic and verified biographical data.", "Agg. 2.17 Aggiornati giocatori storici 1900-1950: Mondiali, Olimpiadi e biografie verificate."),
        ui_text("2.16 Updated historical squads and staff with Gold league formats.", "Agg. 2.16 Aggiornati database storici: rose e staff, con i formati dei campionati Gold."),
        ui_text("2.16 Updated the start date to day, month and year (1900-2026) and gradual historical arrivals.", "Agg. 2.16 Aggiornata partenza: giorno, mese e anno 1900-2026; intake storico graduale."),
        ui_text("2.15 Updated the catalog with Pato at Internacional and 25 verified Legends.", "Agg. 2.15 Aggiornato catalogo: Pato all'Internacional e 25 nuove identita Legends verificate."),
        ui_text("2.14 Kept the chosen season rules during new game creation.", "Agg. 2.14 Aggiornate partenze: conservate le regole della stagione raggiunta durante la creazione."),
        ui_text("2.13 Verified identities, restored clubs and merged database duplicates.", "Agg. 2.13 Aggiornato database: identita verificate, club recuperati e duplicati unificati."),
        ui_text("2.13 Updated profile arrows to show actual changes in the last 30 days.", "Agg. 2.13 Aggiornate frecce profilo: variazioni reali negli ultimi 30 giorni."),
        ui_text("2.13 Added clickable players and their teams to arrival news.", "Agg. 2.13 Aggiornate notizie: arrivi intake con giocatore cliccabile e squadra effettiva."),
        ui_text("2.12 Updated position descriptions to use full original names.", "Agg. 2.12 Aggiornata descrizione ruoli: nomi originali estesi, senza ruoli aggiunti."),
        ui_text("2.11 Split Actions menu entries and isolated the squad overlay.", "Agg. 2.11 Aggiornato menu Azioni: voci separate, sottomenu a sinistra e rosa isolata."),
        ui_text("2.10 Made position and side edits independent and added restore and save.", "Agg. 2.10 Aggiornata modifica ruoli: ruolo e lato indipendenti, ripristino e salvataggio."),
        ui_text("2.09 Updated team selection for preferred foot and formation side.", "Agg. 2.09 Aggiornata scelta formazione: piede preferito e lato effettivo del modulo."),
        ui_text("2.08 Added direct access to the Assistant from Tactics.", "Agg. 2.08 Aggiornato menu Assistente: accesso diretto dalla pagina Tattiche."),
        ui_text("2.07 Updated contract reference repair in saved games.", "Agg. 2.07 Aggiornata riparazione dei riferimenti ai contratti nei salvataggi."),
        ui_text("2.07 Updated checks for clubs without nations and player arrivals during rounds.", "Agg. 2.07 Aggiornati controlli squadre senza nazione e intake nei turni."),
        ui_text("2.06 Moved CA and PA to the first row of the hidden filters.", "Agg. 2.06 Aggiornati filtri Nascoste: CA e PA sulla prima riga."),
        ui_text("2.05 Updated news IDs and injury recovery.", "Agg. 2.05 Aggiornata gestione news: identificativi e recupero infortuni."),
        ui_text("2.04 Updated Hidden and Youth layouts and quick value clicks.", "Agg. 2.04 Aggiornate grafiche Nascoste e Under; clic rapido sui valori."),
        ui_text("2.03 Updated the Gold logo and hidden search switch.", "Agg. 2.03 Aggiornati logo Gold e interruttore della ricerca Nascoste."),
        ui_text("2.03 Updated news and the lightweight player arrival check after loading.", "Agg. 2.03 Aggiornate news e controllo intake leggero dopo il caricamento."),
        ui_text("2.02 Added 13 hidden filters plus CA and PA.", "Agg. 2.02 Aggiornata ricerca: scheda Nascoste con 13 filtri reali, CA e PA."),
        ui_text("2.02 Updated Youth columns, fonts and native panel layout.", "Agg. 2.02 Aggiornate Under: colonne, caratteri e geometria dei pannelli nativi."),
        ui_text("2.01 Aligned CA and potential in the first profile column.", "Agg. 2.01 Aggiornato profilo: CA e potenziale allineati nella prima colonna."),
    };
    const unsigned count=sizeof lines/sizeof *lines;
    static uint32_t items;if(!items)items=win_static_alloc(count*ITEM_SIZE);
    for(unsigned i=0;i<count;i++)fill_item(items+i*ITEM_SIZE,lines[i],0);
    call(MENU,11,(uint32_t[]){110,145,780,505,1,15,2,count,items,0,0});
    uint32_t back=call_this(CANNOT_GO_BACK,SCREENS,1,(uint32_t[]){0})==0;
    call(BACK_BAR,2,(uint32_t[]){back,0});rt_ret_cdecl(0);
}
static void updates_input(void)
{
    uint32_t a[]={rt_arg(0)};uint32_t r=call(SIDE_BAR_INPUT,1,a);
    if(!r)r=call(GAME_INPUT,1,a);rt_ret_cdecl(r);
}
static void updates_open(void)
{
    call_this(PUSH,SCREENS,5,(uint32_t[]){rt_host_fn("updates_build",updates_build),rt_host_fn("updates_input",updates_input),0,0,0});
}

/* The Setup Game input, cdecl (clicked widget or -1). */
RT_WRAP(0081bd70, setup_input)
{
    if(player_import_screen_sync_if_needed()){rt_ret_cdecl((uint32_t)-4);return;}
    /* The date/year must be chosen before 0x81ce00 loads a database and
     * constructs Select Leagues, never after its country IDs are selected. */
    if(start_date_take_confirmation()){
        call(0x81ce00u,0,NULL);rt_ret_cdecl((uint32_t)-4);return;
    }
    int clicked = (int16_t)rt_arg(0);
    int id = clicked >= 0 && clicked < MAX_WIDGETS ? (int16_t)rd16(g_mem, WIDGETS + WIDGET_SIZE * (uint32_t)clicked + 8)
                                                   : 0;
    if(id==1&&!season_game_on()&&(!getenv("RECOMP_SCRIPT")||getenv("RECOMP_INTERACTIVE_START"))){
        int year=season_start_year();if(year<START_DATE_YEAR_FIRST||year>season_last_start_year())year=2001;
        start_date_screen_confirm(year);rt_ret_cdecl((uint32_t)-4);return;
    }
    if (id == OPTIONS_ID) {
        options_screen_open(1);
        rt_ret_cdecl((uint32_t)-4);
        return;
    }
    if(id==UPDATES_ID){updates_open();rt_ret_cdecl((uint32_t)-4);return;}
    if (id == IMPORT_ID) {
        player_import_screen_open();
        rt_ret_cdecl((uint32_t)-4);
        return;
    }
    if (id == SEASON_ID) {
        if (season_code_on()) season_screen_open();     /* RECOMP_SEASON_CODE=off: the item does nothing */
        rt_ret_cdecl((uint32_t)-4);
        return;
    }
    if (id == RULES_ID) {
        if (!season_code_on()) {                        /* RECOMP_SEASON_CODE=off: changing rules stay off */
            rt_ret_cdecl(0);
            return;
        }
        season_screen_set_rules(!season_screen_rules_on());
        season_set_new_game(season_start_year(), season_screen_rules_choice());
        fprintf(stderr, "recomp: changing rules of the next new game: %s\n", season_screen_rules_on() ? "on" : "off");
        rt_ret_cdecl((uint32_t)-4);
        return;
    }
    if (id == EXTRAS_ID) {
        extras_open();
        rt_ret_cdecl((uint32_t)-4);
        return;
    }
    o_0081bd70();
}
