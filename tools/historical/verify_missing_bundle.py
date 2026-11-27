#!/usr/bin/env python3
"""Check shipped-format integrity, preserved rows and researched identities."""
import argparse
import datetime as dt
import hashlib
import json
import struct
import zlib
from pathlib import Path


def catalog(folder):
    generation = (folder / 'current').read_text().strip()
    cat = (folder / f'catalog-{generation}.dat').read_bytes()
    pack = (folder / f'players-{generation}.bin').read_bytes()
    assert cat[:8] == b'GLDIMP01' and pack[:8] == b'BOSINPK1'
    version, count, ns, size, crc, _ = struct.unpack_from('<6I', cat, 8)
    assert (version, size) == (3, 448) and ns == 1
    assert zlib.crc32(cat[32:]) == crc
    assert struct.unpack_from('<4I', pack, 8) == (1, count, 432, zlib.crc32(pack[24:]))
    assert len(pack) == 24 + count * 432
    rows = [cat[32+ns*32+i*448:32+ns*32+(i+1)*448] for i in range(count)]
    assert all(len(row) == 448 for row in rows)
    assert b''.join(row[:432] for row in rows) == pack[24:]
    ids = [row[:32] for row in rows]
    assert ids == sorted(set(ids))
    assert hashlib.sha256(pack).hexdigest().startswith(generation)
    return {row[:32].hex(): row for row in rows}


def verify(output, previous, new_only=False):
    old = catalog(previous)
    current = catalog(output / 'EarlyFootballImports')
    people = json.loads((output / 'players.json').read_text())
    preserved = 0 if new_only else len(old)
    assert len(current) == preserved + len(people)
    if new_only:
        assert not (current.keys() & old.keys()), 'Standalone lot redistributes a baseline profile'
    else:
        assert all(current.get(key) == value for key, value in old.items()), 'Shipped baseline changed'
    for person in people:
        row = current[person['identity']]
        born = dt.date.fromisoformat(person['birth_date'])
        assert struct.unpack_from('<HH', row, 188) == (born.year, (born-dt.date(born.year, 1, 1)).days)
        assert struct.unpack_from('<hh', row, 357) == (person['ca'], person['pa'])
        assert 1 <= person['ca'] <= person['pa'] <= 200
        assert all(1 <= value <= 20 for value in row[379:421])
        end = struct.unpack_from('<H', row, 430)[0]
        assert end == (person.get('playing_end_year') or (0x8000 | person['last_evidenced_playing_year']))
        assert person['sources'] and person['identity'] not in old
    assert (output / 'Giocatori-aggiunti.csv').read_bytes().startswith(b'\xef\xbb\xbf')
    result = {'added': len(people), 'preserved_byte_identical': preserved, 'total': len(current),
              'checks': ['pack/catalog CRC and correspondence', 'unique sorted IDs', 'DOB', 'signed CA/PA', 'attribute ranges', 'career boundary', 'sources', 'Excel UTF-8 BOM']}
    (output / 'verification.json').write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('output', type=Path)
    p.add_argument('previous', type=Path)
    p.add_argument('--new-only', action='store_true')
    args = p.parse_args()
    verify(args.output, args.previous, args.new_only)
