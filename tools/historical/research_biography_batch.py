#!/usr/bin/env python3
"""Verify cached Wikipedia API biographies against an independent birth registry.

Research only: produces factual candidates, never installs or counts a release.
The native bundle builder performs the final existing-player/staff comparison.
"""
import argparse
import collections
import json
import re
from pathlib import Path
from research_early_additions import ADJECTIVES, extract, norm

ADJECTIVES.update({'Albanian':'Albania','Algerian':'Algeria','Croatian':'Croatia',
 'Serbian':'Yugoslavia','Romanian':'Romania','Bulgarian':'Bulgaria','Mexican':'Mexico',
 'Costa Rican':'Costa Rica','Colombian':'Colombia','Ecuadorian':'Ecuador',
 'Icelandic':'Iceland','Luxembourgish':'Luxembourg','Maltese':'Malta','Israeli':'Israel'})

def cached_pages(text):
 """Read complete pages only; reject truncated responses, retain completed pages.

The research browser numbers and wraps its display lines. Original wikitext
newlines remain escaped in API JSON, so only display newlines are removed.
 """
 text=re.sub(r'(?m)^L\d+: ?', '', text)
 start=text.find('{"batchcomplete"')
 if start<0:
  yield None,'RESPONSE_NOT_JSON'
  return
 text=text[start:].replace('\n','')
 decoder=json.JSONDecoder(strict=False)
 for match in re.finditer(r'\{"pageid":',text):
  try:page,_=decoder.raw_decode(text[match.start():])
  except ValueError:
   yield None,'TRUNCATED_PAGE'
   continue
  yield page,None

def run(cache,registry,output,max_first_year,registry_source):
 names=collections.defaultdict(list)
 for row in json.loads(registry.read_text()):names[norm(row['name'])].append(row)
 verified=[];held=[];seen=set()
 for path in sorted(cache.glob('*.txt')):
  for page,error in cached_pages(path.read_text()):
   if error:
    held.append({'cache':path.name,'reason':error});continue
   if page['pageid'] in seen:continue
   seen.add(page['pageid']);title=page['title']
   expected_rows=names.get(norm(title.split(' (')[0]),[])
   if not expected_rows:
    held.append({'title':title,'reason':'SOURCE_IDENTITY_NOT_IN_REGISTRY'});continue
   expected={title:{'births':{(r['date_of_birth'],10) for r in expected_rows},
    'wikidata':'https://www.wikidata.org/wiki/'+expected_rows[0]['key_wikidata']}}
   person,error=extract(page,expected,max_first_year=max_first_year)
   if error:
    held.append({'title':title,'reason':error});continue
   if person['first_playing_year']-int(person['birth_date'][:4])>50:
    held.append({'title':title,'reason':'IMPLAUSIBLE_FIRST_PLAYING_AGE'});continue
   first=min(person['career'],key=lambda c:c['start'])
   person.update(observed_club=first['club'],additional_sources=[registry_source,person['wikidata']],
    research_method='club_career_biography_and_independent_birth_registry',
    editorial_ca=110+min(45,person['caps']//2),
    editorial_pa=min(180,118+min(45,person['caps']//2)),
    rating_basis='Editorial role-based estimate, not a rating quoted from the historical source.')
   verified.append(person)
 output.mkdir(parents=True,exist_ok=True)
 for filename,value in [('research.json',verified),('held.json',held)]:
  (output/filename).write_text(json.dumps(value,ensure_ascii=False,indent=2)+'\n')
 report={'unique_pages':len(seen),'verified_candidates':len(verified),
  'status':'research only; not the count of new native imports',
  'excluded':dict(collections.Counter(x['reason'] for x in held))}
 (output/'research-progress.json').write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps(report,indent=2))

if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--cache',type=Path,required=True)
 p.add_argument('--registry',type=Path,required=True)
 p.add_argument('--registry-source',required=True,help='Revision-pinned independent registry URL')
 p.add_argument('--output',type=Path,required=True)
 p.add_argument('--max-first-year',type=int,default=1980)
 a=p.parse_args();run(a.cache,a.registry,a.output,a.max_first_year,a.registry_source)
