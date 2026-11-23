#!/usr/bin/env python3
"""Prepare the Italian and Uruguayan 1900-1910 add-on without touching correction CSVs."""
from pathlib import Path
import collections,datetime as dt,hashlib,json,re,struct,zipfile,zlib
from early_football import norm,cp,clubkey,attributes
from build_worlds import DB,read,txt,i32
from historical_ratings import assess
ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'packaging/early-football-1900-1910'

def build():
    people=json.loads((OUT/'profiles.json').read_text())
    ratings={p['name']:assess(p) for p in json.loads((OUT/'rating-evidence.json').read_text())}
    references=json.loads((OUT/'club-references.json').read_text())
    db=DB(read(ROOT/'packaging/historical-worlds/1965-66.zip'))
    known=collections.defaultdict(set)
    for c in db.tables[0]:
        ni=i32(c,83)
        if 0<=ni<len(db.tables[4]):
            for label in (txt(c[4:55]),txt(c[56:82])):
                if label:known[(clubkey(label),txt(db.tables[4][ni][4:55]))].add(txt(c[4:55]))
    registry=json.loads((ROOT/'packaging/historical-clubs/clubs.json').read_text())
    # The shipped TSV also contains clubs added after the JSON snapshot.
    # Preserve every installed registration in this cumulative add-on.
    registered={(c['name'],c['nation']) for c in registry['clubs']}
    for line in (ROOT/'packaging/historical-clubs/clubs.tsv').read_text(encoding='cp1252').splitlines()[1:]:
        name,short,country,reputation=line.split('\t')
        if (name,country) not in registered:
            registry['clubs'].append({'name':name,'short_name':short,'nation':country,'reputation':int(reputation),'competitions':[],'source_names':[]})
            registered.add((name,country))
    for c in registry['clubs']:
        for label in [c['name'],*c.get('source_names',[])]:known[(clubkey(label),c['nation'])].add(c['name'])
    aliases={'AC Milan':'Milan','Inter':'Internazionale','San Gallo':'St. Gallen','Grasshopper':'Grasshoppers','Bruhl':'Brühl','Greuther Furth':'Greuther Fürth','Montriond Lausanne':'Lausanne','Genoa II':'Genoa','Juventus II':'Juventus'}
    resolved={};newclubs=[]
    def resolve(label):
        if label in resolved:return resolved[label]
        original=label;ref=references.get(label)
        if not ref:return None
        country=ref['country'];label=ref.get('canonical',aliases.get(label,label))
        candidates=set().union(*(known.get((clubkey(v),country),set()) for v in (label,original)))
        if len(candidates)>1:return None
        if candidates:name=next(iter(candidates))
        else:
            name=cp(label)
            if len(name.encode('cp1252'))>50:return None
            record={'name':name,'nation':country,'short_name':name.encode('cp1252')[:25].decode('cp1252'),'reputation':2000,'competitions':[],'players':[],'source_names':[original],'country_basis':ref['source']}
            registry['clubs'].append(record);newclubs.append(record);known[(clubkey(label),country)].add(name)
        resolved[original]=(name,country);return resolved[original]
    # Resolve all explicitly sourced clubs, including reserves through parents.
    for label in references:resolve(label)
    prior=ROOT/'packaging/missing-players-2.22/EarlyFootballImports'
    generation=(prior/'current').read_text().strip();cat=(prior/f'catalog-{generation}.dat').read_bytes()
    n,ns,size=struct.unpack_from('<3I',cat,12)
    if size!=448:raise ValueError('Unexpected catalog layout')
    body=cat[32+ns*32:32+ns*32+n*448];rows=[body[a:a+448] for a in range(0,len(body),448)]
    ids={r[:32] for r in rows};added=[]
    for p in people:
        if p['status']!='new':continue
        parts=p['name'].rsplit(' ',1);first=cp(p.get('first_name',parts[0] if len(parts)>1 else ''));last=cp(p.get('surname',parts[-1]))
        if not last:first,last='',cp(p['name'])
        born=dt.date.fromisoformat(p['birth_date']);r=bytearray(432)
        firstclub=min(p['career'],key=lambda c:c['start'])['club'] if p['career'] else p.get('initial_club','');club=resolve(firstclub)
        for off,value in ((32,first),(84,last),(136,''),(196,club[0] if club else ''),(248,club[1] if club else ''),(300,p['nation'])):
            b=value.encode('cp1252')
            if len(b)>50:raise ValueError((p['name'],value))
            r[off:off+len(b)]=b
        struct.pack_into('<HHI',r,188,born.year,(born-dt.date(born.year,1,1)).days,0)
        rating=ratings[p['name']];ca=rating['ca'];profile,skills=attributes(p['roles'],ca,p['name']);struct.pack_into('<h',profile,7,rating['pa']);r[352:422]=profile
        r[422:430]=bytes((12,12,16,12,12,13,12,12));struct.pack_into('<H',r,430,p.get('playing_end_year') or 0)
        identity=hashlib.sha256(b'historical-player-v1\0'+(norm(first)+'|'+norm(last)).encode()).digest()
        if identity in ids:identity=hashlib.sha256(b'historical-person-dob-v1\0'+identity+r[188:192]+norm(p['nation']).encode()+b'\0').digest()
        if identity in ids:raise ValueError('Repeated identity: '+p['name'])
        ids.add(identity);r[:32]=identity;year=p['first_playing_year']
        rows.append(bytes(r)+struct.pack('<4I',year*10000+101,year,year*10000+101,0 if club else 64))
        added.append({**p,'identity':identity.hex(),'club':club[0] if club else '', 'club_nation':club[1] if club else '', 'source_initial_club':firstclub,'ca':ca,'pa':rating['pa'],'attributes':skills,'attribute_policy':rating['policy']})
    rows.sort(key=lambda r:r[:32]);payload=b''.join(r[:432] for r in rows)
    pack=b'BOSINPK1'+struct.pack('<4I',1,len(rows),432,zlib.crc32(payload))+payload
    digest=hashlib.sha256(pack).digest();gen=digest.hex()[:16];meta=digest+b'Italian club football 1900-1910; sourced season rosters and biographies'.ljust(1024,b'\0')+bytes(8)
    payload=digest+b''.join(rows)+meta;catalog=b'GLDIMP01'+struct.pack('<6I',3,len(rows),1,448,zlib.crc32(payload),0)+payload
    bundle=OUT/'EarlyFootballImports';bundle.mkdir(exist_ok=True)
    for name,data in ((f'players-{gen}.bin',pack),(f'catalog-{gen}.dat',catalog),('current',(gen+'\n').encode())):(bundle/name).write_bytes(data)
    (OUT/'players.json').write_text(json.dumps(added,ensure_ascii=False,indent=2)+'\n')
    clubs=OUT/'HistoricalClubs';clubs.mkdir(exist_ok=True)
    (clubs/'clubs.json').write_text(json.dumps(registry,ensure_ascii=False,indent=2)+'\n')
    with (clubs/'clubs.tsv').open('w',encoding='cp1252',newline='\n') as f:
        f.write('GOLDEXTRACLUBS1\n')
        for c in sorted(registry['clubs'],key=lambda c:(c['nation'],c['name'])):f.write('\t'.join((cp(c['name']),cp(c['short_name']),c['nation'],str(c['reputation'])))+'\n')
    # Prepare dated overlays for every verified biography, including profiles
    # already distributed. Untouched source intervals remain byte-identical.
    edits=collections.defaultdict(list)
    existing=json.loads((OUT/'existing-index.json').read_text())
    for p in people:
        born=dt.date.fromisoformat(p['birth_date']);names=set(p['aliases']+[p['name']]);nation=p['nation']
        for old in existing:
            if old['birth_date']==p['birth_date'] and any(norm(n)==norm(old['name']) for n in names):names.add(old['name']);nation=old['nation']
        events=[]
        for c in p['career']:
            target=resolve(c['club'])
            if not target:continue
            # Early Italian championships were annual; from 1909/10 the
            # usual seasonal boundary is used. Unknown days stay estimated.
            start=c['start']*10000+(101 if target[1]=='Uruguay' or (target[1]=='Italy' and c['start']<1909) else 701)
            end=c['end']*10000+(101 if target[1]=='Uruguay' or (target[1]=='Italy' and c['end']<1909) else 701) if c['end']>c['start'] else start+10000
            events.append((start,end,target))
        for name in names:edits[(norm(cp(name)),str(born.year),str((born-dt.date(born.year,1,1)).days),norm(nation))].extend(events)
    data=ROOT/'packaging/historical-careers/careers.tsv'
    groups=collections.defaultdict(list);unchanged=[]
    with data.open(encoding='cp1252') as f:
        for line in f:
            if line.startswith('#'):continue
            v=line.rstrip('\r\n').split('\t');key=(norm(v[0]),v[1],v[2],norm(v[3]))
            if key in edits:groups[key].append(v)
            else:unchanged.append(line)
    timeline=OUT/'HistoricalCareers';timeline.mkdir(exist_ok=True)
    with (timeline/'careers.tsv').open('w',encoding='cp1252',newline='\n') as f:
        f.write('# GOLDCAREERS1\tGold 2.22 plus sourced Italian and Uruguayan 1900-1910 careers\n');f.writelines(unchanged)
        for key,events in sorted(edits.items()):
            values=groups.get(key,[]);points={int(v[4]):(v[6],v[7]) for v in values}
            for start,end,target in events:
                for at in list(points):
                    if start<=at<end:del points[at]
                points[start]=target
            profile=next((p for p in people if p['birth_date'].startswith(key[1]+'-') and norm(p['nation'])==key[3] and any(norm(cp(n))==key[0] for n in p['aliases']+[p['name']])),None)
            if values:label=values[0][0];country=values[0][3]
            elif profile:label=cp(profile['name']);country=profile['nation']
            else:continue
            seq=[]
            for at,target in sorted(points.items()):
                if not seq or seq[-1][1]!=target:seq.append((at,target))
            for i,(at,(cl,cn)) in enumerate(seq):
                until=seq[i+1][0] if i+1<len(seq) else 99991231
                f.write('\t'.join((label,key[1],key[2],country,str(at),str(until),cl,cn))+'\n')
    report={'generation':gen,'new_players':len(added),'preserved_players':n,'total_players':len(rows),'new_historical_clubs':len(newclubs),'club_registry_entries':len(registry['clubs']),'players_sha256':digest.hex(),'catalog_sha256':hashlib.sha256(catalog).hexdigest(),'careers_sha256':hashlib.sha256((timeline/'careers.tsv').read_bytes()).hexdigest(),'unresolved_initial_clubs':[p['name'] for p in added if not p['club']],'errors_csv':'not generated or reopened','requires':'Gold 2.22; new game for new actors'}
    for dest in (OUT/'manifest.json',clubs/'manifest.json',timeline/'manifest.json'):dest.write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    with zipfile.ZipFile(timeline/'careers.tsv.zip','w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as z:z.write(timeline/'careers.tsv','careers.tsv')
    print(json.dumps(report,ensure_ascii=False,indent=2))

if __name__=='__main__':build()
