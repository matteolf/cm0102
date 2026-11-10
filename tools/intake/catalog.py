#!/usr/bin/env python3
"""Read every season ZIP without changing it; build a deduplicated intake catalogue.

This tool plans imports. It does not edit a live game or acknowledge an import.
Dates/shifts come from Bosman's authoritative generated metadata, not ZIP labels.
"""
from __future__ import annotations
import argparse
import calendar
import collections
import csv
import datetime as dt
import hashlib
import itertools
import json
from pathlib import Path, PurePosixPath
import re
import sqlite3
import struct
import sys
import tempfile
import unicodedata
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[2]
MAX_FILE = 256 * 1024 * 1024
MAX_DATABASE = 512 * 1024 * 1024
SIZES = {0: 581, 4: 290, 10: 70, 13: 60, 14: 60, 15: 60, 17: 17}
FILES = {0: 'club.dat', 4: 'nation.dat', 6: 'staff.dat', 10: 'staff.dat',
         13: 'first_names.dat', 14: 'second_names.dat', 15: 'common_names.dat',
         17: 'staff_history.dat'}
REQUIRED = {'index.dat', 'staff.dat', 'club.dat', 'nation.dat',
            'first_names.dat', 'second_names.dat'}
OPTIONAL = {'common_names.dat', 'staff_history.dat'}


def normalized(text: str) -> str:
    text = unicodedata.normalize('NFKD', text.casefold())
    return ' '.join(''.join(c if c.isalnum() else ' ' for c in text
                            if not unicodedata.combining(c)).split())


def person_key(first: str, last: str) -> str:
    return normalized(first).replace(' ', '') + '|' + normalized(last).replace(' ', '')


def club_key(name: str) -> str:
    return normalized(name).replace(' ', '')


def ctext(data: bytes) -> str:
    return data.split(b'\0', 1)[0].decode('cp1252', errors='replace').strip()


def i32(data: bytes, offset: int) -> int:
    return struct.unpack_from('<i', data, offset)[0]


def snapshot_date(name: str, season: int) -> str:
    # Ordering precision is one month; never used to infer a DOB shift.
    official={'3.9.60':'2001-07-01','3.9.65':'2001-12-01','3.9.68':'2002-07-01'}
    if name in official:return official[name]
    months={m.casefold():i for i,m in enumerate(calendar.month_name) if m}
    match=re.match(r'(\w+) (\d{4})',name)
    if not match:raise ValueError('Unknown database chronology: '+name)
    month={'summer':7,'autumn':9,'spring':4,'winter':1}.get(match[1].casefold(),months.get(match[1].casefold()))
    if not month:raise ValueError('Unknown database month: '+name)
    return dt.date(int(match[2]),month,1).isoformat()


def metadata(root: Path = ROOT) -> dict:
    """Read generated metadata directly; don't maintain a conflicting DOB table."""
    source = (root / 'src/recomp_rt/win/seasons_table.c').read_text()
    dates = (root / 'src/recomp_rt/win/season_dates_table.c').read_text()
    pattern = re.compile(r'\{"([^"]+)",\s*"[^"]*",\s*(\d+),\s*(SEASONS_ROLE_\w+),\s*'
                         r'(\d+)u?,\s*(\d+)u?,\s*"([0-9a-f]{64})",\s*"([0-9a-f]{64})"\}', re.S)
    shifts = {}
    for line in dates.splitlines():
        match = re.match(r'\s*\{"([^"]+)",\s*(.*)\},', line)
        if not match:
            continue
        fields = [f.strip() for f in match[2].split(',')]
        if len(fields) != 14:
            raise ValueError('Date metadata layout changed: ' + match[1])
        kept = b''
        symbol = fields[11]
        if symbol != '0':
            block = re.search(r'static const char ' + re.escape(symbol) + r'\[\]\s*=\s*(.*?);', dates, re.S)
            if not block:
                raise ValueError('Missing career bitmap ' + symbol)
            kept = bytes.fromhex(''.join(re.findall(r'"([0-9a-f]+)"', block[1])))
        shifts[match[1]] = {'birth_shift': int(fields[0]), 'joined_shift': int(fields[1]),
                            'history_shift': int(fields[4]), 'kept': kept,
                            'kept_rows': int(fields[10].rstrip('u'))}
    out = {}
    matches=list(pattern.finditer(source))
    declared=re.search(r'const int seasons_known_count\s*=\s*(\d+)',source)
    if not declared or len(matches)!=int(declared[1]):raise ValueError('Season signature metadata layout changed')
    for m in matches:
        name, year, role, club_size, staff_size, club_sha, staff_sha = m.groups()
        if role == 'SEASONS_ROLE_NOT_SEASON':
            continue
        if name not in shifts:
            raise ValueError('Missing date metadata: ' + name)
        out[(club_sha, staff_sha)] = {'name': name, 'season': int(year),
            'club_size': int(club_size), 'staff_size': int(staff_size),
            'snapshot':snapshot_date(name,int(year)),**shifts[name]}
    if len(out) < 20:
        raise ValueError('Could not read the authoritative season metadata')
    # Import-only signatures: do not advertise these as selectable game seasons.
    # Read verified content hashes, never infer date shifts from archive names.
    for row in json.loads((root / 'tools/intake/import_sources.json').read_text()):
        info = dict(row, kept=b'', kept_rows=0, joined_shift=0)
        out[(row['club_sha'], row['staff_sha'])] = info
    return out


