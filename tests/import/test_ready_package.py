"""Uploaded repository parts must be complete before any payload is published."""
import hashlib
import importlib.util
import io
import json
import tempfile
import zipfile
from pathlib import Path

root = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("ready", root / "tools/players/assemble_ready.py")
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)

with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "upload"
    destination = Path(tmp) / "ready"
    source.mkdir()
    token = "0123456789abcdef"
    files = {"PlayerImports/current": token + "\n", f"PlayerImports/catalog-{token}.dat": "catalog", f"PlayerImports/players-{token}.bin": "players", "PlayerImports/new-players.bin": "new", "PlayerImports/base-updates.bin": "updates", "PreparedDatabases/names-v1-example.bin": "names"}

    def publish(contents, version=1):
        data = io.BytesIO()
        with zipfile.ZipFile(data, "w", zipfile.ZIP_DEFLATED) as z:
            for name, content in contents.items():
                z.writestr(name, content)
        raw = data.getvalue()
        chunks = [raw[:len(raw)//2], raw[len(raw)//2:]]
        parts = []
        for index, chunk in enumerate(chunks, 1):
            name = f"players-data.zip.part-{index:04}"
            (source / name).write_bytes(chunk)
            parts.append({"name": name, "bytes": len(chunk)})
        (source / "manifest.json").write_text(json.dumps({"version": version, "generation": token, "sha256": hashlib.sha256(raw).hexdigest(), "parts": parts}))

    def snapshot():
        return {str(p.relative_to(destination)): p.read_bytes() for p in destination.rglob("*") if p.is_file()}

    publish(files)
    module.assemble(source, destination)
    before = snapshot()
    assert before == {name: value.encode() for name, value in files.items()}
    (source / "players-data.zip.part-0002").write_bytes(b"broken")
    try:
        module.assemble(source, destination)
        raise AssertionError("corrupt parts accepted")
    except ValueError:
        pass
    assert snapshot() == before
    publish(files)
    part = source / "players-data.zip.part-0001"
    corrupted = bytearray(part.read_bytes()); corrupted[-1] ^= 1; part.write_bytes(corrupted)
    try:
        module.assemble(source, destination)
        raise AssertionError("SHA mismatch accepted")
    except ValueError:
        pass
    assert snapshot() == before
    for invalid in ({**files, "../outside.sav": "bad"}, {**files, "PlayerImports/current": "fedcba9876543210"}, {k: v for k, v in files.items() if not k.endswith("base-updates.bin")}):
        publish(invalid)
        try:
            module.assemble(source, destination)
            raise AssertionError("invalid payload accepted")
        except ValueError:
            pass
        assert snapshot() == before
    minimal={k:v for k,v in files.items() if k in {"PlayerImports/current",f"PlayerImports/catalog-{token}.dat",f"PlayerImports/players-{token}.bin"}}
    publish(minimal,version=2);module.assemble(source,destination)
    assert all((destination/k).read_bytes()==v.encode() for k,v in minimal.items())
    assert not (destination/"PlayerImports/new-players.bin").exists()
    assert not (destination/"PlayerImports/base-updates.bin").exists()
print("PASS split package round-trip; corrupt, unsafe, mismatched and missing files rejected without changing published data")
