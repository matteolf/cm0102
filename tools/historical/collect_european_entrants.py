#!/usr/bin/env python3
"""Prepare factual initial European entrants offline; never fetch at game startup.
Source: James M. Ross / RSSSF European Competitions archive. Club labels remain
source labels until identity resolution; an unmatched club is never guessed.
"""
import argparse,concurrent.futures,hashlib,html,json,re,urllib.request
from pathlib import Path

CUPS={"champions' cup":'champions_cup',"european cup":'champions_cup',"champions league":'champions_cup',"champions' league":'champions_cup',"cup winners' cup":'cup_winners_cup','uefa cup':'uefa_cup','fairs cup':'fairs_cup',"fairs' cup":'fairs_cup','super cup':'super_cup'}
MATCH=re.compile(r'^(.+?)\s+([A-Z][A-Za-z]{2})\s{2,}(.+?)\s+([A-Z][A-Za-z]{2})\s+(?:\d|w/o|awd)',re.I)

def parse(raw,season):
    text=raw.decode('utf-8',errors='replace') if b'charset=utf-8' in raw.lower() else raw.decode('latin1')
    cups=[]
    parts=re.split(r'<h2\b[^>]*>(.*?)</h2>',text,flags=re.I|re.S)
    for i in range(1,len(parts),2):
        heading=html.unescape(re.sub('<[^>]*>','',parts[i])).strip();low=heading.lower()
        kind=next((v for k,v in CUPS.items() if low.startswith(k)),None)
        if not kind:continue
        body=html.unescape(re.sub('<[^>]*>','',parts[i+1]));teams={};stage='unspecified';rounds={};byes={}
        for line in body.splitlines():
            line=line.rstrip();candidate=line.strip()
            if re.fullmatch(r'(?:Preliminary Round|Qualifying Round|First Round|Second Round|Third Round|Fourth Round|Quarter[- ]Finals|Semi[- ]Finals|Final|Group Stage)(?:\s+.*)?',candidate,re.I):stage=candidate
            if candidate.lower().startswith('bye:'):
                byes[candidate[4:].strip()]=stage
                continue
            m=MATCH.match(line)
            if not m:continue
            rounds[stage]=rounds.get(stage,0)+1
            for name,country in [(m[1],m[2]),(m[3],m[4])]:
                key=(name.strip(),country)
                if (stage=='unspecified' or re.match(r'(?:Preliminary|Qualifying|First) Round',stage,re.I) or key[0] in byes) and key not in teams:
                    teams[key]={'club':key[0],'source_country':country,'entry_stage':stage}
                    if key[0] in byes:teams[key]['bye_from_stage']=byes.pop(key[0])
        if teams:cups.append({'competition':kind,'source_edition':heading,'entrants':list(teams.values()),'source_match_rows_by_stage':rounds})
    if not cups:raise ValueError('No supported competition/entrant rows: source requires review')
    return {'season_start':season,'season_end':season+1,'competitions':cups}

def fetch(season):
    url=f'https://rsssf.org/ec/ec{season}{(season+1)%100:02d}.html'
    raw=urllib.request.urlopen(urllib.request.Request(url,headers={'User-Agent':'CM0102 historical-data preparation'}),timeout=30).read()
    row=parse(raw,season);row.update(source=url,source_sha256=hashlib.sha256(raw).hexdigest(),attribution='James M. Ross and contributors / RSSSF')
    return row
if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('--start',type=int,default=1955);ap.add_argument('--end',type=int,default=2000);ap.add_argument('--output',type=Path,required=True);args=ap.parse_args()
    rows=[];failures=[]
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        jobs={pool.submit(fetch,y):y for y in range(args.start,args.end+1)}
        for job in concurrent.futures.as_completed(jobs):
            year=jobs[job]
            try:
                row=job.result();rows.append(row);print(year,[(r['competition'],len(r['entrants'])) for r in row['competitions']],flush=True)
            except Exception as e:failures.append({'season_start':year,'error':str(e)});print(year,'REVIEW',e,flush=True)
    result={'schema':1,'purpose':'Initial real-world entrants, not future simulated qualification','runtime_ready':False,'identity_resolution':'Pending; retain source country and club labels','copyright_attribution':'Match archive by James M. Ross / RSSSF; factual participant extraction with attribution','seasons':sorted(rows,key=lambda r:r['season_start']),'source_failures':sorted(failures,key=lambda r:r['season_start'])}
    args.output.parent.mkdir(parents=True,exist_ok=True);temporary=args.output.with_suffix('.tmp');temporary.write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n');temporary.replace(args.output)