def birthday(day: int, year: int, leap: int, shift: int) -> tuple[str | None, int | None, str]:
    if year <= 1900 or year + shift > 9998 or year + shift <= 1900:
        return None, None, 'missing_year'
    actual_year = year + shift
    if day == 0:  # Many archives use Jan 1 as an unknown day. Never infer early eligibility.
        return None, actual_year, 'year_only'
    if day < 0 or day >= (366 if leap else 365):
        return None, actual_year, 'year_only'
    date = dt.date(2000 if leap else 2001, 1, 1) + dt.timedelta(days=day)
    last_day = calendar.monthrange(actual_year, date.month)[1]
    actual = dt.date(actual_year, date.month, min(date.day, last_day))
    return actual.isoformat(), actual_year, 'day'


def eligible_on(born: str | None, year: int | None) -> str | None:
    if year is None or year + 12 > 9999:
        return None
    if born:
        d=dt.date.fromisoformat(born)
        anniversary=dt.date(d.year+12,d.month,min(d.day,calendar.monthrange(d.year+12,d.month)[1]))
    else:
        anniversary=dt.date(year+12,12,31)
    return anniversary.isoformat()


def intake_window(today: dt.date) -> bool:
    return today.month == 6 or (today.month == 12 and today.day >= 15) or (today.month == 1 and today.day <= 15)


def next_intake(today: dt.date, eligible_on: str | None = None) -> str:
    if eligible_on and dt.date.fromisoformat(eligible_on) > today:
        return eligible_on
    if intake_window(today):
        return today.isoformat()
    if today < dt.date(today.year, 6, 1):
        return dt.date(today.year, 6, 1).isoformat()
    if today < dt.date(today.year, 12, 15):
        return dt.date(today.year, 12, 15).isoformat()
    return dt.date(today.year + 1, 6, 1).isoformat()


def age_on(born: str | None, year: int, today: dt.date) -> int:
    # Unknown birthday: use the latest possible birthday, including squad age caps.
    d = dt.date.fromisoformat(born) if born else dt.date(year, 12, 31)
    anniversary=dt.date(today.year,d.month,min(d.day,calendar.monthrange(today.year,d.month)[1]))
    return today.year-d.year-(today<anniversary)


def team_for_age(age: int) -> str | None:
    if age < 12:
        return None
    for age_limit in (14, 16, 18, 20):
        if age < age_limit:
            return 'Under ' + str(age_limit)
    return 'Reserves'


def possible_name_variant(a, b) -> bool:
    if a['name_key'] == b['name_key'] or a['birth_date'] != b['birth_date']:
        return False
    if normalized(a['last_name']) != normalized(b['last_name']):
        return False
    a_first=set(normalized(a['first_name']).split())
    b_first=set(normalized(b['first_name']).split())
    return bool(a_first and b_first and (a_first <= b_first or b_first <= a_first))


