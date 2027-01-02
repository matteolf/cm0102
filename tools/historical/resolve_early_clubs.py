#!/usr/bin/env python3
"""Resolve confirmed aliases and build a native registry of unlisted clubs.
No competition is added. Player profiles, identities and biographies are kept.
"""
from pathlib import Path
import argparse,collections,csv,hashlib,json,re,struct,sys,unicodedata,zlib
from early_football import DB,read,txt,i32,norm,cp,clubkey
ROOT=Path(__file__).resolve().parents[2]
def key(s):
 s=s.translate(str.maketrans({'ł':'l','Ł':'L','ø':'o','Ø':'O'}))
 value=norm(''.join(w for w in re.findall(r'[^\W_]+',s.casefold()) if w not in {'fc','cf','sc','sk','fk','ac','as','afc','bk','cs','ca','cd','sv','tsv','us','if','club','clube','football','futbol','futebol','calcio','klub','nogometni','de','del','du','des','f','c','s','k','a'}))
 return value.replace('wien','vienna').replace('bucuresti','bucharest')
def render(s):return cp(s.translate(str.maketrans({'ł':'l','Ł':'L','ø':'o','Ø':'O'})))
# Only confirmed spelling variants, scoped to the same nation. Do not remove
# legal prefixes/suffixes from arbitrary names (different clubs may share them).
CATALOG_ALIASES={
 ('Royal Antwerp FC','Belgium'):'Royal Antwerp F.C.',
 ('Royal Standard Club Liege','Belgium'):'Royal Standard Club Liège',
 ('RCD Espanyol','Spain'):'R.C.D. Espanyol',
}
# Keep these explicit federation-scoped keys aligned with club_aliases.h.
# Unlike key(), this does not remove legal prefixes or reserve/age suffixes.
TRANSLATIONS={
 'Germany':{
  'Bayern Munich':('fcbayernmunchen','bayernmunchen','bayernmunich','fcbayernmunich','bayernmonaco','fcbayernmonaco','bayernmonacodibaviera','bayern'),
  '1. FC Koln':('1fckoln','fckoln','1fccologne','fccologne','cologne','colonia','fccolonia','1fccolonia'),
  'Borussia Monchengladbach':('borussiamonchengladbach','borussiamgladbach','borussiamoenchengladbach'),
 },
 'Czech Republic':{'AC Sparta Praha':('acspartapraha','acspartaprag','spartapraha','spartaprague','spartaprag','spartapraga','acspartaprague','acspartapraga')},
 'Spain':{'R.C.D. Espanyol':('rcdespanyol','espanyol','espanyolbarcelona','rcdespanyolbarcelona')},
 'Italy':{'F.C. Internazionale Milano':('fcinternazionalemilano','fcinternazionalemilan','internazionale','intermilan','intermilano','internazionalemilan','internazionalemilano','inter')},
 'Portugal':{'Sporting CP':('sportingcp','sportingportugal','sportinglisbon','sportinglisboa','sportinglisbona')},
}
FEDERATIONS={'Germania':'Germany','Deutschland':'Germany','Italia':'Italy','Spagna':'Spain','Portogallo':'Portugal','Repubblica Ceca':'Czech Republic','Czechia':'Czech Republic'}
def canonical_catalog_club(target):
 name,country=target
 federation=FEDERATIONS.get(country,country)
 k=''.join(c for c in unicodedata.normalize('NFD',name.lower()) if not unicodedata.combining(c) and c not in ". -'’")
 for canonical,aliases in TRANSLATIONS.get(federation,{}).items():
  if k in aliases:return canonical,federation
 return (CATALOG_ALIASES.get((name,country),name),country)
