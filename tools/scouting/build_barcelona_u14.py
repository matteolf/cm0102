#!/usr/bin/env python3
"""Build the reviewed, add-only scouting and local roster bundle. Values are estimates."""
import csv
import datetime as dt,hashlib,json,struct,unicodedata,zlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
def norm(s):return ''.join(c for c in unicodedata.normalize('NFKD',s.casefold()) if c.isalnum() and not unicodedata.combining(c))
FIELDS='Acceleration Aggression Agility Anticipation Balance Bravery Consistency Corners Crossing Decisions Dirtiness Dribbling Finishing Flair FreeKicks Handling Heading ImportantMatches InjuryProneness Jumping Leadership LeftFoot LongShots Marking Movement NaturalFitness OneOnOnes Pace Passing Penalties Positioning Reflexes RightFoot Stamina Strength Tackling Teamwork Technique ThrowIns Versatility Vision WorkRate'.split()
ROLES={'DC':(17,25),'MC':(19,25),'AMR':(20,23),'SC':(21,25)}
def provisional_birth(player):
 seed=hashlib.sha256(('provisional-birthday-v1|'+player['first']+'|'+player['last']).encode()).digest()
 return dt.date(player['birth_year'],1,1)+dt.timedelta(days=int.from_bytes(seed[:4],'little')%365)

def chiesina_rows():
 data=json.loads((ROOT/'packaging/scouting/chiesina-roster.json').read_text())
 return local_roster_rows(data, ROOT/'packaging/scouting/chiesina-careers.tsv')

def pistoia_rows():
 directory = ROOT / 'packaging/pistoia'
 club = 'Intercomunale Monsummano'
 roles = {'goalkeeper': 'GK', 'defender': 'DC', 'midfielder': 'MC', 'forward': 'SC', 'player': ''}
 players = []
 with (directory / 'roster-observations.tsv').open(encoding='utf-8', newline='') as stream:
  for row in csv.DictReader(stream, delimiter='\t'):
   if row['club'] != club or '/stagione-2026-2027/' not in row['source'] or row['role'] not in roles or not row['birth_year']:
    continue
   given_names = 2 if row['person'] in {'Gian Paolo Fiore', 'Tommaso Paolo Torracchi', 'Alessio Costantino Rinaldi'} else 1
   parts = row['person'].split()
   first, last = ' '.join(parts[:given_names]), ' '.join(parts[given_names:])
   players.append({
    'first': first, 'last': last, 'birth_year': int(row['birth_year']),
    'role': roles[row['role']], 'start_season': 2026, 'end_season_exclusive': 2027,
   })
 return local_roster_rows({'club': club, 'players': players}, directory / 'pistoia-careers.tsv')

def toscana_academy_rows():
 directory = ROOT / 'packaging/toscana'
 data = json.loads((directory / 'academies.json').read_text())
 roster = []
 for team in data['teams']:
  for player in team['players']:
   documented_from = player.get('game_from')
   if team['team'].startswith('Primavera'):
    documented_from = team.get('snapshot_date')
   if not documented_from or not all(player.get(field) for field in ('nation', 'role', 'birth_year')) or player.get('transferred_to'):
    continue
   roster.append(player | {
    'club': team['club'], 'start_season': 2026, 'end_season_exclusive': 2027,
    'first_documented_date': documented_from,
   })
 return local_roster_rows({'players': roster}, directory / 'academy-careers.tsv')

def local_roster_rows(data, out):
 result=[];careers=[]
 for player in data['players']:
  first,last=player['first'],player['last']
  if player.get('birth_date'):
   born=dt.date.fromisoformat(player['birth_date'])
  else:
   born=provisional_birth(player)
  club=player.get('club',data.get('club'))
  nation=player.get('nation','Italy')
  day=(born-dt.date(born.year,1,1)).days
  begin=int(player['first_documented_date'].replace('-','')) if 'first_documented_date' in player else player['start_season']*10000+701
  end=player['end_season_exclusive']*10000+701
  r=bytearray(432)
  for off,value in [(32,first),(84,last),(196,club),(248,'Italy'),(300,nation)]:
   try:
    label=value.encode('cp1252')
   except UnicodeEncodeError:
    label=unicodedata.normalize('NFKD',value).encode('ascii','ignore')
   r[off:off+len(label)]=label
  identity=norm(first)+'|'+norm(last)
  r[:32]=hashlib.sha256(b'historical-player-v1\0'+identity.encode()).digest()
  struct.pack_into('<HHI',r,188,born.year,day,int(not player.get('birth_date')))
  attrs=bytearray(70)
  struct.pack_into('<hh',attrs,5,30,-1)
  for index in {'GK':(15,), 'DC':(17,25), 'MC':(19,25),'':(), 'ML':(19,24), 'AMC':(20,25), 'SC':(21,25)}[player['role']]:
   attrs[index]=20
  r[352:422]=attrs
  struct.pack_into('<H',r,430,0x8000|2026)
  result.append((r,struct.pack('<4I',begin,player['start_season'],begin,0)))
  native_first = r[32:84].split(b'\0',1)[0].decode('cp1252')
  native_last = r[84:136].split(b'\0',1)[0].decode('cp1252')
  careers.append(f'{native_first} {native_last}\t{born.year}\t{day}\t{nation}\t{begin}\t{end}\t{club}\tItaly\n')
 header = {
  'chiesina-careers.tsv': 'Chiesina roster snapshots',
  'pistoia-careers.tsv': 'Pistoia roster snapshots',
  'academy-careers.tsv': 'Toscana academy roster snapshots',
 }[out.name]
 out.write_text(f'# GOLDCAREERS1: {header}\n'+''.join(careers),encoding='cp1252',newline='\n')
 return result

