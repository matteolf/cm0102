#!/usr/bin/env python3
"""Add exactly 1,000 sourced people without recreating any corrections CSV."""
from pathlib import Path
import argparse,collections,datetime as dt,hashlib,json,struct,zlib
from early_football import norm,cp,clubkey,CLUB_ALIASES,attributes,STAR_RATINGS
from build_worlds import DB,read,txt,i32

def build(research,baselines,previous,world,registry,output):
    existing=collections.defaultdict(set)
    for path in baselines+[previous]:
        with path.open('rb') as f:
            h=f.read(24)
            if h[:8]!=b'BOSINPK1':raise ValueError(path)
            while r:=f.read(432):
                if len(r)!=432:raise ValueError('truncated baseline')
                year,day=struct.unpack_from('<HH',r,188)
                dob=(dt.date(year,1,1)+dt.timedelta(days=day)).isoformat()
                a,b,c=[txt(r[o:o+52]) for o in (32,84,136)]
                for n in (a+' '+b,c):
                    if n.strip():existing[norm(n)].add(dob)
    db=DB(read(world));nations={norm(txt(r[4:55])):txt(r[4:55]) for r in db.tables[4]}
    clubs=collections.defaultdict(set)
    for r in db.tables[0]:
        ni=i32(r,83)
        if 0<=ni<len(db.tables[4]):
            for label in (txt(r[4:55]),txt(r[56:82])):
                if label:clubs[clubkey(label)].add((txt(r[4:55]),txt(db.tables[4][ni][4:55])))
    for c in json.loads(registry.read_text())['clubs']:
        for label in [c['name'],*c.get('source_names',[])]:clubs[clubkey(label)].add((c['name'],c['nation']))
    accepted=[];added=[];stats=collections.Counter();seen=set();ids=set()
    for p in sorted(json.loads(research.read_text()),key=lambda p:(p['first_playing_year'],p['birth_date'],p['name'])):
        aliases={norm(cp(n)) for n in p['aliases']+[p['name']]}
        born=dt.date.fromisoformat(p['birth_date']);nt=nations.get(norm(p['nation']))
        if not nt:stats['unmapped_nationality']+=1;continue
        if any(n in existing and any(abs(int(d[:4])-born.year)<=3 for d in existing[n]) for n in aliases):stats['existing_or_birth_conflict']+=1;continue
        if any((n,p['birth_date']) in seen for n in aliases):stats['duplicate_alias']+=1;continue
        firstclub=min(p['career'],key=lambda c:c['start'])['club']
        key=clubkey(firstclub);options=set().union(*(clubs.get(k,set()) for k in (key,CLUB_ALIASES.get(key,'')) if k))
        club=next(iter(options)) if len(options)==1 else None
        display=cp(p['name']);parts=display.split(' ',1);first,last=parts if len(parts)==2 else ('',display)
        ca=STAR_RATINGS.get(norm(display),min(166,126+min(24,(p.get('caps') or 0)//2)))
        profile,skills=attributes(p['roles'],ca,display);r=bytearray(432)
        for off,value in ((32,first),(84,last),(136,display if not first else ''),(196,club[0] if club else ''),(248,club[1] if club else ''),(300,nt)):
            encoded=cp(value).encode('cp1252')
            if len(encoded)>50:break
            r[off:off+len(encoded)]=encoded
        else:
            struct.pack_into('<HHI',r,188,born.year,(born-dt.date(born.year,1,1)).days,0)
            r[352:422]=profile;r[422:430]=bytes((12,12,16,12,12,13,12,12))
            # Unknown retirement is deliberately not inferred from a truncated biography.
            end=p.get('playing_end_year') or 0
            struct.pack_into('<H',r,430,end)
            identity=hashlib.sha256(b'historical-player-v1\0'+(norm(first)+'|'+norm(last)).encode()).digest()
            if identity in ids:stats['identity_collision']+=1;continue
            r[:32]=identity;ids.add(identity)
            flags=0 if club else 64;year=p['first_playing_year']
            added.append((bytes(r),struct.pack('<4I',year*10000+701,year,year*10000+701,flags)))
            accepted.append({**p,'name':display,'nationality':nt,'club':club[0] if club else '', 'club_nation':club[1] if club else '', 'club_basis':'unique existing club identity' if club else 'unresolved first club; no guessed country','identity':identity.hex(),'ca':ca,'pa':min(198,ca+6),'attributes':skills,'attribute_policy':'Editorial estimate consistent with the 2.17 policy; not a historical measurement.'})
            for n in aliases:seen.add((n,p['birth_date']))
            stats['assigned_club' if club else 'unresolved_club_free_agent']+=1
            if len(added)==1000:break
    if len(added)!=1000:raise ValueError(f'Only {len(added)} verified new identities')
    raw=previous.read_bytes();oldrows=[raw[o:o+432] for o in range(24,len(raw),432)]
    # Retain the complete, corrected 2.18 bundle byte-for-byte; local edits win in sync.
    oldgen=previous.stem.split('-',1)[1];cat=(previous.parent/f'catalog-{oldgen}.dat').read_bytes()
    oldn=struct.unpack_from('<I',cat,12)[0];ns=struct.unpack_from('<I',cat,16)[0]
    oldrecords=cat[32+32*ns:32+32*ns+448*oldn]
    combined=[(oldrecords[o:o+432],oldrecords[o+432:o+448]) for o in range(0,len(oldrecords),448)]+added
    combined.sort(key=lambda v:v[0][:32]);body=b''.join(r for r,_ in combined)
    if len({r[:32] for r,_ in combined})!=len(combined):raise ValueError('Collision with existing bundle')
    pack=b'BOSINPK1'+struct.pack('<4I',1,len(combined),432,zlib.crc32(body))+body
    digest=hashlib.sha256(pack).digest();gen=digest.hex()[:16]
    meta=digest+b'Early football: 1000 revision-pinned additions; preserves Gold 2.18 people'.ljust(1024,b'\0')+b'\0'*8
    content=digest+b''.join(r+tail for r,tail in combined)+meta
    catalog=b'GLDIMP01'+struct.pack('<6I',3,len(combined),1,448,zlib.crc32(content),0)+content
    output.mkdir(parents=True,exist_ok=True);bundle=output/'EarlyFootballImports';bundle.mkdir(exist_ok=True)
    for name,value in ((f'players-{gen}.bin',pack),(f'catalog-{gen}.dat',catalog),('current',(gen+'\n').encode())):(bundle/name).write_bytes(value)
    (output/'players.json').write_text(json.dumps(accepted,ensure_ascii=False,indent=2)+'\n')
    report={'new_players':1000,'preserved_players':len(oldrows),'total_players':len(combined),'generation':gen,'players_sha256':digest.hex(),'catalog_sha256':hashlib.sha256(catalog).hexdigest(),'counts':dict(stats),'errors_csv':'not generated or reopened','previous_generation':oldgen,'baseline_packs':[{'file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in baselines]}
    (output/'manifest.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(report,indent=2))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--research',type=Path,required=True);p.add_argument('--baseline',type=Path,action='append',required=True);p.add_argument('--previous',type=Path,required=True);p.add_argument('--world',type=Path,required=True);p.add_argument('--registry',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();build(a.research,a.baseline,a.previous,a.world,a.registry,a.output)
