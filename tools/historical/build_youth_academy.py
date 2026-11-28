"""Build modern academy profiles from dated federation and club observations."""
import argparse
import datetime as dt
import hashlib
import json
import struct
from collections import defaultdict
from pathlib import Path

from build_rosters_1902 import write_catalog
from build_worlds import DB, i32, read, txt
from early_football import attributes, cp, norm
from verify_missing_bundle import catalog


# The academy belongs to the parent club listed by the source. Use the native
# names of documented rebrands and of organizations located abroad.
CLUB_NAMES = {
    'LA Galaxy': 'Los Angeles Galaxy',
    'FC Dallas': 'Dallas Burn',
    'Chicago Fire FC': 'Chicago Fire',
    'Borussia Mönchengladbach': "Borussia M'gladbach",
    'Stoccarda': 'VfB Stuttgart',
    'Benfica': 'Sport Lisboa e Benfica',
    'Club Brugge': 'Club Brugge KV',
    'Genk': 'KRC Genk',
    'Leicester': 'Leicester City',
    'Bologna': 'Bologna 1909',
    'Milan': 'AC Milan',
    'Inter': 'Inter',
    'Roma': 'Roma',
}
FOREIGN_ACADEMIES = {
    'Stoccarda': 'Germany', 'Borussia Mönchengladbach': 'Germany',
    'Benfica': 'Portugal', 'Club Brugge': 'Belgium', 'Genk': 'Belgium',
    'Dundee United': 'Scotland', 'Leicester': 'England', 'Manchester City': 'England',
}


def put_text(row, offset, value):
    raw = cp(value).encode('cp1252')
    if len(raw) > 50 or (not raw and value):
        raise ValueError(f'Name too long or unrepresentable: {value}')
    row[offset:offset + len(raw)] = raw


def stock_births(paths):
    existing = set()
    for path in paths:
        with path.open('rb') as stream:
            header = stream.read(24)
            if header[:8] != b'BOSINPK1':
                raise ValueError(f'Invalid player pack: {path}')
            while row := stream.read(432):
                if len(row) != 432:
                    raise ValueError(f'Truncated player pack: {path}')
                year = struct.unpack_from('<H', row, 188)[0]
                if year < 2010:
                    continue
                fields = [txt(row[i:i + 52]) for i in (32, 84, 136)]
                existing.update((norm(name), year) for name in (fields[0]+' '+fields[1], fields[2]) if name.strip())
    return existing


def resolve_club(person, native, nations, registry):
    source_name = person['club']
    country = FOREIGN_ACADEMIES.get(source_name, person['nation'])
    if country not in nations:
        raise ValueError(f'Country absent in Gold: {country}')
    target = CLUB_NAMES.get(source_name, source_name)
    matches = native[(norm(target), country)]
    if len(matches) > 1:
        exact = [name for name in matches if norm(name) == norm(target)]
        if len(exact) != 1:
            raise ValueError(f'Ambiguous Gold club: {source_name} {sorted(matches)}')
        target = exact[0]
    elif matches:
        target = next(iter(matches))
    else:
        short = cp(target).encode('cp1252')[:25].decode('cp1252').strip()
        registry[(target, country)] = (target, short, country, '2000')
    return target, country


def build(source, base, stock, previous, output):
    database = DB(read(base))
    nations = [txt(row[4:55]) for row in database.tables[4]]
    native = defaultdict(set)
    for row in database.tables[0]:
        index = i32(row, 83)
        if not 0 <= index < len(nations):
            continue
        name = txt(row[4:55])
        for alias in (name, txt(row[56:82])):
            native[norm(alias), nations[index]].add(name)

    players = defaultdict(list)
    for fact in json.loads(source.read_text()):
        if fact['birthYear'] < 2010 or len(fact['name'].split()) < 2:
            raise ValueError(f'Invalid academy identity: {fact}')
        players[(norm(fact['name']), fact['birthYear'])].append(fact)
    existing = stock_births(stock)
    prior = catalog(previous)
    rows, metadata, skipped, registry, timelines = {}, [], [], {}, []
    for key, facts in sorted(players.items()):
        ordered = sorted(facts, key=lambda f: f['published'])
        first, latest = ordered[0], ordered[-1]
        known_as = latest.get('common')
        if key in existing or (known_as and (norm(known_as), key[1]) in existing):
            skipped.append(latest['name'])
            continue
        date = dt.date.fromisoformat(latest.get('birth', f'{key[1]}-07-01'))
        if date.year != key[1]:
            raise ValueError(f'Birth year conflict: {latest["name"]}')
        start = int(first['published'].replace('-', ''))
        first_name, surname = latest['name'].rsplit(' ', 1)
        club, club_nation = resolve_club(first, native, nations, registry)
        row = bytearray(432)
        for offset, value in ((32,first_name),(84,surname),(136,known_as or ''),
                              (196,club),(248,club_nation),(300,latest['nation'])):
            put_text(row, offset, value)
        day = (date - dt.date(date.year, 1, 1)).days
        struct.pack_into('<HH', row, 188, date.year, day)
        identity = hashlib.sha256(b'gold-researched-person-v1\0' + key[0].encode() +
                                  row[188:192] + norm(latest['nation']).encode()).digest()
        row[:32] = identity
        if identity.hex() in prior:
            skipped.append(latest['name'])
            continue
        ca, pa = (86, 143) if known_as else (68, 117)
        profile, _ = attributes(latest['roles'], ca, latest['name'])
        struct.pack_into('<h', profile, 7, pa)
        row[352:422] = profile
        row[422:430] = bytes((12, 12, 16, 12, 12, 13, 12, 12))
        rows[identity.hex()] = bytes(row) + struct.pack('<4I',start,start//10000,start,0)
        for index, fact in enumerate(ordered):
            since=fact['published'].replace('-','')
            until=ordered[index+1]['published'].replace('-','') if index+1<len(ordered) else '99991231'
            if since >= until:
                continue
            affiliation, country=resolve_club(fact,native,nations,registry)
            for label in {latest['name'], known_as}-{None}:
                timelines.append((label,str(date.year),str(day),latest['nation'],since,until,affiliation,country))
        metadata.append({'name':latest['name'],'identity':identity.hex(),'birth_date':date.isoformat(),
                         'birth_precision':'day' if 'birth' in latest else 'year',
                         'initial_club':club,'initial_club_nation':club_nation,'nation':latest['nation'],
                         'roles':latest['roles'],'ca':ca,'pa':pa,'observations':ordered})

    generation = write_catalog(output/'EarlyFootballImports', rows, b'Published youth academy team rosters 2010 onwards')
    (output/'players.json').write_text(json.dumps(metadata,ensure_ascii=False,indent=2)+'\n')
    (output/'clubs.tsv').write_bytes(('GOLDEXTRACLUBS1\n'+''.join('\t'.join(r)+'\n' for r in sorted(registry.values()))).encode('cp1252'))
    (output/'careers.tsv').write_bytes(''.join('\t'.join(r)+'\n' for r in sorted(timelines)).encode('cp1252'))
    report={'generation':generation,'added_players':len(rows),'new_clubs':len(registry),'existing_players':sorted(skipped)}
    (output/'manifest.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps(report,ensure_ascii=False,indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--stock', type=Path, action='append', required=True)
    parser.add_argument('--previous', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    build(args.source, args.base, args.stock, args.previous, args.output)
