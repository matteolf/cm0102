"""Checked coach admission/membership mutations for the original 3.9.68.

The original still owns dates, jobs, contracts and player/coach role changes.
Only confirmed club coach storage is redirected. Five-element scratch arrays
and the six-record training assignment format must not be widened blindly.
"""
INSNS = {}


def pointer(address, dest, club, grow=0):
    INSNS[address] = (f"lea {dest}, [{club} + 0x19f]",
                      f"{dest} = rt_club_coach_data({club}, {grow}u);")


def bound(address, index, club):
    INSNS[address] = (f"cmp {index}, 5",
                      f"t0 = {index}; t1 = rt_club_coach_capacity({club}); "
                      "t2 = t0 - t1; SETF(K_SUB | SZ4, t0, t1, t2, 0);")


# database_generate_extra_non_playing_staff 0x527240 checks whether each
# employed coach belongs to their club. The five-slot cache can omit coaches
# in the extended list. Keep the error for a failed membership check.
INSNS[0x527288] = (
    "add edx, 0x19f",
    "t0 = edx; edx = rt_club_coach_data(edx, 0u); "
    "SETF(K_ADD | SZ4, t0, 0x19fu, t0 + 0x19fu, 0);",
)
for address in (0x527296, 0x52729B):
    bound(address, "ecx", "R32(esi + 0x39u)")


# can_add_staff 0x53b9a0. Unlike a read-only membership query, this predicate
# asks whether another coach can join, so reserve an empty vector entry.
pointer(0x53BAA9, "edx", "eax", 1)
pointer(0x53BBF1, "esi", "eax", 1)
for address in (0x53BABD, 0x53BACD, 0x53BC05, 0x53BC15):
    bound(address, "ecx", "R32(esp + 0x20cu)")

# database_join_club 0x53bd10: pure coach and player/coach paths.
for address in (0x53BF33, 0x53C0C7):
    pointer(address, "ecx", "esi", 1)
for address in (0x53BF42, 0x53BF52, 0x53C0D6, 0x53C0E6):
    bound(address, "eax", "esi")
for address in (0x53BF5B, 0x53C0EF):
    INSNS[address] = ("mov dword ptr [esi + eax*4 + 0x19f], edi",
                      "rt_club_coach_write(esi, eax, edi);")

# database_leave_club 0x53c190. Keep its player/coach player removal as well.
for address in (0x53C36B, 0x53C4A5):
    pointer(address, "ecx", "esi")
for address in (0x53C379, 0x53C38B, 0x53C4B3, 0x53C4C5):
    bound(address, "eax", "esi")
for address in (0x53C394, 0x53C4CE):
    INSNS[address] = ("mov dword ptr [esi + eax*4 + 0x19f], ebx",
                      "rt_club_coach_write(esi, eax, ebx);")

# transfer_manager_check_squad_limits 0x8cd450: bypass only coach capacity
# for real clubs, reloading esi at the original no-coach-offers exit. Physio,
# scout and assistant checks following 0x8cda86 are preserved.
INSNS[0x8CDA2F] = (
    "test dl, dl",
    "if (!rt_club_roster_limit(ebx, 51u)) goto L_8cda82; "
    "t0 = edx & 0xffu; SETF(K_RES | SZ1, 0, 0, t0, 0);",
)
# AI offer evaluation 0x84a020, coach-capacity block only. Preserve preferred
# staff sizes elsewhere; removing capacity must not trigger endless AI hiring.
INSNS[0x84A200] = (
    "xor al, al",
    "if (!rt_club_roster_limit(ebx, 51u)) goto L_84a28e; "
    "eax &= 0xffffff00u; SETF(K_RES | SZ1, 0, 0, 0, 0);",
)

# Contract wage totals 0x598370. The accumulator and loop counter are 32-bit;
# unlike the training scratch arrays this loop can safely visit all coaches.
pointer(0x59844C, "edi", "ebp")
INSNS[0x598452] = ("mov ebx, 5", "ebx = rt_club_coach_capacity(ebp);")

# Direct detachment 0x7aaeb0 clears coaching membership before clearing +39.
# Preserve the surrounding training refresh and all subsequent unlinking.
for address in (0x7AAF9C, 0x7AAFE8):
    INSNS[address] = ("xor ecx, ecx",
                      "rt_club_coach_remove(R32(esi + 0x39u), esi); goto L_7ab086;")

# remove_staff_from_club 0x690890: the dual-role branch changes job to player
# before reaching these loops. The suffix still runs that original role change.
for address, target in ((0x69094E, 0x690AB2), (0x69096A, 0x690981),
                        (0x690A4D, 0x690AB2), (0x690A66, 0x690AAF)):
    INSNS[address] = ("lea eax, [edi + 0x19f]",
                      f"rt_club_coach_remove(edi, esi); goto L_{target:x};")

# Scalar searches for another eligible coach, with 32-bit loop counters and
# no output array (0x870700, 0x888260, 0x889c30).
for address, dest in ((0x87409D, "eax"), (0x8889AF, "ecx"), (0x88A36C, "ecx")):
    pointer(address, dest, "esi")
for address, index in ((0x8740A3, "ecx"), (0x8889B5, "edx"), (0x88A372, "edx")):
    bound(address, index, "esi")

# Club Staff screen 0x460590: replace its single 21-entry query and every
# subsequent pointer to that scratch array, retaining the original sort and
# row rendering. Counters ebx/edi are full-width; cap the signed-word renderer
# explicitly rather than overflowing it. Other uses of 0x544c70 stay bounded.
INSNS[0x4616FA] = (
    "call 0x544c70",
    "SYNC(); t0 = rt_club_staff_screen_build(ebp); LOAD(); RT_AFTER_CALL(); eax = t0;",
)
INSNS[0x4616FF] = ("movsx ebx, al", "ebx = eax;")
for address, dest, offset in ((0x461728, "eax", "0x17c"),
                              (0x46173A, "ecx", "0x17c"),
                              (0x461755, "edx", "0x174")):
    INSNS[address] = (f"lea {dest}, [esp + {offset}]",
                      f"{dest} = rt_club_staff_screen_data();")
