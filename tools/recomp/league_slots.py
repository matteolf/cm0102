"""Checked 3.9.68 limits for the expanded domestic league table."""
import re

INSNS = {}


def comparison(address, register, original, offset=None):
    byte = register in ("al", "cl")
    left = {"al": "(eax & 0xffu)", "cl": "(ecx & 0xffu)"}.get(register, register)
    limit = "rt_league_entry_count()"
    if offset is not None:
        limit = f"rt_league_entries_end() + {offset}u"
    subtract = "(t0 - t1) & 0xffu" if byte else "t0 - t1"
    INSNS[address] = (f"cmp {register}, {original}",
                      f"t0 = {left}; t1 = {limit}; t2 = {subtract}; "
                      f"SETF(K_SUB | SZ{1 if byte else 4}, t0, t1, t2, 0);")


for address, register in {
    0x669357:"al", 0x6693AF:"al", 0x66944C:"al", 0x669498:"cl", 0x6695A8:"al",
    0x66A0CC:"al", 0x81D747:"ecx", 0x81DB7F:"ecx", 0x81EA4B:"ebp",
    0x48DE31:"cl", 0x48DE86:"cl", 0x48DF10:"cl", 0x48DF7A:"cl", 0x5AF60A:"cl",
    0x5D5DFB:"ebx", 0x8224E9:"edi", 0x822575:"esi",
}.items():
    comparison(address, register, "0x23")

for address, register, offset in (
    (0x5D5B75,"esi",21), (0x66916C,"eax",20), (0x669207,"esi",8),
    (0x6692E3,"esi",12), (0x669321,"esi",12), (0x6695E8,"ecx",0),
    (0x669621,"ecx",0), (0x6699F2,"ecx",0), (0x669C1B,"eax",0),
    (0x6B66D7,"ecx",0), (0x6B68F1,"ecx",20), (0x81DD5C,"edx",8),
    (0x81E0EC,"ecx",0), (0x81E449,"ecx",0), (0x81E656,"ecx",0),
    (0x82758D,"ebp",8), (0x8276D1,"edi",8), (0x830550,"eax",0),
    (0x8387B8,"edx",12), (0x92AEA8,"eax",4), (0x92B16C,"eax",0),
):
    comparison(address, register, hex(0xB64738 + offset), offset)

for address, register in ((0x66A2AD, "esi"), (0x66A2DB, "ebx")):
    INSNS[address] = (f"mov {register}, 0x23", f"{register} = rt_league_entry_count();")

INSNS[0x6671EA] = ("mov ecx, 0x276", "{ extern void season_domestic_clear_entries(void); season_domestic_clear_entries(); ecx = rt_league_table_dwords(); }")

# qsort takes the active count. The start-season screen instead constructs
# and destroys all reserved temporary rows, including on the SEH unwind path.
INSNS[0x66A0DB] = ("push 0x23", "esp -= 4; W32(esp, rt_league_entry_count());")
for address in (0x81E8FD, 0x81EAD6, 0x961305):
    INSNS[address] = ("push 0x23", "esp -= 4; W32(esp, rt_league_entry_capacity());")

# Preserve offsets below the array and move the SEH record above its new end.
extra = "rt_league_start_season_frame_extra()"
INSNS[0x81E8DE] = ("mov eax, 0x1d08", f"eax = 0x1d08u + {extra};")
INSNS[0x81E910] = ("mov dword ptr [esp + 0x1d20], ebp", f"W32(esp + 0x1d20u + {extra}, ebp);")
INSNS[0x81EAC6] = ("mov dword ptr [esp + 0x1d10], 0xffffffff", f"W32(esp + 0x1d10u + {extra}, 0xffffffffu);")
INSNS[0x81EAE3] = ("mov ecx, dword ptr [esp + 0x1d08]", f"ecx = R32(esp + 0x1d08u + {extra});")
INSNS[0x81EAF1] = ("add esp, 0x1d14", f"t0 = esp; t1 = 0x1d14u + {extra}; "
                  "t2 = t0 + t1; SETF(K_ADD | SZ4, t0, t1, t2, 0); esp = t2;")
INSNS[0x96130C] = ("lea eax, [ebp - 0x1d08]", f"eax = ebp - 0x1d08u - {extra};")


# Only translated shards that use these helpers need their declarations.
for address, (original, code) in INSNS.items():
    functions = dict.fromkeys(re.findall(r"\b(rt_league_\w+)\(\)", code))
    declarations = " ".join(f"extern uint32_t {name}(void);" for name in functions)
    INSNS[address] = (original, f"{{ {declarations} {code} }}")

# Group the native sort order only on Select Leagues. Count all selected
# nations in the first loop, then draw only the expanded groups in the second.
INSNS[0x81CFBF] = ("push 0x81d010",
                  "{ extern void rt_setup_reset_league_groups(void); "
                  "rt_setup_reset_league_groups(); esp -= 4; W32(esp, 0x81d010u); }")
INSNS[0x81D719] = ("mov dword ptr [esp + 0x14], edx",
                  "{ extern void rt_setup_group_leagues(uint32_t); "
                  "rt_setup_group_leagues(edx); W32(esp + 0x14u, edx); }")
