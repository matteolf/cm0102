"""Checked dynamic squad accesses in join/leave/membership and transfer admission.

The game still owns every side effect of the join and leave functions. Only its
player-slot address, bound and writes move to the runtime vector. National-team
helpers retain the original 50-slot storage. All sites are from the original
3.9.68, inspected at the addresses below.
"""

INSNS = {}


def pointer(address, dest, club, grow=0):
    INSNS[address] = (
        f"lea {dest}, [{club} + 0xd7]",
        f"{dest} = rt_club_roster_data({club}, {grow}u);",
    )


def bound(address, index, club):
    INSNS[address] = (
        f"cmp {index}, 0x32",
        f"t0 = {index}; t1 = rt_club_roster_capacity({club}); "
        "t2 = t0 - t1; SETF(K_SUB | SZ4, t0, t1, t2, 0);",
    )


# can_add_staff 0x53b9a0: each playing job succeeds for an existing member OR
# an empty slot. eax starts as club but becomes the current staff while walking,
# so later bounds must reload the original club argument from the stack.
# Reserve an empty slot here too: a completely full vector is still growable.
for address in (0x53BB4B, 0x53BB8B, 0x53BBC3, 0x53BC20):
    pointer(address, "edx", "eax", 1)
for address in (0x53BB67, 0x53BB9F, 0x53BBD7, 0x53BBE7, 0x53BC34, 0x53BC44):
    bound(address, "ecx", "R32(esp + 0x20cu)")

# database_join_club 0x53bd10: ensure one empty slot before each walk. That
# leaves date handling, job conversion, staff jobs and club links in the original.
for address in (0x53BFCF, 0x53C059, 0x53C08E, 0x53C0F8):
    pointer(address, "ecx", "esi", 1)
for address in (0x53BFDE, 0x53BFEE, 0x53C068, 0x53C09D, 0x53C0AF, 0x53C107, 0x53C119):
    bound(address, "eax", "esi")
INSNS[0x53BFF7] = (
    "mov dword ptr [esi + eax*4 + 0xd7], edi",
    "rt_club_roster_write(esi, eax, edi);",
)

# database_leave_club 0x53c190: role removal and unlinking remain in the
# original; the common zero store also updates the fixed first-50 cache.
for address in (0x53C410, 0x53C444, 0x53C478, 0x53C4D7):
    pointer(address, "ecx", "esi")
for address in (0x53C41E, 0x53C452, 0x53C486, 0x53C498, 0x53C4E5, 0x53C4F7):
    bound(address, "eax", "esi")
INSNS[0x53C500] = (
    "mov dword ptr [esi + eax*4 + 0xd7], ebx",
    "rt_club_roster_write(esi, eax, ebx);",
)

# PLAYER_REGEN::place_player 0x7a6f10: historical intake uses the original
# contract lifecycle. Its independent free-slot walk must grow just like
# database_join_club, otherwise a club at 50 players rejects every new youth.
# Original instructions inspected at 0x7a6f32..0x7a6f73 (3.9.68).
pointer(0x7A6F32, "ecx", "edi", 1)
bound(0x7A6F40, "eax", "edi")
bound(0x7A6F45, "eax", "edi")
INSNS[0x7A6F6A] = (
    "mov dword ptr [edi + eax*4 + 0xd7], esi",
    "rt_club_roster_write(edi, eax, esi);",
)

# Legacy count 0x53c590 deliberately remains a walk of the fixed cache. The
# match picker's callers use its signed-byte answer to index 50-entry temporary
# arrays. Dynamic UI and allocation use the independent full-width helper.

# Hard "squad full" checks, not the AI's preferred squad size or competition
# registration limits. prospective = count + the incoming player. The helper
# returns 0 for real clubs and retains the 50-player check for national sides.
for address, club in ((0x4CF841, "ebx"), (0x8C2409, "edi")):
    INSNS[address] = (
        "cmp edx, 0x32",
        f"t0 = rt_club_roster_limit({club}, edx); "
        "SETF(K_SUB | SZ4, t0, 0, t0, 0);",  # following jle accepts when zero
    )
for address, club in ((0x8BF466, "esi"), (0x7AD6AA, "ebx")):
    INSNS[address] = (
        "cmp al, 0x32",
        f"t0 = rt_club_roster_limit({club}, (uint32_t)((int32_t)(int8_t)eax + 1)); "
        "SETF(K_SUB | SZ4, t0, 1, t0 - 1u, 0);",  # following jge rejects when one
    )

# Pending offers + both related squads can exceed 50 in 0x8cd450. For real
# clubs skip only this player-capacity section; coach/scout/physio limits below
# 0x8cda1e still run. edi is the destination club, read at 0x8cd45a.
INSNS[0x8CD794] = (
    "test bl, bl",
    "if (!rt_club_roster_limit(edi, 51u)) goto L_8cda1e; "
    "t0 = ebx & 0xffu; SETF(K_RES | SZ1, 0, 0, t0, 0);",
)

# Transfer-offer removal 0x8c9390 also clears a player's slot directly. Replace
# its signed-byte search with a full-width search and the synchronised store.
# The following original instruction overwrites eax; ebx's old loop index is
# not read again before it is assigned later in the function.
INSNS[0x8C94C8] = (
    "xor al, al",
    "t0 = rt_club_roster_data(edx, 0u); t1 = rt_club_roster_capacity(edx); "
    "for (t2 = 0; t2 < t1; t2++) { "
    "if (R32(t0 + 4u * t2) == ecx) { rt_club_roster_write(edx, t2, 0u); break; } } "
    "goto L_8c94ec;",
)

# move_player_to_club 0x8c9720 repairs +0x39 when the player belongs to a
# related side. The membership walk must include players past the fixed cache.
pointer(0x8C9EBD, "eax", "edi")
INSNS[0x8C9EC3] = ("mov ecx, 0x32", "ecx = rt_club_roster_capacity(edi);")
