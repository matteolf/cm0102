#!/usr/bin/env python3
"""Register exact prepared-world fingerprints; never infer DOB shifts."""
from pathlib import Path
import argparse,hashlib,zipfile
ROOT=Path(__file__).resolve().parents[2]
def register(folder):
 path=ROOT/'docs/research/rules-0.6.0/databases-signatures.tsv';lines=[]
 for line in path.read_text().splitlines():
  f=line.split('\t')
  if len(f)>3 and f[3]=='historical database':
   year=int(f[2][:4]);archive=folder/f'{year}-{(year+1)%100:02d}.zip'
   with zipfile.ZipFile(archive) as z:
    for name,at in [('index.dat',4),('club.dat',6),('staff.dat',8)]:
     raw=z.read('Data/'+name);f[at]=str(len(raw));f[at+1]=hashlib.sha256(raw).hexdigest()
   line='\t'.join(f)
  lines.append(line)
 path.write_text('\n'.join(lines)+'\n')
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--worlds',required=True,type=Path);a=p.parse_args();register(a.worlds)
