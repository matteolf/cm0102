"""Prepare a full CSV with source-backed initial clubs, preserving every row.

Use only previously accepted source identities with identical DOB/nationality.
An earlier valid baseline career wins over a later ZIP's current club. All
changes remain subject to the native CSV transaction and are audited to JSON.
"""
import argparse
import collections
import csv
import json
import mmap
from pathlib import Path
import struct


def catalog(path):
    people, issues = {}, {}
    with path.open('rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as raw:
        n, ns = struct.unpack_from('<II', raw, 12)
        for i in range(n):
            p = raw[32 + ns * 32 + i * 448:32 + ns * 32 + (i + 1) * 448]
            people[p[:32].hex()] = p
        off = 32 + ns * 32 + n * 448 + ns * 1064
        for i in range(struct.unpack_from('<I', raw, 28)[0]):
            at = off + i * 1696
            if struct.unpack_from('<I', raw, at + 376)[0] == 1:
                issues[raw[at:at + 32].hex()] = raw[at + 1248:at + 1696]
    return people, issues


def text(p, off):
    return p[off:off + 52].split(b'\0', 1)[0].decode('cp1252')


def main():
    a = argparse.ArgumentParser(description=__doc__)
    for name in ('evidence', 'baseline', 'catalog', 'csv', 'output', 'audit'):
        a.add_argument('--' + name, type=Path, required=True)
    args = a.parse_args()
    old, _ = catalog(args.baseline)
    people, issues = catalog(args.catalog)
    options = collections.defaultdict(list)
    for item in json.loads(args.evidence.read_text()):
        if item['row']['reason_code'] != 'CLUB_MISSING' or len(item['source']) != 1:
            continue
        p = issues.get(item['key'])
        if p is None:
            continue
        source = item['source'][0]
        club = source.get('preferred_club')
        if club and all(club[:2]):
            options[p[:32].hex()].append((source['preferred_year'], club[0], club[1], item['key']))
    choices, audit = {}, []
    for key, candidates in options.items():
        p = people.get(key)
        if p is None or struct.unpack_from('<I', p, 444)[0] & 55:
            continue
        earliest = min(c[0] for c in candidates)
        clubs = {(c[1], c[2]) for c in candidates if c[0] == earliest}
        baseline = old.get(key)
        if baseline and not struct.unpack_from('<I', baseline, 444)[0] & 55 and text(baseline, 196) and struct.unpack_from('<I', baseline, 444)[0] & 8 and struct.unpack_from('<I', baseline, 436)[0] <= earliest:
            clubs = {(text(baseline, 196), text(baseline, 248))}
        if len(clubs) != 1:
            audit.append({'key': key, 'decision': 'preserve-ambiguous', 'candidates': candidates})
            continue
        choice = next(iter(clubs))
        # Explicit parent-club policy takes precedence for Barcelona's teams.
        if choice[0].startswith('F.C. Barcelona') and choice[1] == 'Spain':
            choice = ('F.C. Barcelona', 'Spain')
        if choice != (text(p, 196), text(p, 248)):
            choices[key] = choice
            audit.append({'key': key, 'before': [text(p, 196), text(p, 248)], 'after': choice, 'candidates': candidates})
    count = 0
    with args.csv.open(encoding='utf-8-sig', newline='') as src, args.output.open('w', encoding='utf-8-sig', newline='') as dst:
        reader, writer = csv.reader(src, delimiter=';'), csv.writer(dst, delimiter=';')
        writer.writerow(next(reader))
        fields = next(reader)
        writer.writerow(fields)
        for values in reader:
            row = dict(zip(fields, values))
            if row.get('tipo') == 'giocatore' and row.get('chiave') in choices:
                row['club'], row['nazione_club'] = choices[row['chiave']]
                values = [row[k] for k in fields]
                count += 1
            writer.writerow(values)
    args.audit.write_text(json.dumps({'updated': count, 'decisions': audit}, ensure_ascii=False, indent=2) + '\n')
    print('Initial-club corrections:', count)


if __name__ == '__main__':
    main()
