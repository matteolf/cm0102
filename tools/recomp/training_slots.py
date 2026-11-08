"""Training editor player rows and counts, original 3.9.68 checked sites.

Original 0x8b3410 / 0x8b0b40 / 0x8b0dc0 / 0x8b5000 were read before
redirecting their embedded 50-row table. Schedule data at +0xfa stays intact.
"""
INSNS = {
    0x8B0B9D: ("mov edi, 0x32", "edi = rt_training_players_count(ebx);"),
    0x8B0BA2: ("mov esi, ebx", "esi = rt_training_players_data(ebx); if (!edi) goto L_8b0bc0;"),
    0x8B5008: ("mov esi, dword ptr [esp + 0x18]", "esi = rt_training_players_data(R32(esp + 0x18u));"),
    0x8B5011: ("mov byte ptr [esp + 0x13], 0", "W32(esp + 0x10u, 0u);"),
    0x8B501B: ("push 0x32", "t0 = rt_training_players_count(R32(esp + 0x24u)); esp -= 4; W32(esp, t0);"),
    0x8B5035: ("mov ebx, 0x32", "ebx = rt_training_players_count(R32(esp + 0x1cu)); if (!ebx) goto L_8b507b;"),
    0x8B5071: ("inc byte ptr [esp + 0x13]", "W32(esp + 0x10u, R32(esp + 0x10u) + 1u);"),
    0x8B507B: ("mov al, byte ptr [esp + 0x13]", "eax = R32(esp + 0x10u);"),
    0x8B5DA0: ("movsx ecx, al", "ecx = eax;"),
}

# General squad view: retain the original renderer, text, status, position,
# selection buttons and scrolling. Nick's to1280x800 patch changes the same
# two group-count sites (file offsets 0x59a3b and 0x5c018). Each player uses
# four cells; extend the original two groups to three without skipping data.
# The original weights occupy only eight bytes before the LLIST, so a third
# group MUST use separate storage rather than overwrite the list head.
INSNS[0x459A22] = ("lea edx, [esp + 0xb4]",
    "edx = rt_squad_three_weights(esp + 0xb4u);")
INSNS[0x459A3A] = ("push 8",
    "t0 = rt_squad_three_enabled() ? 12u : 8u; esp -= 4; W32(esp, t0);")
INSNS[0x45C019] = ("jle 0x45cae7",
    "if (rt_squad_three_enabled() ? (int32_t)ebx <= 8 : cc_le(F)) goto L_45cae7;")
