#!/usr/bin/env python3
"""Build historical people on the unchanged Gold competition world.

Build-time only. Original inputs remain immutable; every source reference is
mapped by identity, never by an accidental equal physical row number.
"""
from pathlib import Path
import argparse,calendar,collections,datetime as dt,hashlib,json,sqlite3,struct,unicodedata,zipfile,functools
SIZES=[581,581,58,198,290,78,157,43,0,68,70,101,107,60,60,60,107,17,58,26,26,56,52]
STAFF_FIELDS=[*range(155,179,4),*range(191,475,4),*range(480,560,4)]
def i32(b,o=0):return struct.unpack_from('<i',b,o)[0]
def u16(b,o=0):return struct.unpack_from('<H',b,o)[0]
def put(b,o,n):struct.pack_into('<i',b,o,n)
def txt(b):return bytes(b).split(b'\0',1)[0].decode('cp1252',errors='replace').strip()
def norm(s):return ''.join(c for c in unicodedata.normalize('NFKD',s.casefold()) if c.isalnum() and not unicodedata.combining(c))
def date_at(b,o):
 y=u16(b,o+2);d=struct.unpack_from('<h',b,o)[0];ref=2000 if i32(b,o+4) else 2001
 if not 1800<=y<=2026 or y==1900 or not 0<=d<365+calendar.isleap(ref):return None
 x=dt.date(ref,1,1)+dt.timedelta(days=d)
 try:return dt.date(y,x.month,x.day)
 except ValueError:return dt.date(y,2,28)
def setdate(b,o,d):struct.pack_into('<hHI',b,o,(d-dt.date(d.year,1,1)).days,d.year,calendar.isleap(d.year))
class DB:
 def __init__(self,files):
  self.files=files;self.index=bytearray(files['index.dat']);self.tables={};self.entries={}
  for a in range(8,1482,67):
   name=txt(self.index[a:a+51]).lower();t,n,o,f=struct.unpack_from('<4i',self.index,a+51)
   if not 0<=t<23 or t in self.tables or n<0 or o<0 or f not in (1,2):raise ValueError('invalid index')
   size=110 if t==6 and f==2 else SIZES[t]
   data=files.get(name,b'')
   if size==0 and n:raise ValueError('unsupported table')
   if o+n*size>len(data):raise ValueError('truncated '+name)
   self.entries[t]=(name,f,a);self.tables[t]=[bytearray(data[o+j*size:o+(j+1)*size]) for j in range(n)]
 def name(self,t,i):return txt(self.tables[t][i][:51]) if 0<=i<len(self.tables[t]) else ''
 def output(self):
  groups=collections.defaultdict(list)
  for t,(name,f,a) in self.entries.items():groups[name].append((a,t))
  files={}
  for name,entries in groups.items():
   data=bytearray()
   for a,t in sorted(entries):
    fmt=1 if t==6 and self.tables[t] and len(self.tables[t][0])==157 else self.entries[t][1]
    struct.pack_into('<iii',self.index,a+55,len(self.tables[t]),len(data),fmt)
    data.extend(b''.join(self.tables[t]))
   files[name]=bytes(data)
  files['index.dat']=bytes(self.index);return files

def read(path):
 if path.is_dir():return {p.name.lower():p.read_bytes() for p in path.iterdir() if p.suffix.lower()=='.dat'}
 with zipfile.ZipFile(path) as z:return {Path(n).name.lower():z.read(n) for n in z.namelist() if n.lower().endswith('.dat')}
