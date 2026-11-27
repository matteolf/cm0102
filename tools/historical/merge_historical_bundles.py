#!/usr/bin/env python3
"""Build the repository catalogue from a cumulative base and standalone lots."""

import argparse
import hashlib
import json
from pathlib import Path

from build_rosters_1902 import write_catalog
from verify_missing_bundle import catalog


def merge(base, lots, output):
    rows = {}
    inputs = []
    for folder in (base, *lots):
        incoming = catalog(folder)
        duplicates = rows.keys() & incoming.keys()
        if duplicates:
            raise ValueError(f'{folder}: {len(duplicates)} identities already present')
        rows.update(incoming)
        inputs.append({
            'bundle': folder.parent.name,
            'generation': (folder / 'current').read_text().strip(),
            'players': len(incoming),
        })

    bundle = output / 'EarlyFootballImports'
    generation = write_catalog(bundle, rows, b'Gold historical catalogue: verified factory profiles and published lots')
    report = {
        'generation': generation,
        'total_factory_players': len(rows),
        'inputs': inputs,
        'players_sha256': hashlib.sha256((bundle / f'players-{generation}.bin').read_bytes()).hexdigest(),
        'catalog_sha256': hashlib.sha256((bundle / f'catalog-{generation}.dat').read_bytes()).hexdigest(),
    }
    (output / 'manifest.json').write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--base', type=Path, required=True)
    parser.add_argument('--lot', type=Path, action='append', required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    merge(args.base, args.lot, args.output)
