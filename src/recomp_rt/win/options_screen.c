#include "startup_workers.h"
/* The Gold Edition Options box (spec 2026-10-16-features-0.5.0, slice 6; #56).
 *
 * A box the size of the original's Game Settings box (build 0x823950), with every option of the settings
 * file (options.h) on Graphics, Game and Starter Kit tabs, with six rows per page (five with larger fonts) (Graphics was Screen until 0.6.0, Max's play
 * test). Labels and notes come from the mockup docs/research/mockups/2026-10-16-options-screen.html, variant B.
 * The version line shows the project version (CMakeLists.txt, CM0102_VERSION).
 *
 * The box is a screen of the runtime on the game's own screen stack, as Team views (views.c). The push of
 * the original 0x7fe600 gets flag 1, as Game Settings does (0x8238bb): the game draws it as a box over the
 * screen below (docs/research/2026-10-16-options-screen.md, 1a). Its build and input functions are host
 * functions (rt_host_fn). The build copies the frame of 0x823950: a dark area over the whole screen
 * (0x823a92), the green box (145, 50)-(744, 549) (0x823af4), the heading (0x803fd0 at 0x823b41) and the
 * version line (0x823bb9). A row uses the original's choice row style: the label in font 3 (0x8247d9),
 * the current value as a yellow framed label, style 0x221 (0x804100 at 0x82477b), and each other value
 * as a green button (0x8040a0 at 0x8247a4). One Close button closes the box.
 *
 * Two places open it. The first is a new item "Gold Edition Options" after "Game Settings" in the side bar
 * drop-down "Game Options" (item create 0x760602, options_screen_widget_before/after). The main loop
 * 0x7fc7e0 handles a click on Game Settings before the input of the screen: it calls the hook at S + 0x37ee
 * when the id of the clicked widget is S + 0x37f2 (0x7fcd25), and the side bar build sets 0x823930 and 0x423
 * there (0x75db3b). So the item works on every screen with the side bar: after the poll of the main loop
 * (0x7fcc14) returns the item, the runtime puts its own hook and id there, and its hook puts the original
 * values back. The second place is an item of the start screen menu (database.c).
 *
 * A click on a value calls options_set at once: the running game has the new value, and settings.txt
 * gets it through its temporary file. Rows whose value the game reads only at start say so in a note.
 * When each value takes effect (docs/research/2026-10-16-options-screen.md, 3b):
 * - display, sound and save_folder: at the next start.
 * - changing_rules: the default of a new game. Setup Game shows and sets the value of the next new game
 *   (database.c); a game keeps the value it started with. The database of a new game is chosen on the Choose
 *   Season screen (0.6.0 slice 13, Q236), so the box has no Database row any more.
 * - match_columns, attribute_groups and the colour switches: when their screen is built next. The screen
 *   below the box is built again when the box closes.
 * - full_player_search: on the next game day (the search keeps its list for the day, 0x7af160).
 * - sharp_picture: at once (win_sharp_picture_changed).
 * - the other switches: at the next key, draw or save.
 * The Display mode row says "Next start. Classic suits this screen" in widescreen on a screen less than 800
 * pixels high (win_short_screen, the widescreen hint).
 * save_folder: the Change button of its row opens the computer's own folder picker (host_pick_folder, Q419)
 * and writes the choice to settings.txt; the row then shows the new folder, and the game uses it at the next
 * start. The test variable RECOMP_PICK_FOLDER gives the answer of the picker without a window. When
 * settings.txt cannot be written, the option keeps its old value and its row shows a note. The Open folder button
 * of the row opens the folder in the computer's file manager (host_open_folder, 0.6.1 item 5: players could not
 * find their saves), and a line under the row shows the whole path, with "\" between the parts on Windows. Both
 * use the folder of the next start when the player chose one in this run. Load Game has the same button
 * (file_dialog_build below).
 *
 * Same game (Q152): the box makes its scratch block when it opens the first time, after a click of the
 * player. The side bar item makes its text block at the first side bar build of each game, so each run has
 * it. A switch in the box does not change the game: smoke_run.py --same-save --options compares two
 * switches with two tab clicks.
 *
 * Node slots: 0 the tab (1 Graphics, 2 Game), 1 the place that opened the box (1 start screen, 2 game). Only
 * numbers, so the box needs no leave function. */
#include "win.h"
#include "options.h"
#include "ui_strings.h"
#include "cp1252.h"
#include "dbfolders.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef CM0102_VERSION
#define CM0102_VERSION "dev"
#endif

extern const uint32_t rt_site_options_item, rt_site_main_poll;

