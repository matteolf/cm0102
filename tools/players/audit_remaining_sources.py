"""Read original ZIPs without extraction; verify every excluded staff tuple.

The ZIP SHA is recorded independently of the historical source key. Repacked
archives can have different container hashes: the complete staff tuple and the
known staff/club table fingerprints remain mandatory before using career data.
"""
import argparse
import collections
import csv
import hashlib
import json
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))
from tools.intake.catalog import i32, metadata, zip_databases


def audit(csv_path, zip_dir, extras):
    known = metadata(ROOT)
    overrides = {path.name: path for path in extras}
    grouped = collections.defaultdict(list)
    with csv_path.open(encoding='utf-8-sig', newline='') as handle:
        for row in csv.DictReader(handle, delimiter=';'):
            grouped[row['source_zip']].append(row)
    output = []
    for name, rows in grouped.items():
        path = overrides.get(name, zip_dir / name)
        if not path.is_file():
            output.extend({'key': row['identity_key'], 'row': row, 'source': [], 'error': 'source ZIP unavailable'} for row in rows)
            continue
        with path.open('rb') as handle:
            archive_sha = hashlib.file_digest(handle, 'sha256').hexdigest()
        databases = []
        for directory, db in zip_databases(path):
            hashes = tuple(hashlib.sha256(db.files[k]).hexdigest() for k in ('club.dat', 'staff.dat'))
            info = known.get(hashes)
            history = db.first_clubs(info) if info else {}
            databases.append((directory, db, hashes, info, history))
        for row in rows:
            values = {key: int(value) for key, value in re.findall(r'(\w+)=(-?\d+)', row['source_values'])}
            matches = []
            for directory, db, hashes, info, history in databases:
                try:
                    sid = int(row['source_id'])
                    staff = db.row(6, sid)
                    size = db.entries[6][2]
                    actual = {'staff_id': i32(staff, 0), 'first_id': i32(staff, 4), 'surname_id': i32(staff, 8),
                              'birth_year': struct.unpack_from('<H', staff, 18)[0], 'birth_day': struct.unpack_from('<h', staff, 16)[0],
                              'nation_id': i32(staff, 26), 'club_id': i32(staff, 57), 'player_id': i32(staff, 97 if size == 110 else 145)}
                    if any(values.get(key) != value for key, value in actual.items()):
                        continue
                    def name_at(table, index):
                        try:
                            return db.name(table, index, optional=True)
                        except (ValueError, IndexError):
                            return ''
                    current = db.clubs.get(values['club_id'])
                    preferred, year = current, int(info['snapshot'][:4]) if info else 0
                    career = history.get(sid)
                    birth_year = int(row['birth_date'][:4]) if re.match(r'^\d{4}-', row['birth_date']) else 0
                    if values['club_id'] >= 0 and career and len(career[1]) == 1 and career[0] >= birth_year + 5:
                        preferred, year = db.clubs[next(iter(career[1]))], career[0]
                    if values['club_id'] < 0:
                        preferred = None
                    matches.append({'directory': directory, 'archive_sha256': archive_sha,
                                    'same_container_sha': archive_sha == row['source_sha256'],
                                    'club_table_sha256': hashes[0], 'staff_table_sha256': hashes[1],
                                    'date_metadata': info['name'] if info else None,
                                    'club': current, 'preferred_club': preferred, 'preferred_year': year,
                                    'first': name_at(13, values['first_id']), 'surname': name_at(14, values['surname_id']),
                                    'common': name_at(15, i32(staff, 12)), 'nation': db.nations.get(values['nation_id']),
                                    'second_nation_id': i32(staff, 30), 'second_nation': db.nations.get(i32(staff, 30))})
                except (ValueError, IndexError, KeyError):
                    continue
            output.append({'key': row['identity_key'], 'row': row, 'source': matches})
        print(name, len(rows), 'verified', flush=True)
    return output


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--csv', type=Path, required=True)
    parser.add_argument('--zip-dir', type=Path, required=True)
    parser.add_argument('--extra-zip', type=Path, action='append', default=[])
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    args.output.write_text(json.dumps(audit(args.csv, args.zip_dir, args.extra_zip), ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
