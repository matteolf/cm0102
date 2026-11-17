"""Rebuild repository-sized uploaded parts before NSIS embeds player data."""
import argparse
import hashlib
import json
import re
import shutil
import tempfile
import zipfile
from pathlib import Path

ALLOWED = re.compile(r"(?:PlayerImports/(?:current|catalog-[0-9a-f]{16}\.dat|players-[0-9a-f]{16}\.bin|new-players\.bin|base-updates\.bin)|PreparedDatabases/names-v1-[A-Za-z0-9_-]+\.bin)")


def assemble(source, destination):
    manifest = json.loads((source / "manifest.json").read_text(encoding="utf-8-sig"))
    generation = manifest.get("generation", "")
    if manifest.get("version") not in (1, 2) or not re.fullmatch(r"[0-9a-f]{16}", generation):
        raise ValueError("Manifest/generazione non validi")
    parts = manifest.get("parts")
    if not isinstance(parts, list) or not 1 <= len(parts) <= 1024:
        raise ValueError("Elenco parti non valido")
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="player-data-", dir=destination.parent) as tmp:
        work = Path(tmp)
        archive = work / "players-data.zip"
        digest = hashlib.sha256()
        total = 0
        with archive.open("wb") as out:
            for index, part in enumerate(parts, 1):
                expected = f"players-data.zip.part-{index:04}"
                if part.get("name") != expected or type(part.get("bytes")) is not int or not 0 < part["bytes"] <= 20 * 1024**2:
                    raise ValueError("Nome/dimensione parte non validi")
                path = source / expected
                if path.stat().st_size != part["bytes"]:
                    raise ValueError(f"Parte incompleta: {expected}")
                total += part["bytes"]
                if total > 2 * 1024**3:
                    raise ValueError("Pacchetto eccessivo: compattare prima dell'esportazione")
                with path.open("rb") as inp:
                    while block := inp.read(1024**2):
                        digest.update(block)
                        out.write(block)
        if digest.hexdigest() != manifest.get("sha256"):
            raise ValueError("SHA-256 non valido: ricaricare tutte le parti")
        payload = work / "payload"
        seen = set()
        with zipfile.ZipFile(archive) as z:
            if sum(item.file_size for item in z.infolist()) > 8 * 1024**3:
                raise ValueError("Contenuto eccessivo")
            for item in z.infolist():
                name = item.filename.replace("\\", "/")
                if item.is_dir() and name.rstrip("/") in ("PlayerImports", "PreparedDatabases"):
                    continue
                if not ALLOWED.fullmatch(name) or name in seen:
                    raise ValueError(f"File inatteso o duplicato: {name}")
                seen.add(name)
                target = payload / name
                target.parent.mkdir(parents=True, exist_ok=True)
                with z.open(item) as inp, target.open("wb") as out:
                    shutil.copyfileobj(inp, out)
        required = {"PlayerImports/current", f"PlayerImports/catalog-{generation}.dat", f"PlayerImports/players-{generation}.bin", "PlayerImports/new-players.bin", "PlayerImports/base-updates.bin"}
        if manifest["version"] == 2:
            required -= {"PlayerImports/new-players.bin", "PlayerImports/base-updates.bin"}
        if not required <= seen or (payload / "PlayerImports/current").read_text(encoding="ascii").strip() != generation:
            raise ValueError("Generazione incompleta o current incoerente")
        other_generations = {n for n in seen if n.startswith(("PlayerImports/catalog-", "PlayerImports/players-"))} - required
        if other_generations:
            raise ValueError("Caricare solo la generazione corrente")
        # Validate everything before publishing any file; the selector goes last.
        for name in sorted(seen - {"PlayerImports/current"}) + ["PlayerImports/current"]:
            target = destination / name
            target.parent.mkdir(parents=True, exist_ok=True)
            temporary = target.with_name(target.name + ".upload-tmp")
            shutil.copyfile(payload / name, temporary)
            temporary.replace(target)
        if manifest["version"] == 2:
            for obsolete in ("new-players.bin", "base-updates.bin"):
                (destination / "PlayerImports" / obsolete).unlink(missing_ok=True)
        for path in (destination / "PlayerImports").iterdir():
            if re.fullmatch(r"(?:catalog-[0-9a-f]{16}\.dat|players-[0-9a-f]{16}\.bin)", path.name) and f"PlayerImports/{path.name}" not in required:
                path.unlink()
    print(f"Dati pronti per il setup: {generation} -> {destination}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--destination", type=Path, required=True)
    args = parser.parse_args()
    assemble(args.source, args.destination)
