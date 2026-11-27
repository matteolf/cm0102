#!/usr/bin/env python3
"""Extract factual early-football biographies from revision-pinned Wikipedia data.
Requires mwparserfromhell for research only; the game reads prepared native files.
"""
from pathlib import Path
import argparse,collections,datetime as dt,gzip,hashlib,json,re,struct,sys,urllib.parse
import mwparserfromhell as mw
from early_football import norm,cp

def clean(value):
 value=re.sub(r'<ref\b[^>]*>.*?</ref\s*>|<ref\b[^>]*/\s*>','',str(value),flags=re.S|re.I)
 return str(mw.parse(value).strip_code(normalize=True,collapse=True)).strip()
def fields(template):return {re.sub(r'[ _]','',str(p.name).strip()).lower():str(p.value).strip() for p in template.params}
def date(value):
 code=mw.parse(value)
 for t in code.filter_templates():
  key=norm(str(t.name))
  if key in {'birthdate','birthdateandage','bda','dob','birthdatebasedonageatdeath'} and key!='birthdatebasedonageatdeath':
   p=fields(t)
   if all(p.get(str(i),'').isdigit() for i in (1,2,3)):
    try:return dt.date(*(int(p[str(i)]) for i in (1,2,3))).isoformat()
    except ValueError:return None
   if p.get('1') and not p.get('2'):return date(p['1'])
 text=clean(value)
 if re.search(r'circa|\bc\.|\?|approximately|unknown|before|after',text,re.I):return None
 for fmt in ('%Y-%m-%d','%d %B %Y','%B %d, %Y','%d.%m.%Y'):
  try:return dt.datetime.strptime(text,fmt).date().isoformat()
  except ValueError:pass
 return None
ADJECTIVES={'English':'England','Scottish':'Scotland','Welsh':'Wales','Northern Irish':'Northern Ireland','Irish':'Republic of Ireland','Danish':'Denmark','Dutch':'Holland','Belgian':'Belgium','French':'France','Italian':'Italy','German':'Germany','Swedish':'Sweden','Norwegian':'Norway','Finnish':'Finland','Austrian':'Austria','Hungarian':'Hungary','Czech':'Czechoslovakia','Swiss':'Switzerland','Portuguese':'Portugal','Spanish':'Spain','Argentine':'Argentina','Argentinian':'Argentina','Brazilian':'Brazil','Uruguayan':'Uruguay','Paraguayan':'Paraguay','Chilean':'Chile','Peruvian':'Peru','Russian':'Russia','American':'United States','Canadian':'Canada','Australian':'Australia','New Zealand':'New Zealand','Greek':'Greece','Turkish':'Turkey','Polish':'Poland','Egyptian':'Egypt','South African':'South Africa','Indian':'India','Chinese':'China PR','Japanese':'Japan'}

def nationality(p,body):
 for i in range(1,30):
  raw=p.get('nationalteam'+str(i),'');team=clean(raw)
  if not team:continue
  if '1882' in raw or 'IFA' in raw:return 'Northern Ireland','documented_first_national_team'
  for name in sorted(set(ADJECTIVES.values()),key=len,reverse=True):
   if team==name or team.startswith(name+' ') or team.startswith(name+'('):return name,'documented_first_national_team'
  if team=='Netherlands':return 'Holland','documented_first_national_team'
  if team.startswith('Republic of Ireland'):return 'Republic of Ireland','documented_first_national_team'
 lead=clean(body)[:5000]
 match=re.search(r'\b(?:was|is)\s+(?:an?|the)\s+([^.;]{0,150}?)\b(?:footballer|football player|association football|football)',lead,re.I)
 if match:
  phrase=match.group(1);found={v for k,v in ADJECTIVES.items() if re.search(r'\b'+re.escape(k)+r'\b',phrase)}
  if len(found)==1:
   nation=next(iter(found))
   if nation=='Republic of Ireland':return None,None # IFA/FAI cannot be inferred from an adjective alone
   return nation,'explicit_biographical_nationality'
 return None,None

def position(value):
 s=clean(value).lower().replace('–','-');roles=[]
 if 'goalkeep' in s:roles+=['GK']
 if any(x in s for x in ('half-back','half back','halfback','centre-half','center-half')) or re.search(r'\b(?:left|right|wing|centre|center)[ -]half\b',s):roles+=['DMC','MC']
 elif re.search(r'\bleft[ -]back\b',s):roles+=['DL']
 elif re.search(r'\bright[ -]back\b',s):roles+=['DR']
 elif any(x in s for x in ('full-back','full back','fullback')):roles+=['DR','DL']
 elif any(x in s for x in ('defender','centre-back','center-back','back')):roles+=['DC']
 if any(x in s for x in ('outside right','right winger','right wing','right-winger')):roles+=['AMR']
 elif any(x in s for x in ('outside left','left winger','left wing','left-winger')):roles+=['AML']
 elif 'winger' in s or 'outside forward' in s:roles+=['AMR','AML']
 elif 'inside forward' in s or 'inside-forward' in s or re.search(r'\binside (?:left|right)\b',s):roles+=['SC','AMC']
 elif any(x in s for x in ('forward','striker','centre forward','center forward')):roles+=['SC']
 if 'midfield' in s:roles+=['MC','DMC']
 return '/'.join(dict.fromkeys(roles))

