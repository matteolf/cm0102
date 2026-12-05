/* Select Team still builds and sorts its full list of eligible clubs. Only
 * the visible page is sent to the original display's fixed widget pool. */
#include "win.h"
#include "ui_strings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    SCREENS = 0xb74450, PLAYER_SLOT = 0xb77c7a, DISPLAYS = 0xb74c4c,
    GET_SLOT = 0x7ff010, SET_SLOT = 0x7ff270, BUTTON = 0x804030, CELL = 0x8040a0,
    LIGHT = 0xae3184, GREY = 0xae317e, WIDGET_SIZE = 0x18c, WIDGET_IDS = 0xba966,
    DIVISION = 0x57, DIVISION_NAME = 4,
    FILTER_SLOT = 3, PAGE_SLOT = 4, CATEGORY_PAGE_SLOT = 5, MENU_SLOT = 6,
    SELECTOR_ID = 0x7db0, CATEGORY_ID, PAGE_ID,
    PAGE_SIZE = 24
};
#define NO_DIVISION UINT32_MAX
#define REBUILD 0xfffffff5u

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t result = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return result;
}

static uint32_t slot(uint32_t n)
{
    return call_this(GET_SLOT, SCREENS, 1, &n);
}

static void set_slot(uint32_t n, uint32_t value)
{
    if (!rt_unwinding) call_this(SET_SLOT, SCREENS, 3, (uint32_t[]){n, value, 0});
}

static uint32_t division(uint32_t club)
{
    uint32_t category = rd32(g_mem, club + DIVISION);
    return category ? category : NO_DIVISION;
}

static const char *category_name(uint32_t category)
{
    if (!category) return ui_text("All", "Tutte");
    if (category == NO_DIVISION) return ui_text("No division", "Senza categoria");
    return win_str(category + DIVISION_NAME);
}

static int category_order(const void *a, const void *b)
{
    uint32_t left = *(const uint32_t *)a, right = *(const uint32_t *)b;
    /* The division records already follow the database's competition order. */
    return (left > right) - (left < right);
}

static uint32_t text(const char *label)
{
    static uint32_t buffer;
    if (!buffer) buffer = win_static_alloc(128);
    snprintf(win_str(buffer), 128, "%s", label);
    return buffer;
}

static void button(unsigned left, unsigned right, const char *label, unsigned id, unsigned data)
{
    uint32_t args[] = {left, 145, right, 165, 0x30, rd16(g_mem, GREY), 0xc, 1,
                       rd16(g_mem, LIGHT), text(label), id, data};
    if (!rt_unwinding) call_this(BUTTON, SCREENS, 12, args);
}

static void category_row(uint32_t area, unsigned row, uint32_t category)
{
    uint32_t args[] = {area, 0, row, 1, 0, 1, 3, rd16(g_mem, LIGHT),
                       text(category_name(category)), CATEGORY_ID, category};
    if (!rt_unwinding) call_this(CELL, SCREENS, 11, args);
}

static unsigned compact_clubs(uint32_t clubs, unsigned count, uint32_t category)
{
    if (!category) return count;
    unsigned kept = 0;
    for (unsigned i = 0; i < count; i++) {
        uint32_t club = rd32(g_mem, clubs + 4 * i);
        if (division(club) == category) wr32(g_mem, clubs + 4 * kept++, club);
    }
    return kept;
}