def world_cup_rows():
 data=json.loads((ROOT/'packaging/scouting/world-cup-2026.json').read_text())
 begin,end=data['snapshot_window']
 rows=[];careers=[]
 for player in data['records']:
  if player.get('gold_intake')!='add only':continue
  born=dt.date.fromisoformat(player['birth'])
  day=(born-dt.date(born.year,1,1)).days
  first,last=player['first'],player['last']
  r=bytearray(432)
  for off,value in [(32,first),(84,last),(196,player['gold_club']),
                    (248,player['club_nation']),(300,player['nation'])]:
   label=value.encode('cp1252')
   if not label or len(label)>50:raise ValueError(f'Invalid player field: {value}')
   r[off:off+len(label)]=label
  identity=norm(first)+'|'+norm(last)
  r[:32]=hashlib.sha256(b'historical-player-v1\0'+identity.encode()).digest()
  struct.pack_into('<HH',r,188,born.year,day)
  attrs=bytearray(70)
  struct.pack_into('<hh',attrs,5,100,-1)
  for index in {'GK':(15,), 'DF':(17,25), 'MF':(19,25), 'FW':(21,25)}[player['position']]:
   attrs[index]=20
  r[352:422]=attrs
  struct.pack_into('<H',r,430,0x8000|2026)
  rows.append((r,struct.pack('<4I',begin,2026,begin,0)))
  careers.append(f'{first} {last}\t{born.year}\t{day}\t{player["nation"]}\t{begin}\t{end}\t{player["gold_club"]}\t{player["club_nation"]}\n')
 out=ROOT/'packaging/scouting/world-cup-2026-careers.tsv'
 out.write_text('# GOLDCAREERS1: FIFA World Cup 2026 squad snapshot\n'+''.join(careers),encoding='cp1252',newline='\n')
 return rows

def build():
 data=json.loads((ROOT/'packaging/scouting/barcelona-u14-2026.json').read_text());rows=[]
 for p in data['players']:
  r=bytearray(432);r[32:32+len(p['first'].encode('cp1252'))]=p['first'].encode('cp1252');r[84:84+len(p['last'].encode('cp1252'))]=p['last'].encode('cp1252')
  for off,s in [(196,'F.C. Barcelona'),(248,'Spain'),(300,'Spain')]:r[off:off+len(s)]=s.encode()
  if p.get('birth_date'):born=dt.date.fromisoformat(p['birth_date'])
  else:born=provisional_birth(p)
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
 rows.extend(chiesina_rows())
 rows.extend(world_cup_rows())
 rows.extend(pistoia_rows())
 rows.extend(toscana_academy_rows())
 rows.sort(key=lambda t:t[0][:32])
 if len({bytes(r[:32]) for r,_ in rows})!=len(rows):raise ValueError('Duplicate scouting identity')
 body=b''.join(r for r,_ in rows);pack=b'BOSINPK1'+struct.pack('<4I',1,len(rows),432,zlib.crc32(body))+body
 digest=hashlib.sha256(pack).digest();token=digest.hex()[:16];meta=digest+b'Barcelona U14, Chiesina Uzzanese, FIFA 2026 and Tuscany; sourced estimates'.ljust(1024,b'\0')+b'\0'*8
 content=digest+b''.join(r+tail for r,tail in rows)+meta;cat=b'GLDIMP01'+struct.pack('<6I',3,len(rows),1,448,zlib.crc32(content),0)+content
 out=ROOT/'packaging/scouting/ScoutingImports';out.mkdir(exist_ok=True)
 for name,b in [(f'players-{token}.bin',pack),(f'catalog-{token}.dat',cat),('current',(token+'\n').encode())]:(out/name).write_bytes(b)
 print(token,len(rows))
if __name__=='__main__':build()
