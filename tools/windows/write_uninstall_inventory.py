"""Inventory only installer-owned files; never recursively erase a game folder."""
from pathlib import Path
import argparse
import hashlib
import json


def digest(path):
    value = hashlib.sha256()
    with path.open('rb') as source:
        while block := source.read(1024 * 1024):
            value.update(block)
    return value.hexdigest()


def nsis_path(path):
    return str(path).replace('/', '\\').replace('$', '$$').replace('"', '$\\"')


def inventory(game, output, manifest):
    files = sorted(p for p in game.rglob('*') if p.is_file())
    if not files or not (game / 'cm0102.exe').is_file():
        raise ValueError('Give a complete staged game folder')
    commands = ['; Generated installer-owned files; unlisted saves/ZIPs remain.']
    commands += [f'  Delete "$INSTDIR\\game\\{nsis_path(p.relative_to(game))}"' for p in files
                 if p.relative_to(game).as_posix() != 'HistoricalClubs/clubs.tsv']
    commands += [f'  Delete "$INSTDIR\\game\\{name}"' for name in
                 ('add from downloaded database.lnk', 'Pulisci ZIP.lnk', 'Invia alla repo.lnk')]
    folders = sorted((p for p in game.rglob('*') if p.is_dir()), key=lambda p: len(p.parts), reverse=True)
    commands += [f'  RMDir "$INSTDIR\\game\\{nsis_path(p.relative_to(game))}"' for p in folders]
    commands += ['  RMDir "$INSTDIR\\game"']
    output.write_text('\n'.join(commands) + '\n', encoding='utf-8')
    manifest.write_text(json.dumps({'files': [
        {'path': p.relative_to(game).as_posix(), 'bytes': p.stat().st_size, 'sha256': digest(p)}
        for p in files]}, indent=2) + '\n', encoding='utf-8')
    print(f'{len(files)} owned files; no recursive directory deletion')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('manifest', type=Path)
    args = parser.parse_args()
    inventory(args.game, args.output, args.manifest)
