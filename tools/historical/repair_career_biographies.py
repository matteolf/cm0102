#!/usr/bin/env python3
"""Repair prepared timelines offline; preserve unrelated actors and genuine ambiguities."""
import argparse,collections,datetime as dt,hashlib,json,os,zipfile
from pathlib import Path
from build_career_timeline import career_club_options,biography_interval
from early_football import norm,clubkey
from build_worlds import NATIONS

def identity(v):return norm(v[0]),int(v[1]),int(v[2]),norm(v[3])
def fields(line):
    if line.startswith(b'#'):return None
    v=line.decode('cp1252').rstrip('\r\n').split('\t')
    return v if len(v)==8 else None

def repair(path,biographies):
    clubs=collections.defaultdict(set)
    with zipfile.ZipFile(path) as z,z.open('careers.tsv') as f:
        for line in f:
            v=fields(line)
            if not v:continue
            for name in (v[6],):
                k=clubkey(name)
                if k:clubs[k].add((v[6],v[7]))
    overrides=collections.defaultdict(list)
    for bio in biographies:
        for p in json.loads(bio.read_text()):
            if not p.get('birth_date'):continue
            born=dt.date.fromisoformat(p['birth_date']);nation=p.get('nationality',p.get('nation',''))
            nation=NATIONS.get(nation,nation)
            if not nation:continue
            spans=[]
            for c in p.get('career',[]):
                y=c.get('start');label=c.get('club','')
                if not isinstance(y,int) or not label:continue
                options=career_club_options(clubs,label)
                if len(options)!=1:continue
                target=next(iter(options));start,stop=biography_interval(c,target[1])
                if stop>start:spans.append((start,stop,*target))
            for name in set(p.get('aliases',[])+[p['name']]):
                key=(norm(name),born.year,(born-dt.date(born.year,1,1)).days,norm(nation))
                overrides[key].extend(spans)
    affected=collections.defaultdict(list);template={};digest=hashlib.sha256();rows=0;rewritten=0;ambiguous=0
    temporary=path.with_name(path.name+'.tmp')
    def emit(f,line):
        nonlocal rows
        f.write(line);digest.update(line)
        if not line.startswith(b'#'):rows+=1
    try:
        with zipfile.ZipFile(path) as src,src.open('careers.tsv') as inp,zipfile.ZipFile(temporary,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=9) as dst:
            info=zipfile.ZipInfo('careers.tsv',(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
            with dst.open(info,'w',force_zip64=True) as out:
                for line in inp:
                    v=fields(line)
                    if not v or identity(v) not in overrides:emit(out,line);continue
                    key=identity(v);template[key]=v[:4];affected[key].append((int(v[4]),int(v[5]),v[6],v[7]))
                for key,old in sorted(affected.items()):
                    extra=overrides[key];points=sorted({x for s in old+extra for x in s[:2]});new=[];conflict=False
                    for a,b in zip(points,points[1:]):
                        choices={(s[2],s[3]) for s in extra if s[0]<=a<s[1]}
                        if not choices:choices={(s[2],s[3]) for s in old if s[0]<=a<s[1]}
                        if len(choices)>1:conflict=True;break
                        if not choices:continue
                        club,country=next(iter(choices))
                        if new and new[-1][1]==a and new[-1][2:]==(club,country):new[-1]=(new[-1][0],b,club,country)
                        else:new.append((a,b,club,country))
                    if conflict:new=old;ambiguous+=1
                    elif sorted(old)!=new:rewritten+=1
                    for span in new:emit(out,('\t'.join(template[key]+list(map(str,span)))+'\n').encode('cp1252'))
        os.replace(temporary,path)
    finally:
        if temporary.exists():temporary.unlink()
    result={'date_rules':4,'interval_rows':rows,'sha256':digest.hexdigest(),'biography_identities_repaired':rewritten,'ambiguous_identities_preserved':ambiguous,'future_transfer_policy':'Initial-date affiliations only; no scheduled real-world transfers in saved careers.'}
    manifest=path.with_name('manifest.json')
    j=json.loads(manifest.read_text()) if manifest.exists() else {};j.update(result);manifest.write_text(json.dumps(j,indent=2,ensure_ascii=False)+'\n')
    print(path,result,flush=True)
    return result
if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('timeline',type=Path);ap.add_argument('--biography',type=Path,action='append',required=True);args=ap.parse_args();repair(args.timeline,args.biography)