class Database:
    def __init__(self, files: dict[str, bytes]):
        self.files = files
        raw = files['index.dat']
        if len(raw) < 8 + 22 * 67:
            raise ValueError('Truncated index.dat')
        self.entries = {}
        for i in range(22):
            at = 8 + i * 67
            table, count, offset, fmt = struct.unpack_from('<4i', raw, at + 51)
            if table not in FILES:
                continue
            if table in self.entries or count < 0 or offset < 0 or fmt not in (1, 2):
                raise ValueError('Invalid or duplicate table entry ' + str(table))
            size = (157 if fmt == 1 else 110) if table == 6 else SIZES[table]
            data = files.get(FILES[table])
            if data is None:
                if table in (15, 17):
                    continue
                raise ValueError('Missing ' + FILES[table])
            if offset + count * size > len(data):
                raise ValueError('Table outside file: ' + FILES[table])
            self.entries[table] = (count, offset, size)
        if not {0, 4, 6, 10, 13, 14}.issubset(self.entries):
            raise ValueError('Missing required database tables')
        self.names = {t: [ctext(row[:51]) for row in self.rows(t)] for t in (13, 14, 15) if t in self.entries}
        self.nations = {i32(r, 0): ctext(r[4:55]) for r in self.rows(4)}
        self.clubs = {i32(r, 0): (ctext(r[4:55]), self.nations.get(i32(r, 0x53), ''), ctext(r[56:82]))
                      for r in self.rows(0)}

    def rows(self, table):
        if table not in self.entries:
            return
        n, offset, size = self.entries[table]
        data = self.files[FILES[table]]
        for i in range(n):
            yield data[offset + i * size:offset + (i + 1) * size]

    def row(self, table, i):
        n, offset, size = self.entries[table]
        if i < 0 or i >= n:
            raise ValueError('Invalid foreign table reference')
        return self.files[FILES[table]][offset + i * size:offset + (i + 1) * size]

    def name(self, table, i, optional=False):
        names = self.names.get(table, [])
        if optional and i == -1:
            return ''
        if i < 0 or i >= len(names):
            raise ValueError('Invalid name reference')
        return names[i]

    @classmethod
    def folder(cls, folder):
        entries=[p for p in Path(folder).iterdir() if p.is_file()]
        members = {p.name.casefold(): p for p in entries}
        if len(members)!=len(entries):raise ValueError('Ambiguous case-insensitive database filenames')
        if not REQUIRED.issubset(members):
            raise ValueError('Existing Data folder lacks required files')
        files = {}
        for name in REQUIRED | OPTIONAL:
            if name in members:
                if members[name].stat().st_size > MAX_FILE:
                    raise ValueError('Database file exceeds size limit')
                files[name] = members[name].read_bytes()
        if sum(map(len,files.values()))>MAX_DATABASE:raise ValueError('Database exceeds size limit')
        return cls(files)

    def first_clubs(self, meta):
        history = {}
        if meta.get('history_shift') is None:
            return history
        for row in self.rows(17):
            staff, year, club = i32(row, 4), struct.unpack_from('<H', row, 8)[0], i32(row, 10)
            if club not in self.clubs or not 1901 <= year <= 2100:
                continue
            kept = meta.get('kept', b'')
            keep = staff >= 0 and staff < meta.get('kept_rows', 0) and staff // 8 < len(kept) and (kept[staff // 8] >> (staff % 8)) & 1
            year += 0 if keep else meta['history_shift']
            if year > meta['season'] + 1:
                continue
            old = history.get(staff)
            if not old or year < old[0]:
                history[staff] = (year, {club})
            elif year == old[0]:
                old[1].add(club)
        return history


def zip_databases(path: Path):
    with zipfile.ZipFile(path) as z:
        if len(z.infolist()) > 10000:
            raise ValueError('Too many ZIP entries')
        members = {}
        for info in z.infolist():
            if info.is_dir():
                continue
            name = PurePosixPath(info.filename.replace('\\', '/'))
            if name.is_absolute() or '..' in name.parts:
                raise ValueError('Unsafe ZIP entry path')
            key = str(name).casefold()
            if key in members:
                raise ValueError('Duplicate case-insensitive ZIP member')
            members[key] = info
        roots = sorted(k[:-len('index.dat')] for k in members if PurePosixPath(k).name == 'index.dat')
        found = 0
        for root in roots:
            if not all(root + name in members for name in REQUIRED):
                continue
            chosen = {name: members[root + name] for name in REQUIRED | OPTIONAL if root + name in members}
            if any(i.file_size > MAX_FILE or i.flag_bits & 1 for i in chosen.values()) or sum(i.file_size for i in chosen.values()) > MAX_DATABASE:
                raise ValueError('Encrypted or oversized database')
            files = {name: z.read(info) for name, info in chosen.items()}
            found += 1
            yield root, Database(files)
        if not found:
            raise ValueError('No complete original-format database in ZIP')


SCHEMA = '''
CREATE TABLE sources(id INTEGER PRIMARY KEY, filename TEXT, root TEXT, name TEXT, season INTEGER, snapshot TEXT,
 fingerprint TEXT UNIQUE, club_sha TEXT, staff_sha TEXT, birth_shift INTEGER, history_shift INTEGER);
CREATE TABLE observations(source INTEGER, staff_id INTEGER, player_id INTEGER, name_key TEXT,
 first_name TEXT, last_name TEXT, common_name TEXT, birth_date TEXT, birth_year INTEGER, precision TEXT,
 nation TEXT, current_club TEXT, first_club TEXT, club_nation TEXT, first_year INTEGER, club_evidence TEXT,
 raw_day INTEGER, raw_year INTEGER, raw_leap INTEGER, player BLOB, personality BLOB, PRIMARY KEY(source,staff_id));
CREATE TABLE best_attributes(name_key TEXT PRIMARY KEY, player BLOB, personality BLOB);
CREATE TABLE players(identity TEXT PRIMARY KEY, name_key TEXT, first_name TEXT, last_name TEXT,
 common_name TEXT, birth_date TEXT, birth_year INTEGER, precision TEXT, eligible_on TEXT,
 nation TEXT, first_club TEXT, club_nation TEXT, first_year INTEGER, club_evidence TEXT,
 source INTEGER, staff_id INTEGER, player_id INTEGER, status TEXT, reason TEXT, observations INTEGER);
CREATE TABLE issues(source INTEGER, staff_id INTEGER, reason TEXT);
CREATE TABLE build_info(key TEXT PRIMARY KEY,value TEXT);
'''


