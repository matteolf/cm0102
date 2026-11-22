#!/usr/bin/env python3
"""Build-time compatibility audit; never treats source IDs as native IDs."""
from pathlib import Path
import re,sys,struct,zipfile,collections,json
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'recomp'))
from pe import Image
repo=Path(__file__).resolve().parents[2];
import argparse
p=argparse.ArgumentParser(description='Audit historical source names against the original native engine keys; does not alter databases.');p.add_argument('--exe',required=True,type=Path);p.add_argument('--output',required=True,type=Path);p.add_argument('--databases',type=Path,default=repo/'packaging/historical-databases');args=p.parse_args();im=Image(str(args.exe));src=(repo/'src/cm3/key_ids_table.c').read_text()
globals=[tuple(int(a,0) for a in row) for row in re.findall(r'\{(0x[0-9a-f]+), (-?\d+), (\d), (\d)\}',src.split('const key_id_entry_t')[0])]
chains={}
for name,body in re.findall(r'const key_id_entry_t g_key_(\w+)_chain\[\] = \{(.*?)\};',src,re.S):
 chains[name]=[(im.read(int(a,0),160).split(b'\0')[0],int(b),int(c),int(d)) for a,b,c,d in re.findall(r'\{(0x[0-9a-f]+), (-?\d+), (-?\d+), (\d+)\}',body)]
files={'colour':['colour.dat'],'nation':['nation.dat'],'club_comp':['club_comp.dat','nation_comp.dat'],'continent':['continent.dat'],'staff_comp':['staff_comp.dat'],'club':['club.dat']}
reports={}
for zpath in sorted(args.databases.glob('*.zip')):
 if zpath.name.startswith('legends'):continue
 with zipfile.ZipFile(zpath) as z: data={Path(n).name.lower():z.read(n) for n in z.namelist() if not n.endswith('/')}
 index=data['index.dat'];tables={}
 for a in range(8,1482,67):
  fn=index[a:a+51].split(b'\0')[0].decode().lower();n,off=struct.unpack_from('<ii',index,a+55);tables[fn]=(n,off)
 seen=set();missing=[]
 for kind,entries in chains.items():
  names=set()
  for fn in files[kind]:
   if fn not in tables:continue
   n,off=tables[fn];b=data[fn];size=(len(b)-off)//n if n else 0
   # Dedicated files contain their single record table.
   for a in range(off,off+n*size,size or 1):names.add(b[a+4:a+55].split(b'\0')[0].lower())
  for name,s1,s2,c in entries:
   if name.lower() in names:seen.update(s for s in (s1,s2) if s>=0)
  for name,s1,s2,c in entries:
   for s in (s1,s2):
    if s>=0 and globals[s][3] and s not in seen:missing.append(dict(kind=kind,name=name.decode('cp1252'),slot=s,address=hex(globals[s][0])))
  missing=list({(r['kind'],r['slot']):r for r in missing}.values())
 reports[zpath.name]=missing;print(zpath.name,len(missing),missing[:14],flush=True)
args.output.write_text(json.dumps(reports,ensure_ascii=False,indent=2))
