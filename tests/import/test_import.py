#!/usr/bin/env python3
"""Exercise the public native import API with original-format synthetic ZIPs.

The small signature table is generated from these fixtures; production still
accepts only the authoritative signatures and corrections committed in source.
"""
import hashlib
import itertools
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[2]


def fixture(current=0, ca=100, career=None, born=2000, day=120, homonym=False):
    names = b'Alpha'.ljust(51,b'\0')+struct.pack('<iiB',0,0,0)
    names += (b'Alpha' if homonym else b'Beta').ljust(51,b'\0')+struct.pack('<iiB',1,0,0)
    lasts = b'Example'.ljust(51,b'\0')+struct.pack('<iiB',0,0,0)
    lasts += (b'Example' if homonym else b'Other').ljust(51,b'\0')+struct.pack('<iiB',1,0,0)
    nation=bytearray(290);struct.pack_into('<i',nation,0,0);nation[4:12]=b'England\0'
    clubs=bytearray(1162)
    for i,n in enumerate((b'Alpha FC',b'Beta FC')):
        struct.pack_into('<i',clubs,i*581,i);clubs[i*581+4:i*581+4+len(n)]=n;struct.pack_into('<i',clubs,i*581+83,0)
    staff=bytearray(2*110+2*70)
    for i in range(2):
        at=i*110
        struct.pack_into('<iiii',staff,at,i,i,i,-1)
        struct.pack_into('<hHI',staff,at+16,day if i==0 else 100,born if i==0 else (0 if homonym else 2001),1)
        struct.pack_into('<i',staff,at+26,0);struct.pack_into('<i',staff,at+57,current if i==0 else 0);struct.pack_into('<i',staff,at+97,i)
        struct.pack_into('<i',staff,220+i*70,i);struct.pack_into('<hh',staff,220+i*70+5,ca if i==0 else 80,180)
        if i==0:
            staff[220+0x1b]=19 if ca==100 else 9
            staff[220+0x1d]=3 if ca==100 else 17
            staff[220+0x25]=14 if ca==100 else 4
            staff[220+0x2d]=0 if ca==100 else 2
            staff[0x56]=16 if ca==100 else 8
            staff[0x58]=13 if ca==100 else 3
    history=bytearray()
    if career is not None:
        cid,year=career;history=bytearray(17);struct.pack_into('<iiHi',history,0,0,0,year,cid)
    index=bytearray(8+22*67)
    for i in range(22):struct.pack_into('<i',index,8+i*67+51,-1)
    tables=[('club.dat',0,2,0,1),('nation.dat',4,1,0,1),('staff.dat',6,2,0,2),('staff.dat',10,2,220,2),('first_names.dat',13,2,0,1),('second_names.dat',14,2,0,1),('staff_history.dat',17,len(history)//17,0,1)]
    for i,(name,table,n,off,fmt) in enumerate(tables):
        at=8+i*67;index[at:at+len(name)]=name.encode();struct.pack_into('<4i',index,at+51,table,n,off,fmt)
    return {'index.dat':index,'staff.dat':staff,'club.dat':clubs,'nation.dat':nation,'first_names.dat':names,'second_names.dat':lasts,'staff_history.dat':history}


def run():
    with tempfile.TemporaryDirectory(prefix='gold-import-fixtures-') as tmp:
        work=Path(tmp)
        fixtures=[('March 2008',fixture()),('November 2008',fixture(current=1,ca=120)),
                  ('December 2009',fixture(ca=140,career=(1,2006))),
                  ('December 2010',fixture(current=1,ca=160,career=(0,2005))),
                  ('January 2011',fixture(homonym=True)),
                  ('April 2011',fixture(born=2000,day=0)),
                  ('July 2011',fixture(born=2002)),
                  ('March 2008',fixture(current=1,ca=101)),
                  ('December 2011',fixture(born=0)),
                  ('June 2007',fixture(current=1,ca=50,born=0))]
        signatures=[];shifts=[];archives=[]
        for i,(name,files) in enumerate(fixtures):
            path=work/f'{i}.zip';archives.append(path)
            with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
                for file,data in files.items():z.writestr('Data/'+file,data)
            signatures.append('{"%s","n/a",%s,SEASONS_ROLE_SEASON,%d,%d,"%s","%s"}' %
                (name,name.split()[-1],len(files['club.dat']),len(files['staff.dat']),hashlib.sha256(files['club.dat']).hexdigest(),hashlib.sha256(files['staff.dat']).hexdigest()))
            shifts.append('{.name="%s"}' % name)
        meta=work/'metadata.c';meta.write_text('#include "seasons_db.h"\n#include "season_dates.h"\nconst SeasonKnownDb seasons_known_dbs[]={'+','.join(signatures)+'};\nconst int seasons_known_count=%d;\nconst SeasonDateShifts season_date_shifts[]={%s};\nconst int season_date_shifts_count=%d;\n' % (len(fixtures),','.join(shifts),len(fixtures)))
        binary=work/'import_driver'
        command=[os.environ.get('CC','cc'),'-std=gnu11','-O1','-g','-fsanitize=address,undefined',
                 '-I'+str(ROOT/'src/recomp_rt'),'-I'+str(ROOT/'src/recomp_rt/win'),
                 str(ROOT/'tests/import/import_driver.c'),str(ROOT/'src/recomp_rt/win/player_import.c'),
                 str(ROOT/'src/recomp_rt/win/seasons_zip.c'),str(ROOT/'src/recomp_rt/host/posix.c'),str(meta),'-o',str(binary)]
        subprocess.run(command,check=True)

        def invoke(label,indices,success=True):
            env={**os.environ,'RECOMP_PLAYER_IMPORT_DIR':str(work/label),'ASAN_OPTIONS':'detect_leaks=0'}
            result=subprocess.run([str(binary),*[str(archives[i]) for i in indices]],env=env,capture_output=True,text=True)
            assert (result.returncode==0)==success,(result.stdout,result.stderr)
            if not success:return result
            path=Path(result.stdout.splitlines()[-1]);data=path.read_bytes();magic,version,n,size,crc=struct.unpack_from('<8s4I',data)
            assert (magic,version,size)==(b'BOSINPK1',1,432) and zlib.crc32(data[24:])==crc
            rows=[data[24+i*432:24+(i+1)*432] for i in range(n)]
            assert [r[:32] for r in rows]==sorted(set(r[:32] for r in rows))
            return path,data,{r[32:84].split(b'\0')[0].decode():r for r in rows}

        original,a,rows=invoke('forward',[0,1]);_,b,_=invoke('reverse',[1,0]);assert a==b
        alpha=rows['Alpha'];assert (alpha[352+0x1b],alpha[352+0x1d],alpha[352+0x25],alpha[352+0x2d],alpha[422],alpha[424])==(19,17,4,2,16,3)
        assert alpha[196:248].split(b'\0')[0]==b'Alpha FC' and struct.unpack_from('<h',alpha,357)[0]==120
        first,again,_=invoke('forward',[1,0]);assert again==a and first==original
        first.unlink();healed,recovered,_=invoke('forward',[0]);assert healed!=first and recovered==a
        damaged=bytearray(recovered);damaged[-1]^=1;healed.write_bytes(damaged)
        healed,recovered,_=invoke('forward',[0]);assert recovered==a
        _,a,rows=invoke('forward',[2]);_,b,_=invoke('reverse',[2]);assert a==b and rows['Alpha'][196:248].split(b'\0')[0]==b'Beta FC'
        _,a,rows=invoke('forward',[3]);_,b,_=invoke('reverse',[3]);assert a==b and rows['Alpha'][196:248].split(b'\0')[0]==b'Alpha FC'
        _,_,rows=invoke('homonym',[4]);assert 'Alpha' not in rows
        _,_,rows=invoke('unknown-birthday',[5]);assert struct.unpack_from('<HHI',rows['Alpha'],188)==(2000,365,1)
        _,_,rows=invoke('unknown-birthday',[0]);assert struct.unpack_from('<HHI',rows['Alpha'],188)==(2000,120,0)
        _,_,rows=invoke('missing-birthday',[8]);assert 'Alpha' not in rows
        _,_,rows=invoke('missing-birthday',[0]);assert 'Alpha' in rows
        _,_,rows=invoke('missing-earlier',[9]);assert 'Alpha' not in rows
        _,_,rows=invoke('missing-earlier',[0]);assert rows['Alpha'][196:248].split(b'\0')[0]==b'Beta FC' and struct.unpack_from('<h',rows['Alpha'],357)[0]==100
        _,_,rows=invoke('conflicting-dob',[0,6]);assert 'Alpha' not in rows
        _,_,rows=invoke('ambiguous-current-club',[0,7]);assert 'Alpha' not in rows
        _,_,rows=invoke('ambiguous-current-club',[2]);assert rows['Alpha'][196:248].split(b'\0')[0]==b'Beta FC'
        # Import selection order and previous sessions must produce identical
        # canonical rows, including career clubs found in a later snapshot.
        for number,order in enumerate(itertools.permutations(range(4))):
            _,data,_=invoke('permutation'+str(number),order);assert data==a
        invoke('forward',[0,6,5],True)
        # Corrupt a selected archive; an earlier good member in the same batch
        # must not replace the committed catalogue when a later ZIP fails.
        archives[6].write_bytes(b'not a zip');prior=(work/'reverse/current').read_bytes();invoke('reverse',[5,6],False)
        assert (work/'reverse/current').read_bytes()==prior
        assert len(list((work/'forward').glob('catalog-*.dat')))<=2
        assert len(list((work/'forward').glob('players-*.bin')))<=2
        # A damaged authoritative catalogue cannot be silently discarded even
        # when the previously derived pack is still present.
        token=(work/'reverse/current').read_text().strip();catalogue=work/'reverse'/('catalog-'+token+'.dat')
        damaged=bytearray(catalogue.read_bytes());damaged[-1]^=1;catalogue.write_bytes(damaged)
        invoke('reverse',[0],False);assert (work/'reverse/current').read_bytes()==prior
        # Version-one catalogues discarded later skills. Selected archives must be
        # rescanned under the new policy, not short-circuited by their old hashes.
        pack,_,_=invoke('old-policy',[0,1]);current=(work/'old-policy/current').read_text().strip()
        cat=work/'old-policy'/('catalog-'+current+'.dat');legacy=bytearray(cat.read_bytes());struct.pack_into('<I',legacy,8,1);cat.write_bytes(legacy)
        _,_,migrated=invoke('old-policy',[0,1]);assert struct.unpack_from('<h',migrated['Alpha'],357)[0]==120
        print('Native ZIP import: order, first snapshot/career, deduplication, homonyms, DOB precision/conflicts and batch rollback passed')


if __name__=='__main__':run()
