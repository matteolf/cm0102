"""Prepare source-backed CSV proposals; never change keys or saved careers.

The evidence file contains raw staff rows verified against *every* ID and DOB
component in source_values. Unresolved facts remain explicit in the audit.
Native --csv validation is still required before distributing the generation.
"""
import argparse
import collections
import csv
import datetime as dt
import json
import mmap
from pathlib import Path
import struct
import unicodedata


def norm(value):
    return ''.join(c for c in unicodedata.normalize('NFKD', value).casefold()
                   if c.isalnum() and not unicodedata.combining(c))


def text(value):
    return value.split(b'\0', 1)[0].decode('cp1252')


def born(person):
    year, day = struct.unpack_from('<HH', person, 188)
    return (dt.date(year, 1, 1) + dt.timedelta(days=day)).isoformat() if year else ''


# Exact missing-name cases, supported by DOB, country and source club history.
# Keep UTF-8 in the CSV; the native reader validates CP1252 before committing.
VERIFIED = {
    ('ScottKashket', '1996-02-25'): ('Scott', 'Kashket', '', 'https://www.skysports.com/football/player/132224/scott-kashket'),
    ('Koulis', '1986-09-04'): ('Kyriacos', 'Pavlou', '', 'https://en.wikipedia.org/wiki/Kyriacos_Pavlou'),
    ('Omre', '2003-02-26'): ('Omre', 'Etienne', '', 'https://www.sofascore.com/football/player/omre-etienne/1002545'),
    ('Ismaël', '1988-07-12'): ('Ismaël', 'Koné', '', 'https://en.wikipedia.org/wiki/Isma%C3%ABl_Kon%C3%A9_(footballer,_born_1988)'),
    ('André Felipe', '1989-03-07'): ('André', 'Carvalhas', '', 'https://en.wikipedia.org/wiki/Andr%C3%A9_Carvalhas'),
    ('Asier', '2004-02-08'): ('Asier', 'Osambela', '2004-10-30', 'https://www.osasuna.es/asier-osambela-2026'),
    ('Albert', '1980-03-29'): ('Albert', 'Streit', '1980-03-28', 'https://en.wikipedia.org/wiki/Albert_Streit'),
    ('Vucina', '1982-01-17'): ('Vucina', 'Scepanovic', '1982-11-17', 'https://en.wikipedia.org/wiki/Vu%C4%8Dina_%C5%A0%C4%87epanovi%C4%87'),
    ('Mandi', '1989-03-01'): ('Armando', 'Sosa Peña', '', 'https://en.wikipedia.org/wiki/Mandi_(footballer)'),
    ('Victor', '1990-09-08'): ('Victor', 'Rangel', '', 'https://en.wikipedia.org/wiki/Victor_Rangel'),
    ('Ivan', '2001-05-09'): ('Ivan', 'Mejia', '', 'https://www.fotmob.com/en-GB/players/1465097/ivan-mejia'),
    ('Pedro', '2000-06-29'): ('Pedro', 'Rangel', '', 'https://en.wikipedia.org/wiki/Pedro_Rangel_(footballer)'),
}
NATIONS = {
    ('Randal', 'Zue', '1994-05-23'): ('Gabon', 'https://www.transfermarkt.com/junior-otoo/profil/spieler/293523'),
    ('Burak Can', 'Saglam', '1997-05-30'): ('Turkey', 'https://www.tff.org/Default.aspx?kisiId=1306208&pageId=526'),
    ('Alige Ousman', 'Barrow', '1997-12-20'): ('The Gambia', 'https://www.transfermarkt.com/alige-ousman-barrow/profil/spieler/342687'),
    ('Albi Lanju', 'Pamungkas', '1997-02-14'): ('Indonesia', 'https://id.scribd.com/document/949603333/LAPORAN-TSG-2018'),
    ('Flamur', 'Vucaj', '1993-11-12'): ('San Marino', 'https://tribuna.com/en/persons/flamur-vucaj/'),
    ('Nicola', 'Maini', '2003-02-10'): ('Italy', 'https://tribuna.com/en/persons/nicola-maini/'),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--evidence', type=Path, required=True)
    parser.add_argument('--catalog', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    evidence = json.loads(args.evidence.read_text(encoding='utf-8'))
    args.output.mkdir(parents=True, exist_ok=True)
    by_first, by_label, by_name = (collections.defaultdict(list) for _ in range(3))
    known_nations = {}
    known_clubs = {}
    current_originals = {}
    with args.catalog.open('rb') as handle, mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as raw:
        n, ns = struct.unpack_from('<II', raw, 12)
        for i in range(n):
            offset = 32 + ns * 32 + i * 448
            person = raw[offset:offset + 448]
            first, last, common, club, country, nation = (
                text(person[k:k + 52]) for k in (32, 84, 136, 196, 248, 300))
            if nation:
                known_nations.setdefault(norm(nation), nation)
            if club and country:
                known_clubs.setdefault((norm(club), norm(country)), (club, country))
            # A pending review does not erase the nationality stated in another
            # source. Require one consistent value and an exact full DOB.
            if last and nation and not struct.unpack_from('<I', person, 192)[0]:
                by_name[norm(first), norm(last), born(person)].append((first, last, nation))
            if not last or struct.unpack_from('<I', person, 444)[0] & 55:
                continue
            birth = born(person)
            entry = (first, last, nation)
            by_first[norm(first), birth, norm(nation)].append(entry)
            for label in {first + ' ' + last, common} - {''}:
                by_label[norm(label), birth, norm(nation)].append(entry)
        ni = struct.unpack_from('<I', raw, 28)[0]
        issue_offset = 32 + ns * 32 + n * 448 + ns * 1064
        for i in range(ni):
            at = issue_offset + i * 1696
            person = raw[at + 800:at + 1248]
            current_originals[raw[at:at + 32].hex()] = [
                text(person[32:84]), text(person[84:136]), born(person),
                text(person[300:352]), text(person[196:248]), text(person[248:300])]
    proposed, pending, excluded, audit = [], [], [], []
    stats = collections.Counter()
    for item in evidence:
        row = dict(item['row'])
        changes = []
        # Rebase the display-only original columns. Otherwise the legacy
        # original-cell editing convenience can interpret an obsolete original
        # spelling as a new request and undo a valid proposed correction.
        original_keys = ('original_first_name', 'original_surname', 'original_birth_date',
                         'original_nationality', 'original_club', 'original_club_nation')
        original_values = current_originals.get(row['identity_key'])
        original_before = {key: row[key] for key in original_keys}
        if original_values:
            for key, value in zip(original_keys, original_values):
                row[key] = value
        source = item['source'][0] if len(item['source']) == 1 else None
        if not source or row['source_id'] == '4294967295':
            pending.append(row)
            audit.append({'key': row['identity_key'], 'decision': 'archive-diagnostic', 'changes': []})
            continue
        if row['reason_code'] == 'CLUB_MISSING' or not row['club'] or not row['club_nation']:
            club = source.get('preferred_club') or source['club']
            if club and club[0] and club[1]:
                row['club'], row['club_nation'] = known_clubs.get((norm(club[0]), norm(club[1])), club[:2])
                changes.append('initial club from verified source career; year=' + str(source.get('preferred_year', 'unknown')))
            else:
                row['club'], row['club_nation'] = 'Svincolato', ''
                changes.append('user decision: unresolved source club -> free agent, no contract')
        if row['reason_code'] == 'NAME_MISSING':
            verified = VERIFIED.get((row['first_name'], row['birth_date']))
            if verified:
                row['first_name'], row['surname'] = verified[:2]
                if verified[2]:
                    row['birth_date'] = verified[2]
                changes.append(verified[3])
            else:
                label = source['common']
                candidates = by_label.get((norm(label), row['birth_date'], norm(row['nationality'])), []) if label else by_first.get((norm(row['first_name']), row['birth_date'], norm(row['nationality'])), [])
                names = {(first, last) for first, last, _ in candidates}
                if len(names) == 1:
                    row['first_name'], row['surname'] = next(iter(names))
                    changes.append('unique complete catalog name with identical birth and nationality')
                elif label:
                    row['first_name'], row['surname'] = '', ' '.join(label.split())
                    changes.append('verified native common_names.dat nickname, valid mononym')
                else:
                    excluded.append(row)
                    audit.append({'key': row['identity_key'], 'decision': 'exclude-unidentified-name', 'changes': ['user decision; no native common name, unique matching profile or verified external identity']})
                    continue
        if row['reason_code'] == 'NATIONALITY_MISSING':
            verified = NATIONS.get((row['first_name'], row['surname'], row['birth_date']))
            if verified:
                row['nationality'] = known_nations.get(norm(verified[0]), verified[0])
                changes.append(verified[1])
            else:
                candidates = by_name.get((norm(row['first_name']), norm(row['surname']), row['birth_date']), [])
                nations = {nation for _, _, nation in candidates}
                if len(nations) == 1:
                    row['nationality'] = next(iter(nations))
                    changes.append('unique nationality from exact name and complete birth date')
                elif source.get('second_nation'):
                    row['nationality'] = source['second_nation']
                    changes.append('verified secondary nationality in original staff record')
        if row['reason_code'] == 'CLUB_AMBIGUOUS':
            # The supplied row repeats the given name on a new line. Do not
            # choose between conflicting clubs solely from the current club.
            row['first_name'] = ' '.join(dict.fromkeys(row['first_name'].split()))
            if (row['first_name'], row['surname'], row['birth_date']) == ('Milton', 'Tembo', '1980-12-08'):
                row['club'], row['club_nation'] = 'VfB Stuttgart', 'Germany'
                changes.append('user-selected VfB Stuttgart; https://datencenter.dfb.de/en/data-center/people/milton-tembo/player')
        valid = bool(changes and row['surname'] and row['nationality'])
        for key in ('first_name', 'surname', 'nationality', 'club', 'club_nation'):
            value = row[key]
            try:
                encoded = value.encode('cp1252')
                valid &= len(encoded) <= 50 and not any(c < 32 or c == 127 for c in encoded)
            except UnicodeError:
                valid = False
        (proposed if valid else pending).append(row)
        decision = 'propose' if valid else 'pending'
        stats[decision, row['reason_code']] += 1
        audit.append({'key': row['identity_key'], 'decision': decision, 'changes': changes,
                      'previous_original_cells': original_before})
    fields = list(evidence[0]['row'])
    for name, rows in [('correzioni.csv', proposed), ('da-verificare.csv', pending), ('esclusi-non-identificabili.csv', excluded)]:
        with (args.output / name).open('w', encoding='utf-8-sig', newline='') as handle:
            writer = csv.DictWriter(handle, fields, delimiter=';', lineterminator='\r\n')
            writer.writeheader()
            writer.writerows(rows)
    (args.output / 'audit.json').write_text(json.dumps({'proposed': len(proposed), 'pending': len(pending), 'excluded': len(excluded), 'rows': audit}, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({'proposed': len(proposed), 'pending': len(pending), 'excluded': len(excluded), 'counts': {str(k): v for k, v in stats.items()}}, ensure_ascii=False, indent=2))


if __name__ == '__main__':
    main()
