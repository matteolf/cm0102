"""Checked scout vectors. Bounded seven-entry caller scratch arrays stay unchanged.

Only the manager's search accessor and its daily/match loop bounds expand;
SearchEditSession keeps its native ten inline records and edits extra scouts
through one borrowed slot. The native archive count includes appended searches.
"""
INSNS={}
def pointer(a,d,c,grow=0):
    INSNS[a]=(f"lea {d}, [{c} + 0x1b3]",f"{d} = rt_club_scout_data({c}, {grow}u);")
def bound(a,i,c,admission=False):
    fn='rt_club_scout_admission_capacity' if admission else 'rt_club_scout_capacity'
    INSNS[a]=(f"cmp {i}, 7",f"t0 = {i}; t1 = {fn}({c}); t2 = t0 - t1; SETF(K_SUB | SZ4, t0, t1, t2, 0);")
pointer(0x53bae3,'edx','eax',1)
for a in (0x53baf7,0x53bb07):bound(a,'ecx','R32(esp + 0x20cu)',True)
pointer(0x53bf69,'ecx','esi',1)
for a in (0x53bf78,0x53bf88):bound(a,'eax','esi',True)
INSNS[0x53bf91]=('mov dword ptr [esi + eax*4 + 0x1b3], edi','rt_club_scout_write(esi, eax, edi);')
pointer(0x53c3a2,'ecx','esi')
for a in (0x53c3b0,0x53c3c2):bound(a,'eax','esi')
INSNS[0x53c3cb]=('mov dword ptr [esi + eax*4 + 0x1b3], ebx','rt_club_scout_write(esi, eax, ebx);')
INSNS[0x7ab00e]=('xor ecx, ecx','rt_club_scout_remove(R32(esi + 0x39u), esi); goto L_7ab032;')
for a,target in ((0x690989,0x6909a0),(0x690a7f,0x690a96)):
    INSNS[a]=('lea eax, [edi + 0x1b3]',f'rt_club_scout_remove(edi, esi); goto L_{target:x};')
pointer(0x59848b,'edi','ebp')
INSNS[0x598491]=('mov ebx, 7','ebx = rt_club_scout_capacity(ebp);')
INSNS[0x84a229]=('mov ecx, dword ptr [ebx + edx*4 + 0x1b3]','ecx = R32(rt_club_scout_data(ebx, 1u) + edx*4u);')
for a in (0x84a236,0x84a23a):
    INSNS[a]=('cmp al, 7','t0 = eax & 0xffu; t1 = rt_club_scout_admission_capacity(ebx); t2 = t0 - t1; SETF(K_SUB | SZ1, t0, t1, t2, 0);')
INSNS[0x8cdad8]=('test dl, dl','if (rt_club_scout_admission_capacity(ebx)>7u) goto L_8cdb22; t0 = edx & 0xffu; SETF(K_RES | SZ1, 0, 0, t0, 0);')
# The only unbounded manager traversal is through get_search (not its editor).
INSNS[0x7f8bc4]=('cmp edi, 0xa','t0 = edi; t1 = rt_scout_list_count(ebp); t2 = t0 - t1; SETF(K_SUB | SZ4, t0, t1, t2, 0);')
# Match searches use a heap visitation array, which must grow with the loop.
INSNS[0x7f8c6a]=('push 0xa','t0 = rt_scout_list_count(edi); esp -= 4; W32(esp, t0);')
INSNS[0x7f8c7a]=('push 0xa','t0 = rt_scout_list_count(edi); esp -= 4; W32(esp, t0);')
INSNS[0x7f8cfc]=('cmp bl, 0xa','t0 = ebx & 0xffu; t1 = rt_scout_list_count(edi); t2 = t0 - t1; SETF(K_SUB | SZ1, t0, t1, t2, 0);')

INSNS[0x7ae64e]=('cmp al, 9','t0 = eax & 0xffu; t1 = 126; t2 = t0 - t1; SETF(K_SUB | SZ1, t0, t1, t2, 0);')
