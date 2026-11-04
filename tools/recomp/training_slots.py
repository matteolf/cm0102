"""Training editor player rows and counts, original 3.9.68 checked sites.

Original 0x8b3410 / 0x8b0b40 / 0x8b0dc0 / 0x8b5000 were read before
redirecting their embedded 50-row table. Schedule data at +0xfa stays intact.
"""
INSNS = {
    0x8B0B9D: ("mov edi, 0x32", "edi = rt_training_players_count(ebx);"),
    0x8B0BA2: ("mov esi, ebx", "esi = rt_training_players_data(ebx);"),
    0x8B5008: ("mov esi, dword ptr [esp + 0x18]", "esi = rt_training_players_data(R32(esp + 0x18u));"),
    0x8B5011: ("mov byte ptr [esp + 0x13], 0", "W32(esp + 0x10u, 0u);"),
    0x8B501B: ("push 0x32", "t0 = rt_training_players_count(R32(esp + 0x24u)); esp -= 4; W32(esp, t0);"),
    0x8B5035: ("mov ebx, 0x32", "ebx = rt_training_players_count(R32(esp + 0x1cu));"),
    0x8B5071: ("inc byte ptr [esp + 0x13]", "W32(esp + 0x10u, R32(esp + 0x10u) + 1u);"),
    0x8B507B: ("mov al, byte ptr [esp + 0x13]", "eax = R32(esp + 0x10u);"),
    0x8B5DA0: ("movsx ecx, al", "ecx = eax;"),
}

# Squad screen: after the original sorted/filtered list query, replace only
# the table rendering. Keep the original header controls and list teardown.
INSNS[0x4599EE] = (
    "mov al, byte ptr [esp + 0x5c]",
    "if (rt_squad_three_enabled()) { esp += 0x38u; SYNC(); "
    "t0 = rt_squad_three_build(esp + 0xacu, (int)R32(esp + 0x3b4u), (int)R32(esp + 0x3b8u)); "
    "LOAD(); RT_AFTER_CALL(); ebp = t0; goto L_45cafb; } "
    "eax = (eax & 0xffffff00u) | R8(esp + 0x5cu);",
)
