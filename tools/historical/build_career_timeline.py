#!/usr/bin/env python3
"""Consolidate all available career observations, outside game startup.

Native history normally labels season starts. Historical edits sometimes use
season endings for individual careers; sourced biography intervals override
those records. July/January boundaries are season estimates, not exact days.
"""
from pathlib import Path
import argparse,collections,datetime as dt,functools,hashlib,json,re,struct
from build_worlds import DB,read,txt,i32,u16,date_at,NATIONS,CLUBS
from early_football import norm,cp,clubkey,CLUB_ALIASES

CALENDAR={'Brazil','Sweden','Norway','Finland','Russia','USSR','Soviet Union','China PR','China','Japan','South Korea','United States','Canada','Iceland','Republic of Ireland','Belarus','Estonia','Latvia','Lithuania','Kazakhstan','Uzbekistan','Georgia','Armenia','Azerbaijan'}

def calendar_season(country,year):
    if country=='Sweden':return year>=1958
    if country=='Norway':return year>=1963
    if country=='Denmark':return year<=1990
    if country=='Republic of Ireland':return year>=2003
    if country=='Japan':return not 1986<=year<=1992
    if country=='Argentina':return not 1986<=year<=2014
    if country=='Uruguay':return not 2006<=year<=2016
    if country=='Australia':return year<=1989
    return country in CALENDAR|{'Chile','Colombia','Ecuador','Paraguay','Peru','Venezuela','Bolivia','New Zealand'}

def career_club_options(clubs,label):
    # Club abbreviations consisting only of stripped tokens (AFC/AC/FC) have
    # no identity. An absent alias must never query that empty-key bucket.
    key=clubkey(label)
    keys={k for k in (key,CLUB_ALIASES.get(key,''),CLUBS.get(norm(label),'')) if k}
    return set().union(*(clubs.get(k,set()) for k in keys))

def biography_interval(c,country):
    start=c['start'];end=c.get('end',start)
    when=int(dt.date.fromisoformat(c['start_date']).strftime('%Y%m%d')) if c.get('start_date') else history_boundary(country,start)
    until=int(dt.date.fromisoformat(c['end_date']).strftime('%Y%m%d')) if c.get('end_date') else history_boundary(country,end) if isinstance(end,int) and end>start else when+10000
    if until<=when:raise ValueError('Career interval ends before its start')
    return when,until

def history_boundary(country,year):
    return year*10000+(101 if calendar_season(country,year) else 701)

def career_db(path):
    # Trimmed importer ZIPs intentionally omit unrelated competition tables.
    files=read(path);index=files['index.dat'];db=object.__new__(DB);db.tables={}
    class Table:
        def __init__(self,data,n,offset,size):self.data=memoryview(data);self.n=n;self.offset=offset;self.size=size
        def __len__(self):return self.n
        def __iter__(self):return (self[i] for i in range(self.n))
        def __getitem__(self,i):
            if not 0<=i<self.n:raise IndexError(i)
            at=self.offset+i*self.size;return self.data[at:at+self.size]
    for at in range(8,1482,67):
        table,n,offset,fmt=struct.unpack_from('<4i',index,at+51)
        if table not in {0,4,6,10,13,14,15,17}:continue
        name=txt(index[at:at+51]).lower();size={0:581,4:290,6:110 if fmt==2 else 157,10:70,13:60,14:60,15:60,17:17}[table]
        data=files.get(name,b'')
        if offset+n*size>len(data):raise ValueError('Truncated career table '+name)
        db.tables[table]=Table(data,n,offset,size)
    return db

