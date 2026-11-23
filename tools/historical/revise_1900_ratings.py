#!/usr/bin/env python3
"""Revise only the 338 shipped estimates; retain all IDs and metadata."""
from pathlib import Path
import collections,hashlib,json,struct,zlib
from early_football import attributes
from historical_ratings import assess
ROOT=Path(__file__).resolve().parents[2]
BASE=ROOT/'packaging/early-football-1900-1910'
PREVIOUS='7594ec22d21015f6'
def build():
 bundle=BASE/'EarlyFootballImports'
 old=(bundle/f'catalog-{PREVIOUS}.dat').read_bytes()
 version,count,ns,size=struct.unpack_from('<4I',old,8)
 assert (version,count,ns,size)==(3,3438,1,448)
 body=old[64:64+count*448];rows=[bytearray(body[i:i+448]) for i in range(0,len(body),448)]
 facts=json.loads((BASE/'rating-evidence.json').read_text())
 reviews={p['identity']:{**p,**assess(p)} for p in facts}
 people=json.loads((BASE/'players.json').read_text());persons={p['identity']:p for p in people}
 changed=0
 for row in rows:
  key=row[:32].hex()
  if key not in reviews:continue
  p=persons[key];a=reviews[key];profile,skills=attributes(p['roles'],a['ca'],p['name'])
  struct.pack_into('<h',profile,7,a['pa'])
  before=bytes(row);row[352:422]=profile
  assert row[:352]==before[:352] and row[422:]==before[422:]
  changed+=row!=before
  p.update(ca=a['ca'],pa=a['pa'],attributes=skills,attribute_policy=a['policy'],rating_basis=a)
 payload=b''.join(r[:432] for r in rows)
 pack=b'BOSINPK1'+struct.pack('<4I',1,count,432,zlib.crc32(payload))+payload
 digest=hashlib.sha256(pack).digest();gen=digest.hex()[:16]
 meta=digest+b'Gold historical ratings revision; sourced editorial assessments'.ljust(1024,b'\0')+bytes(8)
 payload=digest+b''.join(rows)+meta
 cat=b'GLDIMP01'+struct.pack('<6I',3,count,1,448,zlib.crc32(payload),0)+payload
 (bundle/f'players-{gen}.bin').write_bytes(pack);(bundle/f'catalog-{gen}.dat').write_bytes(cat);(bundle/'current').write_text(gen+'\n')
 (BASE/'players.json').write_text(json.dumps(people,ensure_ascii=False,indent=2)+'\n')
 audit={'previous_generation':PREVIOUS,'generation':gen,'reviewed_players':len(reviews),'changed_profiles':changed,
        'ca_range':[min(p['ca'] for p in reviews.values()),max(p['ca'] for p in reviews.values())],
        'pa_range':[min(p['pa'] for p in reviews.values()),max(p['pa'] for p in reviews.values())],
        'distinct_ca_pa_pairs':len({(p['ca'],p['pa']) for p in reviews.values()}),
        'distribution':dict(collections.Counter(f"{p['ca']}/{p['pa']}" for p in reviews.values())),
        'players':list(reviews.values())}
 (BASE/'rating-review.json').write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n')
 manifest=json.loads((BASE/'manifest.json').read_text());manifest.update(generation=gen,previous_generation=PREVIOUS,players_sha256=digest.hex(),catalog_sha256=hashlib.sha256(cat).hexdigest(),rating_policy='historical-evidence-v1',requires='Gold 2.23 plus the previously installed 1900-1910 data add-on')
 (BASE/'manifest.json').write_text(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n')
 print(json.dumps({k:v for k,v in audit.items() if k not in ['players','distribution']}))
if __name__=='__main__':build()