NATIONS={'Soviet Union':'Russia','USSR':'Russia','East Germany':'Germany','West Germany':'Germany','Czechoslovakia':'Czech Republic','Burma':'Myanmar','Zaire':'Democratic Republic of Congo','Serbia and Montenegro':'Yugoslavia','Taiwan':'Chinese Taipei','North Yemen':'Yemen','South Yemen':'Yemen','Kampuchea':'Cambodia','U.S.S.R.':'Russia'}
CLUBS={'acmilan':'milan','fcbarcelona':'barcelona','fcbarcelonab':'barcelona','fcbarcelonac':'barcelona','barcelonab':'barcelona','barcelonac':'barcelona','torinofc':'torino','torinocalcio':'torino','internazionale':'inter','internazionalemilano':'inter','bayernmunchen':'bayernmunich','rscanderlecht':'anderlecht','ferencvarositc':'ferencvaros','asroma':'roma','ssclazio':'lazio'}
FEDERATIONS={'Soviet Union','USSR','Czechoslovakia','Yugoslavia','East Germany','West Germany'}
# Documented identities; changes are deliberately not inferred from filenames.
_facts=None
PERSON_NATIONS={}
FORMER_SOVIET={'Soviet Union','Commonwealth of Soviet States','Russia','Ukraine','Belarus','Estonia','Latvia','Lithuania','Georgia','Armenia','Azerbaijan','Kazakhstan','Uzbekistan','Tajikistan','Turkmenistan','Kyrgyzstan','Moldova'}
@functools.lru_cache(maxsize=200000)
def observations(full,country):
 if _facts is None:return ()
 return tuple(_facts.execute('SELECT o.dob,o.player,s.year,o.club FROM observations o JOIN sources s ON s.id=o.source WHERE o.full=? AND o.nation=?',(full,country)))

def canonical_birth(full,country,born,club):
 values=observations(full,country);counts=collections.Counter(r[0] for r in values if r[0] and (not born or r[0][5:]==born.isoformat()[5:] or (r[0][:4]==str(born.year) and abs((dt.date.fromisoformat(r[0])-born).days)<=1)))
 if not counts:return born
 ordered=counts.most_common();date,n=ordered[0]
 if n<2 or n<sum(counts.values())*.8 or (len(ordered)>1 and ordered[1][1]==n):return born
 current=CLUBS.get(norm(club),norm(club));matches=any(CLUBS.get(norm(r[3]),norm(r[3]))==current for r in values)
 if matches:return dt.date.fromisoformat(date)
 return born

BIRTH_FIXES={('attiliomaldera','Italy'):'1949-04-18',('carloancelotti','Italy'):'1959-06-10',('stevengerrard','England'):'1980-05-30',('alexferguson','Scotland'):'1941-12-31',('alexanderferguson','Scotland'):'1941-12-31',('alexanderchapmanferguson','Scotland'):'1941-12-31',('arsenewenger','France'):'1949-10-22'}
END_FIXES={('pierresinibaldi','France'):1956,('carloancelotti','Italy'):1992,('attiliomaldera','Italy'):1979,('johancruyff','Holland'):1984,('alfredodistefano','Spain'):1966,('levyashin','Russia'):1970,('alexferguson','Scotland'):1974,('alexanderferguson','Scotland'):1974,('alexanderchapmanferguson','Scotland'):1974,('arsenewenger','France'):1981,('paolomaldini','Italy'):2009}

