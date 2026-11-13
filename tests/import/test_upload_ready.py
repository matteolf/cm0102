"""Real PowerShell/Git integration, isolated local bare remote; never GitHub."""
import json, os, random, re, runpy, shutil, subprocess, sys, tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
PS=Path(sys.argv[1])
def git(*args):
    return subprocess.check_output(['git',*map(str,args)],text=True,stderr=subprocess.DEVNULL).strip()
with tempfile.TemporaryDirectory(prefix='gold-upload-') as tmp:
    d=Path(tmp);remote=d/'remote.git';repo=d/'clone con spazi é';src=d/'dati personali';jobs=d/'jobs'
    git('init','--bare','--initial-branch=main',remote);git('init','--initial-branch=main',repo)
    git('-C',repo,'config','user.name','Test User');git('-C',repo,'config','user.email','test@example.invalid')
    for name,value in {'src/recomp_rt/win/historical_intake.c':'original code','README.md':'original readme','packaging/player-data-upload/README.md':'keep documentation','packaging/player-data-upload/players-data.zip.part-0003':'obsolete','packaging/player-data-upload/manifest.json':'{}'}.items():
        p=repo/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(value)
    git('-C',repo,'add','.');git('-C',repo,'commit','-m','Initial');git('-C',repo,'remote','add','origin',str(remote));git('-C',repo,'push','origin','main')
    (repo/'src/recomp_rt/win/historical_intake.c').write_text('uncommitted user code')
    (repo/'README.md').write_text('staged user changes');git('-C',repo,'add','README.md')
    (repo/'notes.txt').write_text('untracked user file')
    status=git('-C',repo,'status','--porcelain');head=git('-C',repo,'rev-parse','HEAD');stashes=git('-C',repo,'stash','list')
    imports=src/'PlayerImports';imports.mkdir(parents=True);(imports/'import.lock').touch()
    generation='0123456789abcdef';(imports/'current').write_text(generation+'\n')
    (imports/f'catalog-{generation}.dat').write_bytes(random.Random(7).randbytes(21*1024**2))
    (imports/f'players-{generation}.bin').write_bytes(b'players')
    (imports/'new-players.bin').write_bytes(b'new players');(imports/'base-updates.bin').write_bytes(b'base updates')
    (imports/'correzioni.csv').write_text('private edits must not be uploaded')
    names=src/'PreparedDatabases';names.mkdir();(names/('names-v1-'+'a'*64+'.bin')).write_bytes(b'names')
    env={**os.environ,'XDG_CACHE_HOME':str(d/'cache'),'XDG_CONFIG_HOME':str(d/'config'),'XDG_DATA_HOME':str(d/'data')}
    cmd=[str(PS),'-NoLogo','-NoProfile','-File',str(ROOT/'tools/players/upload_ready.ps1'),'-Repository',str(repo),'-SourceRoot',str(src),'-WorkRoot',str(jobs),'-AllowLocalRemote']
    def run(success=True):
        r=subprocess.run(cmd,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
        assert (r.returncode==0)==success,r.stdout
        assert git('-C',repo,'status','--porcelain')==status and git('-C',repo,'rev-parse','HEAD')==head and git('-C',repo,'stash','list')==stashes
        assert (repo/'src/recomp_rt/win/historical_intake.c').read_text()=='uncommitted user code'
        return r.stdout
    initial=git('--git-dir',remote,'rev-parse','main');run()
    uploaded=git('--git-dir',remote,'rev-parse','main');assert uploaded!=initial
    changed=git('--git-dir',remote,'diff','--name-only','--no-renames',initial,uploaded).splitlines()
    assert all(re.fullmatch(r'packaging/player-data-upload/(manifest\.json|players-data\.zip\.part-\d+)',p) for p in changed)
    assert git('--git-dir',remote,'show','main:src/recomp_rt/win/historical_intake.c')=='original code'
    assert git('--git-dir',remote,'show','main:README.md')=='original readme'
    assert git('--git-dir',remote,'show','main:packaging/player-data-upload/README.md')=='keep documentation'
    payload=d/'uploaded';payload.mkdir()
    manifest=json.loads(git('--git-dir',remote,'show','main:packaging/player-data-upload/manifest.json'))
    assert len(manifest['parts'])==2
    for name in ['manifest.json',*[p['name'] for p in manifest['parts']]]:
        (payload/name).write_bytes(subprocess.check_output(['git','--git-dir',str(remote),'show','main:packaging/player-data-upload/'+name]))
    assembled=d/'assembled';runpy.run_path(str(ROOT/'tools/players/assemble_ready.py'))['assemble'](payload,assembled)
    assert (assembled/'PlayerImports/current').read_text()==generation+'\n'
    assert not (assembled/'PlayerImports/correzioni.csv').exists()
    assert not list(jobs.iterdir())
    repeated=run();assert 'gia presenti' in repeated,repeated;assert git('--git-dir',remote,'rev-parse','main')==uploaded
    # Server rejection leaves the source clone intact and keeps the prepared transaction.
    hook=remote/'hooks/pre-receive';hook.write_text('#!/bin/sh\necho rejected-for-test >&2\nexit 1\n');hook.chmod(0o755)
    (imports/'new-players.bin').write_bytes(b'updated data')
    output=run(False);assert 'INVIO NON COMPLETATO' in output
    assert git('--git-dir',remote,'rev-parse','main')==uploaded
    assert any((p/'repository/packaging/player-data-upload/manifest.json').exists() for p in jobs.iterdir())
    # Export errors cannot produce a commit or push.
    (imports/'base-updates.bin').unlink();run(False)
    assert git('--git-dir',remote,'rev-parse','main')==uploaded
print('PASS: scoped upload, split/reassembly, dirty/staged/untracked preservation, idempotence, rejection and export failure')