def extract(page,expected,max_first_year=1910):
 revision=page.get('revisions',[{}])[0];raw=revision.get('slots',{}).get('main',{}).get('content','')
 if not raw:return None,'NO_CONTENT'
 code=mw.parse(raw);templates=code.filter_templates();football=[t for t in templates if norm(str(t.name)) in {'infoboxfootballbiography','infoboxfootballer'}]
 if len(football)!=1:return None,'FOOTBALL_INFOBOX_MISSING_OR_AMBIGUOUS'
 p=fields(football[0]);parents=[fields(t) for t in templates if norm(str(t.name)) in {'infoboxperson','infoboxfootballbiography','infoboxsportsperson'}]
 born=date(p.get('birthdate','')) or next((v for q in parents if (v:=date(q.get('birthdate','')))),None)
 if not born:return None,'PRECISE_BIRTH_MISSING'
 known=expected.get(page['title'])
 if known:
  compatible=any(born[:length]==value[:length] for value,length in known['births'])
  if not compatible:return None,'INDEPENDENT_BIRTH_CONFLICT'
 roles=position(p.get('position',''))
 if not roles:return None,'POSITION_UNVERIFIED'
 # Strip the parent infobox too, retaining prose for the nationality claim.
 prose=mw.parse(raw)
 for t in list(prose.filter_templates(recursive=False)):
  if norm(str(t.name)).startswith('infobox'):prose.remove(t)
 country,basis=nationality(p,str(prose))
 if not country:return None,'NATIONALITY_UNVERIFIED'
 lead=clean(str(prose))[:1500]
 if re.search(r'\bshe\b|female footballer',lead,re.I):return None,'OUTSIDE_MALE_GAME_DATA'
 career=[]
 for i in range(1,100):
  y=clean(p.get('years'+str(i),''));club_raw=p.get('clubs'+str(i),'');club=clean(club_raw).strip('→ ').strip()
  numbers=[int(n) for n in re.findall(r'(?<!\d)(18\d{2}|19\d{2})(?!\d)',y)]
  if not numbers or not club or '???' in club:continue
  links=mw.parse(club_raw).filter_wikilinks();wiki=str(links[0].title) if links else None
  if not 1800<=numbers[0]<=max(1940,max_first_year):continue
  career.append({'start':numbers[0],'end':numbers[-1],'club':club,'club_wiki':wiki,'source_years':y})
 if not career:return None,'PLAYING_CAREER_UNVERIFIED'
 first=min(c['start'] for c in career);last=max(c['end'] for c in career)
 for i in range(1,30):
  for value in re.findall(r'(?<!\d)(18\d{2}|19\d{2})(?!\d)',clean(p.get('nationalyears'+str(i),''))):last=max(last,int(value))
 if first>max_first_year or last<1900 or int(born[:4])+12>last:return None,'OUTSIDE_EARLY_1900_COHORT'
 name=clean(p.get('name','')) or next((clean(q['name']) for q in parents if q.get('name')),page['title'].split(' (')[0])
 full=clean(p.get('fullname','')) or next((clean(q['birthname']) for q in parents if q.get('birthname')),'')
 aliases=sorted({v for v in (name,full,page['title'].split(' (')[0]) if v})
 if not cp(name).strip() or len(cp(name).split(' ',1)[-1].encode('cp1252'))>50:return None,'NAME_NOT_NATIVE_REPRESENTABLE'
 end=0
 retirement=re.search(r'(?:retired from (?:playing football|professional football|football|playing)|retired as (?:a )?player|playing career ended)[^.]{0,65}?\b(18\d\d|19\d\d)\b',lead,re.I)
 if retirement and int(retirement.group(1))>=last:end=int(retirement.group(1))
 caps=0
 for i in range(1,30):
  n=clean(p.get('nationalcaps'+str(i),''));team=clean(p.get('nationalteam'+str(i),''))
  if n.isdigit() and any(team in (c,c+' national football team') for c in set(ADJECTIVES.values())):caps+=int(n)
 source='https://en.wikipedia.org/w/index.php?oldid='+str(revision['revid'])
 return {'name':name,'aliases':aliases,'birth_date':born,'nation':country,'nationality_basis':basis,'roles':roles,'career':career,'first_playing_year':first,'year':first,'latest_observed_year':last,'playing_end_year':end,'caps':caps,'biography_source':source,'wiki':'https://en.wikipedia.org/wiki/'+urllib.parse.quote(page['title'].replace(' ','_')),'revision_id':revision['revid'],'revision_timestamp':revision.get('timestamp'),'source_sha256':hashlib.sha256(raw.encode()).hexdigest(),'wikidata':known.get('wikidata') if known else None},None

def run(cache,candidates,output):
 expected={}
 for r in json.loads(candidates.read_text())['results']['bindings']:
  title=urllib.parse.unquote(r['article']['value'].split('/wiki/',1)[1]).replace('_',' ');v=expected.setdefault(title,{'births':set(),'wikidata':r['person']['value']});precision=int(r.get('precision',{'value':'11'})['value']);v['births'].add((r['birth']['value'][:10],10 if precision>=11 else 7 if precision==10 else 4))
 accepted=[];stats=collections.Counter();seen=set()
 for path in sorted(cache.glob('*.json.gz')):
  for page in json.loads(gzip.decompress(path.read_bytes())).get('query',{}).get('pages',[]):
   if page['title'] in seen:continue
   seen.add(page['title']);p,error=extract(page,expected)
   if error:stats[error]+=1
   else:accepted.append(p)
 output.parent.mkdir(parents=True,exist_ok=True);output.write_text(json.dumps(accepted,ensure_ascii=False,indent=2)+'\n')
 print(json.dumps({'read':len(seen),'verified_candidates':len(accepted),'excluded':dict(stats)},indent=2))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--cache',type=Path,required=True);p.add_argument('--candidates',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();run(a.cache,a.candidates,a.output)