#define SCREENS 0xb74450u           /* the screen stack S */
#define PUSH 0x7fe600u              /* thiscall on S (build, input, flag, leave, exit), ret 0x14 */
#define SET_SLOT 0x7ff270u          /* thiscall on S (slot, value, copy) */
#define NODE_SLOT 0x7ff010u         /* thiscall on S (slot) */
#define BACKGROUND_OFF 0x41c0d0u    /* cdecl (0): as the Game Settings build (0x823a57) */
#define COLOUR 0x5e4800u            /* cdecl (0, green, 0, 0): an RGB565 colour (0x823ac0) */
#define BOX_TEXT 0x803fd0u          /* thiscall on S, 11 args: a text widget with its own rect */
#define AREA_CREATE 0x55fba0u       /* thiscall on a Display, 11 args */
#define WIDGET_CREATE 0x55f990u     /* thiscall on a Display, 18 args */
#define CELL_BUTTON 0x8040a0u       /* thiscall on S, 11 args: a button in a cell of an area */
#define CELL_LABEL 0x804100u        /* thiscall on S, 9 args: a label in a cell of an area */
#define HOOK_FN (SCREENS + 0x37eeu) /* the main loop's Game Settings hook and its id (0x7fcd25) */
#define HOOK_ID (SCREENS + 0x37f2u)
#define GAME_SETTINGS_HOOK 0x823930u
#define GAME_SETTINGS_ID 0x423u

#define DISPLAYS 0xb74c4cu          /* the Display of a player slot, 0x300 bytes apart */
#define PLAYER_SLOT 0xb77c7au       /* s16: the player slot that has the turn */
#define WIDGETS 0xba95eu            /* Display + this: widget 0; 0x18c bytes each */
#define WIDGET_SIZE 0x18cu

#define TEXT_YELLOW 0xaebdecu       /* u16 colours of the Game Settings box */
#define TEXT_TITLE 0xaebdeau
#define TEXT_LIGHT 0xae3154u
#define BUTTON_COLOUR 0xae317eu
#define BUTTON_TEXT 0xae3184u

#define VALUE_ID 0x7d3au            /* data: row index * 16 + value index. Ids that the original does not use. */
#define TAB_ID 0x7d3bu              /* data: the tab */
#define PAGE_ID 0x7d3eu
#define CLOSE_ID 0x7d3cu
#define ITEM_ID 0x4b8u              /* the side bar item; the side bar input 0x7615d0 uses no such id */
#define REBUILD 0xfffffff5u         /* -0xb: build the box again */
#define CLOSE 0xfffffff7u           /* -9: close the box, as Ok and Cancel of Game Settings (0x8259a0) */

#define TEXT_SIZE 0x200u

typedef enum { ROW_SWITCH, ROW_DISPLAY, ROW_PATH, ROW_YOUTH, ROW_WINDOW, ROW_NICK, ROW_COMMENTARY, ROW_JUNIORES, ROW_CPU } RowKind;

typedef struct {
    int tab;                        /* 1 Graphics, 2 Game */
    OptionId id;
    RowKind kind;
    const char *label;
    const char *note;
} Row;