def fingerprint(db):
    h = hashlib.sha256()
    for name in sorted(db.files):
        h.update(name.encode() + b'\0' + hashlib.sha256(db.files[name]).digest())
    return h.hexdigest()


def scan(db, meta, source, connection):
    history = db.first_clubs(meta)
    batch, bad = [], []
    raw_size = db.entries[6][2]
    for i, row in enumerate(db.rows(6)):
        player = i32(row, 0x61 if raw_size == 110 else 0x91)
        if player < 0:
            continue
        try:
            if i32(row, 0) != i:
                raise ValueError('noncanonical_staff_id')
            attributes = db.row(10, player)
            if i32(attributes, 0) != player:
                raise ValueError('noncanonical_player_id')
            first = db.name(13, i32(row, 4)); last = db.name(14, i32(row, 8))
            if not normalized(first) or not normalized(last):
                raise ValueError('missing_full_name')
            common = db.name(15, i32(row, 12), optional=True) if 15 in db.entries else ''
            day, year, leap = struct.unpack_from('<hHI', row, 0x10)
            born, born_year, precision = birthday(day, year, leap, meta['birth_shift']) if meta.get('birth_shift') is not None else (None, None, 'unknown_shift')
            snapshot_year = int(meta['snapshot'][:4]) if meta.get('snapshot') else meta['season']
            if born_year is not None and not 0 <= snapshot_year - born_year <= 100:
                born, born_year, precision = None, None, 'implausible_birth'
            current = db.clubs.get(i32(row, 0x39), ('', '', ''))
            club, nation, _ = current; first_year = int((meta['snapshot'] or '9999-01-01')[:4]); evidence = 'earliest_snapshot'
            if i in history:
                first_year, clubs = history[i]
                if len(clubs) == 1:
                    club, nation, _ = db.clubs[next(iter(clubs))]; evidence = 'career_history'
                    if born_year is not None and first_year < born_year + 5:
                        club, nation, first_year, evidence = current[0], current[1], int((meta['snapshot'] or '9999-01-01')[:4]), 'snapshot_implausible_career'
                else:
                    club, nation, evidence = '', '', 'ambiguous_career'
            batch.append((source, i, player, person_key(first,last), first,last,common,born,born_year,precision,
                db.nations.get(i32(row,0x1a),''),current[0],club,nation,first_year,evidence,day,year,leap,attributes,bytes(row[0x56:0x5e])))
        except (ValueError, struct.error) as error:
            bad.append((source,i,str(error)))
        if len(batch) >= 2000:
            connection.executemany('INSERT INTO observations VALUES('+','.join('?'*21)+')', batch); batch=[]
    if batch:
        connection.executemany('INSERT INTO observations VALUES('+','.join('?'*21)+')', batch)
    connection.executemany('INSERT INTO issues VALUES(?,?,?)',bad)


def resolve_group(rows):
    """Name is primary; ambiguity blocks automatic intake instead of cloning a name."""
    per_source = collections.Counter(r['source'] for r in rows)
    if max(per_source.values()) > 1:
        return None, 'homonymous_name', None
    dated = [r for r in rows if r['birth_date']]
    years = [r for r in rows if r['birth_year'] is not None]
    if dated:
        counts = collections.Counter(r['birth_date'] for r in dated)
        date, support = counts.most_common(1)[0]
        if len(counts)>1 and (support<2 or support*5<len(dated)*4):
            return None,'conflicting_birth_dates',None
        chosen = next(r for r in dated if r['birth_date']==date)
        if any(r['birth_year'] not in (None,chosen['birth_year']) for r in rows if not r['birth_date']):
            return None,'conflicting_birth_years',None
        return chosen,'',None
    if years:
        distinct = {r['birth_year'] for r in years}
        if len(distinct)>1:
            return None,'conflicting_birth_years',None
        return years[0],'year_only_conservative',None
    return None,'unknown_birth_or_shift',None


