void rt_attribute_audit(const char *stage){(void)stage;}
#include "rt.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

Cpu cpu;
int rt_unwinding;
static int depth, calls, expect_depth, unwind_after;
uint32_t historical_capacity_detach_unused(void){return 0;}

void rt_club_roster_freeze(int begin)
{
    depth += begin ? 1 : -1;
    assert(depth >= 0);
}

void o_0052dad0(void)
{
    assert(depth == expect_depth);
    calls++;
    cpu = (Cpu){13, 12, 11, 10, 9, 8, 7, 6, 1};
    rt_unwinding = unwind_after;
}

void f_0052dad0(void);

int main(void)
{
    for (int nesting = 0; nesting < 2; nesting++)
        for (int unwind = 0; unwind < 2; unwind++) {
            depth = nesting;
            expect_depth = nesting + 1;
            unwind_after = unwind;
            int before = calls;
            f_0052dad0();
            assert(calls == before + 1 && depth == nesting && rt_unwinding == unwind);
            assert(cpu.eax == 13 && cpu.ecx == 12 && cpu.edx == 11 && cpu.ebx == 10 &&
                   cpu.esp == 9 && cpu.ebp == 8 && cpu.esi == 7 && cpu.edi == 6 && cpu.df == 1);
        }
    puts("roster lifecycle: save freeze nesting and unwind return preserve original CPU result");
    return 0;
}
