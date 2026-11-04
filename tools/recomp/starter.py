"""Executable Starter Kit options, default off, translated from Nick's patches.

Source: nckstwrt/CM0102Patcher Patcher.cs (hideprivatebids,
disableunprotectedcontracts, forceloadallplayers) and MiscPatches.zip,
Misc Patches/NoWorkPermits.patch. Original 3.9.68 instructions were inspected
at every address below. Other Starter Kit options are NOT implemented here.
"""

INSNS = {
    0x524CD2: ("push 0x7d1",
               "t0 = rt_starter_option(1u) ? 0x77d1u : 0x7d1u; esp -= 4; W32(esp, t0);"),
    0x8D1493: ("je 0x8d15a2",
               "if (rt_starter_option(0u) || cc_e(F)) goto L_8d15a2;"),
    0x5269EF: ("je 0x526bcb",
               "if (cc_e(F)) { if (rt_starter_option(2u)) goto L_527229; else goto L_526bcb; }"),
    0x8C75F1: ("jne 0x8c75e0",
               "if (rt_starter_option(3u) || !cc_e(F)) goto L_8c75e0;"),
}
for address in (0x5255FF, 0x525637):
    INSNS[address] = (
        "cmp word ptr [eax + 0x80], 0x1d4c",
        "t0 = R16(eax + 0x80u); t1 = rt_starter_option(2u) ? 1u : 0x1d4cu; "
        "t2 = (t0 - t1) & 0xffffu; SETF(K_SUB | SZ2, t0, t1, t2, 0);",
    )

# Misc Patches/AllowJanuaryTransfersInChampionsLeague.patch (file 0x18334a).
# Original eligibility method 0x5832e0; retain the other transfer rules.
INSNS[0x58334A] = (
    "je 0x583363",
    "if (!rt_starter_option(4u) && cc_e(F)) goto L_583363;",
)
# Misc Patches/EnableSeasonTicketMoneyOnFirstYear.patch (file 0x19b581).
# Original season-ticket initialisation 0x59b4c0.
INSNS[0x59B581] = (
    "jb 0x59b589",
    "if (!rt_starter_option(5u) && cc_b(F)) goto L_59b589;",
)
# Misc Patches/StopYoungstersAlwaysRejectingOffers.patch (file 0x447ef8).
# Original offer evaluation 0x846920. Skip only this age penalty.
INSNS[0x847EF8] = (
    "jge 0x847f1f",
    "if (rt_starter_option(6u) || !cc_l(F)) goto L_847f1f;",
)
