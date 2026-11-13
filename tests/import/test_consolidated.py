"""Targeted compact migration, subsequent imports and obsolete-file safety."""
import csv,hashlib,importlib.util,os,struct,subprocess,tempfile,zipfile,zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('fixtures',ROOT/'tests/import/test_import.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
with tempfile.TemporaryDirectory(prefix='gold-consolidate-') as temporary:
 w=Path(temporary);data=w/'data';data.mkdir();fixtures=[m.fixture(),m.fixture(ca=120),m.fixture(),m.fixture(born=1979)]
 struct.pack_into('<h',fixtures[1]['staff.dat'],227,160)
 fixtures[2]['first_names.dat']=b'Gamma'.ljust(51,b'\0')+fixtures[2]['first_names.dat'][51:]
 struct.pack_into('<i',fixtures[3]['staff.dat'],110+97,-1)
 archives=[];rows=[]
 for i,files in enumerate(fixtures):
  path=w/f'{i}.zip';archives.append(path)
  with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
   for name,content in files.items():z.writestr('Data/'+name,content)
  rows.append('{"March 2008","n/a",2008,SEASONS_ROLE_SEASON,%d,%d,"%s","%s"}'%(len(files['club.dat']),len(files['staff.dat']),hashlib.sha256(files['club.dat']).hexdigest(),hashlib.sha256(files['staff.dat']).hexdigest()))
 meta=w/'metadata.c';meta.write_text('#include "seasons_db.h"\n#include "season_dates.h"\nconst SeasonKnownDb seasons_known_dbs[]={'+','.join(rows)+'};const int seasons_known_count=4;const SeasonDateShifts season_date_shifts[]={{.name="March 2008"}};const int season_date_shifts_count=1;')
 binary=w/'driver';subprocess.run([os.getenv('CC','cc'),'-std=gnu11','-O2','-I'+str(ROOT/'src/recomp_rt'),'-I'+str(ROOT/'src/recomp_rt/win'),*[str(ROOT/p) for p in ['tests/import/import_driver.c','src/recomp_rt/win/player_import.c','src/recomp_rt/win/seasons_zip.c','src/recomp_rt/host/posix.c']],str(meta),'-o',str(binary)],check=True)
 env={**os.environ,'RECOMP_PLAYER_IMPORT_DIR':str(data)}
 def run(*args,success=True):
  r=subprocess.run([str(binary),*map(str,args)],env=env,capture_output=True,text=True);assert (r.returncode==0)==success,(r.stdout,r.stderr);return r
 def snapshot():
  token=(data/'current').read_text().strip();cat=data/f'catalog-{token}.dat';raw=cat.read_bytes();n,ns=struct.unpack_from('<II',raw,12);ni=struct.unpack_from('<I',raw,28)[0];assert zlib.crc32(raw[32:])==struct.unpack_from('<I',raw,24)[0]
  people=[raw[32+ns*32+i*448:32+ns*32+(i+1)*448] for i in range(n)];pack=(data/f'players-{token}.bin').read_bytes();assert zlib.crc32(pack[24:])==struct.unpack_from('<I',pack,20)[0]
  return token,cat,raw,people,pack,ni,ns
 run(archives[0]);token,cat,raw,people,before,ni,ns=snapshot();assert len(people)==2 and ni==0
 alpha=next(p for p in people if p[32:84].split(b'\0')[0]==b'Alpha');beta=next(p for p in people if p[32:84].split(b'\0')[0]==b'Beta')
 def issue(p,sid,state):
  r=bytearray(1696);r[:32]=hashlib.sha256(str(sid).encode()).digest();r[32:64]=raw[32:64];r[64:69]=b'Data/';struct.pack_into('<I',r,324,sid);struct.pack_into('<II',r,376,state,1);r[800:1248]=p;r[1248:1696]=p;return r
 legacy=[issue(alpha,i,3) for i in range(5000)];manual=issue(beta,6000,1);struct.pack_into('<H',manual,800+188,1999);legacy.append(manual)
 deleted=bytearray(alpha);deleted[32:84]=b'Gamma'.ljust(52,b'\0');deleted[:32]=hashlib.sha256(b'historical-player-v1\0gamma|example').digest();legacy.append(issue(deleted,6001,4))
 h=bytearray(raw[:32]);body=raw[32:]+b''.join(legacy);struct.pack_into('<I',h,28,len(legacy));struct.pack_into('<I',h,24,zlib.crc32(body));cat.write_bytes(h+body);old_size=cat.stat().st_size
 run('--consolidate');_,cat,raw,people,after,ni,ns=snapshot();assert after==before and ni==2 and cat.stat().st_size<old_size/100
 print('Legacy conversion:',old_size,'->',cat.stat().st_size,'bytes; identical player pack')
 run(archives[1]);_,_,_,people,_,ni,_=snapshot();p=next(p for p in people if p[32:84].split(b'\0')[0]==b'Alpha');assert struct.unpack_from('<hh',p,357)==(120,200) and p[352+0x1b]==9,(struct.unpack_from('<hh',p,357),p[352+0x1b]);assert len(people)==2 and ni==2
 run(archives[2]);assert len(snapshot()[3])==2 # persistent Gamma deletion
 run(archives[3]);assert len(snapshot()[3])==2 # 1979 and non-player never added
 run('--consolidate');assert not (data/'database.csv').exists();assert len(list(csv.DictReader((data/'correzioni.csv').open(encoding='utf-8-sig'),delimiter=';')))==0
 # Controlled old generations and large generated CSV are deleted; real inputs
 # and corrections remain. Current corruption must prevent all cleanup.
 obsolete=data/'catalog-0000000000000001.dat';obsolete.write_bytes(b'obsolete')
 (data/'database.csv').write_text('obsolete complete export');run('--prune');assert not obsolete.exists() and not (data/'database.csv').exists() and archives[0].exists()
 token,cat,raw,*_=snapshot();obsolete.write_bytes(b'keep on error');broken=bytearray(raw);broken[-1]^=1;cat.write_bytes(broken);run('--prune',success=False);assert obsolete.exists();cat.write_bytes(raw)
 print('PASS compact baseline CA/PA/whole profile, corrections/deletions, cutoff, non-players, error-only CSV and guarded obsolete cleanup')
