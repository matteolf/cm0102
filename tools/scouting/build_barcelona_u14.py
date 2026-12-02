#!/usr/bin/env python3
"""Build the reviewed, add-only Barcelona scouting bundle. Values are estimates."""
import datetime as dt,hashlib,json,struct,unicodedata,zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def norm(s):return ''.join(c for c in unicodedata.normalize('NFKD',s.casefold()) if c.isalnum() and not unicodedata.combining(c))
FIELDS='Acceleration Aggression Agility Anticipation Balance Bravery Consistency Corners Crossing Decisions Dirtiness Dribbling Finishing Flair FreeKicks Handling Heading ImportantMatches InjuryProneness Jumping Leadership LeftFoot LongShots Marking Movement NaturalFitness OneOnOnes Pace Passing Penalties Positioning Reflexes RightFoot Stamina Strength Tackling Teamwork Technique ThrowIns Versatility Vision WorkRate'.split()
ROLES={'DC':(17,25),'MC':(19,25),'AMR':(20,23),'SC':(21,25)}
def build():
 data=json.loads((ROOT/'packaging/scouting/barcelona-u14-2026.json').read_text());rows=[]
 for p in data['players']:
  r=bytearray(432);r[32:32+len(p['first'].encode('cp1252'))]=p['first'].encode('cp1252');r[84:84+len(p['last'].encode('cp1252'))]=p['last'].encode('cp1252')
  for off,s in [(196,'F.C. Barcelona'),(248,'Spain'),(300,'Spain')]:r[off:off+len(s)]=s.encode()
  if p.get('birth_date'):born=dt.date.fromisoformat(p['birth_date'])
  else:
   seed=hashlib.sha256(('provisional-birthday-v1|'+p['first']+'|'+p['last']).encode()).digest()
   born=dt.date(p['birth_year'],1,1)+dt.timedelta(days=int.from_bytes(seed[:4],'little')%365)
  day=(born-dt.date(born.year,1,1)).days
  struct.pack_into('<HHI',r,188,born.year,day,int(not p.get('birth_date')))
  r[:32]=hashlib.sha256(b'historical-player-v1\0'+(norm(p['first'])+'|'+norm(p['last'])).encode()).digest()
  a=bytearray(70);sc=p.get('scout');ca=round(sc['overall']*200/99) if sc else 50;pa=round(sc['potential']*200/99) if sc else -1
  struct.pack_into('<hh',a,5,ca,pa);line,side=ROLES[p['role']];a[line]=a[side]=20
  if sc:
   # Aggregates become estimated CM skills, not measured individual attributes.
   groups={'technical':['Crossing','Dribbling','Finishing','FreeKicks','Passing','Technique'], 'mental':['Anticipation','Decisions','Movement','Positioning','Teamwork','Vision','WorkRate'], 'physical':['Acceleration','Agility','Balance','Jumping','Pace','Stamina','Strength'], 'defending':['Heading','Marking','Tackling']}
   for group,fields in groups.items():
    if group in sc:
     for f in fields:a[27+FIELDS.index(f)]=max(1,min(20,round(sc[group]*20/99)))
   for f,value in sc.get('individual',{}).items():a[27+FIELDS.index(f)]=max(1,min(20,round(value*20/99)))
  if p.get('foot')=='left':a[27+FIELDS.index('LeftFoot')]=20
  r[352:422]=a
  # No fabricated personality, injury tendency or career end date.
  struct.pack_into('<H',r,430,0x8000|2026)
  rows.append((r,struct.pack('<4I',20261202,2026,20261202,0)))
 rows.sort(key=lambda t:t[0][:32]);body=b''.join(r for r,_ in rows);pack=b'BOSINPK1'+struct.pack('<4I',1,len(rows),432,zlib.crc32(body))+body
 digest=hashlib.sha256(pack).digest();token=digest.hex()[:16];meta=digest+b'Barcelona U14 2026; sourced scouting estimates; see packaging/scouting'.ljust(1024,b'\0')+b'\0'*8
 content=digest+b''.join(r+tail for r,tail in rows)+meta;cat=b'GLDIMP01'+struct.pack('<6I',3,len(rows),1,448,zlib.crc32(content),0)+content
 out=ROOT/'packaging/scouting/ScoutingImports';out.mkdir(exist_ok=True)
 for name,b in [(f'players-{token}.bin',pack),(f'catalog-{token}.dat',cat),('current',(token+'\n').encode())]:(out/name).write_bytes(b)
 print(token,len(rows))
if __name__=='__main__':build()
