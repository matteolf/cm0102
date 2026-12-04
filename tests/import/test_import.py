#!/usr/bin/env python3
"""Exercise the public native import API with original-format synthetic ZIPs.

The small signature table is generated from these fixtures; production still
accepts only the authoritative signatures and corrections committed in source.
"""
import csv
import io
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
        struct.pack_into('<hHI',staff,at+16,day if i==0 else 100,born if i==0 else (2002 if homonym else 2001),1)
        struct.pack_into('<i',staff,at+26,0);struct.pack_into('<i',staff,at+57,current if i==0 else 0);struct.pack_into('<i',staff,at+97,i)
        struct.pack_into('<i',staff,220+i*70,i);struct.pack_into('<hh',staff,220+i*70+5,ca if i==0 else 80,200 if i==0 and ca==100 else 180)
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
        missing_name=fixture();missing_name['second_names.dat']=bytes(120)
        missing_nation=fixture();struct.pack_into('<i',missing_nation['staff.dat'],26,999)
        missing_club=fixture(current=999)
        fixtures.extend([('March 2008',missing_name),('March 2008',missing_nation),('March 2008',missing_club)])
        accented=fixture(current=999);accented['first_names.dat']=b'Jos\xe9'.ljust(51,b'\0')+accented['first_names.dat'][51:]
        fixtures.append(('December 2011',accented))
        french=fixture();french['nation.dat'][4:12]=b'France\0\0';fixtures.append(('March 2008',french))
        bad_attributes=fixture();bad_attributes['first_names.dat']=bytes(120);struct.pack_into('<i',bad_attributes['staff.dat'],97,999)
        fixtures.append(('March 2008',bad_attributes))
        unemployed=fixture(current=-1);nickname=fixture();nickname['first_names.dat']=bytes(120)
        exact=fixture(homonym=True);struct.pack_into('<hHI',exact['staff.dat'],126,120,2000,1)
        fixtures.extend([('March 2008',unemployed),('March 2008',nickname),('March 2008',exact)])
        fixtures.extend([("March 2008",fixture(born=1979)),("March 2008",fixture(born=1980))])
        tie_a=fixture(ca=120);tie_b=fixture(ca=120)
        tie_b['staff.dat'][220+0x1b]=15
        fixtures.extend([('March 2008',tie_a),('November 2008',tie_b)])
        # One real person under two source spellings; Spain club, Argentina person.
        for given,clubname in [('Leo','F.C. Barcelona C'),('Lionel','F.C. Barcelona')]:
            files=fixture(born=1987,day=175)
            files['first_names.dat']=given.encode().ljust(51,b'\0')+files['first_names.dat'][51:]
            files['second_names.dat']=b'Messi'.ljust(51,b'\0')+files['second_names.dat'][51:]
            nat=bytearray(files['nation.dat']);nat[4:55]=b'Argentina'.ljust(51,b'\0');other=bytearray(290);struct.pack_into('<i',other,0,1);other[4:55]=b'Spain'.ljust(51,b'\0');files['nation.dat']=nat+other
            files['club.dat'][4:55]=clubname.encode().ljust(51,b'\0');struct.pack_into('<i',files['club.dat'],83,1);struct.pack_into('<i',files['club.dat'],581+83,1)
            for i in range(22):
                at=8+i*67
                if struct.unpack_from('<i',files['index.dat'],at+51)[0]==4:struct.pack_into('<i',files['index.dat'],at+55,2)
            fixtures.append(('March 2008',files))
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
            env={**os.environ,'RECOMP_PLAYER_IMPORT_DIR':str(work/label),'ASAN_OPTIONS':'detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1'}
            result=subprocess.run([str(binary),*[str(archives[i]) for i in indices]],env=env,capture_output=True,text=True)
            assert (result.returncode==0)==success,(result.stdout,result.stderr)
            if not success:return result
            path=Path(result.stdout.splitlines()[-1]);data=path.read_bytes();magic,version,n,size,crc=struct.unpack_from('<8s4I',data)
            assert (magic,version,size)==(b'BOSINPK1',1,432) and zlib.crc32(data[24:])==crc
            rows=[data[24+i*432:24+(i+1)*432] for i in range(n)]
            assert [r[:32] for r in rows]==sorted(set(r[:32] for r in rows))
            return path,data,{r[32:84].split(b'\0')[0].decode():r for r in rows}

        _,_,messi_rows=invoke('messi-source-alias',[23,24]);messi=messi_rows['Lionel']
        assert messi[84:136].split(b'\0')[0]==b'Messi' and messi[196:248].split(b'\0')[0]==b'F.C. Barcelona'
        assert messi[:32]==hashlib.sha256(b'historical-player-v1\0leo|messi').digest()
        assert 'Leo' not in messi_rows


        _,tie_forward,_=invoke('equal-ca-forward',[21,22]);_,tie_reverse,_=invoke('equal-ca-reverse',[22,21]);assert tie_forward==tie_reverse
        original,a,rows=invoke('forward',[0,1]);_,b,_=invoke('reverse',[1,0]);assert a==b
        alpha=rows['Alpha'];assert (alpha[352+0x1b],alpha[352+0x1d],alpha[352+0x25],alpha[352+0x2d],alpha[422],alpha[424])==(9,17,4,2,16,3)
        assert alpha[196:248].split(b'\0')[0]==b'Alpha FC' and struct.unpack_from('<h',alpha,357)[0]==120
        assert struct.unpack_from('<h',alpha,359)[0]==200  # maximum PA comes from the lower-CA source
        first,again,_=invoke('forward',[1,0]);assert again==a and first==original
        first.unlink();healed,recovered,_=invoke('forward',[0]);assert healed!=first and recovered==a
        damaged=bytearray(recovered);damaged[-1]^=1;healed.write_bytes(damaged)
        healed,recovered,_=invoke('forward',[0]);assert recovered==a
        _,a,rows=invoke('forward',[2]);_,b,_=invoke('reverse',[2]);assert a==b and rows['Alpha'][196:248].split(b'\0')[0]==b'Beta FC'
        _,a,rows=invoke('forward',[3]);_,b,_=invoke('reverse',[3]);assert a==b and rows['Alpha'][196:248].split(b'\0')[0]==b'Alpha FC'
        _,_,rows=invoke('homonym',[4]);assert 'Alpha' not in rows
        _,_,rows=invoke('unknown-birthday',[5]);assert 'Alpha' not in rows
        _,_,rows=invoke('unknown-birthday',[0]);assert struct.unpack_from('<HHI',rows['Alpha'],188)==(2000,120,0)
        _,_,rows=invoke('missing-birthday',[8]);assert 'Alpha' not in rows
        _,_,rows=invoke('missing-birthday',[0]);assert 'Alpha' in rows
        _,_,rows=invoke('missing-earlier',[9]);assert 'Alpha' not in rows
        _,_,rows=invoke('missing-earlier',[0]);assert rows['Alpha'][196:248].split(b'\0')[0]==b'Alpha FC' and struct.unpack_from('<h',rows['Alpha'],357)[0]==100
        _,_,rows=invoke('conflicting-dob',[0,6]);assert 'Alpha' not in rows
        _,_,rows=invoke('ambiguous-current-club',[0,7]);assert 'Alpha' not in rows
        _,_,rows=invoke('ambiguous-current-club',[2]);assert rows['Alpha'][196:248].split(b'\0')[0]==b'Beta FC'
        # Import selection order and previous sessions must produce identical
        # canonical rows, including career clubs found in a later snapshot.
        for number,order in enumerate(itertools.permutations(range(4))):
            _,data,_=invoke('permutation'+str(number),order);assert data==a
        invoke('forward',[0,6,5],True)
        def command(label,*args,success=True):
            env={**os.environ,'RECOMP_PLAYER_IMPORT_DIR':str(work/label),'ASAN_OPTIONS':'detect_leaks=0','UBSAN_OPTIONS':'halt_on_error=1'}
            r=subprocess.run([str(binary),*map(str,args)],env=env,capture_output=True,text=True)
            assert (r.returncode==0)==success,(args,r.stdout,r.stderr)
            return r
        # Previously persisted club-conflict flags must not hide the corrected alias.
        directory=work/'messi-source-alias';token=(directory/'current').read_text().strip();catalog=directory/f'catalog-{token}.dat';raw=bytearray(catalog.read_bytes());count,sources=struct.unpack_from('<II',raw,12)
        for i in range(count):
            at=32+sources*32+i*448
            if raw[at+32:at+84].split(b'\0')[0]==b'Lionel':struct.pack_into('<I',raw,at+444,struct.unpack_from('<I',raw,at+444)[0]|4)
        struct.pack_into('<I',raw,24,zlib.crc32(raw[32:]));catalog.write_bytes(raw)
        command('messi-source-alias','--consolidate');_,_,messi_rows=invoke('messi-source-alias',[23,24]);assert 'Lionel' in messi_rows
        def csv_rows(label):
            data=(work/label/'correzioni.csv').read_bytes();assert data.startswith(b'\xef\xbb\xbf')
            reader=csv.DictReader(io.StringIO(data.decode('utf-8-sig')),delimiter=';')
            assert 'action' not in reader.fieldnames
            # Exercise backward-compatible actions in the legacy cases below.
            result=[]
            for row in reader:
                copy={}
                for key,value in row.items():
                    copy[key]=value
                    if key=='how_to_fix':copy['action']=''
                result.append(copy)
            return result
        _,_,older=invoke('cutoff-old',[19]);assert 'Alpha' in older
        _,_,boundary=invoke('cutoff-boundary',[20]);assert 'Alpha' in boundary
        command('cutoff-boundary','--prepare');_,_,boundary=invoke('cutoff-boundary',[20]);assert 'Alpha' in boundary
        # ZIP packaging must not change database identity or reject repeated
        # directory entries. Mixed separators and ./ are common repackaging.
        _,layout_expected,_=invoke('layout-reference',[0])
        for label,prefix in [('root-layout',''),('windows-layout','Bundle\\Data\\'),('dot-layout','./Bundle//Data/')]:
            path=work/(label+'.zip')
            with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
                if prefix:
                    import warnings
                    with warnings.catch_warnings():
                        warnings.simplefilter('ignore',UserWarning)
                        z.writestr(prefix,b'');z.writestr(prefix,b'')
                for number,(name,data) in enumerate(fixtures[0][1].items()):
                    z.writestr(prefix+('./' if number%2 else '')+name.upper(),data)
            result=command(label,path)
            assert Path(result.stdout.splitlines()[-1]).read_bytes()==layout_expected
        ambiguous_zip=work/'ambiguous-layout.zip'
        with zipfile.ZipFile(ambiguous_zip,'w') as z:
            for name,data in fixtures[0][1].items():z.writestr('Data/'+name,data)
            z.writestr('./Data//STAFF.DAT',fixtures[0][1]['staff.dat'])
        for _ in range(2):
            result=command('retry-layout',ambiguous_zip)
            assert '0 gia presenti' in result.stdout and 'Nomi duplicati' in result.stdout
            assert len(csv_rows('retry-layout'))==1
        def edit(label,rows):
            target=work/(label+'-edited.csv')
            with target.open('w',encoding='utf-8-sig',newline='') as f:
                writer=csv.DictWriter(f,fieldnames=rows[0].keys(),delimiter=';');writer.writeheader();writer.writerows(rows)
            return target
        # All early exclusions retain source row IDs even without identity hashes.
        for idx,reason in [(10,'NAME_MISSING'),(11,'NATIONALITY_MISSING'),(12,'CLUB_MISSING')]:
            label='early'+str(idx);invoke(label,[idx]);issues=csv_rows(label)
            assert issues and all(r['reason_code']==reason for r in issues)
            assert issues[0]['source_id']=='0' and issues[0]['source_zip']==str(idx)+'.zip'
            assert issues[0]['source_sha256']==hashlib.sha256(archives[idx].read_bytes()).hexdigest()
        # A changed row without action must not be silently ignored, nor may
        # consolidation overwrite the selected edits. Preserve a byte-exact copy.
        invoke('blank-action',[12]);rows=csv_rows('blank-action')
        rows[0]['club']='Alpha FC';rows[0]['club_nation']='England'
        edited=edit('blank-action',rows);direct=work/'blank-action/correzioni.csv';direct.write_bytes(edited.read_bytes())
        edited_bytes=direct.read_bytes();previous=(work/'blank-action/current').read_bytes()
        outcome=command('blank-action','--csv',direct);assert '1 aggiunti' in outcome.stdout
        assert (work/'blank-action/current').read_bytes()!=previous
        backups=list((work/'blank-action/CSVBackup').glob('*.csv'));assert backups and any(p.read_bytes()==edited_bytes for p in backups)
        command('blank-action','--consolidate')
        assert not csv_rows('blank-action')
        _,_,fixed=invoke('blank-action',[12]);assert 'Alpha' in fixed
        # Old exports omitted action: retain column alignment and apply a
        # changed proposal, exactly as for the Papadopoulos report.
        invoke('legacy-columns',[12]);rows=csv_rows('legacy-columns')
        rows[0].update(club='Alpha FC',club_nation='England',birth_date='17/01/1985')
        for row in rows:row.pop('action')
        outcome=command('legacy-columns','--csv',edit('legacy-columns',rows));assert '1 aggiunti' in outcome.stdout
        _,_,fixed=invoke('legacy-columns',[12]);assert struct.unpack_from('<HH',fixed['Alpha'],188)==(1985,16)
        # Excel's Italian date formatting must also work in corrections.csv.
        for number,date in enumerate(['1/5/2000',' 01/05/2000 ','2000-05-01']):
            label='localized-date'+str(number);invoke(label,[12]);rows=csv_rows(label)
            rows[0].update(club='Alpha FC',club_nation='England',action='apply',birth_date=date)
            command(label,'--csv',edit(label,rows));_,_,fixed=invoke(label,[12])
            assert struct.unpack_from('<HH',fixed['Alpha'],188)==(2000,121)
        for number,date in enumerate(['31/02/2000','05/31/2000','', '01/05/00','########']):
            label='invalid-local-date'+str(number);invoke(label,[12]);rows=csv_rows(label)
            rows[0].update(club='Alpha FC',club_nation='England',action='apply',birth_date=date)
            previous=(work/label/'current').read_bytes()
            result=command(label,'--csv',edit(label,rows),success=False)
            assert 'birth_date non valida' in result.stdout and (work/label/'current').read_bytes()==previous
        invoke('date-format-only',[12]);rows=csv_rows('date-format-only')
        rows[0]['birth_date']='30/04/2000';rows[0]['original_birth_date']='30/04/2000'
        command('date-format-only','--csv',edit('date-format-only',rows))
        # Accept corrections entered in the original columns without action.
        invoke('original-only',[12]);rows=csv_rows('original-only')
        rows[0].update(original_club='Alpha FC',original_club_nation='England')
        result=command('original-only','--csv',edit('original-only',rows));assert '1 aggiunti' in result.stdout
        # A changed proposal takes precedence over a changed reference cell.
        invoke('both-columns',[12]);rows=csv_rows('both-columns')
        rows[0].update(original_club='Not a club',club='Alpha FC',club_nation='England')
        result=command('both-columns','--csv',edit('both-columns',rows));assert '1 aggiunti' in result.stdout
        # Invalid edits in original cells remain pending, not a fatal CSV error.
        invoke('invalid-original',[12,13]);rows=csv_rows('invalid-original')
        for row in rows:
            row.update(club='Alpha FC',club_nation='England')
            if row['first_name']!='Alpha':row['original_birth_date']='31/02/2000'
        result=command('invalid-original','--csv',edit('invalid-original',rows))
        assert '1 aggiunti' in result.stdout and '1 righe ancora non valide' in result.stdout
        # Repair an identity which never existed. Existing Beta is never overwritten.
        issues=csv_rows('early11');issues[0]['nationality']='England';issues[0]['action']='apply'
        corrected=edit('early11',issues);command('early11','--csv',corrected)
        _,_,rows=invoke('early11',[11]);assert 'Alpha' in rows and not csv_rows('early11')
        invoke('accented',[13]);accent=csv_rows('accented');assert accent[0]['first_name']=='José'
        accent[0]['club']='Alpha FC';accent[0]['club_nation']='England';accent[0]['action']='apply'
        command('accented','--csv',edit('accented',accent));assert not csv_rows('accented')
        invoke('nationality-conflict',[0,14]);conflicts=csv_rows('nationality-conflict')
        assert conflicts and all(v['reason_code']=='NATIONALITY_CONFLICT' for v in conflicts)
        invoke('bad-attributes',[15]);badattrs=csv_rows('bad-attributes');badattrs[0]['first_name']='Alpha';badattrs[0]['action']='apply'
        command('bad-attributes','--csv',edit('bad-attributes',badattrs),success=False)
        # Existing identities accept edited valid proposals without action.
        # Keep the selected attributes rather than an issue's older source values.
        invoke('repair',[4]);issues=csv_rows('repair');assert issues[0]['reason_code']=='BIRTH_DATE_CONFLICT'
        issues[0]['birth_date']='2000-02-29';issues[0]['action']=''
        corrected=edit('repair',issues);outcome=command('repair','--csv',corrected);assert '1 aggiornati' in outcome.stdout
        _,_,rows=invoke('repair',[0]);assert struct.unpack_from('<HH',rows['Alpha'],188)==(2000,59)
        command('repair','--csv',corrected) # identical replay is a no-op
        issues[0]['birth_date']='2000-03-01';command('repair','--csv',edit('repair',issues),success=False)
        # Complete conflict proposals apply with the current action-free CSV.
        invoke('confirm-no-action',[4]);issues=csv_rows('confirm-no-action')
        for issue in issues:issue.pop('action')
        assert '1 aggiornati' in command('confirm-no-action','--csv',edit('confirm-no-action',issues)).stdout
        # Legacy apply remains accepted for identities already in the catalogue.
        invoke('legacy-apply',[4]);issues=csv_rows('legacy-apply');issues[0].update(birth_date='2000-02-29',action='apply')
        assert '1 aggiornati' in command('legacy-apply','--csv',edit('legacy-apply',issues)).stdout
        # One invalid edited row does not discard another valid correction.
        invoke('partial-csv',[12,13]);issues=csv_rows('partial-csv');assert len(issues)>=2
        for row in issues:
            if row['first_name']=='Alpha':row.update(club='Alpha FC',club_nation='England')
            else:row.update(club='Alpha FC',club_nation='England',birth_date='31/02/2000')
        outcome=command('partial-csv','--csv',edit('partial-csv',issues))
        assert '1 aggiunti' in outcome.stdout and '1 righe ancora non valide' in outcome.stdout
        # Entire CSV rolls back for bad key, duplicate row, formula, date, mapping or action.
        invoke('badcsv',[4]);base=csv_rows('badcsv');previous=(work/'badcsv/current').read_bytes()
        for field,value in [('identity_key','0'*64),('source_sha256','f'*64),('source_id','999'),('birth_date','2001-02-29'),('nationality','Unknown'),('action','delete'),('first_name','=1+1')]:
            rows=[dict(base[0])];rows[0]['birth_date']='2000-01-01';rows[0]['action']='replace_review';rows[0][field]=value
            command('badcsv','--csv',edit('badcsv',rows),success=False)
            assert (work/'badcsv/current').read_bytes()==previous
        rows=[dict(base[0]),dict(base[0])];rows[0]['action']='skip';command('badcsv','--csv',edit('badcsv',rows),success=False)
        rows=[dict(base[0])];rows[0]['action']='skip';command('badcsv','--csv',edit('badcsv',rows));assert not csv_rows('badcsv')
        # Persistence after process restart, quoted filename, UTF-8 and Excel formula safety.
        weird=work/'=é;"quoted".zip';weird.write_bytes(archives[4].read_bytes())
        command('utf8',weird);issues=csv_rows('utf8');assert issues[0]['source_zip'].startswith("'=é;")
        command('utf8','--export');assert len(csv_rows('utf8'))==1
        assert 'da correggere' in command('utf8','--history').stdout
        # Unknown complete database and incomplete database are durable issues.
        unknown=fixture(ca=177);up=work/'unknown.zip'
        with zipfile.ZipFile(up,'w') as z:
            for name,data in unknown.items():z.writestr('Data/'+name,data)
        command('unknown',up);assert len(csv_rows('unknown'))==3 and csv_rows('unknown')[0]['reason_code']=='DATABASE_NOT_RECOGNIZED'
        assert 'firma non censita' in (work/'unknown/riepilogo.txt').read_text()
        nested=work/'bundle.zip'
        with zipfile.ZipFile(nested,'w') as z:z.writestr('Database.zip',archives[0].read_bytes())
        result=command('bundle',nested)
        assert 'archivi ZIP interni' in result.stdout
        incomplete=work/'incomplete.zip'
        with zipfile.ZipFile(incomplete,'w') as z:z.writestr('Data/index.dat',b'incomplete')
        command('incomplete',incomplete);assert csv_rows('incomplete')[0]['reason_code']=='DATABASE_INCOMPLETE'
        assert 'staff.dat' in (work/'incomplete/riepilogo.txt').read_text()
        command('unreadable',work/'missing.zip',archives[0]);assert csv_rows('unreadable')[0]['reason_code']=='ZIP_UNREADABLE'
        assert 'missing.zip' in (work/'unreadable/riepilogo.txt').read_text()
        # Every early exclusion survives a large report and process restart.
        many=work/'many.zip'
        with zipfile.ZipFile(many,'w',zipfile.ZIP_DEFLATED) as z:
            for i in range(80):
                for name,data in missing_name.items():z.writestr(f'Data{i}/'+name,data)
        command('many',many);assert len(csv_rows('many'))==160
        command('many','--export');assert len(csv_rows('many'))==160
        # Structural ZIP traversal/duplicate members are rejected durably.
        unsafe=work/'unsafe.zip'
        with zipfile.ZipFile(unsafe,'w') as z:z.writestr('../index.dat',b'bad')
        command('unsafe',unsafe);assert csv_rows('unsafe')[0]['reason_code']=='ZIP_INVALID'
        # A ZIP may change an existing player in its first database and fail
        # CRC validation in the second. Roll back players and appended source
        # history without copying the entire existing multi-GB issue array.
        prior=invoke('partial-rollback',[0])[1]
        partial=work/'partial.zip'
        with zipfile.ZipFile(partial,'w') as z:
            for group,files in [('Data1',fixtures[1][1]),('Data2',fixtures[2][1])]:
                for name,data in files.items():z.writestr(group+'/'+name,data)
        damaged=bytearray(partial.read_bytes());at=damaged.index(b'PK\x01\x02')
        while damaged[at:at+4]==b'PK\x01\x02':
            namelen,extra,comment=struct.unpack_from('<HHH',damaged,at+28)
            name=damaged[at+46:at+46+namelen]
            if name==b'Data2/staff.dat':
                struct.pack_into('<I',damaged,at+16,123);break
            at+=46+namelen+extra+comment
        else:raise AssertionError('missing central directory entry')
        partial.write_bytes(damaged)
        command('partial-rollback',partial)
        pack=next((work/'partial-rollback').glob('players-'+(work/'partial-rollback/current').read_text().strip()+'.bin'))
        assert pack.read_bytes()==prior
        issues=csv_rows('partial-rollback')
        assert len(issues)==1 and issues[0]['reason_code']=='ZIP_INVALID'
        # Manifest replacement failure preserves the authoritative generation and CSV.
        invoke('rollback',[0]);token=(work/'rollback/current').read_bytes();csv_before=(work/'rollback/correzioni.csv').read_bytes()
        (work/'rollback/current.tmp').mkdir();invoke('rollback',[8],False)
        assert (work/'rollback/current').read_bytes()==token and (work/'rollback/correzioni.csv').read_bytes()==csv_before
        # Complete CSV synchronization: omissions delete, new rows add, precise counts.
        def db_read(label):
            target=work/label/'database.csv'
            with target.open(encoding='utf-8-sig',newline='') as f:
                meta=f.readline().rstrip('\r\n');reader=csv.DictReader(f,delimiter=';')
                return meta,list(reader),reader.fieldnames
        def db_write(label,meta,rows,columns):
            target=work/(label+'-database-edited.csv')
            with target.open('w',encoding='utf-8-sig',newline='') as f:
                # Excel pads the control row to the same column count.
                csv.writer(f,delimiter=';').writerow(meta.split(';'))
                writer=csv.DictWriter(f,fieldnames=columns,delimiter=';');writer.writeheader();writer.writerows(rows)
            return target
        invoke('sync',[0]);command('sync','--export');meta,full,cols=db_read('sync')
        assert len(full)==2 and all(r['tipo']=='giocatore' for r in full)
        assert 'NAME_MISSING' in (work/'sync/GUIDA-CSV.txt').read_text(encoding='utf-8-sig')
        unchanged=command('sync','--csv',work/'sync/database.csv');assert '0 aggiunti, 0 aggiornati, 0 eliminati' in unchanged.stdout
        before_cutoff=[dict(r) for r in full];before_cutoff[0]['data_nascita']='1799-12-31'
        invalid_cutoff=command('sync','--csv',db_write('sync',meta,before_cutoff,cols),success=False);assert 'data_nascita non valida' in invalid_cutoff.stdout
        alpha=next(dict(r) for r in full if r['nome']=='Alpha');alpha['data_nascita']='28/02/1999'
        new={k:'' for k in cols};new.update(tipo='nuovo',nome='Gamma',cognome='Nuovo',data_nascita='2000-01-31',nazione='England',club='Alpha FC',nazione_club='England',abilita_attuale='60',abilita_potenziale='120',ruolo='MC')
        changed_file=db_write('sync',meta,[alpha,new],cols)
        outcome=command('sync','--csv',changed_file);assert '1 aggiunti, 1 aggiornati, 1 eliminati' in outcome.stdout
        assert '1 aggiunti' in (work/'sync/risultato-CSV.txt').read_text()
        _,_,people=invoke('sync',[1]);assert set(people)=={'Alpha','Gamma'} and struct.unpack_from('<H',people['Alpha'],188)[0]==1999
        assert struct.unpack_from('<h',people['Gamma'],357)[0]==60 and people['Gamma'][352+19]==20
        # A stale snapshot cannot silently delete a changed catalogue.
        previous=(work/'sync/current').read_bytes();command('sync','--csv',changed_file,success=False);assert (work/'sync/current').read_bytes()==previous
        command('sync','--export');meta,full,cols=db_read('sync')
        for field,value in [('chiave','f'*64),('data_nascita','2001-02-29'),('nazione','Invented'),('azione','oops')]:
            bad=[dict(r) for r in full];bad[0][field]=value
            result=command('sync','--csv',db_write('sync',meta,bad,cols),success=False)
            assert '0 aggiunti, 0 aggiornati, 0 eliminati' in result.stdout
            assert (work/'sync/current').read_bytes()==previous
        duplicate=dict(new);duplicate['nome']='Alpha';duplicate['cognome']='Example'
        command('sync','--csv',db_write('sync',meta,full+[duplicate],cols),success=False)
        assert (work/'sync/current').read_bytes()==previous
        # Rename is persistent and does not let future ZIP merges resurrect the old name.
        renamed=[dict(r) for r in full];next(r for r in renamed if r['nome']=='Alpha')['nome']='Delta'
        command('sync','--csv',db_write('sync',meta,renamed,cols));_,_,people=invoke('sync',[2]);assert set(people)=={'Delta','Gamma'}
        command('sync','--export');meta,full,cols=db_read('sync')
        # Failed manifest publication rolls back deletions and manual additions together.
        previous=(work/'sync/current').read_bytes();(work/'sync/current.tmp').mkdir()
        command('sync','--csv',db_write('sync',meta,[],cols),success=False);assert (work/'sync/current').read_bytes()==previous
        (work/'sync/current.tmp').rmdir()
        command('sync','--csv',db_write('sync',meta,[],cols));_,_,people=invoke('sync',[3]);assert not people
        command('sync','--export');meta,full,cols=db_read('sync');assert not full
        restore=dict(new);restore['abilita_attuale']='70'
        command('sync','--csv',db_write('sync',meta,[restore],cols));_,_,people=invoke('sync',[0]);assert set(people)=={'Gamma'} and struct.unpack_from('<h',people['Gamma'],357)[0]==70
        # Early exclusions can be repaired in the full CSV without touching unchanged errors.
        invoke('sync-errors',[10]);command('sync-errors','--export');meta,full,cols=db_read('sync-errors')
        assert len(full)==2 and all(r['tipo']=='escluso' for r in full)
        full[0]['nome']='Recovered';full[0]['cognome']='RecoveredLast';edited=db_write('sync-errors',meta,full,cols);direct=work/'sync-errors/database.csv';direct.write_bytes(edited.read_bytes());outcome=command('sync-errors','--csv',direct);assert '1 aggiunti' in outcome.stdout
        command('sync-errors','--export');meta,full,cols=db_read('sync-errors')
        player=next(r for r in full if r['tipo']=='giocatore')
        command('sync-errors','--csv',db_write('sync-errors',meta,[player],cols));assert not csv_rows('sync-errors')
        _,data,people=invoke('free-agents',[16])
        assert not people['Alpha'][196]
        assert struct.unpack_from('<H',people['Alpha'],430)[0]==(0x8000|2008)
        _,data,people=invoke('nicknames',[17]);assert struct.unpack_from('<I',data,12)[0]==2
        assert all(not data[24+i*432+32] and data[24+i*432+84] for i in range(2))
        _,data,people=invoke('exact-homonyms',[18]);assert set(people)=={'Alpha'} and not csv_rows('exact-homonyms')
        assert struct.unpack_from('<h',people['Alpha'],357)[0]==100 and people['Alpha'][352+0x1b]==19
        assert len(csv_rows('homonym'))==1
        invoke('automatic-missing',[8]);assert not csv_rows('automatic-missing')
        # Bundled update corrects existing identities without source-key matching.
        # Local accepted edits/deletions and unrelated manual players win.
        invoke('bundle',[0]);command('bundle','--export');meta,brows,bcols=db_read('bundle')
        next(r for r in brows if r['nome']=='Alpha')['nome']='Bundled'
        command('bundle','--csv',db_write('bundle',meta,brows,bcols))
        # The consolidated profile may contain better attributes than an old
        # accepted issue snapshot. Never replay that stale snapshot on install.
        bt=(work/'bundle/current').read_text().strip();bc=work/'bundle'/f'catalog-{bt}.dat';raw=bytearray(bc.read_bytes())
        bn,bns=struct.unpack_from('<II',raw,12);bi=struct.unpack_from('<I',raw,28)[0];start=32+bns*32+bn*448+bns*1064
        for i in range(bi):
            at=start+i*1696
            if struct.unpack_from('<I',raw,at+376)[0]==1 and raw[at+1248+32:at+1248+84].split(b'\0')[0]==b'Bundled':struct.pack_into('<h',raw,at+1248+357,50)
        struct.pack_into('<I',raw,24,zlib.crc32(raw[32:]));bc.write_bytes(raw)
        invoke('bundle-plain',[0]);command('bundle-plain','--bundle',work/'bundle')
        _,_,people=invoke('bundle-plain',[0]);assert set(people)=={'Bundled','Beta'} and struct.unpack_from('<h',people['Bundled'],357)[0]==100
        before=(work/'bundle-plain/current').read_bytes()
        command('bundle-plain','--bundle',work/'bundle');assert (work/'bundle-plain/current').read_bytes()==before
        command('sync','--bundle',work/'bundle');_,_,people=invoke('sync',[0]);assert set(people)=={'Gamma'}
        invoke('bundle-edited',[0]);command('bundle-edited','--export');meta,lrows,lcols=db_read('bundle-edited')
        next(r for r in lrows if r['nome']=='Alpha')['nome']='Local'
        command('bundle-edited','--csv',db_write('bundle-edited',meta,lrows,lcols))
        command('bundle-edited','--bundle',work/'bundle');_,_,people=invoke('bundle-edited',[0]);assert set(people)=={'Local','Beta'}
        # Three-way update: unchanged shipped corrections advance; user edits
        # and row deletions remain local. Keep the old immutable generation in
        # the cache until synchronization has completed.
        for label in ('bundle-next-plain','bundle-next-edit','bundle-next-delete'):
            command(label,'--bundle',work/'bundle')
        command('bundle-next-edit','--export');m,rs,cols=db_read('bundle-next-edit')
        next(r for r in rs if r['nome']=='Bundled')['nome']='Personal'
        command('bundle-next-edit','--csv',db_write('bundle-next-edit',m,rs,cols))
        command('bundle-next-delete','--export');m,rs,cols=db_read('bundle-next-delete')
        rs=[r for r in rs if r['nome']!='Bundled']
        command('bundle-next-delete','--csv',db_write('bundle-next-delete',m,rs,cols))
        command('bundle','--export');m,rs,cols=db_read('bundle')
        next(r for r in rs if r['nome']=='Bundled')['nome']='Latest'
        command('bundle','--csv',db_write('bundle',m,rs,cols))
        command('bundle-next-plain','--bundle',work/'bundle')
        _,_,people=invoke('bundle-next-plain',[0]);assert set(people)=={'Latest','Beta'},set(people)
        command('bundle-next-edit','--bundle',work/'bundle')
        _,_,people=invoke('bundle-next-edit',[0]);assert set(people)=={'Personal','Beta'},set(people)
        command('bundle-next-delete','--bundle',work/'bundle')
        _,_,people=invoke('bundle-next-delete',[0]);assert set(people)=={'Beta'},set(people)
        # Strict pruning only touches obsolete generation files, not CSV/saves.
        (work/'bundle/keep.sav').write_bytes(b'private')
        csv_before=(work/'bundle/database.csv').read_bytes()
        command('bundle','--prune-bundle',work/'bundle')
        assert (work/'bundle/keep.sav').read_bytes()==b'private'
        assert (work/'bundle/database.csv').read_bytes()==csv_before
        assert len(list((work/'bundle').glob('catalog-*.dat')))==1
        # A failed publication or corrupt bundle never replaces local current.
        invoke('bundle-fail',[0]);before=(work/'bundle-fail/current').read_bytes();(work/'bundle-fail/current.tmp').mkdir()
        command('bundle-fail','--bundle',work/'bundle',success=False);assert (work/'bundle-fail/current').read_bytes()==before
        (work/'bundle-fail/current.tmp').rmdir()
        token=(work/'bundle/current').read_text().strip();bp=work/'bundle'/f'players-{token}.bin';damaged=bytearray(bp.read_bytes());damaged[-1]^=1;bp.write_bytes(damaged)
        command('bundle-fail','--bundle',work/'bundle',success=False);assert (work/'bundle-fail/current').read_bytes()==before
        # Corrupt a selected archive; an earlier good member in the same batch
        # must not replace the committed catalogue when a later ZIP fails.
        archives[6].write_bytes(b'not a zip');prior=(work/'reverse/current').read_bytes();invoke('reverse',[5,6],True)
        assert (work/'reverse/current').read_bytes()!=prior
        prior=(work/'reverse/current').read_bytes()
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
        cat=work/'old-policy'/('catalog-'+current+'.dat');legacy=bytearray(cat.read_bytes());n,ns=struct.unpack_from('<II',legacy,12);legacy=legacy[:32+ns*32+n*448];struct.pack_into('<I',legacy,8,1);struct.pack_into('<I',legacy,28,0);struct.pack_into('<I',legacy,24,zlib.crc32(legacy[32:]));cat.write_bytes(legacy)
        _,_,migrated=invoke('old-policy',[0,1]);assert struct.unpack_from('<h',migrated['Alpha'],357)[0]==120
        print('Native ZIP/CSV: UTF-8, error guidance, full sync add/update/delete, exact counters, stale/duplicate protection, persistent deletions and atomic rollback passed')


if __name__=='__main__':run()