uint32_t rt_team_picker_page(uint32_t clubs, unsigned count, uint32_t area)
{
    uint32_t category = slot(FILTER_SLOT), menu = slot(MENU_SLOT);
    unsigned page = slot(menu ? CATEGORY_PAGE_SLOT : PAGE_SLOT);
    if (rt_unwinding) return 0;
    uint32_t *categories = NULL;
    if (menu) {
        /* Include All as a separate first row, and deduplicate by competition
         * record so divisions with identical initials stay distinguishable. */
        categories = malloc((count + 1u) * sizeof *categories);
        if (!categories) rt_fatal("cannot allocate team picker categories");
        categories[0] = 0;
        for (unsigned i = 0; i < count; i++) categories[i + 1] = division(rd32(g_mem, clubs + 4 * i));
        qsort(categories + 1, count, sizeof *categories, category_order);
        unsigned unique = 1;
        for (unsigned i = 1; i <= count; i++)
            if (categories[i] != categories[unique - 1]) categories[unique++] = categories[i];
        count = unique;
    } else {
        count = compact_clubs(clubs, count, category);
    }

    unsigned pages = count ? 1 + (count - 1) / PAGE_SIZE : 1;
    if (page >= pages) page = pages - 1;
    unsigned first = page * PAGE_SIZE, visible = count - first;
    if (visible > PAGE_SIZE) visible = PAGE_SIZE;

    char label[96];
    snprintf(label, sizeof label, "%s: %.52s %s", ui_text("Division", "Categoria"),
             category_name(category), menu ? "^" : "v");
    button(245, 565, label, SELECTOR_ID, 0);
    if (pages > 1) {
        if (page) button(570, 625, ui_text("Prev", "Prec."), PAGE_ID, page - 1);
        snprintf(label, sizeof label, "%u / %u", page + 1, pages);
        button(630, 712, label, 0, 0);
        if (page + 1 < pages) button(717, 775, ui_text("Next", "Succ."), PAGE_ID, page + 1);
    }
    if (menu) {
        for (unsigned row = 0; row < visible && !rt_unwinding; row++)
            category_row(area, row, categories[first + row]);
        free(categories);
        return 0;
    }
    memmove(g_mem + clubs, g_mem + clubs + 4 * first, 4 * visible);
    return visible;
}

void o_008228f0(void);
RT_WRAP(008228f0, team_picker_input)
{
    int widget = (int16_t)rt_arg(0);
    unsigned id = 0, data = 0;
    if (widget >= 0 && widget < 1200) {
        unsigned player = rd16(g_mem, PLAYER_SLOT);
        uint32_t display = rd32(g_mem, DISPLAYS + 0x300u * player);
        uint32_t item = display + WIDGET_IDS + WIDGET_SIZE * (unsigned)widget;
        id = rd16(g_mem, item);
        data = rd32(g_mem, item + 0x40);
    }
    switch (id) {
    case SELECTOR_ID: set_slot(MENU_SLOT, !slot(MENU_SLOT)); break;
    case PAGE_ID: set_slot(slot(MENU_SLOT) ? CATEGORY_PAGE_SLOT : PAGE_SLOT, data); break;
    case CATEGORY_ID:
        set_slot(FILTER_SLOT, data);
        set_slot(PAGE_SLOT, 0);
        set_slot(MENU_SLOT, 0);
        break;
    default:
        o_008228f0();
        if (rt_unwinding || id != 0x1f || cpu.eax != REBUILD) return;
        /* Choosing another nation opens its complete list at the first page. */
        {
            Cpu result = cpu;
            for (unsigned n = FILTER_SLOT; n <= MENU_SLOT; n++) set_slot(n, 0);
            if (!rt_unwinding) cpu = result;
        }
        return;
    }
    set_slot(1, 0); /* native scrollbar position */
    if (!rt_unwinding) rt_ret_cdecl(REBUILD);
}

/* The database uses single-byte names. Convert all-uppercase display names
 * without changing the saved spelling, matching keys or mixed-case names. */
static unsigned lower(unsigned c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7)) return c + 32;
    switch (c) {
    case 0x8a: return 0x9a;
    case 0x8c: return 0x9c;
    case 0x8e: return 0x9e;
    case 0x9f: return 0xff;
    default: return c;
    }
}

static int lowercase(unsigned c)
{
    return (c >= 'a' && c <= 'z') || (c >= 0xdf && c <= 0xff && c != 0xf7) ||
           c == 0x9a || c == 0x9c || c == 0x9e;
}

static void title_case(unsigned char *name, unsigned size)
{
    unsigned i = 0;
    for (; i < size && name[i]; i++) if (lowercase(name[i])) return;
    if (i == size) return;
    int first = 1;
    for (i = 0; name[i]; i++) {
        unsigned c = name[i], lc = lower(c);
        if (lc != c) {
            if (!first) name[i] = (unsigned char)lc;
            first = 0;
        } else if (c < '0' || c > '9') {
            first = 1;
        }
    }
}

void o_00542100(void);
RT_WRAP(00542100, club_display_title_case)
{
    uint32_t out = rt_arg(2), size = rt_arg(3);
    o_00542100();
    if (!rt_unwinding && cpu.eax && out && size) title_case(g_mem + out, size);
}
