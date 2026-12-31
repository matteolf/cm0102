#ifdef NDEBUG
#undef NDEBUG
#endif
#include "rt.h"

#include <assert.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
void f_008228f0(void);
void f_00542100(void);
uint32_t rt_team_picker_page(uint32_t clubs, unsigned count, uint32_t area);

enum {
    CLUBS = 0x200000, CLUB_SIZE = 0x245, POINTERS = 0x400000, COUNT = 1405,
    SERIE_A = 0x500000, SERIE_B = 0x500100, DISPLAY = 0x600000, STACK = 0x800000,
    SELECTOR = 0x7db0, CATEGORY, PAGE
};
static uint32_t node[8], categories[4];
static unsigned category_count;
static char selected_label[128];
static const char *club_name;

uint32_t win_static_alloc(uint32_t size)
{
    assert(size == 128);
    return 0x900000;
}

char *win_str(uint32_t address) { return (char *)g_mem + address; }

uint32_t rt_callback(uint32_t target, int nargs, const uint32_t *args)
{
    assert(cpu.ecx == 0xb74450);
    switch (target) {
    case 0x7ff010: assert(nargs == 1); return node[args[0]];
    case 0x7ff270: assert(nargs == 3); node[args[0]] = args[1]; return 0;
    case 0x804030:
        assert(nargs == 12 && args[1] == 145);
        if (args[10] == SELECTOR) strcpy(selected_label, win_str(args[9]));
        return 0;
    case 0x8040a0:
        assert(nargs == 11 && args[9] == CATEGORY && category_count < 4);
        categories[category_count++] = args[10];
        return 0;
    default: abort();
    }
}

void o_008228f0(void) { rt_ret_cdecl(0xfffffff5u); }
void o_00542100(void)
{
    strcpy(win_str(rt_arg(2)), club_name);
    rt_ret_cdecl(1);
}
void rt_fatal(const char *format, ...) { (void)format; abort(); }

static void click(unsigned id, uint32_t data)
{
    wr32(g_mem, DISPLAY + 0xba966, id);
    wr32(g_mem, DISPLAY + 0xba9a6, data);
    cpu.esp = STACK;
    wr32(g_mem, STACK + 4, 0);
    f_008228f0();
    assert(cpu.eax == 0xfffffff5u);
}

static unsigned list(void)
{
    for (unsigned i = 0; i < COUNT; i++) wr32(g_mem, POINTERS + 4 * i, CLUBS + i * CLUB_SIZE);
    category_count = 0;
    return rt_team_picker_page(POINTERS, COUNT, 0);
}

static void check_name(const char *name, const char *expected)
{
    club_name = name;
    cpu.esp = STACK;
    wr32(g_mem, STACK + 12, 0x910000);
    wr32(g_mem, STACK + 16, 200);
    f_00542100();
    assert(!strcmp(win_str(0x910000), expected));
}

int main(void)
{
    g_mem = calloc(1, 0xc00000);
    assert(g_mem);
    wr32(g_mem, 0xb74c4c, DISPLAY);
    wr32(g_mem, 0x9eb2dc, 4);
    strcpy(win_str(SERIE_A + 4), "Serie A");
    strcpy(win_str(SERIE_B + 4), "Serie B");
    for (unsigned i = 0; i < COUNT; i++)
        wr32(g_mem, CLUBS + i * CLUB_SIZE + 0x57, i == COUNT - 1 ? 0 : i % 2 ? SERIE_B : SERIE_A);

    unsigned page_size = list();
    assert(page_size && page_size < COUNT && strstr(selected_label, "Tutte"));
    unsigned last = (COUNT - 1) / page_size;
    click(PAGE, last);
    unsigned visible = list();
    assert(visible == COUNT - last * page_size);
    assert(rd32(g_mem, POINTERS + 4 * (visible - 1)) == CLUBS + (COUNT - 1) * CLUB_SIZE);

    click(SELECTOR, 0);
    /* All, both divisions, and the club without a division. */
    assert(list() == 0 && category_count == 4);
    assert(categories[0] == 0 && categories[1] == SERIE_A && categories[2] == SERIE_B);
    click(CATEGORY, SERIE_B);
    assert(list() == page_size && strstr(selected_label, "Serie B"));
    for (unsigned i = 0; i < page_size; i++)
        assert(rd32(g_mem, POINTERS + 4 * i) == CLUBS + (2 * i + 1) * CLUB_SIZE);

    click(0x1f, 0);
    assert(list() == page_size && strstr(selected_label, "Tutte"));
    assert(rd32(g_mem, POINTERS) == CLUBS);
    check_name("CITT\xc0 DI SANT'ANGELO", "Citt\xe0 di Sant'Angelo");
    check_name("Inter Miami CF", "Inter Miami CF");
    check_name("VIRTUS BOTTEGONE ASD", "Virtus Bottegone ASD");
    check_name("VIRTUS BOTTEGONE A.S.D.", "Virtus Bottegone A.s.d.");
    check_name("Virtus Bottegone a.S.D", "Virtus Bottegone A.s.d");
    check_name("A.S.D. VIRTUS", "A.s.d. Virtus");
    check_name("CAMAIORE CALCIO SSD ARL", "Camaiore Calcio SSD ARL");
    check_name("MONTAGNA PISTOIESE B", "Montagna Pistoiese B");
    check_name("OLIMPIA PISTOIESE S.S.D A", "Olimpia Pistoiese S.S.D A");
    check_name("AGOVV", "AGOVV");
    free(g_mem);
    return 0;
}
