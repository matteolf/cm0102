#!/usr/bin/env python3
import sys,json,gzip,time,urllib.request,urllib.parse,hashlib,re
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import research_early_additions as r
import mwparserfromhell as mw
r.ADJECTIVES['Ukrainian']='Ukraine'
titles=['Marco van Basten','Ruud Gullit','Frank Rijkaard','Diego Maradona','Pelé','Johan Cruyff','Michel Platini','Franz Beckenbauer','Alfredo Di Stéfano','Ferenc Puskás','Paolo Maldini','Franco Baresi','Roberto Baggio','Zinedine Zidane','Andriy Shevchenko','Ronaldo (Brazilian footballer)','Eusébio','George Best','Bobby Charlton','Denis Law','Bobby Moore','Gerd Müller','Luís Figo','Gianluca Vialli','Dino Zoff','Gianni Rivera','Kevin Keegan','Kenny Dalglish','Cristiano Ronaldo','Ronaldinho']
q=urllib.parse.urlencode({'action':'query','format':'json','formatversion':'2','prop':'revisions','rvprop':'ids|timestamp|content','rvslots':'main','titles':'|'.join(titles),'redirects':'1','maxlag':'60'})
cache=Path('work/career-reference-pages.json.gz');cache.parent.mkdir(parents=True,exist_ok=True)
if not cache.exists():
 req=urllib.request.Request('https://en.wikipedia.org/w/api.php?'+q,headers={'User-Agent':'CM0102HistoricalResearch/1.0','Accept-Encoding':'gzip'})
 with urllib.request.urlopen(req,timeout=60) as f:
  b=f.read()
  if f.headers.get('Content-Encoding')=='gzip':b=gzip.decompress(b)
 data=json.loads(b)
 if 'error' in data:raise ValueError(data['error'])
 cache.write_bytes(gzip.compress(b))
else:data=json.loads(gzip.decompress(cache.read_bytes()))
people=[]
for page in data['query']['pages']:
 rev=page.get('revisions',[{}])[0];raw=rev.get('slots',{}).get('main',{}).get('content','');boxes=[t for t in mw.parse(raw).filter_templates() if r.norm(str(t.name))=='infoboxfootballbiography']
 if len(boxes)!=1:print('held infobox',page['title']);continue
 p=r.fields(boxes[0]);born=r.date(p.get('birthdate','')) or next((value for t in mw.parse(raw).filter_templates() if r.norm(str(t.name)).startswith('infobox') and (value:=r.date(r.fields(t).get('birthdate','')))),None)
 if not born:print('held birth',page['title']);continue
 nation,basis=r.nationality(p,raw);name=r.clean(p.get('name','')) or page['title'].split(' (')[0];career=[]
 for i in range(1,60):
  years=r.clean(p.get('years'+str(i),''));label=r.clean(p.get('clubs'+str(i),'')).strip('→ ').strip();nums=[int(n) for n in re.findall(r'(?<!\d)(18\d{2}|19\d{2}|20\d{2})(?!\d)',years)]
  if nums and label:career.append({'start':nums[0],'end':nums[-1],'club':label,'source_years':years})
 if not nation or not career:print('held nationality/career',page['title']);continue
 aliases=sorted({name,r.clean(p.get('fullname','')),page['title'].split(' (')[0]}-{''})
 people.append({'name':name,'aliases':aliases,'birth_date':born,'nation':nation,'nationality_basis':basis,'nationality_history':sorted({r.clean(p.get('nationalteam'+str(i),'')) for i in range(1,20)}&set(r.ADJECTIVES.values())|{nation}),'career':career,'biography_source':'https://en.wikipedia.org/w/index.php?oldid='+str(rev['revid']),'revision_id':rev['revid'],'revision_timestamp':rev.get('timestamp'),'source_sha256':hashlib.sha256(raw.encode()).hexdigest()})
p=Path('packaging/historical-careers/biographies.json');p.parent.mkdir(exist_ok=True);p.write_text(json.dumps(people,ensure_ascii=False,indent=2)+'\n');print('Sourced career references',len(people))
