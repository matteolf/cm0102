"""Exercise complete file preparation, repeat no-op and rollback on IO failure."""
import argparse
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile


def fixture(p):
    sizes = {0:581, 1:581, 4:290, 6:110, 9:68, 10:70, 13:60, 14:60, 17:17, 19:26, 20:26, 22:52}
    files = {0:'club.dat', 1:'nat_club.dat', 4:'nation.dat', 6:'staff.dat', 9:'non_player.dat', 10:'player.dat', 13:'first_names.dat', 14:'second_names.dat', 17:'staff_history.dat', 19:'club_history.dat', 20:'nation_history.dat', 22:'preferences.dat'}
    counts = {0:7, 1:2, 4:2, 6:70, 9:0, 10:70, 13:70, 14:70, 17:1, 19:1, 20:1, 22:1}
    index = bytearray(8)
    raw = {}
    for t in sizes:
        raw[t] = bytearray(sizes[t]*counts[t])
        entry = bytearray(67)
        entry[:len(files[t])] = files[t].encode()
        struct.pack_into('<IIII', entry, 51, t, counts[t], 0, 2)
        index += entry
    raw[4][4:13] = b'Argentina'
    raw[4][294:299] = b'Italy'
    for i, name in enumerate(['River Plate', 'River (R)', 'River Plate II', 'F.C. Internazionale Milan', 'Inter (R) Two', 'Inter (R3)', 'Inter B']):
        club, off = raw[0], i*581
        struct.pack_into('<I', club, off, i)
        club[off+4:off+4+len(name)] = name.encode()
        struct.pack_into('<I', club, off+83, int(i >= 3))
        for k in (179, 183, 187):
            struct.pack_into('<I', club, off+k, 7)
    for i in range(2):
        struct.pack_into('<I', raw[1], i*581, 7+i)
    for i in range(70):
        off, staff = i*110, raw[6]
        struct.pack_into('<III', staff, off, i, i, i)
        reserve = 1 + i % 2 if i < 65 else 4
        struct.pack_into('<I', staff, off+57, reserve)
        staff[off+95] = 2
        struct.pack_into('<I', staff, off+97, i)
        struct.pack_into('<H', staff, off+18, 2007)
        for t, name in [(13, 'First'), (14, 'Last')]:
            value = (name+str(i)).encode()
            raw[t][i*60:i*60+len(value)] = value
    struct.pack_into('<I', raw[17], 10, 4)
    struct.pack_into('<I', raw[22], 4, 2)
    for t in (19,20):
        for off in (10,14,18,22):
            struct.pack_into('<I', raw[t], off, 4)
    (p/'index.dat').write_bytes(index)
    for t, b in raw.items():
        (p/files[t]).write_bytes(b)


def tables(p):
    return {f.name: hashlib.sha256(f.read_bytes()).digest() for f in p.glob('*.dat')}


def main():
    ap=argparse.ArgumentParser();ap.add_argument('exe',type=Path);args=ap.parse_args()
    with tempfile.TemporaryDirectory(prefix='gold-subteams-') as name:
        p=Path(name);fixture(p)
        subprocess.run([str(args.exe.resolve()),str(p)],check=True)
        before=tables(p)
        subprocess.run([str(args.exe.resolve()),str(p)],check=True)
        assert tables(p)==before
        index=(p/'index.dat').read_bytes()
        counts={struct.unpack_from('<I',index,i+51)[0]:struct.unpack_from('<I',index,i+55)[0] for i in range(8,len(index),67)}
        assert counts[0]==3 and counts[6]==70
        staff=(p/'staff.dat').read_bytes()
        for i in range(70):
            assert struct.unpack_from('<I',staff,i*110+57)[0]==(0 if i<65 else 1)
        assert struct.unpack_from('<I',(p/'nat_club.dat').read_bytes())[0]==3
        assert struct.unpack_from('<I',(p/'staff_history.dat').read_bytes(),10)[0]==1
        fixture(p)
        (p/'gold-subteams-players.tsv').unlink()
        (p/'gold-subteams-players.tsv').mkdir()
        before=tables(p)
        result=subprocess.run([str(args.exe.resolve()),str(p)],stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        assert result.returncode!=0 and tables(p)==before
    print('PASS physical removal, 65-player parent, assignments, history/national IDs, idempotence and rollback')

if __name__=='__main__':
    main()
