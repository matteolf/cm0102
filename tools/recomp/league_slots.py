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

# Group the native sort order only on Select Leagues, then add a label row
# immediately before the first nation of each continent.
INSNS[0x81D719] = ("mov dword ptr [esp + 0x14], edx",
                  "{ extern void rt_setup_group_leagues(uint32_t); "
                  "rt_setup_group_leagues(edx); W32(esp + 0x14u, edx); }")
INSNS[0x81D76D] = ("cmp dword ptr [0xdd7118], ebx",
                  "{ extern uint32_t rt_setup_continent_heading(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t); "
                  "SYNC(); t3 = rt_setup_continent_heading(edx, ecx, ebp, esi, edi); LOAD(); RT_AFTER_CALL(); "
                  "edi = t3; t0 = R32(0xdd7118u); t1 = ebx; t2 = t0 - t1; SETF(K_SUB | SZ4,t0,t1,t2,0); }")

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
