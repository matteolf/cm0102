#!/usr/bin/env python3
"""Generate the cumulative Gold roster update from reviewed PDF observations."""

import argparse
import csv
import datetime as dt
import hashlib
import json
from pathlib import Path
import struct
import zipfile
import zlib

from early_football import attributes, norm
from verify_missing_bundle import catalog

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / 'packaging'
PREVIOUS = DATA / 'historical-club-rosters-lot3/EarlyFootballImports'
BASE = DATA / 'early-football-1900-1910'
OBSERVATIONS = DATA / 'historical-rosters-1902/rose.json'
SOURCE = 'https://www.yumpu.com/it/document/view/15879942/le-rose-delle-squadre-del-1902-magliarossonerait'
ROSTER_YEAR = 1902


def field(row, offset):
    return row[offset:offset + 52].split(b'\0', 1)[0].decode('cp1252')


def label(row):
    return (field(row, 32) + ' ' + field(row, 84)).strip()


def birth(row):
    year, day = struct.unpack_from('<HH', row, 188)
    return dt.date(year, 1, 1) + dt.timedelta(days=day)


def new_player(observation):
    precision = observation['birth']
    born = dt.date.fromisoformat(precision if len(precision) > 4 else precision + '-07-01')
    if observation['year'] and born.year != observation['year']:
        raise ValueError('Conflicting birth year for ' + observation['label'])
    row = bytearray(432)
    for offset, value in (
        (32, observation['first_name']), (84, observation['surname']),
        (196, observation['club']), (248, 'Italy'), (300, observation['nation']),
    ):
        encoded = value.encode('cp1252')
        if not encoded or len(encoded) > 50:
            raise ValueError('Invalid player field: ' + value)
        row[offset:offset + len(encoded)] = encoded
    struct.pack_into('<HH', row, 188, born.year, (born - dt.date(born.year, 1, 1)).days)
    row[:32] = hashlib.sha256(
        b'gold-researched-person-v1\0' + norm(label(row)).encode() +
        row[188:192] + norm(observation['nation']).encode()
    ).digest()
    ca = 120
    profile, _ = attributes(observation['roles'], ca, label(row))
    row[352:422] = profile
    row[422:430] = bytes((12, 12, 16, 12, 12, 13, 12, 12))
    struct.pack_into('<H', row, 430, 0x8000 | observation['last_evidenced_playing_year'])
    detail = {
        **observation, 'name': label(row), 'identity': row[:32].hex(),
        'birth_date': born.isoformat(), 'birth_precision': 'anno' if len(precision) == 4 else 'giorno',
        'ca': ca, 'pa': ca + 6,
        'sources': [observation.get('source', SOURCE), *observation.get('references', [observation['birth_reference']])],
    }
    first_year = observation.get('first_observed_year', ROSTER_YEAR)
    debut = first_year * 10000 + 101
    return bytes(row) + struct.pack('<4I', debut, first_year, debut, 0), detail


def write_catalog(destination, rows, source_label=b'Rose italiane 1902, Magliarossonera.it'):
    destination.mkdir(parents=True, exist_ok=True)
    records = [rows[key] for key in sorted(rows)]
    packed = b''.join(row[:432] for row in records)
    pack = b'BOSINPK1' + struct.pack('<4I', 1, len(rows), 432, zlib.crc32(packed)) + packed
    digest = hashlib.sha256(pack).digest()
    token = digest.hex()[:16]
    source = digest + source_label.ljust(1024, b'\0') + bytes(8)
    body = digest + b''.join(records) + source
    content = b'GLDIMP01' + struct.pack('<6I', 3, len(rows), 1, 448, zlib.crc32(body), 0) + body
    (destination / f'players-{token}.bin').write_bytes(pack)
    (destination / f'catalog-{token}.dat').write_bytes(content)
    (destination / 'current').write_text(token + '\n')
    if catalog(destination) != rows:
        raise ValueError('Generated catalogue does not match the source rows')
    return token


def write_clubs(output):
    registry = (BASE / 'HistoricalClubs/clubs.tsv').read_bytes()
    name = 'Squadra Studenti di Milano'
    entries = registry.decode('cp1252').splitlines()
    if any(line.split('\t')[0] == name for line in entries[1:]):
        raise ValueError('Student club already registered')
    destination = output / 'HistoricalClubs'
    destination.mkdir(exist_ok=True)
    (destination / 'clubs.tsv').write_bytes(registry + f'{name}\tStudenti Milano\tItaly\t2000\n'.encode())
    return {line.split('\t')[0] for line in entries[1:] if '\tItaly\t' in line} | {name}