def best_player(a: bytes, b: bytes) -> bytes:
    out=bytearray(a)
    for off in range(5,14,2):
        x,y=struct.unpack_from('<h',out,off)[0],struct.unpack_from('<h',b,off)[0]
        rank=lambda v: 175 if v==-2 else 130 if v==-1 else v if 0<v<=200 else 0
        xr,yr=(rank(x),rank(y)) if off==7 else (x,y)
        limit=200 if off<=7 else 10000
        if not 0<xr<=limit and not 0<yr<=limit:struct.pack_into('<h',out,off,0)
        elif 0<yr<=limit and (not 0<xr<=limit or yr>xr or (off==7 and yr==xr and y>x)):struct.pack_into('<h',out,off,y)
    for off in range(15,69):
        x,y=out[off],b[off];minimum=0 if off<27 else 1
        if not minimum<=y<=20:
            if not minimum<=x<=20:out[off]=0
        elif not minimum<=x<=20 or (y<x if off in (0x25,0x2d) else y>x):out[off]=y
    return bytes(out)


def best_personality(a: bytes, b: bytes) -> bytes:
    out=bytearray(a)
    for i,(x,y) in enumerate(zip(a,b)):
        if not 1<=x<=20 and not 1<=y<=20:out[i]=0
        elif 1<=y<=20 and (not 1<=x<=20 or (y<x if i==2 else y>x)):out[i]=y
    return bytes(out)


def finalize(connection):
    connection.execute('CREATE INDEX observation_names ON observations(name_key,source,staff_id)')
    connection.row_factory=sqlite3.Row
    query='SELECT o.*,s.season,s.snapshot,s.name AS source_name FROM observations o JOIN sources s ON s.id=o.source ORDER BY name_key,(s.snapshot IS NULL),s.snapshot,s.name,staff_id'
    for key, group in itertools.groupby(connection.execute(query),key=lambda r:r['name_key']):
        rows=list(group); chosen,reason,_=resolve_group(rows); example=rows[0]
        attributes=best_player(example['player'],example['player']);personality=best_personality(example['personality'],example['personality'])
        for observation in rows[1:]:
            attributes=best_player(attributes,observation['player'])
            personality=best_personality(personality,observation['personality'])
        connection.execute('INSERT INTO best_attributes VALUES(?,?,?)',(key,attributes,personality))
        ready=chosen is not None
        career=[r for r in rows if r['club_evidence'] in ('career_history','ambiguous_career')]
        dated=career or [r for r in rows if r['first_club']]
        dated.sort(key=lambda r:(r['first_year'],r['snapshot'] or '9999-12-31',r['source_name'],r['staff_id']))
        first=dated[0] if dated else example
        if chosen:
            earliest_rows=[r for r in dated if r['first_year']==first['first_year']]
            earliest={club_key(r['first_club'])+'|'+normalized(r['club_nation']) for r in earliest_rows}
            if any(r['club_evidence']=='ambiguous_career' for r in earliest_rows):
                reason='ambiguous_first_career_club';ready=False
            elif len(earliest)>1:
                reason='conflicting_first_club';ready=False
            elif not first['first_club']:
                reason='missing_first_club';ready=False
            elif not first['club_nation']:
                reason='missing_first_club_nation';ready=False
            elif not career:
                reason='current_club_fallback' if not reason else reason+';current_club_fallback'
        identity=hashlib.sha256(('historical-player-v1\0'+key).encode()).hexdigest()
        connection.execute('INSERT INTO players VALUES('+','.join('?'*20)+')',(
            identity,key,example['first_name'],example['last_name'],example['common_name'],
            chosen['birth_date'] if chosen else None,chosen['birth_year'] if chosen else None,
            chosen['precision'] if chosen else 'unresolved',eligible_on(chosen['birth_date'],chosen['birth_year']) if chosen else None,
            example['nation'],first['first_club'],first['club_nation'],first['first_year'],first['club_evidence'],
            example['source'],example['staff_id'],example['player_id'],'ready' if ready else 'review',reason,len(rows)))
    connection.execute('CREATE INDEX players_names ON players(name_key)')
    connection.row_factory=sqlite3.Row
    dated=connection.execute(
        'SELECT identity,name_key,first_name,last_name,birth_date,status,reason FROM players '
        'WHERE birth_date IS NOT NULL ORDER BY birth_date,last_name,name_key').fetchall()
    for _, group in itertools.groupby(dated,key=lambda r:(normalized(r['last_name']),r['birth_date'])):
        rows=list(group)
        for i,a in enumerate(rows):
            for b in rows[i+1:]:
                if possible_name_variant(a,b):
                    for person in (a,b):
                        reason=';'.join(filter(None,(person['reason'],'possible_name_variant')))
                        connection.execute(
                            "UPDATE players SET status='review',reason=? WHERE identity=?",
                            (reason,person['identity']))
    connection.row_factory=None


