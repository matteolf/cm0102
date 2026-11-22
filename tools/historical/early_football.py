#!/usr/bin/env python3
"""Create an add-only, editable early-football bundle from sourced factual rows.

Ability/skills are explicitly editorial estimates. A last tournament observation
is tagged separately from a documented playing-career end, never invented as one.
"""
from pathlib import Path
import argparse,calendar,collections,csv,datetime as dt,hashlib,json,re,struct,sys,unicodedata,zlib
sys.path.insert(0,str(Path(__file__).resolve().parent))
from build_worlds import DB,read,txt,i32
ROOT=Path(__file__).resolve().parents[2]
def norm(s):return ''.join(c for c in unicodedata.normalize('NFKD',s.casefold()) if c.isalnum() and not unicodedata.combining(c))
def cp(s):
 out=''
 for c in s:
  try:c.encode('cp1252');out+=c
  except UnicodeEncodeError:out+=''.join(x for x in unicodedata.normalize('NFKD',c) if ord(x)<128 and not unicodedata.combining(x))
 return out

def clubkey(s):
 s=re.sub(r'\^.*','',s);parts=re.findall(r'[^\W_]+',s.casefold());parts=[p for p in parts if p not in {'fc','cf','sc','sk','fk','ac','as','afc','bk','club','football','f','c','a','s','k','deportivo'}];return norm(''.join(parts))
