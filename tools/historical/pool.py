"""Build a chronological supplemental intake without altering the modern catalog."""
from pathlib import Path
import calendar,collections,datetime as dt,hashlib,json,struct,sys,unicodedata,zlib
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from tools.intake.catalog import best_player,best_personality

def norm(s):return ''.join(c for c in unicodedata.normalize('NFKD',s.casefold()) if c.isalnum() and not unicodedata.combining(c))
def text(r,o):return bytes(r[o:o+52]).split(b'\0',1)[0].decode('cp1252',errors='replace')
def ae_key(first,last,birth,country):
 if country not in {'denmark','norway','iceland','faroeislands','sweden','finland'}:return None
 a,b=norm(first),norm(last)
 if not a or not b or not any('æ' in n or 'ae' in n for n in (a,b)):return None
 return a.replace('æ','ae'),b.replace('æ','ae'),birth,country

class Pool:
 def __init__(self,current,facts):
  self.existing=set();self.existing_names=set();self.existing_ae=set();self.ae_aliases={};self.names=set();self.rows={};self.by_person=collections.defaultdict(list);self.facts=facts;self.stats=collections.Counter()
  token=(current/'current').read_text().strip();raw=(current/f'players-{token}.bin').read_bytes();n,size,crc=struct.unpack_from('<III',raw,12)
  assert raw[:8]==b'BOSINPK1' and size==432 and len(raw)==24+n*size and zlib.crc32(raw[24:])==crc
  for a in range(24,len(raw),432):
   r=raw[a:a+432];first,last=text(r,32),text(r,84)
   name=norm(first+' '+last);birth=struct.unpack_from('<HH',r,188);country=norm(text(r,300))
   self.existing.add((name,birth,country));self.existing_names.add((name,birth));self.names.add(name)
   alias=ae_key(first,last,birth,country) if not struct.unpack_from('<I',r,192)[0] else None
   if alias:self.existing_ae.add(alias)
 def add(self,first,last,common,born,country,club,club_country,attrs,personality,year,end,observations=()):
  if not born or not last:return
  key=(norm(first+' '+last),(born.year,(born-dt.date(born.year,1,1)).days),norm(country))
  alias=ae_key(first,last,key[1],key[2])
  if key in self.existing or alias in self.existing_ae or (country in {'Soviet Union','Commonwealth of Soviet States','West Germany','East Germany','Czechoslovakia','Yugoslavia'} and key[:2] in self.existing_names):self.stats['already_in_modern_pack']+=1;return
  related={'sovietunion','commonwealthofsovietstates','russia','ukraine','belarus','estonia','latvia','lithuania','georgia','armenia','azerbaijan','kazakhstan','uzbekistan','tajikistan','turkmenistan','kyrgyzstan','moldova'}
  german={'eastgermany','westgermany','germany'};czech={'czechoslovakia','czechrepublic','slovakia'}
  for earlier in self.by_person[key[:2]]:
   if any(key[2] in group and earlier[2] in group for group in (related,german,czech)):
    country=text(self.rows[earlier][0],300);key=earlier;break
  latest=max([year if year>=born.year+12 else 0]+[r[2] for r in observations if r[0]==born.isoformat() and r[1]])
  if not end and not latest:self.stats['no_confirmed_playing_year']+=1;return
  if alias:key=self.ae_aliases.get(alias,key)
  r=bytearray(432);r[:32]=hashlib.sha256(('gold-historical-person-v1\0'+key[0]+'|'+born.isoformat()+'|'+key[2]).encode()).digest()
  for off,value in [(32,first),(84,last),(136,common),(196,club),(248,club_country),(300,country)]:
   encoded=value.encode('cp1252',errors='replace')
   if len(encoded)>50 or b'\0' in encoded:self.stats['unrepresentable_record']+=1;return
   r[off:off+len(encoded)]=encoded
  struct.pack_into('<HHI',r,188,born.year,key[1][1],0);r[352:422]=best_player(bytes(attrs),bytes(attrs));r[422:430]=best_personality(bytes(personality),bytes(personality))
  struct.pack_into('<H',r,430,end if end else (0x8000|latest))
  if key in self.rows:
   prior,prior_year,prior_latest,prior_end=self.rows[key];r[352:422]=best_player(bytes(prior[352:422]),bytes(r[352:422]));r[422:430]=best_personality(bytes(prior[422:430]),bytes(r[422:430]));latest=max(latest,prior_latest);end=max(end,prior_end)
   original_spelling=bytes(r[32:188])
   if prior_year<=year:r[:352]=prior[:352]
   if alias:
    prior_ligature='æ' in (text(prior,32)+text(prior,84)).casefold()
    current_ligature='æ' in (first+last).casefold()
    if prior_ligature and not current_ligature:r[32:188]=prior[32:188]
    if current_ligature and not prior_ligature:r[32:188]=original_spelling
   struct.pack_into('<H',r,430,end if end else (0x8000|latest));self.rows[key]=(r,min(year,prior_year),latest,end);self.stats['merged_repeated_identity']+=1
  else:
   self.rows[key]=(r,year,latest,end);self.by_person[key[:2]].append(key)
   if alias:self.ae_aliases[alias]=key
 def write(self,path):
  occupied=set(self.names)
  for key,v in self.rows.items():
   r=v[0];legacy=hashlib.sha256(b'historical-player-v1\0'+(norm(text(r,32))+'|'+norm(text(r,84))).encode()).digest()
   display=norm(text(r,32)+' '+text(r,84))
   if display in occupied:r[:32]=hashlib.sha256(b'historical-person-qualified-v1\0'+legacy+bytes(r[188:192])+norm(text(r,300)).encode()+b'\0').digest()
   else:r[:32]=legacy;occupied.add(display)
  rows=sorted((v[0] for v in self.rows.values()),key=lambda r:r[:32]);assert len({bytes(r[:32]) for r in rows})==len(rows)
  body=b''.join(rows);header=b'BOSINPK1'+struct.pack('<4I',1,len(rows),432,zlib.crc32(body));path.write_bytes(header+body)
  report={'players':len(rows),'bytes':len(header)+len(body),'sha256':hashlib.sha256(header+body).hexdigest(),'policy':'Known completed career ends when documented; otherwise new admissions stop after the latest evidenced playing year. Observation is not represented as a retirement date. Already active saved actors are never forcibly retired.','counts':dict(self.stats)}
  # A native editable bundle lets CSV corrections/deletions keep their normal
  # transactional semantics. No accepted-source audit or private save is copied.
  generation=hashlib.sha256(header+body).hexdigest()[:16];bundle=path.parent/'HistoricalImports';bundle.mkdir(exist_ok=True)
  digest=hashlib.sha256(header+body).digest();meta=digest+b'Gold historical databases / original 3.9.68'.ljust(1024,b'\0')+b'\0'*8
  profiles=bytearray()
  by_identity={bytes(v[0][:32]):v for v in self.rows.values()}
  for r in rows:
   year=by_identity[bytes(r[:32])][1];flags=64 if not r[196] else 0;profiles.extend(r+struct.pack('<4I',year*10000+701,year,year*10000+701,flags))
  content=digest+profiles+meta;catalog=b'GLDIMP01'+struct.pack('<6I',3,len(rows),1,448,zlib.crc32(content),0)+content
  (bundle/f'catalog-{generation}.dat').write_bytes(catalog);(bundle/f'players-{generation}.bin').write_bytes(header+body);(bundle/'current').write_text(generation+'\n')
  report['generation']=generation;report['catalog_sha256']=hashlib.sha256(catalog).hexdigest()
  path.with_suffix('.json').write_text(json.dumps(report,indent=2)+'\n');return report
