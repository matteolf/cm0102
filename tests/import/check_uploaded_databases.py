#!/usr/bin/env python3
"""Optional integration check against the three user-provided ZIPs.

Usage: python3 tests/import/check_uploaded_databases.py <3.9.60.zip> <3.9.68.zip> <October-2026.zip>
No database content is committed to the repository.
"""
import hashlib
import importlib.util
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile
import zlib

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('catalog', ROOT / 'tools/intake/catalog.py')
catalog = importlib.util.module_from_spec(spec)
spec.loader.exec_module(catalog)

def pack_rows(path):
    data = Path(path).read_bytes()
    magic, version, count, size, crc = struct.unpack_from('<8s4I', data)
    assert (magic, version, size) == (b'BOSINPK1', 1, 432)
    assert len(data) == 24 + count * size and zlib.crc32(data[24:]) == crc
    rows = [data[i:i + size] for i in range(24, len(data), size)]
    assert [r[:32] for r in rows] == sorted(set(r[:32] for r in rows))
    return rows

def main(paths):
    assert len(paths) == 3
    metadata = catalog.metadata()
    for path, name, size in zip(paths, ('3.9.60', '3.9.68', 'October 2026'), (157, 157, 110)):
        _, db = next(catalog.zip_databases(path))
        key = tuple(hashlib.sha256(db.files[n]).hexdigest() for n in ('club.dat', 'staff.dat'))
        assert metadata[key]['name'] == name and db.entries[6][2] == size
    with tempfile.TemporaryDirectory(prefix='gold-uploaded-zips-') as temp:
        work = Path(temp)
        binary = work / 'import_driver'
        subprocess.run([os.environ.get('CC', 'cc'), '-std=gnu11', '-O2',
                        '-I' + str(ROOT / 'src/recomp_rt'), '-I' + str(ROOT / 'src/recomp_rt/win'),
                        *[str(ROOT / p) for p in ('tests/import/import_driver.c',
                          'src/recomp_rt/win/player_import.c', 'src/recomp_rt/win/seasons_zip.c',
                          'src/recomp_rt/win/seasons_table.c', 'src/recomp_rt/win/season_dates_table.c',
                          'src/recomp_rt/host/posix.c')], '-o', str(binary)], check=True)
        def invoke(folder, archives, ok=True):
            result = subprocess.run([str(binary), *map(str, archives)], text=True, capture_output=True,
                                    env={**os.environ, 'RECOMP_PLAYER_IMPORT_DIR': str(work / folder)})
            assert (result.returncode == 0) == ok, (result.stdout, result.stderr)
            return result
        for i, path in enumerate(paths):
            result = invoke(str(i), [path])
            assert 'recognized' in result.stderr
            pack = result.stdout.splitlines()[-1]
            rows = pack_rows(pack)
            assert 50000 < len(rows) < 150000
            duplicate = invoke(str(i), [path])
            assert '0 ZIP aggiunti, 1 gia presenti' in duplicate.stdout
            assert duplicate.stdout.splitlines()[-1] == pack
            if i == 2:
                names = {(r[32:84].split(b'\0')[0], r[84:136].split(b'\0')[0]): r for r in rows}
                camarda = names[b'Francesco', b'Camarda']
                assert struct.unpack_from('<H', camarda, 188)[0] == 2008
                assert camarda[196:248].split(b'\0')[0] == b'AC Milan'
                assert struct.unpack_from('<H', names[b'Lionel', b'Messi'], 188)[0] == 1987
                assert struct.unpack_from('<H', names[b'Cristiano', b'Ronaldo'], 188)[0] == 1985
                # Filename is never a date/signature authority.
                renamed = work / 'July 1901.zip'
                shutil.copyfile(path, renamed)
                assert invoke(str(i), [renamed]).stdout.splitlines()[-1] == pack
        result = invoke('combined', paths)
        pack = result.stdout.splitlines()[-1]
        pack_rows(pack)
        assert '0 ZIP aggiunti, 3 gia presenti' in invoke('combined', list(reversed(paths))).stdout
        # Structurally valid but unknown content must not inherit a shift from its filename.
        _, db = next(catalog.zip_databases(paths[2]))
        files = dict(db.files)
        changed = bytearray(files['club.dat']); changed[4] ^= 1; files['club.dat'] = changed
        unknown = work / 'October 2026.zip'
        with zipfile.ZipFile(unknown, 'w', zipfile.ZIP_DEFLATED) as archive:
            for name, data in files.items(): archive.writestr('Data/' + name, data)
        rejected = invoke('combined', [unknown], ok=False)
        assert 'versione non ancora censita' in rejected.stdout
        assert invoke('combined', paths).stdout.splitlines()[-1] == pack
    print('PASS: three real ZIPs, legacy/modern tables, birth years, first club, CRC, deduplication and rollback')

if __name__ == '__main__':
    main([Path(p) for p in sys.argv[1:]])