def build(folder, output, root=ROOT):
    folder=Path(folder);output=Path(output)
    if output.suffix.casefold()!='.sqlite':raise ValueError('Catalogue output must have the .sqlite extension')
    archives=sorted((p for p in folder.rglob('*') if p.is_file() and p.suffix.casefold()=='.zip'),key=lambda p:str(p).casefold())
    if not archives:
        raise ValueError('No ZIP files found in '+str(folder))
    known=metadata(root);output.parent.mkdir(parents=True,exist_ok=True)
    failures=[];scanned=0;duplicates=0
    with tempfile.TemporaryDirectory(prefix='historical-intake-',dir=output.parent) as temp:
        working=Path(temp)/'catalog.sqlite';connection=sqlite3.connect(working)
        try:
            connection.executescript(SCHEMA)
            for archive in archives:
                print('Scanning '+archive.name,flush=True)
                try:
                    for prefix,db in zip_databases(archive):
                        digest=fingerprint(db)
                        if connection.execute('SELECT 1 FROM sources WHERE fingerprint=?',(digest,)).fetchone():
                            duplicates+=1;continue
                        club_sha=hashlib.sha256(db.files['club.dat']).hexdigest();staff_sha=hashlib.sha256(db.files['staff.dat']).hexdigest()
                        info=known.get((club_sha,staff_sha))
                        if info is None:
                            # Unknown chronology/shift is reported, never guessed from a filename.
                            failures.append({'file':archive.name,'root':prefix,'error':'unrecognized_database_signature'})
                            info={'name':archive.stem,'season':0,'snapshot':None,'birth_shift':None,'history_shift':None}
                        connection.execute('SAVEPOINT intake_source')
                        try:
                            cursor=connection.execute('INSERT INTO sources(filename,root,name,season,snapshot,fingerprint,club_sha,staff_sha,birth_shift,history_shift) VALUES(?,?,?,?,?,?,?,?,?,?)',
                                (archive.name,prefix,info['name'],info['season'],info['snapshot'],digest,club_sha,staff_sha,info['birth_shift'],info['history_shift']))
                            scan(db,info,cursor.lastrowid,connection);scanned+=1
                        except Exception:
                            connection.execute('ROLLBACK TO intake_source');connection.execute('RELEASE intake_source');raise
                        connection.execute('RELEASE intake_source')
                except (ValueError,zipfile.BadZipFile,RuntimeError,NotImplementedError,OSError) as error:
                    failures.append({'file':archive.name,'error':str(error)})
            if not scanned:
                raise ValueError('No recognized databases could be scanned: '+json.dumps(failures,ensure_ascii=False))
            finalize(connection)
            report={'archives_found':len(archives),'databases_scanned':scanned,'duplicate_databases':duplicates,
                    'observations':connection.execute('SELECT count(*) FROM observations').fetchone()[0],
                    'identities':connection.execute('SELECT count(*) FROM players').fetchone()[0],
                    'statuses':dict(connection.execute('SELECT status,count(*) FROM players GROUP BY status')),
                    'review_reasons':dict(connection.execute("SELECT reason,count(*) FROM players WHERE status='review' GROUP BY reason")),
                    'possible_name_variant_records':connection.execute(
                        "SELECT count(*) FROM players WHERE reason LIKE '%possible_name_variant%'").fetchone()[0],
                    'invalid_rows':connection.execute('SELECT count(*) FROM issues').fetchone()[0],'failures':failures,
                    'live_game_modified':False}
            connection.execute('INSERT INTO build_info VALUES(?,?)',('report',json.dumps(report,ensure_ascii=False,sort_keys=True)))
            connection.execute('PRAGMA user_version=1');connection.commit()
        finally:
            connection.close()
        working.replace(output)
    report_path=output.with_suffix(output.suffix+'.report.json');report_path.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    return report


def existing_people(db):
    out=collections.defaultdict(list)
    for row in db.rows(6):
        try:
            first=db.name(13,i32(row,4));last=db.name(14,i32(row,8))
            out[person_key(first,last)].append(i32(row,0))
        except ValueError:
            continue
    return out