def build(base,source,year,facts=None,club_sources=None):
 out=DB(read(base));src=DB(read(source));original_comp={t:b''.join(out.tables[t]) for t in (11,12,16)}
 report={'source':source.name,'year':year,'policy':'Gold competition formats; historical people; exact remapped references','birth_fixes':[],'excluded':[],'added_clubs':[],'unmapped_nations':[],'deduplicated':0}
 nations={norm(txt(r[4:55])):i for i,r in enumerate(out.tables[4])}
 def nation(n):return nations.get(norm(n),nations.get(norm(NATIONS.get(n,n)),-1))
 nm={i32(r):nation(txt(r[4:55])) for r in src.tables[4]}
 source_nation={i32(r):txt(r[4:55]) for r in src.tables[4]}
 # Make empty staff links before rebuilding all Gold and appended clubs.
 old_nc=len(out.tables[0]);nat_clubs=out.tables[1]
 for c in out.tables[0]+nat_clubs:
  for pos in STAFF_FIELDS:put(c,pos,-1)
 # Map source clubs against a unique name/country match. Historical federations
 # may match a uniquely named successor club across their former members.
 byname=collections.defaultdict(set)
 for j,c in enumerate(out.tables[0]):
  for field in (c[4:55],c[56:82]):
   key=norm(txt(field));byname[key].add(j)
 cm={};new_rows=[]
 union=[];current_prefix=0;source_paths=club_sources or [source]
 for ordinal,path in enumerate(source_paths):
  club_db=src if path==source else DB(read(path))
  if path==source:current_prefix=ordinal<<20
  cnames={i32(r):txt(r[4:55]) for r in club_db.tables[4]}
  for c in club_db.tables[0]:
   country=cnames.get(i32(c,83),'');union.append(((ordinal<<20)|i32(c),c,country,nation(country)))
 for sid,c,country,nid in union:
  keys=[norm(txt(c[4:55])),norm(txt(c[56:82]))];keys=[CLUBS.get(k,k) for k in keys]
  candidates=set()
  for k in keys:
   possible=byname.get(k,set());local={j for j in possible if i32(out.tables[0][j],83)==nid}
   if len(local)==1:candidates=local;break
   if country in FEDERATIONS and len(possible)==1:candidates=possible;break
  if len(candidates)==1:cm[sid]=next(iter(candidates));continue
  if nid<0:
   report['unmapped_nations'].append({'club':txt(c[4:55]),'nation':country});cm[sid]=-1;continue
  # Native template preserves Gold's invariants; this unlisted club does not
  # replace a competition member or change a league's size.
  template=next((r for r in out.tables[0] if i32(r,83)==nid),out.tables[0][0]);r=bytearray(template)
  j=len(out.tables[0]);put(r,0,j);r[4:55]=c[4:55];r[56:82]=c[56:82];put(r,83,nid)
  for pos in (87,91,96):put(r,pos,-1)
  r[128:130]=c[128:130]
  for pos in STAFF_FIELDS+list(range(179,191,4)):put(r,pos,-1)
  r[580]=0;out.tables[0].append(r);cm[sid]=j;new_rows.append(j)
  for k in keys:byname[k].add(j)
  report['added_clubs'].append({'source_id':sid,'id':j,'name':txt(c[4:55]),'nation':country})
 cm={i32(c):cm.get(current_prefix|i32(c),-1) for c in src.tables[0]}
 # Original national rows follow every ordinary club, including appended rows.
 delta=len(out.tables[0])-old_nc
 for r in out.tables[0][:old_nc]+nat_clubs:
  for pos in range(179,191,4):
   x=i32(r,pos)
   if x>=old_nc:put(r,pos,x+delta)
 for j,r in enumerate(nat_clubs):put(r,0,len(out.tables[0])+j)
 national_byname={norm(txt(r[4:55])):i32(r) for r in nat_clubs}
 for j,c in enumerate(src.tables[1]):
  key=norm(txt(c[4:55]));target=national_byname.get(key,-1)
  if target<0:
   sn=source_nation.get(i32(c,83),'');bn=NATIONS.get(sn,sn);target=national_byname.get(norm(bn),-1)
   if j>=len(src.tables[4]) and target>=0:target+=len(out.tables[4])
  cm[i32(c)]=target
 # The source name IDs are disjoint from Gold IDs; intern explicit strings.
 name_maps={};name_indexes={t:{txt(r[:51]):i for i,r in enumerate(out.tables[t])} for t in (13,14,15)}
 for t in (13,14,15):
  m={-1:-1}
  for j,row in enumerate(src.tables[t]):
   name=txt(row[:51]);idx=name_indexes[t].get(name)
   if idx is None:
    idx=len(out.tables[t]);r=bytearray(60);r[:len(name.encode('cp1252',errors='replace'))]=name.encode('cp1252',errors='replace');put(r,51,idx);put(r,55,nm.get(i32(row,55),-1));r[59]=1;out.tables[t].append(r);name_indexes[t][name]=idx
   m[j]=idx
  name_maps[t]=m
 # Only historical source people remain. Original modern people will be
 # considered by the separate chronological intake, not hidden in this base.
 people=[];pm={};seen={};variants=collections.defaultdict(list);original=[]
 for raw in src.tables[6]:
  sid=i32(raw);first=src.name(13,i32(raw,4));last=src.name(14,i32(raw,8));common=src.name(15,i32(raw,12));country=source_nation.get(i32(raw,26),'');nid=nm.get(i32(raw,26),-1);born=date_at(raw,16)
  if not last and common:first,last='',common
  full=norm(first+' '+last);fix=BIRTH_FIXES.get((full,NATIONS.get(country,country)))
  inferred=canonical_birth(full,NATIONS.get(country,country),born,txt(src.tables[0][i32(raw,57)][4:55]) if 0<=i32(raw,57)<len(src.tables[0]) else '')
  if not fix and inferred and inferred!=born:fix=inferred.isoformat()
  if fix:
   actual=dt.date.fromisoformat(fix)
   if born!=actual:report['birth_fixes'].append({'source_id':sid,'name':first+' '+last,'source':str(born),'corrected':fix})
   born=actual
  if not born or not last or nid<0:
   report['excluded'].append({'source_id':sid,'name':first+' '+last,'reason':'missing_identity_birth_or_nation'});continue
  r=bytearray(raw) if len(raw)==157 else bytearray(raw[:97]+b'\xff'*48+raw[97:101]+b'\xff'*4+raw[105:109])
  pid=i32(raw,145 if len(raw)==157 else 97);npid=i32(raw,153 if len(raw)==157 else 105)
  player=bytearray(src.tables[10][pid]) if 0<=pid<len(src.tables[10]) else None
  npc=bytearray(src.tables[9][npid]) if 0<=npid<len(src.tables[9]) else None
  end=END_FIXES.get((full,NATIONS.get(country,country)),0)
  # When a completed career precedes this epoch, retain the person's staff
  # role/profile if available, otherwise do not fabricate a player career.
  if player is not None and end and year>end:
   player=None
   if npc is None and facts:
    record=facts.execute('SELECT nonplayer FROM observations WHERE full=? AND nation=? AND np=1 ORDER BY source LIMIT 1',(full,NATIONS.get(country,country))).fetchone()
    if record:npc=bytearray(record[0]);r[61]=5
  if player is None and npc is None:
   report['excluded'].append({'source_id':sid,'name':first+' '+last,'reason':'no_playing_or_staff_role_for_epoch'});continue
  if player is not None and npc is None and end and facts:
   record=facts.execute('SELECT nonplayer FROM observations WHERE full=? AND nation=? AND np=1 ORDER BY source LIMIT 1',(full,NATIONS.get(country,country))).fetchone()
   if record:npc=bytearray(record[0])
  national_key=(full,born)
  earlier=PERSON_NATIONS.get(national_key)
  if earlier and earlier in FORMER_SOVIET and country in FORMER_SOVIET:nid=nation(earlier)
  if national_key not in PERSON_NATIONS and year-born.year>=(12 if player is not None else 18):PERSON_NATIONS[national_key]=country
  key=(full,born,nid)
  group=(norm(last),born,nid);first_fold=norm(first).split(' ')[0]
  candidates=[]
  for target in variants[group]:
   previous=people[target];pf=norm(previous[7]);common_old=norm(src.name(15,i32(previous[3],12)));common_new=norm(common)
   if first_fold and pf and min(len(first_fold),len(pf))>=3 and (first_fold.startswith(pf) or pf.startswith(first_fold)) or common_new and common_new in (previous[4],common_old) or common_old and common_old==full:candidates.append(target)
  if len(candidates)==1:key=(people[candidates[0]][4],born,nid)
  existing=seen.get(key)
  idx=existing if existing is not None else len(people);pm[sid]=idx;put(r,0,idx)
  for t,o in ((13,4),(14,8),(15,12)):put(r,o,name_maps[t].get(i32(raw,o),-1))
  if not first:put(r,4,-1)
  if not src.name(14,i32(raw,8)) and common:put(r,8,name_maps[14].get(-1,-1)) # corrected below through a surname row
  if i32(r,8)<0:
   t=14;idxname=name_indexes[t].get(last)
   if idxname is None:
    idxname=len(out.tables[t]);n=bytearray(60);encoded=last.encode('cp1252',errors='replace');n[:len(encoded)]=encoded;put(n,51,idxname);put(n,55,nid);n[59]=1;out.tables[t].append(n);name_indexes[t][last]=idxname
   put(r,8,idxname)
  setdate(r,16,born);struct.pack_into('<h',r,24,max(0,min(127,year-born.year)))
  put(r,26,nid);put(r,30,nm.get(i32(raw,30),-1));put(r,36,cm.get(i32(raw,36),-1));put(r,57,cm.get(i32(raw,57),-1))
  if player is None and r[61] in (11,12,13,15):r[61]=5 if npc is not None else 14
  for pos in (41,49):setdate(r,pos,dt.date(1900,1,1))
  setdate(r,62,dt.date(year,1,1));setdate(r,70,dt.date(min(2028,year+2),6,30));r[95]=3 if player is not None and npc is not None else 2 if player is not None else 1
  if existing is not None:
   prev=people[existing];report['deduplicated']+=1
   if prev[1] is None and player is not None:prev[0]=r;prev[1]=player;prev[3]=raw;prev[7]=first;prev[8]=last
   if prev[1] is not None and player is not None:
    from pool import best_player
    prev[1]=bytearray(best_player(bytes(prev[1]),bytes(player)))
   if prev[2] is None and npc is not None:prev[2]=npc
   prev[6]=max(prev[6],end);continue
  seen[key]=idx;variants[group].append(idx)
  people.append([r,player,npc,raw,full,born,end,first,last,country]);original.append(sid)
 out.tables[6]=[];out.tables[9]=[];out.tables[10]=[];out.tables[17]=[];out.tables[18]=[]
 # Rebuild source preferences, NP staff links and club rosters using new IDs.
 for idx,(r,p,n,raw,full,born,end,first,last,country) in enumerate(people):
  put(r,0,idx)
  for k in range(12):
   old=i32(raw,97+4*k) if len(raw)==157 else -1
   put(r,97+4*k,(cm if k<6 else pm).get(old,-1))
  if p is not None:put(p,0,len(out.tables[10]));put(r,145,len(out.tables[10]));out.tables[10].append(p)
  else:put(r,145,-1)
  put(r,149,-1)
  if n is not None:
   put(n,0,len(out.tables[9]));put(r,153,len(out.tables[9]));
   for off in range(35,67,4):put(n,off,pm.get(i32(n,off),-1) if i32(raw,153 if len(raw)==157 else 105)>=0 else -1)
   out.tables[9].append(n)
  else:put(r,153,-1)
  out.tables[6].append(r)
  cid=i32(r,57)
  if cid>=0:
   c=out.tables[0][cid] if cid<len(out.tables[0]) else nat_clubs[cid-len(out.tables[0])]
   job=r[61];slots={1:(191,1),2:(195,3),3:(195,3),4:(195,3),5:(207,1),6:(211,1),7:(211,1),8:(415,5),9:(435,7),10:(463,3),12:(207,1),13:(211,1),15:(415,5)}
   if n is not None and job in slots:
    start,count=slots[job]
    for off in range(start,start+count*4,4):
     if i32(c,off)<0:put(c,off,idx);break
   if p is not None:
    for off in range(215,415,4):
     if i32(c,off)<0:put(c,off,idx);break
 # Rebuild national staff posts as well as domestic club posts.
 for idx,r in enumerate(out.tables[6]):
  cid=i32(r,36);job=r[40]
  if cid<len(out.tables[0]) or cid>=len(out.tables[0])+len(nat_clubs) or i32(r,153)<0:continue
  c=nat_clubs[cid-len(out.tables[0])];slot={1:(191,1),2:(195,3),3:(195,3),4:(195,3),5:(207,1),6:(211,1),7:(211,1),8:(415,5),9:(435,7),10:(463,3),12:(207,1),13:(211,1),15:(415,5)}.get(job)
  if slot:
   for off in range(slot[0],slot[0]+slot[1]*4,4):
    if i32(c,off)<0:put(c,off,idx);break
 for h in src.tables[17]:
  sid=pm.get(i32(h,4),-1);cid=cm.get(i32(h,10),-1)
  if sid<0 or cid<0 or not 1800<=u16(h,8)<=year:continue
  r=bytearray(h);put(r,0,len(out.tables[17]));put(r,4,sid);put(r,10,cid);out.tables[17].append(r)
 for t in (19,20):out.tables[t]=[r for r in out.tables[t] if u16(r,8)<=year]
 # Future referees' biographical records are not part of historical actors;
 # keep the engine-required officials table unchanged, as with competitions.
 assert all(b''.join(out.tables[t])==v for t,v in original_comp.items())
 report.update(staff=len(people),players=len(out.tables[10]),nonplayers=len(out.tables[9]),clubs=len(out.tables[0]),native_competitions_unchanged=True)
 return out.output(),report,people

