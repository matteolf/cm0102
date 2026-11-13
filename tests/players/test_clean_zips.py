"""Integrity tests for the offline ZIP cleaner; pass its native test driver."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zipfile

TABLES = ('index.dat', 'staff.dat', 'club.dat', 'nation.dat',
          'first_names.dat', 'second_names.dat', 'common_names.dat', 'staff_history.dat')
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    for method in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
        folder = root / str(method)
        folder.mkdir()
        source = folder / 'season.zip'
        expected = {}
        with zipfile.ZipFile(source, 'w', compression=method) as z:
            for group in ('2001/Data', '2002/Data', 'Stagione-é/Data'):
                for table in TABLES:
                    data = (group + table).encode() * 40
                    expected[group + '/' + table] = data
                    z.writestr(group + '/' + table, data)
            z.writestr('unneeded.exe', b'unused' * 1000)
            z.writestr('Pictures/portrait.bmp', b'picture' * 1000)
        original = source.read_bytes()
        subprocess.run([sys.argv[1], str(folder)], check=True)
        target = folder / 'ZIP-alleggeriti' / source.name
        with zipfile.ZipFile(target) as z:
            actual = {n: z.read(n) for n in z.namelist()}
            assert actual == expected
            assert z.testzip() is None
        assert source.read_bytes() == original
        valid_target = target.read_bytes()
        # Bad CRC: the previous good copy must survive a failed clean.
        damaged = bytearray(original)
        at = damaged.index(b'PK\x01\x02')
        struct.pack_into('<I', damaged, at + 16, 123)
        source.write_bytes(damaged)
        assert subprocess.run([sys.argv[1], str(folder)]).returncode != 0
        assert target.read_bytes() == valid_target
        assert source.read_bytes() == damaged
        assert not list(target.parent.glob('*.tmp'))
        assert not list(target.parent.glob('*.verify'))
    folder = root / 'incomplete'
    folder.mkdir()
    with zipfile.ZipFile(folder / 'bad.zip', 'w') as z:
        z.writestr('Data/index.dat', b'missing tables')
    assert subprocess.run([sys.argv[1], str(folder)]).returncode != 0
    assert not list((folder / 'ZIP-alleggeriti').glob('*.zip'))
    folder = root / 'unsafe'
    folder.mkdir()
    with zipfile.ZipFile(folder / 'bad.zip', 'w') as z:
        for table in TABLES:
            z.writestr('../Data/' + table, b'unsafe')
    assert subprocess.run([sys.argv[1], str(folder)]).returncode != 0
    assert not list((folder / 'ZIP-alleggeriti').glob('*.zip'))
print('PASS: stored/deflated, multiple databases, CRC failure, atomic replacement, missing tables')