def plan(catalog, existing, date, output, ledger=None):
    """Build a reviewable plan, never mark candidates imported just for planning."""
    today=dt.date.fromisoformat(date);date=today.isoformat()
    if Path(output).suffix.casefold()!='.csv':raise ValueError('Plan output must have the .csv extension')
    base=Database.folder(existing);present=existing_people(base)
    clubs=collections.defaultdict(set)
    for cid,(name,nation,short) in base.clubs.items():
        if not nation:continue
        for alias in (name,short):
            if alias:clubs[(club_key(alias),normalized(nation))].add(cid)
    acknowledged={}
    if ledger:
        acknowledged=json.loads(Path(ledger).read_text())
        if not isinstance(acknowledged,dict) or any(not re.fullmatch('[0-9a-f]{64}',k) or type(v) is not int or v<0 for k,v in acknowledged.items()):
            raise ValueError('Ledger must map 64-character identity IDs to nonnegative live staff IDs')
    con=sqlite3.connect(Path(catalog).resolve().as_uri()+'?mode=ro',uri=True);con.row_factory=sqlite3.Row
    fields=['identity','first_name','last_name','birth_date','birth_year','eligible_on','intake_on','first_club','club_nation','club_evidence','source_name','staff_id','player_id','status','reason','club_id','team']
    counts=collections.Counter()
    try:
        with Path(output).open('w',newline='',encoding='utf-8-sig') as f:
            writer=csv.DictWriter(f,fieldnames=fields);writer.writeheader()
            for p in con.execute('SELECT p.*,s.name source_name FROM players p JOIN sources s ON s.id=p.source ORDER BY p.identity'):
                r={k:p[k] for k in fields if k in p.keys()};r.update(club_id='',team='',intake_on=next_intake(today,p['eligible_on']) if p['eligible_on'] else '')
                if p['identity'] in acknowledged:
                    r.update(status='already_imported',reason='saved_identity_ledger')
                elif p['name_key'] in present:
                    r.update(status='already_present' if len(present[p['name_key']])==1 and p['status']=='ready' else 'review',
                             reason='existing_full_name' if len(present[p['name_key']])==1 and p['status']=='ready' else 'existing_full_name_needs_review')
                elif p['status']=='ready':
                    if p['eligible_on']>date:r.update(status='not_due',reason='minimum_age_12')
                    elif today.isoformat()!=p['eligible_on'] and not intake_window(today):
                        r.update(status='waiting_scheduled_batch',reason='outside_intake_window')
                    else:
                        ids=clubs.get((club_key(p['first_club']),normalized(p['club_nation'])),set())
                        if len(ids)!=1:r.update(status='review',reason='missing_or_ambiguous_club_in_current_game')
                        else:
                            # Year-only DOB: latest birthday for admission, oldest possible age for a cap.
                            age=age_on(p['birth_date'],p['birth_year'],today)
                            if not p['birth_date']:age=today.year-p['birth_year']
                            r.update(status='due',club_id=next(iter(ids)),team=team_for_age(age))
                counts[r['status']]+=1
                writer.writerow({k:("'"+v if isinstance(v,str) and v.startswith(('=','+','-','@','\t','\r')) else v) for k,v in r.items()})
    finally:con.close()
    return dict(counts)


PACK_MAGIC = b'BOSINPK1'
PACK_RECORD_SIZE = 432
PACK_MAX_PLAYERS = 400000