def staff_fallback(files,prior_files,year,people,report):
 """1970 source has no NPC profiles: retain the closest earlier staff source.
 One physical identity is reused when also listed as a player in 1970.
 """
 out=DB(files);prior=DB(prior_files);mapping={};by_identity={};families=collections.defaultdict(list)
 def key(db,r):return (norm(db.name(13,i32(r,4))+' '+db.name(14,i32(r,8))),date_at(r,16),i32(r,26))
 for j,r in enumerate(out.tables[6]):
  by_identity[key(out,r)]=j;families[(norm(out.name(14,i32(r,8))),date_at(r,16),i32(r,26))].append(j)
 indexes={t:{txt(r[:51]):i for i,r in enumerate(out.tables[t])} for t in (13,14,15)}
 additions=[]
 for j,r in enumerate(prior.tables[6]):
  npid=i32(r,153);born=date_at(r,16)
  if npid<0 or not born or year-born.year<18 or year-born.year>100:continue
  k=key(prior,r);country=txt(prior.tables[4][i32(r,26)][4:55]);end=END_FIXES.get((k[0],country),0)
  if end and year<=end:continue
  if k not in by_identity:
   first=norm(prior.name(13,i32(r,4)));poss=[]
   for candidate in families[(norm(prior.name(14,i32(r,8))),born,i32(r,26))]:
    other=norm(out.name(13,i32(out.tables[6][candidate],4)))
    if min(len(first),len(other))>=3 and (first.startswith(other) or other.startswith(first)):poss.append(candidate)
   if len(poss)==1:by_identity[k]=poss[0]
  if k in by_identity:mapping[j]=by_identity[k];continue
  nr=bytearray(r);idx=len(out.tables[6]);put(nr,0,idx);mapping[j]=idx;by_identity[k]=idx
  for t,o in ((13,4),(14,8),(15,12)):
   old=i32(r,o)
   if old<0:put(nr,o,-1);continue
   name=prior.name(t,old);target=indexes[t].get(name)
   if target is None:
    target=len(out.tables[t]);row=bytearray(prior.tables[t][old]);put(row,51,target);out.tables[t].append(row);indexes[t][name]=target
   put(nr,o,target)
  put(nr,145,-1);put(nr,149,-1);put(nr,153,-1);nr[95]=1
  if nr[61] in (11,12,13,15):nr[61]={12:5,13:6,15:8}.get(nr[61],8)
  for off in range(97,145,4):put(nr,off,-1)
  setdate(nr,62,dt.date(year,1,1));setdate(nr,70,dt.date(year+2,6,30));out.tables[6].append(nr);additions.append((j,idx))
  # Keep metadata aligned; these are staff-only, never new intake players.
  people.append([nr,None,None,r,k[0],born,0,prior.name(13,i32(r,4)),prior.name(14,i32(r,8)),txt(prior.tables[4][i32(r,26)][4:55])])
 for old,new in additions:
  src=prior.tables[6][old];nr=out.tables[6][new];np=bytearray(prior.tables[9][i32(src,153)]);put(np,0,len(out.tables[9]));put(nr,153,len(out.tables[9]));out.tables[9].append(np)
  for off in range(35,67,4):put(np,off,mapping.get(i32(np,off),-1))
  cid=i32(nr,57)
  if not 0<=cid<len(out.tables[0]):continue
  c=out.tables[0][cid];job=nr[61];slot={1:(191,1),2:(195,3),3:(195,3),4:(195,3),5:(207,1),6:(211,1),7:(211,1),8:(415,5),9:(435,7),10:(463,3)}.get(job)
  if slot:
   for off in range(slot[0],slot[0]+slot[1]*4,4):
    if i32(c,off)<0:put(c,off,new);break
 report['staff_fallback']={'source_year':1965,'added_staff':len(additions),'identity_matches_reused':len(mapping)-len(additions)};report['staff']=len(out.tables[6]);report['nonplayers']=len(out.tables[9]);return out.output()

