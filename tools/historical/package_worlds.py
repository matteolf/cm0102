#!/usr/bin/env python3
"""Publish only current prepared worlds and repository-sized native bundle parts."""
from pathlib import Path
import argparse,hashlib,json,shutil,tempfile,zipfile

def package(source,dest):
 dest.mkdir(parents=True,exist_ok=True);worlds=[]
 for name in ('1965-66','1970-71','1984-85','1993-94','1998-99'):
  path=source/(name+'.zip');target=dest/path.name;shutil.copyfile(path,target)
  audit=json.loads((source/(name+'-audit.json')).read_text());actual=hashlib.sha256(path.read_bytes()).hexdigest();audit['archive_sha256']=actual
  (dest/(name+'-audit.json')).write_text(json.dumps(audit,ensure_ascii=False,indent=2)+'\n')
  worlds.append({'year':audit['year'],'archive':path.name,'sha256':actual,'bytes':path.stat().st_size,'staff':audit['staff'],'players':audit['players'],'nonplayers':audit['nonplayers'],'source_archive_sha256':audit['source_archive_sha256']})
 bundle=source/'HistoricalImports';generation=(bundle/'current').read_text().strip();upload=dest/'player-data-upload';upload.mkdir(exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='historical-package-',dir=dest.parent) as tmp:
  archive=Path(tmp)/'players-data.zip'
  with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
   for name in ('current',f'catalog-{generation}.dat',f'players-{generation}.bin'):
    info=zipfile.ZipInfo('PlayerImports/'+name,(1980,1,1,0,0,0));info.compress_type=zipfile.ZIP_DEFLATED
    with (bundle/name).open('rb') as inp,z.open(info,'w',force_zip64=True) as out:shutil.copyfileobj(inp,out)
  parts=[]
  with archive.open('rb') as f:
   while block:=f.read(20*1024**2):
    name=f'players-data.zip.part-{len(parts)+1:04d}';p=upload/name;temporary=p.with_suffix(p.suffix+'.tmp');temporary.write_bytes(block);temporary.replace(p);parts.append({'name':name,'bytes':len(block)})
  with archive.open('rb') as f:digest=hashlib.file_digest(f,'sha256').hexdigest()
  manifest={'version':2,'generation':generation,'sha256':digest,'parts':parts};temp=upload/'manifest.json.tmp';temp.write_text(json.dumps(manifest,indent=2)+'\n');temp.replace(upload/'manifest.json')
  keep={p['name'] for p in parts}
  for p in upload.glob('players-data.zip.part-*'):
   if p.name not in keep:p.unlink()
 stats=json.loads((source/'historical-intake.json').read_text());shutil.copyfile(source/'historical-intake.json',dest/'historical-intake.json')
 manifest={'version':1,'runtime_enabled':True,'competition_formats':'Gold; native competition definition tables unchanged','year_picker':[1900,2026],'source_coverage':[1965,1970,1984,1993,1998],'worlds':worlds,'supplemental_players':stats['players'],'supplemental_generation':generation,'admission_policy':stats['policy']}
 (dest/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n');print(json.dumps({'worlds':len(worlds),'players':stats['players'],'generation':generation,'parts':len(parts)},indent=2))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--source',required=True,type=Path);p.add_argument('--destination',required=True,type=Path);a=p.parse_args();package(a.source,a.destination)
