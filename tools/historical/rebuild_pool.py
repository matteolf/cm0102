#!/usr/bin/env python3
"""Build the shared supplemental actors from the final compatible snapshots."""
from pathlib import Path
import argparse,sqlite3
import build_worlds as w
from pool import Pool

def rebuild(base,worlds,current,facts):
 conn=sqlite3.connect(f'file:{facts}?mode=ro',uri=True) if facts else None;w._facts=conn;pool=Pool(current,conn)
 for source,year in [(worlds/'1965-66.zip',1965),(worlds/'1970-71.zip',1970),(worlds/'1984-85.zip',1984),(worlds/'1993-94.zip',1993),(worlds/'1998-99.zip',1998),(base,2001)]:
  db=w.DB(w.read(source));first_club={}
  for h in db.tables[17]:
   sid=w.i32(h,4);cid=w.i32(h,10);hy=w.u16(h,8)
   if not 0<=cid<len(db.tables[0]) or hy>year:continue
   if sid not in first_club or hy<first_club[sid][0]:first_club[sid]=(hy,cid)
  for row in db.tables[6]:
   pid=w.i32(row,145 if len(row)==157 else 97)
   if not 0<=pid<len(db.tables[10]):continue
   first,last,common=(db.name(t,w.i32(row,o)) for t,o in ((13,4),(14,8),(15,12)));nid=w.i32(row,26)
   if not 0<=nid<len(db.tables[4]):continue
   country=w.txt(db.tables[4][nid][4:55]);born=w.date_at(row,16);cid=w.i32(row,57)
   if not last and common:first,last='',common
   full=w.norm(first+' '+last);club=db.tables[0][cid] if 0<=cid<len(db.tables[0]) else None;club_name=w.txt(club[4:55]) if club is not None else ''
   born=w.canonical_birth(full,w.NATIONS.get(country,country),born,club_name)
   early=first_club.get(w.i32(row))
   if born and early and early[0]>=born.year+5:club=db.tables[0][early[1]];club_name=w.txt(club[4:55])
   cn=w.txt(db.tables[4][w.i32(club,83)][4:55]) if club is not None and w.i32(club,83)>=0 else ''
   end=w.END_FIXES.get((full,w.NATIONS.get(country,country)),0)
   pool.add(first,last,common,born,country,club_name,cn,db.tables[10][pid],row[86:94],year,end,w.observations(full,w.NATIONS.get(country,country)))
 print(pool.write(worlds/'historical-intake.bin'),flush=True)
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--base',required=True,type=Path);p.add_argument('--worlds',required=True,type=Path);p.add_argument('--current',required=True,type=Path);p.add_argument('--facts',type=Path);a=p.parse_args();rebuild(a.base,a.worlds,a.current,a.facts)