static const Row rows[] = {
    {6, OPT_NEW_GAME_CPU, ROW_CPU, "CPU threads", "Database, saves and supported\nmatch operations"},
    {2, OPT_COMMENTARY_SPEED, ROW_COMMENTARY, "Commentary speed", "Also saved in the match menu.\nApplies to later matches."},
    {4, OPT_PRESTIGE_INTEREST, ROW_SWITCH, "Interest in higher-reputation clubs", "Includes young players\nContract still to negotiate"},
#define NICK_OPTION(symbol, key, label, choices) {5, OPT_NICK_##symbol, ROW_NICK, label, "Choose / Disable\nSaved immediately"},
#include "nicks_options.inc"
#undef NICK_OPTION
    {4, OPT_REMEMBER_SETUP, ROW_SWITCH, "Remember setup", "Restore league choices\non the next new game"},
    {4, OPT_EXPANDED_SCOUTS, ROW_SWITCH, "Additional scouts", "Up to 124 per club"},
    {4, OPT_PRESERVE_STARTING_PLAYERS, ROW_SWITCH, "Keep database players", "New games; real intake only"},
    {4, OPT_YOUTH_TEAMS, ROW_YOUTH, "Under teams", "Playable clubs only"},
    {4, OPT_ACADEMY_JUNIORES, ROW_JUNIORES, "Junior teams at youth clubs", "FIGC 2026/27: youth clubs only\nExemptions require approval"},
    {4, OPT_YOUTH_LEAGUES, ROW_SWITCH, "Youth leagues", "After game creation"},
    {1, OPT_FULLSCREEN, ROW_WINDOW, "Window mode", "Applies immediately\nWindow can be minimised"},
    {1, OPT_DISPLAY, ROW_DISPLAY, "Display mode", "Applies at the next start"},
    {1, OPT_SHARP_PICTURE, ROW_SWITCH, "Sharp picture", ""},
    {1, OPT_REMEMBER_WINDOW, ROW_SWITCH, "Remember window", ""},
    {1, OPT_SOUND, ROW_SWITCH, "All sound", "Applies at the next start"},
    {1, OPT_ATTRIBUTE_COLOURS, ROW_SWITCH, "Attribute colours", ""},
    {1, OPT_CONDITION_COLOURS, ROW_SWITCH, "Condition colours", ""},
    {1, OPT_FOREIGN_COLOURS, ROW_SWITCH, "Foreign colours", ""},
    {1, OPT_MATCH_COLUMNS, ROW_SWITCH, "Match columns", "When the tactics or\nmatch screen opens next"},
    {1, OPT_ATTRIBUTE_GROUPS, ROW_SWITCH, "Attribute groups", "When a profile opens next"},
    {1, OPT_FOURTH_ATTRIBUTE_COLUMN, ROW_SWITCH, "Fourth attribute column", "Nick's Patcher\nWhen a profile opens next"},
    {2, OPT_SPACE_TO_CONTINUE, ROW_SWITCH, "Space to continue", ""},
    {2, OPT_SHORTCUTS, ROW_SWITCH, "Shortcut keys", ""},
    {2, OPT_CLICKABLE_NAMES, ROW_SWITCH, "Clickable names", ""},
    {2, OPT_SQUAD_VIEWS, ROW_SWITCH, "Team views", ""},
    {2, OPT_FULL_PLAYER_SEARCH, ROW_SWITCH, "Full player search", "From the next game day"},
    {2, OPT_FASTER_DAYS, ROW_SWITCH, "Faster holidays", ""},
    {2, OPT_SAVE_BACKUPS, ROW_SWITCH, "Save backups", ""},
    {2, OPT_CHANGING_RULES, ROW_SWITCH, "Changing rules", "Default for a new game\nSetup Game sets each game"},
    {2, OPT_SAVE_FOLDER, ROW_PATH, "Save folder", "Applies at the next start\nOld saves do not move"},
    {3, OPT_THREE_COLUMN_SQUADS, ROW_SWITCH, "Three-column squads", "When the squad screen\nopens next"},
    {3, OPT_STARTER_JANUARY_EUROPE, ROW_SWITCH, "January transfers in Europe", "Other registration rules\nstill apply"},
    {3, OPT_STARTER_SEASON_TICKETS, ROW_SWITCH, "First-year season tickets", "Enable before starting\na new game"},
    {3, OPT_STARTER_YOUTH_OFFERS, ROW_SWITCH, "Under-18 offer fix", "Players may still reject\nfor other reasons"},
    {3, OPT_STARTER_HIDE_BIDS, ROW_SWITCH, "Hide private bids", "Nick's Patcher"},
    {3, OPT_STARTER_NO_UNPROTECTED, ROW_SWITCH, "No unprotected contracts", "Applies at the next start"},
    {3, OPT_STARTER_LOAD_ALL, ROW_SWITCH, "Load all players", "New games only\nNot full player search"},
    {3, OPT_STARTER_NO_WORK_PERMITS, ROW_SWITCH, "No work permits", "Foreign-player rules\nremain separate"},
    {3, OPT_STARTER_MANAGE_ANY_TEAM, ROW_SWITCH, "Manage any team", "Includes background leagues"},
    {3, OPT_STARTER_FIVE_SUBS, ROW_SWITCH, "9 on bench / 5 changes", "Upcoming fixtures"},
    {4, OPT_HIDDEN_SEARCH, ROW_SWITCH, "Search hidden attributes", "Hidden tab and filters\nOff keeps your thresholds"},
    {4, OPT_SHOW_ABILITY, ROW_SWITCH, "Show CA and potential", "Player profile"},
    {4, OPT_SHOW_REGEN_ORIGIN, ROW_SWITCH, "Show regen origin", "Transfer tab"},
    {4, OPT_ROLE_EDITOR, ROW_SWITCH, "Edit player positions", "Actions in the player profile\nRemove a position or side, or reset"},
    {4, OPT_DEBUG_MODE, ROW_SWITCH, "Debug mode", "Show/hide log console\nApplies immediately"},
};
#define ROW_COUNT ((int)(sizeof rows / sizeof rows[0]))

static const char *const cpu_word[] = {"1", "2", "3", "4", "5", "6", "Auto"};
static const char *const switch_text[] = {"On", "Off"}, *const switch_word[] = {"on", "off"};
static const char *const window_text[] = {"Full screen", "Windowed"};
static const char *const display_text[] = {"1280x800", "Classic", "Desktop"};
static const char *const commentary_text[] = {"From match", "Maximum", "Very fast", "Fast", "Medium", "Slow", "Very slow"};
static const char *const commentary_word[] = {"native", "10", "20", "55", "90", "125", "150"};
static const char *const display_word[] = {"widescreen", "classic", "desktop"};