INSNS[0x81D76D] = ("cmp dword ptr [0xdd7118], ebx",
                  "{ extern uint32_t rt_setup_continent_row(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t); "
                  "SYNC(); t3 = rt_setup_continent_row(edx, ecx, ebp, esi, edi); LOAD(); RT_AFTER_CALL(); "
                  "edi = t3 & 0x7fffffffu; if (t3 & 0x80000000u) goto L_81db7e; "
                  "if (!R32(0xdd7118u)) { extern int rt_setup_nation_heading(uint32_t, unsigned, uint32_t, uint32_t, unsigned); "
                  "SYNC(); t3 = rt_setup_nation_heading(edx, ecx, ebp, esi, edi); LOAD(); RT_AFTER_CALL(); "
                  "if (t3) goto L_81da33; } "
                  "t0 = R32(0xdd7118u); t1 = ebx; t2 = t0 - t1; SETF(K_SUB | SZ4,t0,t1,t2,0); }")

INSNS[0x81DB79] = ("mov ecx, dword ptr [esp + 0x14]",
                  "{ extern unsigned rt_setup_division_rows(uint32_t, uint32_t, unsigned); "
                  "if (!R32(0xdd7118u)) { SYNC(); t3 = rt_setup_division_rows(ebp, esi, edi); "
                  "LOAD(); RT_AFTER_CALL(); edi = t3; } ecx = R32(esp + 0x14u); }")

# Preserve the human-club and related-team checks above this point, and the
# native scouting veto at the quick-result path.
INSNS[0x6B6834] = ("mov eax, dword ptr [0xae2364]",
                  "{ extern int rt_playable_match_background(uint32_t); "
                  "if (rt_playable_match_background(esi)) goto L_6b694d; eax = R32(0xae2364u); }")

# Continent buttons use the same native redraw result as a nation selection.
INSNS[0x81DCCA] = ("cmp ax, 0xa",
                  "{ extern int rt_setup_league_action(uint32_t); "
                  "if (rt_setup_league_action(eax)) goto L_81e48d; "
                  "t0 = eax & 0xffffu; t1 = 10; t2 = (t0 - t1) & 0xffffu; SETF(K_SUB | SZ2,t0,t1,t2,0); }")

# The same constructor is used on a new game and when reading the league's
# temporary save file. The original Korean object keeps its original sizes.
INSNS[0x66BBAB] = ("push 0x24e", "{ extern unsigned rt_domestic_club_count(uint32_t, unsigned); "
                  "esp -= 4; W32(esp, 0x3bu * rt_domestic_club_count(esi, 10u)); }")
INSNS[0x66BCF1] = ("mov word ptr [esi + 0x3c], cx", "{ extern unsigned rt_domestic_meetings(uint32_t); "
                  "W16(esi + 0x3cu, rt_domestic_meetings(esi)); }")

# Register eligible additional competitions only after the original table exists.
INSNS[0x669138] = ("ret", "{ extern void rt_register_oceania_leagues(void); "
                  "SYNC(); rt_register_oceania_leagues(); LOAD(); RT_AFTER_CALL(); "
                  "esp += 4; SYNC(); return; }")

# The sort order, league indexes and fixture buckets are unsigned bytes.
# Keep 0xff as the explicit no-index value where the original accepts it.
for address, dest, source in (
    (0x669346, "ecx", "al"), (0x66939A, "ecx", "al"),
    (0x669436, "ecx", "al"), (0x669487, "eax", "cl"),
    (0x669584, "ecx", "al"), (0x66A127, "eax", "bl"), (0x66A12A, "ecx", "dl"),
    (0x44795E, "eax", "al"), (0x45531D, "eax", "al"), (0x45F485, "eax", "al"),
    (0x49D112, "eax", "al"), (0x519959, "eax", "al"), (0x519C64, "eax", "al"),
    (0x59CEC6, "eax", "al"), (0x66967B, "eax", "al"), (0x6697F9, "eax", "al"),
    (0x66997A, "eax", "al"), (0x68489B, "eax", "al"), (0x77DF38, "eax", "al"),
    (0x7C1407, "eax", "al"), (0x7D44C2, "eax", "al"), (0x7D7CD0, "eax", "al"),
    (0x75F679, "ecx", "al"), (0x842A0A, "eax", "al"), (0x861E64, "eax", "al"), (0x8D3023, "ecx", "al"),
    (0x48DE10, "eax", "cl"), (0x48DE4B, "eax", "cl"),
    (0x48DE65, "eax", "cl"), (0x48DE91, "eax", "cl"),
    (0x48DEEF, "eax", "cl"), (0x48DF29, "eax", "cl"),
    (0x48DF59, "eax", "cl"), (0x48DF83, "eax", "cl"),
    (0x5AF5E9, "eax", "cl"), (0x5AF613, "eax", "cl"),
    (0x5A9EA8, "eax", "cl"), (0x5A9FD4, "dx", "cl"), (0x5AA5BC, "dx", "al"),
    (0x5AB0F4, "ecx", "bl"), (0x5AB1D2, "esi", "dl"), (0x5AB2E8, "ecx", "al"),
    (0x5ABCE8, "ecx", "al"), (0x5AC251, "edx", "al"), (0x5AC528, "ecx", "al"),
    (0x5AC858, "ecx", "al"), (0x6B6933, "eax", "al"),
    (0x904801, "eax", "al"), (0x904AEF, "eax", "al"),
):
    value = f"e{source[0]}x & 0xffu"
    register = f"e{dest}" if len(dest) == 2 else dest
    if len(dest) == 2:
        value = f"({register} & 0xffff0000u) | ({value})"
    INSNS[address] = (f"movsx {dest}, {source}", f"{register} = {value};")

