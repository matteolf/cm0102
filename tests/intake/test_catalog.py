#!/usr/bin/env python3
import contextlib
import datetime as dt
import hashlib
import importlib.util
import io
import json
import os
from pathlib import Path
import shutil
import sqlite3
import struct
import tempfile
import unittest
from unittest import mock
import zipfile
import zlib

ROOT=Path(__file__).resolve().parents[2]
spec=importlib.util.spec_from_file_location('intake_catalog',ROOT/'tools/intake/catalog.py')
catalog=importlib.util.module_from_spec(spec);spec.loader.exec_module(catalog)


def database(people,fmt=2,club_name='F.C. Barcelona'):
    def names(values):
        return b''.join(v.encode('cp1252').ljust(51,b'\0')+struct.pack('<iiB',i,0,1) for i,v in enumerate(values))
    first=list(dict.fromkeys(p['first'] for p in people));last=list(dict.fromkeys(p['last'] for p in people))
    nations=bytearray(290*2)
    for i,name in enumerate(['Spain','Ecuador']):
        struct.pack_into('<i',nations,i*290,i);nations[i*290+4:i*290+4+len(name)]=name.encode()
    clubs=bytearray(581*3)
    for i,(name,nation) in enumerate([(club_name,0),('Valencia',0),(club_name,1)]):
        struct.pack_into('<i',clubs,i*581,i);clubs[i*581+4:i*581+4+len(name)]=name.encode();clubs[i*581+56:i*581+65]=b'Barcelona';struct.pack_into('<i',clubs,i*581+83,nation)
    staff=[];players=[];history=[]
    for i,p in enumerate(people):
        r=bytearray(110 if fmt==2 else 157);struct.pack_into('<4i',r,0,i,first.index(p['first']),last.index(p['last']),-1)
        struct.pack_into('<hHIh',r,16,p.get('day',174),p.get('year',1987),0,p.get('age_field',0))
        struct.pack_into('<i',r,26,0);struct.pack_into('<i',r,57,p.get('club',0));r[61]=11
        struct.pack_into('<i',r,97 if fmt==2 else 145,i)
        r[0x56]=p.get('adaptability',0);r[0x58]=p.get('controversy',0)
        staff.append(r);q=bytearray(70);struct.pack_into('<i',q,0,i);q[20]=p.get('ability_marker',10)
        struct.pack_into('<hh',q,5,p.get('ca',0),p.get('pa',0))
        for offset,value in p.get('skills',{}).items():q[offset]=value
        players.append(q)
        for year,club in p.get('history',[]):history.append(struct.pack('<iiHi3B',len(history),i,year,club,0,0,0))
    staff=b''.join(staff);player=b''.join(players);hist=b''.join(history)
    tables={0:('club.dat',3,0,2),4:('nation.dat',2,0,2),6:('staff.dat',len(people),0,fmt),10:('staff.dat',len(people),len(staff),2),13:('first_names.dat',len(first),0,1),14:('second_names.dat',len(last),0,1),17:('staff_history.dat',len(history),0,1)}
    index=bytearray(struct.pack('<ii',0,16))
    for i in range(22):
        name,n,o,f=tables.get(i,('unused.dat',0,0,1));table=i if i in tables else 100+i
        index+=name.encode().ljust(51,b'\0')+struct.pack('<4i',table,n,o,f)
    return {'index.dat':bytes(index),'staff.dat':staff+player,'club.dat':bytes(clubs),'nation.dat':bytes(nations),'first_names.dat':names(first),'second_names.dat':names(last),'staff_history.dat':hist}