def main():
 p=argparse.ArgumentParser();p.add_argument('--base',required=True,type=Path);p.add_argument('--sources',required=True,type=Path);p.add_argument('--output',required=True,type=Path);p.add_argument('--facts',type=Path);p.add_argument('--current',required=True,type=Path);args=p.parse_args();args.output.mkdir(parents=True,exist_ok=True)
 global _facts
 facts=sqlite3.connect(f'file:{args.facts}?mode=ro',uri=True) if args.facts else None
 _facts=facts
 club_sources=[args.sources/(name+'.zip') for name in ('1965-66','1970-71','1984-85','1993-94','1998-99')]
 summaries=[];prior_files=None
 for name,year in [('1965-66',1965),('1970-71',1970),('1984-85',1984),('1993-94',1993),('1998-99',1998)]:
  files,report,people=build(args.base,args.sources/(name+'.zip'),year,facts,club_sources)
  if year==1970 and prior_files is not None:files=staff_fallback(files,prior_files,year,people,report)
  if year==1965:prior_files=files
  dest=args.output/(name+'.zip')
  with zipfile.ZipFile(dest,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
   for fn,data in sorted(files.items()):
    info=zipfile.ZipInfo('Data/'+fn,(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED;z.writestr(info,data)
   z.writestr('Data/gold-careers.bin',b'GHTM0002'+b''.join(struct.pack('<II',person[6]|(65536 if person[1] is not None and person[2] is not None and i32(person[3],145 if len(person[3])==157 else 97)>=0 and i32(person[3],153 if len(person[3])==157 else 105)<0 else 0),person[6]+1 if person[6] and person[1] is not None and person[2] is not None and i32(person[3],153 if len(person[3])==157 else 105)<0 else 1965 if year==1970 and i>=report['staff']-report.get('staff_fallback',{}).get('added_staff',0) else year) for i,person in enumerate(people)));z.writestr('Data/player_setup.cfg',b'');z.writestr('Data/gold-historical-world.txt',f'GOLDHIST1\n{year}\n'.encode())
  report['source_archive_sha256']=hashlib.sha256((args.sources/(name+'.zip')).read_bytes()).hexdigest();report['archive_sha256']=hashlib.sha256(dest.read_bytes()).hexdigest();report['files']={n:{'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest()} for n,b in files.items()}
  (args.output/(name+'-audit.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n');summaries.append(report)
  print(name,report['staff'],report['players'],report['nonplayers'],'added clubs',len(report['added_clubs']),'excluded',len(report['excluded']),flush=True)
 from rebuild_pool import rebuild as rebuild_supplement
 rebuild_supplement(args.base,args.output,args.current,args.facts)
 (args.output/'manifest.json').write_text(json.dumps({'format':1,'competition_formats':'Gold','sources':summaries},ensure_ascii=False,indent=2)+'\n')
if __name__=='__main__':main()
