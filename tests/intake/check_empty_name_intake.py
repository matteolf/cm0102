"""Native ID resolution plus real intake: common-name ID zero is not identity.
Usage: python check_empty_name_intake.py <generated-dir> <output-dir>
"""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[2];gen,out=map(Path,sys.argv[1:]);out.mkdir(parents=True,exist_ok=True)
s=(gen/'fn_014.c').read_text();a=s.index('    /* 532718:');b=s.index('    /* 53277b:',a)
chunk=s[a:b]
if chunk.rstrip().endswith('L_53277b:'):chunk=chunk[:chunk.rfind('L_53277b:')]
code='#define main existing_test_main\n#include "'+str(root/'tests/intake/test_runtime.c')+'"\n#undef main\n'
code+='''static void native_names(unsigned row){
 uint8_t *const M=g_mem;uint32_t eax=0,ecx=0,edx=0,ebx=0,esp=0x80000,ebp=0,esi=row*110u,edi=0;
 uint32_t ad=0,t0=0,t1=0,t2=0,t3=0;uint64_t q0=0;Flags F={K_RAW|SZ4,0,0,2,0};
'''+chunk+'''L_53277b:;}
int main(void){
 g_mem=calloc(1,0x2000000);assert(g_mem);setup();
 for(unsigned i=1;i<24;i++){
  uint32_t at=STAFF_BASE+i*110;wr32(g_mem,at+4,UINT32_MAX);wr32(g_mem,at+8,UINT32_MAX);wr32(g_mem,at+12,0);
  native_names(i);assert(!rd32(g_mem,at+4)&&!rd32(g_mem,at+8)&&rd32(g_mem,at+12)==0x1702000);
 }
 char path[]="/tmp/native-empty-intake-XXXXXX";int fd=mkstemp(path);assert(fd>=0);
 uint8_t r[432],h[24]={0};record(r,1,"Francesco","Camarda",2008,69,"AC Milan");
 memcpy(h,"BOSINPK1",8);wr32(h,8,1);wr32(h,12,1);wr32(h,16,432);wr32(h,20,crc(r,432));
 FILE *f=fdopen(fd,"wb");assert(f);assert(fwrite(h,1,24,f)==24&&fwrite(r,1,432,f)==432);fclose(f);setenv("RECOMP_INTAKE_PACK",path,1);
 date(2020,182);historical_intake_new_game();assert(placed==1&&intake_ledger_count()==1);
 uint8_t key[32]={1};uint32_t id;assert(intake_ledger_find(key,&id)&&id==1);
 unlink(path);free(g_mem);puts("PASS original name-ID instructions resolve empty common name and real intake admits the player");
}
'''
c=out/'native_empty_intake.c';c.write_text(code);exe=out/'native_empty_intake'
sources=['historical_intake.c','historical_capacity.c','historical_attributes.c','intake_ledger.c','club_teams.c','intake_preference_sort.c']
subprocess.run(['cc','-std=c11','-I'+str(root/'src/recomp_rt'),'-I'+str(root/'src/recomp_rt/win'),str(c),*[str(root/'src/recomp_rt/win'/p) for p in sources],'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