class CatalogTests(unittest.TestCase):
    def setUp(self):
        self.temp=tempfile.TemporaryDirectory();self.root=Path(self.temp.name);self.seasons=self.root/'Seasons';self.seasons.mkdir();self.known={}
    def tearDown(self):self.temp.cleanup()
    def add(self,name,people,season,shift=0,fmt=2,kept=b''):
        files=database(people,fmt);path=self.seasons/(name+'.zip')
        with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
            for file,data in files.items():z.writestr('Data/'+file,data)
        key=(hashlib.sha256(files['club.dat']).hexdigest(),hashlib.sha256(files['staff.dat']).hexdigest())
        self.known[key]={'name':name,'season':season,'snapshot':catalog.snapshot_date(name,season),'birth_shift':shift,'history_shift':shift,'joined_shift':shift,'kept':kept,'kept_rows':len(people)}
        return path
    def build(self):
        out=self.root/'catalog.sqlite'
        with mock.patch.object(catalog,'metadata',return_value=self.known),contextlib.redirect_stdout(io.StringIO()):report=catalog.build(self.seasons,out)
        return out,report
    def baseline(self,people=None):
        folder=self.root/'Data';folder.mkdir(exist_ok=True)
        for name,data in database(people or [{'first':'Baseline','last':'Keeper','year':1980}],club_name='FC Barcelona').items():(folder/name).write_bytes(data)
        return folder
    def test_best_values_across_seasons(self):
        person={'first':'Alpha','last':'Example','year':1987}
        self.add('March 2008',[dict(person,ca=120,pa=180,skills={27:18,29:5,37:15,45:0},adaptability=12,controversy=13)],2008)
        self.add('December 2011',[dict(person,ca=160,pa=170,skills={27:10,29:19,37:4,45:2},adaptability=18,controversy=3)],2011)
        source,_=self.build();output=self.root/'best.bin';catalog.export_runtime(source,output);row=output.read_bytes()[24:]
        self.assertEqual(struct.unpack_from('<hh',row,357),(160,180))
        self.assertEqual(tuple(row[352+i] for i in (27,29,37,45)),(18,19,4,2))
        self.assertEqual((row[422],row[424]),(18,3))

    def test_authoritative_metadata_and_dates(self):
        m=catalog.metadata();nov=[r for r in m.values() if r['name']=='November 2007'][0]
        self.assertEqual(nov['birth_shift'],6);self.assertEqual(nov['history_shift'],6)
        self.assertGreater(catalog.snapshot_date('February 2008',2007),nov['snapshot'])
        self.assertEqual(catalog.birthday(174,1981,0,6),('1987-06-24',1987,'day'))
        self.assertEqual(catalog.birthday(59,1984,1,6)[0],'1990-02-28')
        self.assertEqual(catalog.birthday(0,1981,0,6),(None,1987,'year_only'))
        self.assertEqual(catalog.eligible_on(None,1987),'1999-12-31')
        self.assertIsNone(catalog.eligible_on(None,None))

        self.assertEqual(catalog.age_on('2088-02-29',2088,dt.date(2100,2,28)),12)
        self.assertEqual(catalog.eligible_on('2008-03-10',2008),'2020-03-10')
        self.assertEqual(catalog.team_for_age(catalog.age_on('2008-03-10',2008,dt.date(2020,3,10))),'Under 14')
        self.assertEqual(catalog.team_for_age(catalog.age_on('2008-03-10',2008,dt.date(2022,3,10))),'Under 16')
        self.assertEqual(catalog.eligible_on('2008-07-02',2008),'2020-07-02')
        self.assertEqual(catalog.eligible_on('2008-07-01',2008),'2020-07-01')
        self.assertEqual(catalog.person_key("Jean-Pierre","O’Neil"),catalog.person_key('Jean Pierre','ONeil'))
        self.assertEqual(catalog.next_intake(dt.date(2001,8,1),'2001-08-15'),'2001-08-15')
        self.assertEqual(catalog.next_intake(dt.date(2001,8,1),'1999-06-24'),'2001-12-15')
        self.assertTrue(catalog.intake_window(dt.date(2002,1,15)))
        self.assertFalse(catalog.intake_window(dt.date(2002,1,16)))
        for age,team in [(11,None),(12,'Under 14'),(14,'Under 16'),(16,'Under 18'),(18,'Under 20'),(20,'Reserves')]:self.assertEqual(catalog.team_for_age(age),team)
    def test_additional_import_sources(self):
        sources=catalog.metadata()
        official=[r for r in sources.values() if r['name']=='3.9.60']
        self.assertEqual(len(official),2)
        self.assertTrue(all(r['birth_shift']==r['history_shift']==0 for r in official))
        latest=[r for r in sources.values() if r['name']=='October 2026'][0]
        self.assertEqual((latest['season'],latest['snapshot']),(2026,'2026-10-01'))
        self.assertEqual((latest['birth_shift'],latest['history_shift']),(25,25))
        self.assertEqual(catalog.birthday(68,1983,0,25)[0],'2008-03-10')
        generator=importlib.util.spec_from_file_location('import_sources',ROOT/'tools/intake/make_sources.py')
        module=importlib.util.module_from_spec(generator);generator.loader.exec_module(module)
        self.assertEqual((ROOT/'src/recomp_rt/win/player_import_sources.h').read_text(),module.render())
    def test_all_archives_earliest_club_and_payload_once(self):
        a=self.add('October 2003',[{'first':'Lionel','last':'Messi','year':1987,'history':[(2002,0)],'ability_marker':10}],2003)
        self.add('November 2007',[{'first':'Liónel','last':'Messi','year':1981,'club':1,'history':[(2000,1)],'ability_marker':20}],2007,6)
        self.add('December 2008',[{'first':'Lionel','last':'Messi','year':1980,'club':1,'history':[(2002,0)],'ability_marker':30}],2008,7,kept=b'\1')
        shutil.copy(a,self.seasons/'Copy.ZIP')
        out,report=self.build();self.assertEqual((report['archives_found'],report['databases_scanned'],report['duplicate_databases']),(4,3,1))
        c=sqlite3.connect(out);c.row_factory=sqlite3.Row;p=c.execute('select * from players').fetchone()
        self.assertEqual(p['observations'],3);self.assertEqual(p['birth_date'],'1987-06-24');self.assertEqual(p['eligible_on'],'1999-06-24')
        self.assertEqual((p['first_club'],p['first_year']),('F.C. Barcelona',2002));self.assertEqual(p['status'],'ready')
        raw=c.execute('select player from observations where source=? and staff_id=?',(p['source'],p['staff_id'])).fetchone()[0];self.assertEqual(raw[20],10);c.close()
        original=a.read_bytes();baseline=self.baseline();plan=self.root/'plan.csv'
        result=catalog.plan(out,baseline,'2001-06-30',plan);self.assertEqual(result,{'due':1})
        with plan.open(encoding='utf-8-sig') as f:rows=list(__import__('csv').DictReader(f))
        self.assertEqual((rows[0]['club_id'],rows[0]['team']),('0','Under 16'))
        self.assertEqual(original,a.read_bytes())
        # Planning never marks an import. A verified external ledger suppresses it.
        self.assertEqual(catalog.plan(out,baseline,'2001-06-30',plan),result)
        self.assertEqual(catalog.plan(out,baseline,'2001-08-01',plan),{'waiting_scheduled_batch':1})
        ledger=self.root/'ledger.json';ledger.write_text(json.dumps({rows[0]['identity']:123}))
        self.assertEqual(catalog.plan(out,baseline,'2001-06-30',plan,ledger),{'already_imported':1})
        (baseline/'staff.dat').write_bytes(database([{'first':'LIONEL','last':'MESSI','year':1987}],club_name='FC Barcelona')['staff.dat'])
        # Replace all tables consistently for a valid existing database.
        self.baseline([{'first':'LIONEL','last':'MESSI','year':1987}])
        self.assertEqual(catalog.plan(out,baseline,'2001-06-30',plan),{'already_present':1})
    def test_month_order_transfers_and_original_format_one(self):
        self.add('November 2007',[{'first':'One','last':'Player','year':1981,'club':0,'history':[(1996,0)]}],2007,6,fmt=1)
        self.add('February 2008',[{'first':'One','last':'Player','year':1981,'club':1,'history':[(1996,0)]}],2007,6)
        out,_=self.build();c=sqlite3.connect(out);self.assertEqual(c.execute('select first_club,status from players').fetchone(),('F.C. Barcelona','ready'));c.close()
    def test_ambiguities_and_year_only_gate(self):
        one=[{'first':'John','last':'Smith','year':1987},{'first':'Alex','last':'Brown','year':1988},{'first':'Alex','last':'Brown','year':1989},{'first':'No','last':'Date','year':0,'age_field':1985},{'first':'Year','last':'Only','year':1990,'day':0,'history':[(2002,0)]}]
        self.add('October 2003',one,2003)
        self.add('November 2007',[{'first':'John','last':'Smith','year':1982}],2007,6)
        out,report=self.build();self.assertEqual(report['review_reasons']['homonymous_name'],1);self.assertEqual(report['review_reasons']['conflicting_birth_dates'],1)
        c=sqlite3.connect(out);self.assertEqual(c.execute("select status from players where name_key='no|date'").fetchone()[0],'review');c.close()
        result=catalog.plan(out,self.baseline(),'2001-06-30',self.root/'p.csv');self.assertEqual(result['not_due'],1)
        result=catalog.plan(out,self.root/'Data','2003-06-30',self.root/'p.csv');self.assertEqual(result['due'],1)
    def test_middle_name_variants_are_quarantined_with_source_ids_preserved(self):
        self.add('October 2003',[
            {'first':'Lionel','last':'Messi','year':1987,'day':174},
            {'first':'Lionel Andres','last':'Messi','year':1987,'day':174},
        ],2003)
        out,report=self.build();c=sqlite3.connect(out);c.row_factory=sqlite3.Row
        try:
            people=c.execute('SELECT name_key,status,reason,source,staff_id,player_id FROM players ORDER BY name_key').fetchall()
            self.assertEqual(len(people),2)
            self.assertTrue(all(p['status']=='review' and 'possible_name_variant' in p['reason'] for p in people))
            observations=c.execute(
                'SELECT name_key,staff_id,player_id FROM observations ORDER BY name_key').fetchall()
            self.assertEqual([(o['staff_id'],o['player_id']) for o in observations],[(1,1),(0,0)])
            self.assertEqual(report['possible_name_variant_records'],2)
            output=io.StringIO()
            with contextlib.redirect_stdout(output):
                self.assertEqual(catalog.main(['inspect','--catalog',str(out),'--first','Lionel','--last','Messi']),0)
            inspected=json.loads(output.getvalue())
            self.assertEqual(len(inspected),1)
            self.assertEqual(inspected[0]['possible_name_variants'][0]['first_name'],'Lionel Andres')
            self.assertEqual([(o['staff_id'],o['player_id']) for o in inspected[0]['observations']],[(0,0)])
        finally:
            c.close()
    def test_career_club_wins_and_missing_career_uses_earliest_current_club(self):
        self.add('October 2003',[{'first':'Career','last':'Player','year':1987,'club':1},
                                {'first':'Unknown','last':'Club','year':1987}],2003)
        self.add('November 2007',[{'first':'Career','last':'Player','year':1981,'history':[(1998,0)]},
                                 {'first':'Unknown','last':'Club','year':1981,'club':1}],2007,6)
        out,_=self.build();c=sqlite3.connect(out)
        self.assertEqual(c.execute("select first_club,club_evidence,status from players where name_key='career|player'").fetchone(),('F.C. Barcelona','career_history','ready'))
        self.assertEqual(c.execute("select first_club,status,reason from players where name_key='unknown|club'").fetchone(),('F.C. Barcelona','ready','current_club_fallback'))
        self.assertEqual(c.execute("select birth_date,eligible_on from players where name_key='unknown|club'").fetchone(),('1987-06-24','1999-06-24'));c.close()
    def test_ambiguous_earliest_career_is_not_replaced_by_a_later_club(self):
        self.add('October 2003',[{'first':'Career','last':'Clash','year':1987,'history':[(2002,0),(2002,1)]}],2003)
        self.add('November 2007',[{'first':'Career','last':'Clash','year':1981,'history':[(1997,1)]}],2007,6)
        out,_=self.build();c=sqlite3.connect(out)
        self.assertEqual(c.execute('select status,reason from players').fetchone(),('review','ambiguous_first_career_club'));c.close()
    def test_unknown_zip_is_indexed_but_not_guessed(self):
        self.add('October 2003',[{'first':'Known','last':'Player','year':1987}],2003)
        unknown=self.add('November 2007',[{'first':'Unknown','last':'Player','year':1981}],2007,6)
        self.known.pop(next(key for key,value in self.known.items() if value['name']=='November 2007'))
        out,report=self.build();self.assertEqual(report['databases_scanned'],2);self.assertEqual(len(report['failures']),1)
        c=sqlite3.connect(out);self.assertEqual(c.execute("select status,reason from players where name_key='unknown|player'").fetchone(),('review','unknown_birth_or_shift'));c.close()
    def test_unsafe_zip_and_failed_build_preserve_inputs(self):
        self.add('October 2003',[{'first':'Safe','last':'Player','year':1987}],2003)
        with zipfile.ZipFile(self.seasons/'bad.zip','w') as z:z.writestr('../escape','bad')
        out,report=self.build();self.assertEqual(len(report['failures']),1);self.assertFalse((self.root/'escape').exists())
        old=out.read_bytes()
        for p in self.seasons.glob('*.zip'):p.unlink()
        with self.assertRaises(ValueError):self.build()
        self.assertEqual(out.read_bytes(),old)
        with self.assertRaises(ValueError):catalog.plan(out,self.baseline(),'2001-07-01',self.root/'staff.dat')
    def test_bad_table_and_foreign_row_are_not_import_candidates(self):
        files=database([{'first':'Valid','last':'Player'},{'first':'Invalid','last':'Player'}])
        index=bytearray(files['index.dat']);struct.pack_into('<i',index,8+6*67+55,999999999)
        with self.assertRaises(ValueError):catalog.Database({**files,'index.dat':bytes(index)})
        raw=bytearray(files['staff.dat']);struct.pack_into('<i',raw,110+97,999)
        db=catalog.Database({**files,'staff.dat':bytes(raw)})
        con=sqlite3.connect(':memory:');con.executescript(catalog.SCHEMA)
        catalog.scan(db,{'snapshot':'2003-10-01','season':2003,'birth_shift':0,'history_shift':0},1,con)
        self.assertEqual(con.execute('select count(*) from observations').fetchone()[0],1)
        self.assertEqual(con.execute('select count(*) from issues').fetchone()[0],1);con.close()
    def test_runtime_export_identity_dates_payload_and_checksum(self):
        self.add('October 2003',[{'first':'Liónel','last':'Messi','year':1987,'history':[(2002,0)],'ability_marker':17},
                                {'first':'Year','last':'Only','year':1990,'day':0,'history':[(2002,0)]},
                                {'first':'No','last':'Date','year':0}],2003)
        source,_=self.build();output=self.root/'historical-intake.bin'
        result=catalog.export_runtime(source,output)
        self.assertEqual((result['players'],result['rejected']),(2,[]))
        raw=output.read_bytes();magic,version,count,size,crc=struct.unpack_from('<8s4I',raw)
        self.assertEqual((magic,version,count,size),(b'BOSINPK1',1,2,432))
        self.assertEqual(len(raw),24+count*size);self.assertEqual(zlib.crc32(raw[24:]),crc)
        records=[raw[24+i*432:24+(i+1)*432] for i in range(count)]
        by_name={r[32:84].split(b'\0')[0].decode('cp1252'):r for r in records}
        messi=by_name['Liónel'];self.assertEqual(messi[84:136].split(b'\0')[0],b'Messi')
        self.assertEqual(struct.unpack_from('<HHI',messi,188),(1987,174,0))
        self.assertEqual(messi[196:248].split(b'\0')[0],b'F.C. Barcelona')
        self.assertEqual(messi[352+20],17);self.assertEqual(messi[422:],b'\0'*10)
        year_only=by_name['Year'];self.assertEqual(struct.unpack_from('<HHI',year_only,188),(1990,364,1))
        expected=hashlib.sha256(('historical-player-v1\0'+catalog.person_key('Liónel','Messi')).encode()).digest()
        self.assertEqual(messi[:32],expected)
        catalogue_bytes=source.read_bytes();catalog.export_runtime(source,output)
        self.assertEqual(output.read_bytes(),raw);self.assertEqual(source.read_bytes(),catalogue_bytes)
        self.assertTrue(output.with_suffix('.bin.report.json').is_file())
    def test_runtime_export_rejects_bad_records_without_corrupting_pack(self):
        self.add('October 2003',[{'first':'Valid','last':'Person','year':1987,'history':[(2002,0)]},
                                {'first':'Invalid','last':'Person','year':1987,'history':[(2002,0)]}],2003)
        source,_=self.build();con=sqlite3.connect(source)
        con.execute("update players set first_name=? where name_key='invalid|person'",('x'*52,));con.commit();con.close()
        output=self.root/'historical-intake.bin';report=catalog.export_runtime(source,output)
        self.assertEqual(report['players'],1);self.assertEqual(report['rejected'][0]['error'],'invalid_first_name')
        raw=output.read_bytes();self.assertEqual(len(raw),456)
        with self.assertRaises(ValueError):catalog.export_runtime(source,self.root/'staff.dat')
    @unittest.skipUnless(os.environ.get('CM0102_INTAKE_SAMPLE_ZIP'),'optional original-format archive')
    def test_uploaded_real_archive(self):
        source=Path(os.environ['CM0102_INTAKE_SAMPLE_ZIP'])
        for _,db in catalog.zip_databases(source):
            key=(hashlib.sha256(db.files['club.dat']).hexdigest(),hashlib.sha256(db.files['staff.dat']).hexdigest())
            meta=catalog.metadata()[key];self.assertEqual(meta['name'],'November 2007')
            row=db.row(6,126886);day,year,leap=struct.unpack_from('<hHI',row,16)
            self.assertEqual(catalog.birthday(day,year,leap,meta['birth_shift'])[0],'1987-06-24')
            self.assertEqual(db.name(13,struct.unpack_from('<i',row,4)[0]),'Lionel')
            self.assertEqual(db.name(14,struct.unpack_from('<i',row,8)[0]),'Messi')
            self.assertEqual(db.entries[10][0],127077)

if __name__=='__main__':unittest.main()