# The native UEFA Cup reserves domestic cup places. Regional leagues have no
# cup record, so use the original next-unqualified-club paths for these slots.
for address, fallback in ((0x904804, 0x904AB7), (0x904AF2, 0x904B28)):
    INSNS[address] = ("add esp, 4",
                      "t0 = esp; t2 = t0 + 4u; SETF(K_ADD | SZ4, t0, 4u, t2, 0); esp = t2; "
                      f"if (eax >= 35u) goto L_{fallback:x};")

# These callers use key_nation_index_of_nation to look up competition
# records. Keep the original -1 value for the no-league case.
for address in (0x412BB6, 0x5797C7, 0x5A981B, 0x5C6CDC, 0x5DFEF0, 0x63C0F7,
                0x66E5CE, 0x7935DF, 0x7943B5, 0x79DC6B, 0x79F437, 0x7CD73B,
                0x7F5F1B, 0x904941, 0x906F1B, 0x90EFE2):
    INSNS[address] = ("movsx eax, al", "eax &= 0xffu; if (eax == 0xffu) eax = UINT32_MAX;")

for address, dest, source in (
    (0x66A2E0, "eax", "edi + ebp"), (0x66A2F2, "eax", "edi"),
    (0x6AF533, "eax", "edx + eax"), (0x6B0DF4, "eax", "ecx + edx"),
    (0x76522B, "eax", "eax + esi"), (0x809586, "eax", "edi"),
    (0x814986, "eax", "eax"), (0x815B87, "eax", "edx"),
    (0x81D725, "eax", "ecx + edx"), (0x81D757, "eax", "ecx + edx"),
    (0x81D9C9, "eax", "ecx + edx"), (0x81DA3B, "eax", "ecx + edx"),
    (0x81E994, "eax", "eax + ebp"), (0x822470, "eax", "edi + ecx"),
    (0x82250C, "eax", "esi + edi"), (0x8F5645, "eax", "ebx + edx"),
    (0x5ABFBF, "edx", "esp + 0x228"),
    (0x40E7BE, "di", "0xb64738"), (0x5A9EB9, "ecx", "0xb64738"),
    (0x5A9ECC, "edx", "0xb64738"), (0x5AA234, "dx", "0xb64738"),
    (0x5AA43D, "si", "0xb64738"), (0x6B3FD2, "ecx", "0xb64738"),
):
    value = f"R8({source})"
    register = f"e{dest}" if len(dest) == 2 else dest
    if len(dest) == 2:
        value = f"({register} & 0xffff0000u) | {value}"
    INSNS[address] = (f"movsx {dest}, byte ptr [{source}]", f"{register} = {value};")

for address, target in (
    (0x669359, 0x669346), (0x6693B1, 0x66939A), (0x66944E, 0x669432),
    (0x66949B, 0x669487), (0x6695AA, 0x669584), (0x66A0CE, 0x66A0C7),
    (0x48DE34, 0x48DE10), (0x48DE89, 0x48DE65), (0x48DF13, 0x48DEEF),
    (0x48DF7D, 0x48DF59), (0x5AF60D, 0x5AF5E9), (0x5AB173, 0x5AB0F0),
    (0x5FE8BA, 0x5FE80C), (0x7E6B3E, 0x7E6AB2),
):
    INSNS[address] = (f"jl {target:#x}", f"if (cc_b(F)) goto L_{target:x};")

for address, target in (
    (0x5A9F09, 0x5A9FE5), (0x5AA186, 0x5AA24E), (0x5AA39A, 0x5AA45E),
    (0x5AA4E5, 0x5AA5CD), (0x5AB0D1, 0x5AB179), (0x5FE806, 0x5FE8C0),
    (0x6B3CB0, 0x6B3FE8), (0x7E6AAA, 0x7E6B46), (0x6B6931, 0x6B694D),
    (0x5AD098, 0x5AD0A1), (0x5AD9B4, 0x5AD9BD),
):
    INSNS[address] = (f"jle {target:#x}", f"if (cc_e(F)) goto L_{target:x};")

INSNS[0x5AC180] = ("jle 0x5ac268", "if (cc_b(F) || cc_e(F)) goto L_5ac268;")

# The club lookup returns 0xff on failure.
INSNS[0x59B4E5] = ("jge 0x59b558", "if ((eax & 0xffu) != 0xffu) goto L_59b558;")