NATIONS={'Netherlands':'Holland','Ireland':'Republic of Ireland','China':'China PR','Great Britain':None,'Czechoslovakia':'Czechoslovakia','Russian Empire':'Russia'}
CLUB_ALIASES={'mtkbudapest':'mtk','halsingborgsif':'helsingborgsif','rcparis':'racingclubparis','racingparis':'racingclubparis','leicesterfosse':'leicester','manchesterunited':'manutd','manchestercity':'mancity','wolverhamptonwanderers':'wolves','tottenhamhotspur':'tottenham','birminghamcity':'birmingham','westbromwichalbion':'westbrom','sheffieldunited':'sheffutd','sheffieldwednesday':'sheffwed','newcastleunited':'newcastle','leedsunited':'leeds','nottinghamforest':'nottmforest','leedsunitedafc':'leeds','rcstrasbourg':'strasbourg','olympiquedemarseille':'marseille','redstarolympique':'redstar93','standarddeliege':'standard','unionstgilloise':'unionsg','unionsaintgilloise':'unionsg','sportingclubeportugal':'sporting','sportingcp':'sporting','fenerbahce':'fenerbahce','basics':'basics','southchinaa':'southchina','southchinab':'southchina','ambrosianainter':'inter','ambrosiana':'inter','gimnasiayesgrimadelaplata':'gimnasialp','estudiantesdelaplata':'estudiantes','racingavellaneda':'racingclub','ferencvarositc':'ferencvaros','slaviaprague':'slaviaprague','spartaprague':'spartaprague','b93':'b93','b1903':'b1903','kjobenhavnsboldklub':'kb','ab':'ab','kb':'kb'}
KNOWN_ALIASES={'castilho':'Carlos Jose Castilho','ernstwilimowski':'Ernest Wilimowski','juanalbertoschiaffino':'Pepe Schiaffino','victoragustinugarte':'Víctor Ugarte'}
STAR_RATINGS={norm(k):v for k,v in {'Leônidas':192,'Leônidas da Silva':192,'Zizinho':190,'Ademir':187,'Alcides Ghiggia':182,'Gunnar Nordahl':192,'Gunnar Gren':190,'Nils Liedholm':190,'Abe Lenstra':188,'Faas Wilkes':187,'Guillermo Stábile':184,'Carlos Peucelle':181,'Manuel Ferreira':180,'Francisco Varallo':182,'Roberto Cherro':181,'Antonín Puč':185,'Oldřich Nejedlý':186,'Gyula Zsengellér':187,'Géza Toldi':181,'Pál Titkos':178,'Ricardo Zamora':190,'František Plánička':189,'Gianpiero Combi':185,'Luis Monti':188,'Tom Finney':192,'Stan Mortensen':185,'Wilf Mannion':185,'Billy Wright':188,'Alf Ramsey':178,'Jackie Milburn':184,'Sven Rydell':185,'Sven Jonasson':184,'Erik Nilsson':184,'István Avar':183,'Gyula Mándi':183,'Jacinto Quincoces':186,'Luis Regueiro':184,'Isidro Lángara':189,'Guillermo Gorostiza':184,'Adolfo Baloncieri':188,'Attilio Ferraris':181,'Aldo Olivieri':182,'Pietro Rava':183,'Alfredo Foni':181,'Ugo Locatelli':181,'Giovanni Ferrari':187,'Pedro Cea':185,'Pedro Petrone':187,'Ángel Romano':185,'Héctor Castro':180,'Santos Iriarte':179,'Andrés Mazali':181,'Enrique Ballestrero':177,'Sergio Livingstone':180,'Teodoro Fernández':185,'Abdulrahman Fawzi':174}.items()}
FIELDS='Acceleration Aggression Agility Anticipation Balance Bravery Consistency Corners Crossing Decisions Dirtiness Dribbling Finishing Flair FreeKicks Handling Heading ImportantMatches InjuryProneness Jumping Leadership LeftFoot LongShots Marking Movement NaturalFitness OneOnOnes Pace Passing Penalties Positioning Reflexes RightFoot Stamina Strength Tackling Teamwork Technique ThrowIns Versatility Vision WorkRate'.split()
ROLES={'GK':(15,25),'SW':(16,25),'DC':(17,25),'DL':(17,24),'DR':(17,23),'DMC':(18,25),'MC':(19,25),'ML':(19,24),'MR':(19,23),'AMC':(20,25),'AML':(20,24),'AMR':(20,23),'SC':(21,25)}
TRAITS={'Billy Meredith':{'Crossing':20,'Dribbling':18,'Pace':17,'Flair':18,'Stamina':18},'José Piendibene':{'Passing':18,'Vision':18,'Technique':18,'Finishing':18},'Paulino Alcántara':{'Finishing':20,'Movement':19,'Pace':17,'Heading':18},'Imre Schlosser':{'Finishing':19,'Movement':19,'Technique':18},'Alex James':{'Vision':20,'Passing':20,'Technique':19,'Flair':19,'Finishing':14},'Fernando Peyroteo':{'Finishing':20,'Heading':19,'Movement':19},'Heleno de Freitas':{'Finishing':19,'Heading':19,'Technique':18},'Adolfo Pedernera':{'Vision':20,'Passing':20,'Technique':20,'Dribbling':19},'Ángel Labruna':{'Finishing':19,'Movement':20},'Arsenio Erico':{'Heading':20,'Jumping':20,'Finishing':19},'Larbi Benbarek':{'Dribbling':20,'Technique':20,'Vision':19,'Flair':20},'Frank Swift':{'Handling':19,'Reflexes':19,'Agility':18},'Virgilio Maroso':{'Marking':18,'Tackling':18,'Pace':18,'Technique':17},'Hughie Gallacher':{'Finishing':19,'Movement':19,'Balance':18,'Dribbling':18},'Jimmy McGrory':{'Heading':20,'Finishing':19,'Bravery':19}}
def attributes(roles,ca,name):
 r=bytearray(70);struct.pack_into('<hh',r,5,ca,min(198,ca+6));r[9]=max(50,ca//2);base=min(16,round(8+ca/26));a={f:base for f in FIELDS};a.update(InjuryProneness=7,Dirtiness=7,Versatility=10,LeftFoot=12,RightFoot=12)
 for role in roles.split('/'):
  line,side=ROLES[role];r[line]=20;r[side]=20
 if 'GK' in roles:
  for f in ('Handling','Reflexes','Agility','Positioning','Anticipation'):a[f]=min(20,base+3)
  for f in ('Finishing','Crossing','Marking','Tackling'):a[f]=4
  a['OneOnOnes']=base+2
 else:
  a['Handling']=2;a['Reflexes']=3;a['OneOnOnes']=4
  for f in ('Finishing','Dribbling','Heading','Crossing','Marking','Tackling'):a[f]=max(5,base-3)
  if any(t in roles.split('/') for t in ('DC','DL','DR','SW','DMC')):
   for f in ('Marking','Tackling','Positioning','Bravery','Heading'):a[f]=min(19,base+3)
  if any(t in roles.split('/') for t in ('MC','DMC','AMC','ML','MR')):
   for f in ('Passing','Vision','Technique','Teamwork','Decisions'):a[f]=min(19,base+2)
  if any(t in roles.split('/') for t in ('AML','AMR','ML','MR')):
   for f in ('Crossing','Dribbling','Pace','Acceleration'):a[f]=min(19,base+3)
  if 'SC' in roles.split('/'):
   for f in ('Finishing','Movement','Heading','Anticipation'):a[f]=min(19,base+3)
 a.update(TRAITS.get(name,{}))
 for j,f in enumerate(FIELDS):r[27+j]=max(1,min(20,a[f]))
 return r,a

def build(research,current,world,output):
 data=DB(read(world));nations={norm(txt(r[4:55])):txt(r[4:55]) for r in data.tables[4]};clubs=collections.defaultdict(set)
 for c in data.tables[0]:
  ni=i32(c,83)
  if 0<=ni<len(data.tables[4]):
   for label in (txt(c[4:55]),txt(c[56:82])):
    if label:clubs[clubkey(label)].add((txt(c[4:55]),txt(data.tables[4][ni][4:55])))
 def nation(name):return nations.get(norm(NATIONS.get(name,name) or ''))
 def mappedclub(s,n):
  key=clubkey(s);keys=[k for k in (key,CLUB_ALIASES.get(key,'')) if k];v=set().union(*(clubs.get(k,set()) for k in keys));local={c for c in v if c[1]==n}
  return next(iter(local)) if len(local)==1 else next(iter(v)) if len(v)==1 else None
 token=(current/'current').read_text().strip();raw=(current/f'players-{token}.bin').read_bytes();assert raw[:8]==b'BOSINPK1' and len(raw)==24+432*struct.unpack_from('<I',raw,12)[0] and zlib.crc32(raw[24:])==struct.unpack_from('<I',raw,20)[0];old=collections.defaultdict(list);old_names=collections.defaultdict(list);occupied=set()
 for at in range(24,len(raw),432):
  r=raw[at:at+432];dob=struct.unpack_from('<HH',r,188);first,last,common=[r[o:o+52].split(b'\0')[0].decode('cp1252') for o in (32,84,136)];occupied.add(norm(first+' '+last))
  for name in (first+' '+last,common):
   if name:
    old[(norm(name),dob)].append(r[:32].hex());old_names[norm(name)].append((dob[0],r[300:352].split(b'\0')[0].decode('cp1252'),r[:32].hex()))
 candidates=json.loads((research/'roster-research.json').read_text());biographies=json.loads((research/'biographies.json').read_text());people={};audit=[]
 for p in candidates:
  if norm(p['name'])=='zizinho':p={**p,'birth_date':'1921-09-14','birth_correction_source':'packaging/historical-databases/legends-research.json: known_duplicates source_id 9064'}
  k=(norm(cp(p['name'])),p['birth_date']);people[k]={**p,'playing_end_year':0,'sources':sorted({o['roster_source'] for o in p['observations']}),'roles':{'GK':'GK','DF':'DC/DR/DL','MF':'MC/DMC','FW':'SC/AMC'}[p['role']]}
 for p in biographies:
  k=(norm(cp(p['name'])),p['birth_date']);prior=people.get(k,{});people[k]={**prior,**p,'year':p['first_playing_year'],'sources':sorted(set(prior.get('sources',[])+[p['biography_source']]))}
 # A documented biography takes precedence over a shorter roster spelling,
 # only at the same DOB and canonical nation and with one unambiguous match.
 biographies_by_birth=collections.defaultdict(list)
 for k,p in people.items():
  if p.get('career'):biographies_by_birth[(p['birth_date'],nation(p['nation']))].append((k,p))
 for k,p in list(people.items()):
  if p.get('career'):continue
  aliases=[(bk,bp) for bk,bp in biographies_by_birth.get((p['birth_date'],nation(p['nation'])),[]) if len(k[0])>=6 and (bk[0].endswith(k[0]) or bk[0].startswith(k[0]))]
  if len(aliases)==1:
   bk,bp=aliases[0];bp['sources']=sorted(set(bp['sources']+p['sources']));del people[k]
 names=collections.defaultdict(list)
 for k,p in people.items():names[k[0]].append(p)
 rows=[];accepted=[];seen=set();stats=collections.Counter()
 for key,p in sorted(people.items()):
  display=cp(p['name']);born=dt.date.fromisoformat(p['birth_date']);day=(born-dt.date(born.year,1,1)).days;nt=nation(p['nation']);birth=(born.year,day)
  prior=old.get((norm(display),birth)) or old.get((norm(KNOWN_ALIASES.get(norm(display),'')),birth))
  if prior:stats['existing_skipped']+=1;audit.append({'name':p['name'],'birth_date':p['birth_date'],'reason':'ALREADY_PRESENT','existing_ids':sorted(set(prior)),'sources':p['sources']});continue
  possible=[v for v in old_names.get(norm(display),[]) if abs(v[0]-born.year)<=3 and v[1]==nt]
  if possible:stats['existing_date_conflicts_held']+=1;audit.append({'name':p['name'],'birth_date':p['birth_date'],'reason':'EXISTING_IDENTITY_BIRTH_CONFLICT','existing_ids':[v[2] for v in possible],'sources':p['sources']});continue
  conflict=[q for q in names[key[0]] if q['birth_date']!=p['birth_date'] and abs(int(q['birth_date'][:4])-born.year)<=2]
  if conflict:stats['birth_conflicts_held']+=1;audit.append({'name':p['name'],'birth_date':p['birth_date'],'reason':'BIRTH_DATE_CONFLICT','sources':p['sources']});continue
  if not nt:stats['unmapped_nation_held']+=1;audit.append({'name':p['name'],'birth_date':p['birth_date'],'reason':'NATIONALITY_UNRESOLVED','nationality':p['nation'],'sources':p['sources']});continue
  end=p.get('playing_end_year',0);last=p.get('latest_observed_year',p['year']);limit=end or last
  if not 1800<=born.year<=1938 or limit<1900 or born.year+12>limit:stats['outside_period']+=1;continue
  options=[c['club'] for c in p.get('career',[])]+[p.get('observed_club','')];club=next((c for s in options if s and (c:=mappedclub(s,nt))),None)
  if club:stats['with_club']+=1
  else:stats['free_agents']+=1
  ca=p.get('ca') or STAR_RATINGS.get(norm(p['name'])) or min(166,126+min(24,(p.get('caps') or 0)//2)+(6 if p.get('kind')=='world_cup' else 0));roles=p['roles'];attrs,skills=attributes(roles,ca,p['name']);parts=display.split(' ',1);first,last_name=parts if len(parts)==2 else ('',display);common=display if not first else ''
  r=bytearray(432)
  for off,value in ((32,first),(84,last_name),(136,common),(196,club[0] if club else ''),(248,club[1] if club else ''),(300,nt)):
   b=value.encode('cp1252');assert len(b)<=50,(display,value);r[off:off+len(b)]=b
  struct.pack_into('<HHI',r,188,born.year,day,0);r[352:422]=attrs;r[422:430]=bytes((12,12,16,12,12,13,12,12));struct.pack_into('<H',r,430,limit if end else 0x8000|limit)
  legacy=hashlib.sha256(b'historical-player-v1\0'+(norm(first)+'|'+norm(last_name)).encode()).digest();qualified=norm(display) in occupied
  r[:32]=hashlib.sha256((b'historical-person-dob-v1\0' if first else b'historical-mononym-v1\0')+legacy+r[188:192]+norm(nt).encode()+b'\0').digest() if qualified else legacy
  assert bytes(r[:32]) not in seen;seen.add(bytes(r[:32]));occupied.add(norm(display));firstyear=p['year'];flags=0 if club else 64;rows.append((r,struct.pack('<4I',firstyear*10000+701,firstyear,firstyear*10000+701,flags)))
  accepted.append({'name':display,'birth_date':born.isoformat(),'nationality':nt,'club':club[0] if club else '', 'club_nation':club[1] if club else '', 'source_clubs':options,'roles':roles,'ca':ca,'pa':min(198,ca+6),'playing_end_year':end or None,'last_evidenced_playing_year':limit if not end else None,'sources':p['sources'],'evidence_traits':p.get('evidence_traits',[]),'attribute_policy':'Editorial estimates; documented playing position; neutral two-foot rating where foot not verified.','attributes':skills,'birth_correction_source':p.get('birth_correction_source'),'identity':r[:32].hex()})
  stats['added']+=1;stats['documented_career_end' if end else 'observation_limit']+=1
 rows.sort(key=lambda v:v[0][:32]);body=b''.join(r for r,_ in rows);pack=b'BOSINPK1'+struct.pack('<4I',1,len(rows),432,zlib.crc32(body))+body;digest=hashlib.sha256(pack).digest();gen=digest.hex()[:16];meta=digest+b'Early football 1900-1950; sourced biographies and tournament squads'.ljust(1024,b'\0')+b'\0'*8;content=digest+b''.join(r+tail for r,tail in rows)+meta;catalog=b'GLDIMP01'+struct.pack('<6I',3,len(rows),1,448,zlib.crc32(content),0)+content
 output.mkdir(parents=True,exist_ok=True)
 for n,b in ((f'players-{gen}.bin',pack),(f'catalog-{gen}.dat',catalog),('current',(gen+'\n').encode())):(output/n).write_bytes(b)
 (research/'players.json').write_text(json.dumps(accepted,ensure_ascii=False,indent=2)+'\n');(research/'audit.json').write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n')
 with (research/'Giocatori-aggiunti.csv').open('w',encoding='utf-8-sig',newline='') as f:
  keys=['name','birth_date','nationality','club','club_nation','roles','ca','pa','playing_end_year','last_evidenced_playing_year'];w=csv.DictWriter(f,keys,delimiter=';',extrasaction='ignore');w.writeheader();w.writerows(accepted)
 report={'generation':gen,'counts':dict(stats),'baseline_generation':token,'baseline_pack_sha256':hashlib.sha256(raw).hexdigest(),'players_sha256':digest.hex(),'catalog_sha256':hashlib.sha256(catalog).hexdigest(),'attribute_policy':'Editorial estimates, not historical measurements; existing people are never upgraded by this add-only bundle.','sources':sorted({s for p in accepted for s in p['sources']})};(research/'manifest.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');print(json.dumps(report['counts'],indent=2),gen)
 return report
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--research',type=Path,default=ROOT/'packaging/early-football');p.add_argument('--current',type=Path,required=True);p.add_argument('--world',type=Path,default=ROOT/'packaging/historical-worlds/1965-66.zip');p.add_argument('--output',type=Path,required=True);a=p.parse_args();build(a.research,a.current,a.world,a.output)
