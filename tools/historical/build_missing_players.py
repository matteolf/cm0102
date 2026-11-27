#!/usr/bin/env python3
"""Build a sourced, add-only missing-player bundle. Alias similarity only holds
ambiguous candidates: it never rewrites or merges baseline identities.
"""
import sys,json,struct,collections,datetime as dt,re
from pathlib import Path
sys.path.insert(0,'tools/historical')
from early_football import norm as basic_norm
def norm(s):return basic_norm(s.translate(str.maketrans({"ł":"l","Ł":"L","đ":"dj","Đ":"Dj","ı":"i","ø":"o","Ø":"O"})))
def surname(s):
 s=norm(s.split()[-1] if s.split() else s)
 for a,b in [("kh","h"),("iy","i"),("yi","i"),("ii","i"),("ou","u"),("zh","j"),("y","i")]:s=s.replace(a,b)
 return re.sub(r"(.)\1+",r"\1",s)
def create_bundle(people,previous,world,registry,output,baseline_paths,audit,staff_count,limit=None,require_count=None,new_only=False):
 from early_football import cp,clubkey,CLUB_ALIASES,attributes,STAR_RATINGS
 from build_worlds import DB,read,txt,i32
 import hashlib,zlib,csv
 db=DB(read(world));nations={norm(txt(r[4:55])):txt(r[4:55]) for r in db.tables[4]};clubs=collections.defaultdict(set);native_labels=collections.defaultdict(set)
 for r in db.tables[0]:
  ni=i32(r,83)
  if 0<=ni<len(db.tables[4]):
   for label in (txt(r[4:55]),txt(r[56:82])):
    if label:
     target=(txt(r[4:55]),txt(db.tables[4][ni][4:55]));clubs[clubkey(label)].add(target);native_labels[norm(label)].add(target)
 native_clubs={key:set(values) for key,values in clubs.items()}
 for c in json.loads(registry.read_text())['clubs']:
  for label in [c['name'],*c.get('source_names',[])]:clubs[clubkey(label)].add((c['name'],c['nation']))
 def encode(s):return cp(s.translate(str.maketrans({'ł':'l','Ł':'L','đ':'dj','Đ':'Dj','ı':'i','ø':'o','Ø':'O'})))
 overrides={norm('Gianpiero Combi'):(190,'https://www.juventus.com/it/news/articoli/a-111-anni-dalla-nascita-di-combi'),norm('Américo Tesoriere'):(185,'https://historiadeboca.com.ar/jugadores/americo-miguel-tesoriere/7131/1927/1927/1011.html'),norm('Fritz Walter'):(190,'https://www.uefa.com/uefaeuro/history/news/0252-0cddc122cf37-daa9097ffd64-1000--germany-s-marvellous-captain/'),norm('Gyula Grosics'):(185,'https://www.fifa.com/en/articles/gyula-grosics-hungary-goalkeeping-legacy'),norm('Nándor Hidegkuti'):(188,'https://www.uefa.com/news-media/news/0182-0f843740d946-db3d74ac82d3-1000--magic-magyar-hidegkuti-dies/'),norm('József Bozsik'):(190,'https://www.olympedia.org/athletes/25670')}
 added=[];accepted=[];held=[];counts=collections.Counter()
 for p in people:
  if limit is not None and len(added)>=limit:break
  nt=nations.get(norm(p['nation']))
  if not nt:held.append({'name':p['name'],'reason':'unmapped_verified_nation','nation':p['nation']});continue
  observations=sorted(p['observations'],key=lambda o:o['year']);first=observations[0];latest=max(max(o['year'],o.get('latest_observed_year',o['year'])) for o in observations)
  rawclub=first['observed_club'];k=clubkey(rawclub);options=set().union(*(clubs.get(t,set()) for t in (k,CLUB_ALIASES.get(k,'')) if t))
  if first.get('observed_club_nation'):options={c for c in options if norm(c[1])==norm(first['observed_club_nation'])}
  # A sourced country plus one existing native club outranks registry spelling
  # variants; never prefer a country merely from the player's nationality.
  if len(options)>1 and first.get('observed_club_nation'):
   native=options & native_labels.get(norm(rawclub),set())
   if not native:native=options & set().union(*(native_clubs.get(t,set()) for t in (k,CLUB_ALIASES.get(k,'')) if t))
   if len(native)==1:options=native
  club=next(iter(options)) if len(options)==1 else None
  display=encode(p['name'])
  if p.get('first_name') and p.get('surname'):
   a,b=encode(p['first_name']),encode(p['surname'])
  else:
   parts=display.split(' ',1);a,b=parts if len(parts)==2 else ('',display)
  ca=STAR_RATINGS.get(norm(display),min(166,126+min(24,max(o.get('caps') or 0 for o in observations)//2)))
  extra=[]
  if norm(display) in overrides:ca,url=overrides[norm(display)];extra=[url]
  ca=p.get('editorial_ca',ca);pa=p.get('editorial_pa',min(198,ca+6))
  if not 1<=ca<=pa<=200:raise ValueError('Invalid editorial CA/PA: '+p['name'])
  profile,skills=attributes(p['roles'],ca,display);struct.pack_into('<h',profile,7,pa);row=bytearray(432)
  for off,value in ((32,a),(84,b),(136,display if not a else ''),(196,club[0] if club else ''),(248,club[1] if club else ''),(300,nt)):
   value=encode(value).encode('cp1252')
   if len(value)>50:break
   row[off:off+len(value)]=value
  else:
   born=dt.date.fromisoformat(p['birth_date']);struct.pack_into('<HHI',row,188,born.year,(born-dt.date(born.year,1,1)).days,0)
   row[352:422]=profile;row[422:430]=bytes((12,12,16,12,12,13,12,12));end=p.get('playing_end_year') or 0
   if end and not first['year']<=end<=latest:raise ValueError('Invalid documented career end: '+p['name'])
   struct.pack_into('<H',row,430,end or (0x8000|latest))
   # DOB-qualified key: never combine real same-name people of different ages/nations.
   row[:32]=hashlib.sha256(b'gold-researched-person-v1\0'+norm(display).encode()+row[188:192]+norm(nt).encode()).digest()
   tail=struct.pack('<4I',first['year']*10000+101,first['year'],first['year']*10000+101,0 if club else 64)
   added.append(bytes(row)+tail);counts['assigned_club' if club else 'unresolved_club_free_agent']+=1
   sources=sorted({o['biography_source'] for o in observations}|{u for o in observations for u in o.get('additional_sources',[])}|set(extra))
   accepted.append({**p,'name':display,'identity':row[:32].hex(),'nationality':nt,'club':club[0] if club else '', 'club_nation':club[1] if club else '', 'club_basis':'unique existing club matching the earliest roster observation' if club else 'unresolved source club; no guessed country','ca':ca,'pa':pa,'attributes':skills,'attribute_policy':'Editorial estimates; roster role or documented biography position; neutral feet unless verified.','last_evidenced_playing_year':latest,'playing_end_year':end or None,'sources':sources})
   continue
  held.append({'name':p['name'],'reason':'native_text_length_limit'})
 if require_count is not None and len(added)!=require_count:
  raise ValueError(f'Incomplete research batch: {len(added)} accepted players; {require_count} required. No bundle written.')
 token=(previous/'current').read_text().strip();raw=(previous/f'catalog-{token}.dat').read_bytes();n,ns=struct.unpack_from('<II',raw,12);start=32+ns*32;old=[raw[start+i*448:start+(i+1)*448] for i in range(n)]
 combined=sorted(added if new_only else old+added,key=lambda r:r[:32]);assert len({r[:32] for r in combined})==len(combined),'identity collision'
 body=b''.join(r[:432] for r in combined);pack=b'BOSINPK1'+struct.pack('<4I',1,len(combined),432,zlib.crc32(body))+body;digest=hashlib.sha256(pack).digest();gen=digest.hex()[:16]
 source=digest+b'Researched missing players, all eras; existing factory profiles preserved'.ljust(1024,b'\0')+bytes(8);content=digest+b''.join(combined)+source;catalog=b'GLDIMP01'+struct.pack('<6I',3,len(combined),1,448,zlib.crc32(content),0)+content
 output.mkdir(parents=True,exist_ok=True);bundle=output/'EarlyFootballImports';bundle.mkdir(exist_ok=True)
 for name,b in ((f'players-{gen}.bin',pack),(f'catalog-{gen}.dat',catalog),('current',(gen+'\n').encode())):(bundle/name).write_bytes(b)
 def save(name,value):
  text='[\n'+',\n'.join(json.dumps(v,ensure_ascii=False,sort_keys=True) for v in value)+'\n]\n' if isinstance(value,list) else json.dumps(value,ensure_ascii=False,indent=2)+'\n';(output/name).write_text(text)
 save('players.json',accepted);save('held.json',held);save('dedup-audit.json',audit)
 with (output/'Giocatori-aggiunti.csv').open('w',encoding='utf-8-sig',newline='') as f:
  fields=['name','birth_date','nationality','club','club_nation','roles','ca','pa','last_evidenced_playing_year'];w=csv.DictWriter(f,fields,delimiter=';',extrasaction='ignore',lineterminator='\n');w.writeheader();w.writerows(accepted)
 audit={'added_players':len(added),'preserved_factory_players':0 if new_only else len(old),'baseline_factory_players':len(old),'standalone_additions':new_only,'total_factory_players':len(combined),'generation':gen,'previous_generation':token,'players_sha256':digest.hex(),'catalog_sha256':hashlib.sha256(catalog).hexdigest(),'new_by_first_observation':dict(sorted(collections.Counter(str(min(o['year'] for o in p['observations'])) for p in accepted).items())),'club_resolution':dict(counts),'baseline_packs':[{'file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in baseline_paths],'native_staff_observations_checked':staff_count,'held_during_build':len(held),'excluded_candidates':dict(collections.Counter(a['reason'] for a in audit)),'lifetime_policy':'High-bit last-observed-year metadata, not an invented retirement date. Admission after that year awaits further evidence. Existing live careers are not forcibly retired.'}
 save('manifest.json',audit);print(json.dumps(audit,indent=2))

import argparse
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--research',type=Path,required=True)
parser.add_argument('--baseline',type=Path,action='append',required=True)
parser.add_argument('--previous',type=Path,required=True)
parser.add_argument('--world',type=Path,default=Path('packaging/historical-worlds/1965-66.zip'))
parser.add_argument('--registry',type=Path,default=Path('packaging/historical-clubs/clubs.json'))
parser.add_argument('--output',type=Path,required=True)
parser.add_argument('--limit',type=int,help='Maximum newly accepted players, after identity and native-format checks')
parser.add_argument('--require-count',type=int,help='Refuse to write a bundle unless this many new players are accepted')
parser.add_argument('--new-only',action='store_true',help='Use the previous bundle for identity checks without redistributing its profiles')
args=parser.parse_args()
if args.limit is not None and args.limit<1:parser.error('--limit must be positive')
if args.require_count is not None and args.require_count<1:parser.error('--require-count must be positive')
if args.limit is not None and args.require_count is not None and args.limit!=args.require_count:parser.error('--limit and --require-count must agree when both are specified')
old_token=(args.previous/'current').read_text().strip()
paths=args.baseline+[args.previous/f'players-{old_token}.bin']
exact=collections.defaultdict(set);birthnames=collections.defaultdict(set);allids=set();total=0;details=collections.defaultdict(list)
for path in paths:
 with path.open('rb') as f:
  h=f.read(24);assert h[:8]==b'BOSINPK1'
  while r:=f.read(432):
   assert len(r)==432;allids.add(r[:32].hex());y,d=struct.unpack_from('<HH',r,188)
   if not 1800<=y<=9987:continue
   try:birth=(dt.date(y,1,1)+dt.timedelta(days=d)).isoformat()
   except ValueError:continue
   text=lambda o:r[o:o+52].split(b'\0')[0].decode('cp1252')
   names=[text(32)+' '+text(84),text(136)];nation=norm(text(300))
   for n in names:
    n=norm(n)
    if n:exact[n].add((birth,nation));birthnames[birth].add(n)
   details[birth].append((names,nation))
   total+=1
# Include native staff too: a coach/scout identity must not become a duplicate player.
from build_worlds import DB,read,i32,date_at
staff_indexed=0
for world in sorted(Path('packaging/historical-worlds').glob('*.zip')):
 db=DB(read(world))
 for st in db.tables[6]:
  born=date_at(st,16)
  if not born:continue
  names=[db.name(13,i32(st,4))+' '+db.name(14,i32(st,8)),db.name(15,i32(st,12))]
  ni=i32(st,26);nation=norm(db.name(4,ni)) if ni>=0 else ''
  # Nation records start with their numeric ID; use the name field directly.
  if 0<=ni<len(db.tables[4]):nation=norm(bytes(db.tables[4][ni][4:55]).split(b'\0')[0].decode('cp1252'))
  birth=born.isoformat()
  for label in names:
   n=norm(label)
   if n:exact[n].add((birth,nation));birthnames[birth].add(n)
  details[birth].append((names,nation));staff_indexed+=1
 del db
print('Native staff observations indexed',staff_indexed,flush=True)
people=json.loads(args.research.read_text());new={};audit=[]
for p in people:
 ns={norm(x) for x in p['aliases']};birth=p['birth_date'];nation=norm(p['nation']);
 if p.get('hold_reason'):audit.append({'name':p['name'],'birth_date':birth,'reason':p['hold_reason'],'year':p['year']});continue
 prior=set().union(*(exact.get(n,set()) for n in ns));reason=None
 if any(b==birth for b,nt in prior):reason='existing_name_and_birth'
 elif any(abs(int(b[:4])-int(birth[:4]))<=3 and nt==nation for b,nt in prior):reason='existing_name_near_birth_held'
 elif any(any(min(len(n),len(old))>=6 and (n in old or old in n) for old in birthnames.get(birth,())) for n in ns):reason='existing_long_short_name_same_birth'
 if not reason:
  same=[v for v in details.get(birth,[]) if any(any(surname(alias)==surname(n) and (v[1]==nation or norm(n)[0:1]==norm(alias)[0:1]) for alias in p['aliases']) for n in v[0] if n.strip())]
  if not same:
   import difflib
   for names,nt in details.get(birth,[]):
    for label in names:
     a,b=surname(p['name']),surname(label)
     tokens=lambda z:''.join(sorted(norm(w.replace('-','')) for w in z.split()))
     if (len(a)>=6 and len(b)>=6 and difflib.SequenceMatcher(None,a,b).ratio()>=0.84 and norm(label)[:1]==norm(p['name'])[:1]) or tokens(label)==tokens(p['name']):same=[1];break
    if same:break
  if same:reason='existing_surname_alias_same_birth'
 if reason:audit.append({'name':p['name'],'birth_date':birth,'reason':reason,'year':p['year']});continue
 key=(norm(p['name']),birth,p['nation'])
 if key in new:new[key]['observations'].append(p);continue
 new[key]={**p,'observations':[p]}
result=list(new.values())
create_bundle(result,args.previous,args.world,args.registry,args.output,paths,audit,staff_indexed,args.limit,args.require_count,args.new_only)