def export_runtime(catalog: Path, output: Path) -> dict:
    """Write checked portable input for the native runtime, without source row IDs."""
    output = Path(output)
    if output.suffix.casefold() != '.bin':
        raise ValueError('Runtime pack must have the .bin extension')
    output.parent.mkdir(parents=True, exist_ok=True)
    con = sqlite3.connect(Path(catalog).resolve().as_uri() + '?mode=ro', uri=True)
    con.row_factory = sqlite3.Row
    count, checksum, rejected = 0, 0, []
    try:
        with tempfile.TemporaryDirectory(prefix='intake-pack-', dir=output.parent) as temp:
            staged = Path(temp) / 'historical-intake.bin'
            with staged.open('w+b') as stream:
                stream.write(b'\0' * 24)
                query = '''SELECT p.*,o.player,o.personality FROM players p LEFT JOIN best_attributes o
                           ON o.name_key=p.name_key
                           WHERE p.status='ready' ORDER BY p.identity'''
                for person in con.execute(query):
                    try:
                        identity = bytes.fromhex(person['identity'])
                        if len(identity) != 32 or not any(identity):
                            raise ValueError('invalid_identity')
                        year = person['birth_year']
                        if not isinstance(year, int) or not 1901 <= year <= 9987:
                            raise ValueError('invalid_birth_year')
                        born = dt.date.fromisoformat(person['birth_date']) if person['birth_date'] else dt.date(year, 12, 31)
                        if born.year != year:
                            raise ValueError('inconsistent_birth_year')
                        flags = 0 if person['birth_date'] else 1
                        day = (born - dt.date(year, 1, 1)).days
                        attributes = person['player']
                        if not isinstance(attributes, bytes) or len(attributes) != 70:
                            raise ValueError('invalid_player_record')
                        record = bytearray(PACK_RECORD_SIZE)
                        record[:32] = identity
                        for field, offset in [('first_name',32),('last_name',84),('common_name',136),
                                              ('first_club',196),('club_nation',248),('nation',300)]:
                            value = person[field] or ''
                            encoded = value.encode('cp1252')
                            if b'\0' in encoded or len(encoded) > 50:
                                raise ValueError('invalid_' + field)
                            if field != 'common_name' and not encoded:
                                raise ValueError('missing_' + field)
                            record[offset:offset+len(encoded)] = encoded
                        struct.pack_into('<HHI', record, 188, year, day, flags)
                        record[352:422] = best_player(attributes,attributes)
                        record[422:430] = best_personality(person['personality'],person['personality'])
                    except (ValueError, UnicodeError) as error:
                        rejected.append({'identity':person['identity'], 'error':str(error)})
                        continue
                    count += 1
                    if count > PACK_MAX_PLAYERS:
                        raise ValueError('Runtime pack exceeds the supported player count')
                    stream.write(record)
                    checksum = zlib.crc32(record, checksum)
                stream.seek(0)
                stream.write(struct.pack('<8s4I', PACK_MAGIC, 1, count, PACK_RECORD_SIZE, checksum))
            staged.replace(output)
    finally:
        con.close()
    report = {'players':count, 'record_size':PACK_RECORD_SIZE, 'crc32':checksum,
              'rejected':rejected, 'live_game_modified':False}
    output.with_suffix('.bin.report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
    return report


def prepare_runtime(seasons: Path, output: Path) -> dict:
    """Build-time entry point: unknown sources remain quarantined, not a build failure."""
    output = Path(output)
    catalogue = output.with_suffix('.sqlite')
    build_report = build(seasons, catalogue)
    report = export_runtime(catalogue, output)
    report['archive_failures'] = build_report['failures']
    if build_report['failures']:
        print('Historical intake: some archives require review; see ' + str(catalogue) + '.report.json', file=sys.stderr)
    return report


def main(argv=None):
    parser=argparse.ArgumentParser(description=__doc__);sub=parser.add_subparsers(dest='command',required=True)
    b=sub.add_parser('build');b.add_argument('--seasons',required=True,type=Path);b.add_argument('--output',required=True,type=Path)
    p=sub.add_parser('plan');p.add_argument('--catalog',required=True,type=Path);p.add_argument('--existing',required=True,type=Path);p.add_argument('--on',required=True);p.add_argument('--output',required=True,type=Path);p.add_argument('--ledger',type=Path)
    q=sub.add_parser('inspect');q.add_argument('--catalog',required=True,type=Path);q.add_argument('--first',required=True);q.add_argument('--last',required=True)
    e=sub.add_parser('export');e.add_argument('--catalog',required=True,type=Path);e.add_argument('--output',required=True,type=Path)
    r=sub.add_parser('prepare');r.add_argument('--seasons',required=True,type=Path);r.add_argument('--output',required=True,type=Path)
    args=parser.parse_args(argv)
    try:
        if args.command=='build':
            report=build(args.seasons,args.output);print(json.dumps(report,ensure_ascii=False,indent=2));return 2 if report['failures'] else 0
        if args.command=='plan':print(json.dumps(plan(args.catalog,args.existing,args.on,args.output,args.ledger),indent=2));return 0
        if args.command=='export':print(json.dumps(export_runtime(args.catalog,args.output),indent=2));return 0
        if args.command=='prepare':print(json.dumps(prepare_runtime(args.seasons,args.output),indent=2));return 0
        con=sqlite3.connect(args.catalog.resolve().as_uri()+'?mode=ro',uri=True);con.row_factory=sqlite3.Row
        try:
            people=[]
            for row in con.execute('SELECT p.*,s.name source_name FROM players p JOIN sources s ON s.id=p.source WHERE name_key=?',(person_key(args.first,args.last),)):
                person=dict(row)
                observation_query=(
                    'SELECT s.name source_name,s.snapshot,o.staff_id,o.player_id,o.first_name,o.last_name,o.common_name,'
                    'o.birth_date,o.birth_year,o.precision,o.nation,o.current_club,o.first_club '
                    'FROM observations o JOIN sources s ON s.id=o.source WHERE o.name_key=? ORDER BY s.snapshot,s.name,o.staff_id')
                person['observations']=[dict(o) for o in con.execute(observation_query,(person['name_key'],))]
                candidates=con.execute(
                    'SELECT identity,name_key,first_name,last_name,birth_date,status,reason FROM players '
                    'WHERE birth_date=? ORDER BY name_key',
                    (person['birth_date'],))
                variants=[]
                for other in candidates:
                    if possible_name_variant(person,other):
                        variant=dict(other)
                        variant['observations']=[dict(o) for o in con.execute(observation_query,(variant['name_key'],))]
                        variants.append(variant)
                person['possible_name_variants']=variants
                people.append(person)
            print(json.dumps(people,ensure_ascii=False,indent=2))
        finally:con.close()
        return 0
    except (ValueError,OSError,sqlite3.Error) as error:
        print(str(error),file=sys.stderr);return 1

if __name__=='__main__':
    raise SystemExit(main())