def build(sources,baseline,reference,biographies,output):
    db=DB(read(reference));countrymap={norm(txt(r[4:55])):txt(r[4:55]) for r in db.tables[4]}
    clubs=collections.defaultdict(set)
    for r in db.tables[0]:
        ni=i32(r,83)
        if 0<=ni<len(db.tables[4]):
            for label in (txt(r[4:55]),txt(r[56:82])):
                if label and clubkey(label):clubs[clubkey(label)].add((txt(r[4:55]),txt(db.tables[4][ni][4:55])))
    def country(label):return countrymap.get(norm(label),countrymap.get(norm(NATIONS.get(label,label)),label))
    def club(label,nation):
        opts=career_club_options(clubs,label)
        local={c for c in opts if c[1]==nation}
        return next(iter(local)) if len(local)==1 else next(iter(opts)) if len(opts)==1 else (label,nation)
    births=collections.defaultdict(set)
    with baseline.open('rb') as f:
        f.read(24)
        while r:=f.read(432):
            y,d=struct.unpack_from('<HH',r,188);born=dt.date(y,1,1)+dt.timedelta(days=d)
            a,b,c=[txt(r[o:o+52]) for o in (32,84,136)]
            for label in (a+' '+b,c):
                if label.strip():births[norm(label)].add(born)
    observations=collections.defaultdict(lambda:collections.defaultdict(collections.Counter));labels={};audit=[]
    for path in sources:
        db=career_db(path);actors={};shiftvotes=collections.Counter()
        for s in db.tables[6]:
            born=date_at(s,16);pid=i32(s,145 if len(s)==157 else 97)
            if born is None or pid<0:continue
            first=db.name(13,i32(s,4));last=db.name(14,i32(s,8));full=(first+' '+last).strip();common=db.name(15,i32(s,12))
            ni=i32(s,26)
            if not full or not 0<=ni<len(db.tables[4]):continue
            nation=country(txt(db.tables[4][ni][4:55]));actors[i32(s)]=(full,common,born,nation,s)
            values=births.get(norm(full),set())
            if len(values)==1:
                other=next(iter(values))
                if other.month==born.month and other.day==born.day and abs(other.year-born.year)<=30:shiftvotes[other.year-born.year]+=1
        shift,n=shiftvotes.most_common(1)[0] if shiftvotes else (0,0)
        if n<100 or n<sum(shiftvotes.values())*.8:shift=0
        @functools.lru_cache(maxsize=None)
        def actor(sid):
            a=actors.get(sid)
            if not a:return None
            full,common,born,nation,s=a
            try:born=born.replace(year=born.year+shift)
            except ValueError:born=born.replace(year=born.year+shift,day=28)
            key=(norm(full),born.isoformat(),nation);labels[key]=(full,common,born,nation)
            return key
        @functools.lru_cache(maxsize=None)
        def destination(cid):
            c=db.tables[0][cid];ni=i32(c,83)
            if not 0<=ni<len(db.tables[4]):return None
            rawcountry=txt(db.tables[4][ni][4:55]);cn=country(rawcountry)
            return rawcountry,club(txt(c[4:55]),cn)
        count=0
        for h in db.tables.get(17,[]):
            key=actor(i32(h,4));cid=i32(h,10);year=u16(h,8)+shift
            if key is None or not 1800<=year<=2027 or not 0<=cid<len(db.tables[0]):continue
            dest=destination(cid)
            if dest is None:continue
            rawcountry,target=dest
            start=history_boundary(rawcountry,year)
            if start//10000<int(key[1][:4])+12:continue
            observations[key][start][target]+=1;count+=1
        audit.append({'source':path.name,'sha256':hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else None,'birth_and_career_shift':shift,'shift_consensus':n,'history_observations':count})
        print(path.name,'shift',shift,'history',count,flush=True)
    # Biographies have real year intervals, so do not apply native season-end
    # subtraction to them. They also retain an explicit uncertainty label.
    by_birth=collections.defaultdict(list)
    playing_end_dates={}
    for key in observations:by_birth[(key[0],key[1])].append(key)
    for path in biographies:
        for p in json.loads(path.read_text()):
            career=p.get('career',[]);dob=p.get('birth_date');nation=country(p.get('nationality',p.get('nation','')))
            if not career or not dob or not nation:continue
            born=dt.date.fromisoformat(dob);full=p['name'];key=(norm(full),dob,nation);labels[key]=(full,'',born,nation)
            valid_nations={country(n) for n in p.get('nationality_history',[nation])}|{nation}
            identities={key}
            for name in p.get('aliases',[])+[full]:
                identities.update(k for k in by_birth.get((norm(name),dob),[]) if k[2] in valid_nations)
            intervals=[]
            for c in career:
                start=c.get('start');label=c.get('club')
                if not isinstance(start,int) or not label:continue
                options=career_club_options(clubs,label)
                if c.get('club_country'):
                    documented_country=country(c['club_country'])
                    options={option for option in options if option[1]==documented_country}
                    if not options:options={(label,documented_country)}
                if len(options)!=1:continue # A person's nationality is not proof of a club's country.
                target=next(iter(options));when,until=biography_interval(c,target[1])
                intervals.append((when,until,target))
            for identity in identities:
                if p.get('playing_end_date'):
                    retirement=dt.date.fromisoformat(p['playing_end_date'])
                    playing_end_dates[identity]=int(retirement.strftime('%Y%m%d'))
                for when,until,target in intervals:
                    # A documented club interval wins throughout its period,
                    # not only at the first year's point. This also repairs
                    # careers whose source used season-ending labels.
                    for old in list(observations[identity]):
                        if when<=old<until:del observations[identity][old]
                    observations[identity][when][target]+=1000
    output.mkdir(parents=True,exist_ok=True);rows=0;ambiguous=0
    with (output/'careers.tsv').open('w',encoding='cp1252',newline='\n') as f:
        f.write('# GOLDCAREERS1\tnative season starts; sourced biographies override edited careers\n')
        for key,history in sorted(observations.items()):
            full,common,born,nation=labels[key];points=[]
            cutoff=playing_end_dates.get(key,99991231)
            for when,choices in sorted(history.items()):
                if when>=cutoff:break
                best=choices.most_common()
                if len(best)>1 and best[0][1]==best[1][1]:ambiguous+=1;continue
                target=best[0][0]
                if not points or points[-1][1]!=target:points.append((when,target))
            for i,(when,(cname,cn)) in enumerate(points):
                end=points[i+1][0] if i+1<len(points) else cutoff
                for name in sorted({full,common}- {''}):
                    values=[cp(name),str(born.year),str((born-dt.date(born.year,1,1)).days),cp(nation),str(when),str(end),cp(cname),cp(cn)]
                    if any('\t' in s or '\n' in s for s in values):continue
                    f.write('\t'.join(values)+'\n');rows+=1
    report={'schema':1,'date_rules':4,'people':len(observations),'interval_rows':rows,'ambiguous_seasons_held':ambiguous,'sources':audit,'biography_inputs':[{'file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in biographies],'baseline_sha256':hashlib.sha256(baseline.read_bytes()).hexdigest(),'date_precision':'Native season-start labels; country/year season calendars; documented biography intervals override inconsistent history. Boundaries estimate transfer days.','save_policy':'New careers only; existing saves keep game transfers.','sha256':hashlib.sha256((output/'careers.tsv').read_bytes()).hexdigest()}
    (output/'manifest.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:v for k,v in report.items() if k!='sources'},indent=2))

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--source',type=Path,action='append',required=True);p.add_argument('--baseline',type=Path,required=True);p.add_argument('--reference',type=Path,required=True);p.add_argument('--biography',type=Path,action='append',default=[]);p.add_argument('--output',type=Path,required=True);a=p.parse_args();build(a.source,a.baseline,a.reference,a.biography,a.output)
