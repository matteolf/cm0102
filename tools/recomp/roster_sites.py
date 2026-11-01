"""Checked original instructions for the read-only roster join/leave shadows.

These are not patches: they bind the diagnostic wrappers and the memory importer
to the original 3.9.68 instructions inspected for this work.
"""

SITES = {
    0x53BD10: "81ec08020000568bb42410020000",  # frame, club at first cdecl argument
    0x53BD8F: "8bbc2418020000",              # staff at second cdecl argument
    0x53C12F: "8a84241c02000089773988473d",  # write active club (+39) and job (+3d)
    0x53C190: "81ec080200005355568bb42418020000",  # leave frame and club argument
    0x53C271: "8a473d",                      # leave reads active job at +3d
    0x53C539: "895f39",                      # leave clears active club at +39
}


def check(image):
    for address, encoded in SITES.items():
        expected = bytes.fromhex(encoded)
        if image.read(address, len(expected)) != expected:
            raise SystemExit(f"roster_sites.py: unexpected original at {address:#x}")


if __name__ == "__main__":
    import sys
    from pe import Image
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 tools/recomp/roster_sites.py <original cm0102.exe>")
    check(Image(sys.argv[1]))
    print(f"roster sites: {len(SITES)} original instruction sequences match")