/* Game memory for the texts and the column weights. The create functions copy each text. */
static uint32_t scratch;
static int failed_row = -1;         /* the row whose last value could not be written to settings.txt */
static int open_failed;             /* the last Open folder of the box could not start the file manager */
static char picked[1100];           /* the save folder chosen in this run, for the next start */

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t call(uint32_t fn, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t node_slot(int n)
{
    uint32_t a[1] = {(uint32_t)n};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static void set_slot(int n, uint32_t value)
{
    uint32_t a[3] = {(uint32_t)n, value, 0};
    call_this(SET_SLOT, SCREENS, 3, a);
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static unsigned options_language(void)
{
    unsigned language = ui_language();
    return language >= UI_FRENCH && language <= UI_SWEDISH ? language : UI_ENGLISH;
}

static const char *option_text(const char *source)
{
    static const char *const messages[][UI_SWEDISH + 1] = {
#include "options_strings.inc"
    };
    unsigned language = options_language();
    if (language != UI_ENGLISH) {
        for (size_t i = 0; i < sizeof messages / sizeof *messages; i++) {
            if (!strcmp(source, messages[i][UI_ENGLISH])) {
                const char *translation = messages[i][language];
                return translation ? translation : source;
            }
        }
    }
    return source;
}

const char *options_screen_title(void)
{
    return option_text("Gold Edition Options");
}

static uint32_t text(const char *s)
{
    win_put_str(scratch, option_text(s), TEXT_SIZE);
    return scratch;
}

static uint32_t colour16(uint32_t at) { return rd16(g_mem, at); }

/* An area with columns of the given weights (bytes in game memory), one row. */
static int area(int x1, int y1, int x2, int y2, int columns, const uint8_t *weights, uint32_t flags,
                uint32_t colour)
{
    uint32_t w = 0;
    if (weights) {
        w = scratch + TEXT_SIZE;
        memcpy(g_mem + w, weights, (size_t)columns);
    }
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, (uint32_t)columns, w, 1, 0, flags,
                      colour, 0xffffffffu};
    return (int16_t)call_this(AREA_CREATE, display(), 11, a);
}

static void box_text(int x1, int y1, int x2, int y2, uint32_t style, uint32_t colour, uint32_t flags, uint32_t font,
                     uint32_t text_colour, const char *s)
{
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, style, colour, flags, font,
                      text_colour, text(s), 1};
    call_this(BOX_TEXT, SCREENS, 11, a);
}

/* The current value: a yellow label with a frame, as Game Settings (0x82477b). */
static void current(int a, int column, const char *s)
{
    uint32_t y = colour16(TEXT_YELLOW);
    uint32_t l[9] = {(uint32_t)a, (uint32_t)column, 0, 0x221, y, 0xc, 2, y, text(s)};
    call_this(CELL_LABEL, SCREENS, 9, l);
}

/* Another value: a green button, as Game Settings (0x8247a4). */
static void choice(int a, int column, const char *s, uint32_t id, uint32_t data, uint32_t green)
{
    uint32_t b[11] = {(uint32_t)a, (uint32_t)column, 0, 1, 0, 0xc, 2, green, text(s), id, data};
    call_this(CELL_BUTTON, SCREENS, 11, b);
}

/* The characters of font 2 that fit width screen pixels: 7 pixels for each character. Paths measured on
 * the screen take about 6.4 pixels for each character. The box does not call the game's text width 0x5e5ad0 for this: the count of its calls would
 * then depend on the path. Note: the text that the game draws changes later days (Q152), so the path
 * itself does too; it is the same in every game of one player. */
static size_t chars_for(int width) { return (size_t)(width > 0 ? width : 0) / 7u; }

/* A label with a text wider than its cell shows nothing. This cuts the text at the front, with "..." before
 * it, to the characters that fit width screen pixels. */
static void fit_front(const char *s, int width, char *out, size_t room)
{
    size_t n = strlen(s), fit = chars_for(width);
    if (n <= fit || fit < 4) snprintf(out, room, "%s", n <= fit ? s : "");
    else snprintf(out, room, "...%s", s + n - (fit - 3));
}

/* The folder of the saved games: the folder of the next start when the player chose another one in this run, else
 * the folder in use. */
static const char *shown_folder(void) { const char *actual=win_last_save_folder();return picked[0]?picked:actual?actual:win_save_folder(); }

/* The whole path of that folder in code page 1252, as the system writes it: "\" between the parts on Windows. */
static void folder_text(char *out, size_t room)
{
    char path[1100];
    snprintf(path, sizeof path, "%s", shown_folder());
    if (HOST_FOLDS_CASE) for (char *c = path; *c; c++) if (*c == '/') *c = '\\';
    dbfolders_label(path, out, room);
}

/* Opens the save folder in the file manager. 1 when the file manager started. */
static int open_save_folder(const char *dir)
{
    int ok = picked[0]?host_open_folder(dir):win_open_save_locations();
    fprintf(stderr, "recomp: open folder %s: %s\n", dir, ok ? "started" : "failed");
    return ok;
}

/* The index of the current value of a row: 0 or 1. */
static int current_index(const Row *r)
{
    if (r->kind == ROW_SWITCH || r->kind == ROW_WINDOW) return options_bool(r->id) ? 0 : 1;
    if (r->kind == ROW_DISPLAY || r->kind == ROW_YOUTH || r->kind == ROW_COMMENTARY || r->kind == ROW_JUNIORES || r->kind == ROW_CPU) return options_enum(r->id);
    return 0;
}

/* Every row uses the same label and control edges. Explanations occupy a
 * separate full-width line, rather than changing the widths of the buttons. */
#define ROW_X1 160
#define ROW_X2 729
#define LABEL_X1 164
#define LABEL_X2 439
#define CONTROL_X1 448
#define NOTE_X1 164

static void row_note(const char *value, int y, int height, uint32_t colour)
{
    char line[192];
    snprintf(line, sizeof line, "%s", option_text(value));
    for (char *c=line; *c; c++) if (*c=='\n') *c=' ';
    box_text(NOTE_X1, y, ROW_X2-4, y+height-1, 1, 0, 1, 1, colour, line);
}

static void build_row(const Row *r, int index, int y1, int y2, uint32_t green, uint32_t light)
{
    int large = options_enum(OPT_NICK_LARGER_FONTS) != 0;
    int note_height = large ? 19 : 15;
    uint32_t label_font = large ? 1u : 2u;
    box_text(LABEL_X1, y1, LABEL_X2, y2, 1, 0, 1, label_font, light, r->label);
    if (r->kind == ROW_COMMENTARY) {
        static const uint8_t weights[] = {15,70,15};
        int a = area(CONTROL_X1, y1, ROW_X2, y2, 3, weights, 1, 0);
        int selected = current_index(r);if(selected<0||selected>6)selected=0;
        choice(a, 0, "-", VALUE_ID, (uint32_t)index*16u, green);
        current(a, 1, commentary_text[selected]);
        choice(a, 2, "+", VALUE_ID, (uint32_t)index*16u+1u, green);
        row_note(index==failed_row?"Not saved: settings.txt cannot be written":r->note,y2+2,note_height,light);
        return;
    }
    if (r->kind == ROW_NICK) {
        int a = area(CONTROL_X1, y1, ROW_X2, y2, 3, NULL, 1, 0);
        current(a, 0, options_string(r->id));
        choice(a, 1, "Apply +", VALUE_ID, (uint32_t)index * 16u, green);
        choice(a, 2, "Disable", VALUE_ID, (uint32_t)index * 16u + 1u, green);
        if (index==failed_row)
            row_note("Not saved: settings.txt cannot be written", y2+2, note_height, light);
        return;
    }
    if (r->kind == ROW_PATH) {
        int a = area(CONTROL_X1, y1, ROW_X2, y2, 2, NULL, 1, 0);
        choice(a, 0, "Change", VALUE_ID, (uint32_t)index * 16u, green);
        choice(a, 1, "Open folder", VALUE_ID, (uint32_t)index * 16u + 1u, green);
        const char *n = index == failed_row ? "Not saved: settings.txt cannot be written"
                        : open_failed ? "The folder could not be opened" : r->note;
        row_note(n, y2+2, note_height, light);
        char folder[1100], path[1104];
        folder_text(folder, sizeof folder);
        fit_front(folder, (ROW_X2 - NOTE_X1 - 4) * (int)rt_screen_w / 800, path, sizeof path);
        box_text(NOTE_X1, y2+note_height+3, ROW_X2-4, y2+2*note_height+2,
                 1, 0, 1, 1, colour16(TEXT_YELLOW), path);
        return;
    }
    int cur = current_index(r);
    int count = r->kind == ROW_CPU ? PLAYER_DATA_CPU_MAX + 1 : r->kind == ROW_YOUTH ? 5 :
                (r->kind == ROW_DISPLAY || r->kind == ROW_JUNIORES) ? 3 : 2;
    static const char *const youth_words[] = {"0","1","2","3","4"};
    int a = area(CONTROL_X1, y1, ROW_X2, y2, count, NULL, 1, 0);
    for (int i = 0; i < count; i++) {
        const char *value = r->kind == ROW_CPU ? cpu_word[i] : r->kind == ROW_JUNIORES ? (i==2?"Reg. + exemption":i?"Regional":"Provincial") : r->kind == ROW_YOUTH ? youth_words[i] : r->kind == ROW_WINDOW ? window_text[i] : r->kind == ROW_SWITCH ? switch_text[i] : display_text[i];
        if (i == cur) current(a, i, value);
        else choice(a, i, value, VALUE_ID, (uint32_t)index * 16u + (uint32_t)i, green);
    }
    const char *n = r->note;
    char cpu_note[96];
    if (r->kind == ROW_CPU && cur == PLAYER_DATA_CPU_MAX) {
        snprintf(cpu_note, sizeof cpu_note, "%s %u",
                 option_text("Automatic worker limit"), startup_worker_auto_limit());
        n = cpu_note;
    }
    if (r->id == OPT_DISPLAY && win_short_screen()) n = "Next start. Classic suits this screen";
    row_note(index == failed_row ? "Not saved: settings.txt cannot be written" : n,
             y2+2, note_height, light);

}

/* The build of the box: cdecl, no arguments. The frame follows 0x823950. */
static void options_build(void)
{
    if (!scratch) scratch = rt_alloc_zero(TEXT_SIZE + 16);
    int tab = (int)node_slot(0);
    if (tab < 1 || tab > 6) {
        tab = 1;
        set_slot(0, 1);
    }
    area(0, 0, 0x31f, 0x257, 1, NULL, 2, 0);                    /* the dark cover, 0x823a92 */
    uint32_t off[1] = {0};
    call(BACKGROUND_OFF, 1, off);
    uint32_t c[4] = {0, 0x38, 0, 0};
    uint32_t box_colour = call(COLOUR, 4, c) & 0xffff;
    uint32_t g[4] = {0, 0xc0, 0, 0};
    uint32_t green = call(COLOUR, 4, g) & 0xffff;              /* the value buttons, 0x823979 */
    uint32_t light = colour16(TEXT_LIGHT);
    area(145, 50, 744, 549, 1, NULL, 0x30, box_colour);
    box_text(160, 60, 729, 105, 0x30, colour16(TEXT_TITLE), 0xc, 4, colour16(BUTTON_TEXT), "Gold Edition Options");
    box_text(160, 115, 420, 135, 1, 0, 1, 1, light, "Gold Edition " CM0102_VERSION);
    box_text(490, 115, 729, 135, 1, 0, 1, 1, light, tab==5 ? "AI: new game only" : "Saved automatically");

    /* The tabs: the open tab as a framed label, the other as a button. */
    int t = area(160, 142, 729, 168, 6, NULL, 1, 0);
    static const char *const tab_names[6] = {"Graphics", "Game", "Starter Kit", "Gold", "Nick's Patcher", "CPU"};
    for (int i = 1; i <= 6; i++) {
        if (i == tab) current(t, i - 1, tab_names[i - 1]);
        else choice(t, i - 1, tab_names[i - 1], TAB_ID, (uint32_t)i, green);
    }

    int large = options_enum(OPT_NICK_LARGER_FONTS) != 0;
    int per_page = large ? 5 : 6;
    int row_height = large ? 29 : 25;
    int row_step = large ? 54 : 46;
    int path_height = large ? 19 : 15;
    int total = 0;
    for (int i=0; i<ROW_COUNT; i++) if(rows[i].tab==tab) total++;
    int pages = (total + per_page - 1) / per_page;
    int page = (int)node_slot(2);
    if (page < 0 || page >= pages) { page = 0; set_slot(2, 0); }
    int ordinal = 0, y = 176;
    for (int i=0; i<ROW_COUNT; i++) {
        if (rows[i].tab != tab) continue;
        int position = ordinal++;
        if (position / per_page != page) continue;
        build_row(&rows[i], i, y, y+row_height, green, light);
        y += row_step + (rows[i].kind==ROW_PATH ? path_height : 0);
    }
    if (pages > 1) {
        int nav = area(160, 473, 729, 499, 3, NULL, 1, 0);
        char page_text[40];
        snprintf(page_text, sizeof page_text, "%d / %d", page+1, pages);
        if (page) choice(nav, 0, "<< Previous", PAGE_ID, (uint32_t)(page-1), green);
        current(nav, 1, page_text);
        if (page+1 < pages) choice(nav, 2, "Next >>", PAGE_ID, (uint32_t)(page+1), green);
    }

    int close = area(160, 509, 729, 539, 1, NULL, 1, 0);
    uint32_t b[11] = {(uint32_t)close, 0, 0, 0x30, colour16(BUTTON_COLOUR), 0xc, 3, colour16(BUTTON_TEXT),
                      text("Close"), CLOSE_ID, 0};
    call_this(CELL_BUTTON, SCREENS, 11, b);
    fprintf(stderr, "recomp: options box built, tab %d\n", tab);
    rt_ret_cdecl(0);
}

/* Sets the value of a row from a click, and applies what can apply at once. When settings.txt cannot be
 * written, the old value goes back into memory and the row shows a note. */
/* The Change button of the Save folder row: the folder picker, then save_folder in settings.txt. */
static void pick_save_folder(int index)
{
    char dir[1100];
    const char *test = getenv("RECOMP_PICK_FOLDER");
    char title[160];
    cp1252_to_utf8(option_text("Choose the folder for saved games"), title, sizeof title);
    int got = test ? (snprintf(dir, sizeof dir, "%s", test), *test ? 1 : 0)
                   : host_pick_folder(title, dir, sizeof dir);
    if (got <= 0) {
        fprintf(stderr, "recomp: save folder picker: %s\n", got < 0 ? "none on this computer" : "cancelled");
        return;
    }
    char old[1100];
    snprintf(old, sizeof old, "%s", options_string(OPT_SAVE_FOLDER));
    int ok = options_set(OPT_SAVE_FOLDER, dir);
    if (!ok) {
        fprintf(stderr, "recomp: option save_folder = %s refused\n", dir);
        return;
    }
    if (ok < 0) {
        options_set(OPT_SAVE_FOLDER, old);
        failed_row = index;
        fprintf(stderr, "recomp: option save_folder = %s not saved, kept %s\n", dir, old);
        return;
    }
    failed_row = -1;
    snprintf(picked, sizeof picked, "%s", dir);
    fprintf(stderr, "recomp: option save_folder = %s (%d), from the next start\n", dir, ok);
}

static void apply(const Row *r, int index, int value)
{
    if (r->kind == ROW_PATH) {
        if (value == 1) {
            open_failed = !open_save_folder(shown_folder());
            return;
        }
        open_failed = 0;
        pick_save_folder(index);
        return;
    }
    const char *word = NULL;
    char nick_word[32];
    if (r->kind == ROW_COMMENTARY) {
        if(value<0||value>1)return;
        int next=(current_index(r)+(value?1:6))%7;word=commentary_word[next];
    }
    if (r->kind == ROW_NICK) {
        const char *choices = options_choices(r->id);
        int next = value == 1 ? 0 : options_enum(r->id) + 1;
        const char *p = choices;
        while (next-- > 0 && p && *p) { p = strchr(p, '|'); if (p) p++; }
        if (!p || !*p) p = choices;
        size_t n = strcspn(p, "|");
        if (n >= sizeof nick_word) return;
        memcpy(nick_word, p, n); nick_word[n] = 0; word = nick_word;
    }
    if ((r->kind == ROW_SWITCH || r->kind == ROW_WINDOW) && value >= 0 && value < 2) word = switch_word[value];
    if (r->kind == ROW_DISPLAY && value < 3) word = display_word[value];
    static const char *const youth_words[] = {"0","1","2","3","4"};
    if (r->kind == ROW_YOUTH && value >= 0 && value < 5) word = youth_words[value];
    if (r->kind == ROW_JUNIORES && value >= 0 && value < 3) word = value==2?"regional-overage":value?"regional":"provincial";
    if (r->kind == ROW_CPU && value >= 0 && value <= PLAYER_DATA_CPU_MAX)
        word = value == PLAYER_DATA_CPU_MAX ? "auto" : cpu_word[value];
    if (!word) return;
    char old[1100];
    snprintf(old, sizeof old, "%s", options_string(r->id));
    int ok = options_set(r->id, word);
    if (ok < 0) {
        options_set(r->id, old);        /* the file cannot be written: only the memory changes back */
        failed_row = index;
        fprintf(stderr, "recomp: option %s = %s not saved, kept %s\n", options_name(r->id), word, old);
        return;
    }
    failed_row = -1;
    fprintf(stderr, "recomp: option %s = %s (%d)\n", options_name(r->id), word, ok);
    if (r->id == OPT_SHARP_PICTURE) win_sharp_picture_changed();
    if (r->id == OPT_FULLSCREEN) win_fullscreen_changed();
    if (r->id == OPT_DEBUG_MODE) host_debug_console(options_bool(OPT_DEBUG_MODE));
}

/* The input of the box: cdecl (s16 widget). Only the box's own widgets: the box covers the screen. */
static uint32_t handled_press = 0xffffffffu;   /* the mouse press of the last click that the box handled */

static void options_input(void)
{
    int16_t w = (int16_t)rt_arg(0);
    uint32_t r = 0;
    /* A held button gives its widget again after 400 ms of real time (the repeat of the poll, user32.c). After
     * a build the same widget number can be another button, and the count of builds would depend on the
     * speed of the machine. So the box takes one click for each press of the mouse button. */
    if (w >= 0 && win_press_count() == handled_press) w = -1;
    if (w >= 0) {
        handled_press = win_press_count();
        uint32_t at = display() + WIDGETS + 8 + (uint32_t)w * WIDGET_SIZE;
        uint32_t id = (uint16_t)rd32(g_mem, at), data = rd32(g_mem, at + 0x40);
        if (id == CLOSE_ID) {
            r = CLOSE;
        } else if (id == TAB_ID && data >= 1 && data <= 6) {
            set_slot(0, data);
            set_slot(2, 0);
            r = REBUILD;
        } else if (id == PAGE_ID && data < (uint32_t)ROW_COUNT) {
            set_slot(2, data);
            r = REBUILD;
        } else if (id == VALUE_ID && data / 16 < (uint32_t)ROW_COUNT) {
            apply(&rows[data / 16], (int)(data / 16), (int)(data % 16));
            r = REBUILD;
        }
    }
    rt_ret_cdecl(r);
}

/* The Open folder button of Load Game (0.6.1 item 5). Load Game is the original's file dialog: open_file_dialog
 * 0x58f500 pushes the build 0x58f7c0 and the input 0x58ff80 and keeps its arguments in node slots, the mode in
 * slot 2 (0x58f606) and the routine of Ok in slot 5 (0x58f647). Restore Saved Game (start screen, 0x81ca9a) and
 * Restore Network Game (0x81f837) open it with mode 0 and the load routine 0x838e10; Save Game has mode 1, Delete
 * Saved Game mode 2. The build lays out the File row (190, 195)-(700, 231), the list of six saves (190, 234)-(700,
 * 510) and the row of Cancel, Info and Ok (100, 555)-(790, 590), so the button goes in the free space under the
 * list, at its left edge, in the style of Cancel (0x58fd46). The text goes through the game's own text buffer
 * 0xde1f64, as the build's own buttons do (0x58fd09): the create function copies it, and the button needs no
 * block of its own (Q152: nothing is allocated before a load). The input runs the original unless the widget is
 * the button. */
#define FILE_DIALOG_MODE_SLOT 2
#define FILE_DIALOG_OK_SLOT 5
#define LOAD_ROUTINE 0x838e10u
#define BUTTON_TEXT_BUFFER 0xde1f64u
#define LOAD_OPEN_ID 0x7d3du            /* an id that the original does not use */

static int is_load_dialog(void)
{
    return node_slot(FILE_DIALOG_MODE_SLOT) == 0 && node_slot(FILE_DIALOG_OK_SLOT) == LOAD_ROUTINE;
}

void o_0058f7c0(void);
void o_0058ff80(void);

RT_WRAP(0058f7c0, file_dialog_build)
{
    o_0058f7c0();
    if (rt_unwinding || !is_load_dialog()) return;
    Cpu saved = cpu;
    int a = area(190, 517, 390, 547, 1, NULL, 1, 0);
    win_put_str(BUTTON_TEXT_BUFFER, option_text("Save folders"), 0x40);
    uint32_t b[11] = {(uint32_t)a, 0, 0, 0x30, colour16(BUTTON_COLOUR), 0xc, 3, colour16(BUTTON_TEXT),
                      BUTTON_TEXT_BUFFER, LOAD_OPEN_ID, 0};
    call_this(CELL_BUTTON, SCREENS, 11, b);
    cpu = saved;
}

static uint32_t load_handled_press = 0xffffffffu;

RT_WRAP(0058ff80, file_dialog_input)
{
    int16_t w = (int16_t)rt_arg(0);
    if (w >= 0 && w < 1200 && rd16(g_mem, display() + WIDGETS + 8 + (uint32_t)w * WIDGET_SIZE) == LOAD_OPEN_ID) {
        if (win_press_count() != load_handled_press) {     /* a held button repeats: one press, one window */
            load_handled_press = win_press_count();
            win_open_save_locations();
        }
        rt_ret_cdecl(0);
        return;
    }
    o_0058ff80();
}

uint32_t options_screen_build_fn(void) { return rt_host_fn("options_build", options_build); }

int options_screen_open(int from)
{
    uint32_t p[5] = {options_screen_build_fn(), rt_host_fn("options_input", options_input), 1, 0, 0};
    if (!call_this(PUSH, SCREENS, 5, p)) {          /* as 0x8238c0: no node, no slots */
        fprintf(stderr, "recomp: options box not opened\n");
        return 0;
    }
    set_slot(0, 1);
    set_slot(1, (uint32_t)from);
    failed_row = -1;
    open_failed = 0;
    handled_press = win_press_count();              /* the press that opened the box does not click in it */
    fprintf(stderr, "recomp: options box opened from %s\n", from == 1 ? "the start screen" : "the side bar");
    return 1;
}

/* The hook that the main loop calls for the item, cdecl (0), as 0x823930. The main loop then builds the
 * screen on top (-4 at 0x7fcd34). */
static void options_hook(void)
{
    wr32(g_mem, HOOK_FN, GAME_SETTINGS_HOOK);
    wr32(g_mem, HOOK_ID, GAME_SETTINGS_ID);
    options_screen_open(2);
    rt_ret_cdecl(0);
}

void options_screen_after_poll(uint32_t ret, uint32_t display_of_poll, uint32_t widget)
{
    if (ret != rt_site_main_poll || widget >= 1200) return;
    if (rd16(g_mem, display_of_poll + WIDGETS + 8 + widget * WIDGET_SIZE) != ITEM_ID) return;
    wr32(g_mem, HOOK_FN, rt_host_fn("options_hook", options_hook));
    wr32(g_mem, HOOK_ID, ITEM_ID);
}

/* The side bar item. */
static uint32_t item_args[18];
static uint32_t item_display;

int options_screen_widget_before(void)
{
    if (rd32(g_mem, cpu.esp) != rt_site_options_item) return 0;
    for (int i = 0; i < 18; i++) item_args[i] = rt_arg(i);
    item_display = cpu.ecx;
    return 1;
}

/* After the Game Settings item: one more item with the same arguments, but with its own text and id. The
 * text block is made at the first side bar build of each game, so each run has it. */
void options_screen_widget_after(void)
{
    static uint32_t labels[UI_SWEDISH + 1];
    unsigned language = options_language();
    if (!labels[language]) labels[language] = rt_alloc_str(options_screen_title());
    uint32_t args[18];
    memcpy(args, item_args, sizeof args);
    args[13] = labels[language];
    args[15] = ITEM_ID;
    uint32_t eax = cpu.eax;
    call_this(WIDGET_CREATE, item_display, 18, args);
    cpu.eax = eax;
}