def write_careers(output, placements):
    destination = output / 'HistoricalCareers'
    destination.mkdir(exist_ok=True)
    edits = {}
    for row, club, start, end in placements.values():
        year, day = struct.unpack_from('<HH', row, 188)
        for name in {label(row), field(row, 136)} - {''}:
            country = field(row, 300)
            edits[(norm(name), str(year), str(day), norm(country))] = (
                name, str(year), str(day), country, str(start), str(end), club, 'Italy',
            )
    archive = BASE / 'HistoricalCareers/careers.tsv.zip'
    with zipfile.ZipFile(archive) as source, source.open('careers.tsv') as original:
        with (destination / 'careers.tsv').open('wb') as stream:
            for raw in original:
                parts = raw.rstrip(b'\r\n').split(b'\t')
                if len(parts) != 8 or raw.startswith(b'#'):
                    stream.write(raw)
                    continue
                values = [part.decode('cp1252') for part in parts]
                name, year, day, country, start, end, _, _ = values
                key = (norm(name), year, day, norm(country))
                edit = edits.get(key)
                if not edit or int(end) <= int(edit[4]) or int(start) >= int(edit[5]):
                    stream.write(raw)
                    continue
                if int(start) < int(edit[4]):
                    left = values.copy()
                    left[5] = edit[4]
                    stream.write(('\t'.join(left) + '\n').encode('cp1252'))
                if int(end) > int(edit[5]):
                    values[4] = edit[5]
                    stream.write(('\t'.join(values) + '\n').encode('cp1252'))
            for values in sorted(edits.values()):
                stream.write(('\t'.join(values) + '\n').encode('cp1252'))


def build(output):
    previous = catalog(PREVIOUS)
    index = {}
    for row in previous.values():
        index.setdefault(norm(label(row)), []).append(row)
    observations = json.loads(OBSERVATIONS.read_text(encoding='utf-8'))
    research = json.loads(OBSERVATIONS.with_name('ricerca-1900.json').read_text(encoding='utf-8'))
    for player in research['new_candidates']:
        observations.append({
            **player, 'decision': 'nuovo', 'label': player['name'], 'page': None,
            'year': player['birth_year'], 'birth': str(player['birth_year']),
            'source': research['source'], 'references': player['sources'],
            'birth_reference': player['sources'][0],
            'last_evidenced_playing_year': player['last_observed_year'],
        })
    rows = dict(previous)
    added, placements = [], {}
    for entry in observations:
        decision = entry['decision']
        if decision == 'nuovo':
            row, profile = new_player(entry)
            identity = profile['identity']
            if identity in rows or norm(profile['name']) in index:
                raise ValueError('Existing player: ' + profile['name'])
            rows[identity] = row
            added.append(profile)
            entry.update(name=profile['name'], birth_date=profile['birth_date'],
                         birth_precision=profile['birth_precision'], target=entry['club'])
        elif decision == 'Gold':
            matches = index.get(norm(entry['name']), [])
            if len(matches) != 1:
                raise ValueError('Expected exactly one Gold identity: ' + entry['name'])
            row = matches[0]
            identity = row[:32].hex()
            born = birth(row)
            if entry['year'] and born.year != entry['year'] and 'birth_reference' not in entry:
                raise ValueError('Review the birth-year conflict: ' + entry['name'])
            entry.update(birth_date=born.isoformat(), birth_precision='Gold')
        else:
            continue
        if identity in placements and placements[identity][1] != entry['target']:
            raise ValueError('Multiple 1902 teams for ' + entry['name'])
        first_year = entry.get('first_observed_year', ROSTER_YEAR)
        last_year = entry.get('last_observed_year', ROSTER_YEAR)
        placements[identity] = (row, entry['target'], first_year * 10000 + 101, (last_year + 1) * 10000 + 101)

    output.mkdir(parents=True, exist_ok=True)
    registered = write_clubs(output) | {'AC Milan', 'Juventus', 'Genoa'}
    if not all(club in registered for _, club, _, _ in placements.values()):
        raise ValueError('An assignment refers to an unregistered club')
    token = write_catalog(output / 'EarlyFootballImports', rows)
    write_careers(output, placements)
    with (output / 'Rose-1902.csv').open('w', encoding='utf-8-sig', newline='') as stream:
        writer = csv.writer(stream, delimiter=';')
        writer.writerow(('Pagina PDF', 'Squadra PDF', 'Voce PDF', 'Anno PDF', 'Esito',
                         'Giocatore Gold', 'Data di nascita', 'Precisione', 'Club Gold', 'Fonte integrativa'))
        for r in observations:
            writer.writerow((r['page'], r['club'], r['label'], r['year'], r['decision'],
                             r.get('name'), r.get('birth_date'), r.get('birth_precision'),
                             r.get('target'), r.get('birth_reference') or r.get('club_reference')))
    (output / 'players.json').write_text(json.dumps(added, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    manifest = {
        'source': SOURCE, 'additional_source': research['source'], 'observations': len(observations), 'players_added': len(added),
        'birth_dates_with_conventional_day': sum(p['birth_precision'] == 'anno' for p in added),
        'club_assignments': len(placements), 'clubs_added_to_baseline_registry': ['Squadra Studenti di Milano'],
        'preserved_factory_players': len(previous), 'generation': token,
        'previous_generation': (PREVIOUS / 'current').read_text().strip(),
    }
    (output / 'manifest.json').write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(manifest, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    build(parser.parse_args().output)