def run(source,world,out):
 data=DB(read(world));nations={txt(r[4:55]) for r in data.tables[4]};clubs=[];exact=collections.defaultdict(set)
 for c in data.tables[0]:
  ni=i32(c,83)
  if ni<0 or ni>=len(data.tables[4]):continue
  row=(txt(c[4:55]),txt(data.tables[4][ni][4:55]));clubs.append((row,key(row[0]),key(txt(c[56:82]))))
  for n in (row[0],txt(c[56:82])):
   if key(n):exact[key(n)].add(row)
 decisions=json.loads((source/'club-decisions.json').read_text());confirmed={key(d['source']):d for d in decisions['confirmed_by_user']};players=json.loads((source/'players.json').read_text());registry={};changes=[];retained=0
 for p in players:
  if p['club']:continue
  options=[n for n in p['source_clubs'] if n]
  if not options:retained+=1;continue
  raw=options[0];k=key(raw);decision=confirmed.get(k);target=None;reason=''
  common={('intermilan','Italy'):'Inter',('palmeiras','Brazil'):'Sociedade Esportiva Palmeiras',('internacional','Brazil'):'Sport Club Internacional'}
  canonical=common.get((k,p['nationality']))
  if canonical:
   matches=[r for r,full,short in clubs if r[1]==p['nationality'] and (r[0]==canonical or short==key(canonical))]
   if len(matches)==1:target=matches[0];reason='canonical_club_name'
  if decision:
   wanted=(decision['target'],decision['nation']);assert wanted[1] in nations
   if wanted in {v[0] for v in clubs}:target=wanted;reason=decision['kind']
   elif decision['kind']=='create_if_absent':target=wanted;reason='create'
   else:raise ValueError('Confirmed target missing: '+str(wanted))
  elif not target:
   candidates=exact.get(k,set());local={c for c in candidates if c[1]==p['nationality']}
   if len(local)==1:target=next(iter(local));reason='exact_domestic_name'
   elif len(candidates)==1:target=next(iter(candidates));reason='unique_existing_name'
   elif len(k)>=6:
    expanded={row for row,full,short in clubs if full.endswith(k) or k.endswith(full) and len(full)>=8}
    local={c for c in expanded if c[1]==p['nationality']}
    if len(local)==1:target=next(iter(local));reason='unique_full_name_domestic'
    elif len(expanded)==1:target=next(iter(expanded));reason='unique_full_name'
   if not target:
    first=key(raw.split()[0]);abbreviated={r for r,full,short in clubs if r[1]==p['nationality'] and len(first)>=3 and short==first}
    if len(abbreviated)==1:target=next(iter(abbreviated));reason='unique_domestic_short_name_with_city'
  if not target:
   country={'dfcprag':'Czechoslovakia','gradanskizagreb':'Croatia','haskzagreb':'Croatia','concordiazagreb':'Croatia'}.get(k,p['nationality']);assert country in nations
   target=(render(raw),country);reason='create_roster_domestic';assert 0<len(target[0].encode('cp1252'))<=50
  if reason.startswith('create'):target=canonical_catalog_club(target)
  old=(p['club'],p['club_nation']);p['club'],p['club_nation']=target
  p['club_resolution']={'source_name':raw,'decision':reason,'sources':p['sources']}
  if reason.startswith('create'):
   r=registry.setdefault(target,{'name':target[0],'nation':target[1],'short_name':target[0][:25],'reputation':2000,'competitions':[],'players':[],'source_names':set(),'country_basis':'user_confirmed' if decision else 'domestic club in the source tournament roster; subject to later historical verification'})
   r['players'].append(p['identity']);r['source_names'].add(raw)
  changes.append({'identity':p['identity'],'name':p['name'],'from_club':old[0],'from_club_nation':old[1],'to_club':target[0],'to_club_nation':target[1],'source_club':raw,'reason':reason})
 out.mkdir(parents=True,exist_ok=True)
 for r in registry.values():r['source_names']=sorted(r['source_names'])
 records=sorted(registry.values(),key=lambda r:(r['nation'],r['name']))
 targets={canonical_catalog_club((p['club'],p['club_nation'])) for p in players if p['club']}
 text='GOLDEXTRACLUBS1\n'+''.join(f"{name}\t{name[:25]}\t{country}\t2000\n" for name,country in sorted(targets,key=lambda v:(v[1],v[0])))
 (out/'clubs.tsv').write_bytes(text.encode('cp1252'))
 (out/'clubs.json').write_text(json.dumps({'schema':1,'clubs':records,'updates':changes,'remaining_genuine_free_agents':retained},ensure_ascii=False,indent=2)+'\n')
 # Read the shipped catalogue, retaining the exact native bytes and identities.
 bundle=source/'EarlyFootballImports';token=(bundle/'current').read_text().strip();cat=(bundle/f'catalog-{token}.dat').read_bytes();n,ns,size=struct.unpack_from('<III',cat,12);assert size==448
 rows=bytearray(cat[32+32*ns:32+32*ns+n*448]);byid={r['identity']:r for r in players}
 for i in range(n):
  at=i*448;p=byid[rows[at:at+32].hex()]
  rows[at+196:at+300]=bytes(104)
  for off,value in ((196,p['club']),(248,p['club_nation'])):
   encoded=value.encode('cp1252');assert len(encoded)<=50;rows[at+off:at+off+len(encoded)]=encoded
  flags=struct.unpack_from('<I',rows,at+444)[0]
  if p['club']:flags&=~64
  struct.pack_into('<I',rows,at+444,flags)
 packbody=b''.join(rows[i*448:i*448+432] for i in range(n));pack=b'BOSINPK1'+struct.pack('<4I',1,n,432,zlib.crc32(packbody))+packbody;digest=hashlib.sha256(pack).digest();gen=digest.hex()[:16];meta=digest+b'Gold historical club assignments; user decisions and unlisted clubs'.ljust(1024,b'\0')+bytes(8);body=digest+rows+meta;catalog=b'GLDIMP01'+struct.pack('<6I',3,n,1,448,zlib.crc32(body),0)+body
 dest=out/'EarlyFootballImports';dest.mkdir(exist_ok=True)
 for name,b in ((f'players-{gen}.bin',pack),(f'catalog-{gen}.dat',catalog),('current',(gen+'\n').encode())):(dest/name).write_bytes(b)
 with (out/'Assegnazioni.csv').open('w',encoding='utf-8-sig',newline='') as f:
  w=csv.writer(f,delimiter=';',lineterminator='\n');w.writerow(['Giocatore','Squadra sorgente','Squadra Gold','Paese','Criterio'])
  for r in changes:w.writerow([r['name'],r['source_club'],r['to_club'],r['to_club_nation'],r['reason']])
 (out/'players.json').write_text(json.dumps(players,ensure_ascii=False,indent=2)+'\n');report={'generation':gen,'players':n,'club_assignments_corrected':len(changes),'new_unaffiliated_clubs':len(records),'remaining_genuine_free_agents':retained,'players_sha256':digest.hex(),'catalog_sha256':hashlib.sha256(catalog).hexdigest()};(out/'manifest.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--source',type=Path,default=ROOT/'packaging/early-football');p.add_argument('--world',type=Path,default=ROOT/'packaging/historical-worlds/1965-66.zip');p.add_argument('--output',required=True,type=Path);a=p.parse_args();run(a.source,a.world,a.output)
