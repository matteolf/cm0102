"""Split a verified complete installer into ordinary-Git sized offline pieces."""
import argparse
import hashlib
import json
from pathlib import Path


def package(setup, output, include, part_bytes=20*1024**2, version="2.0.0", prefix="Gold-Edition-2.0"):
    output.mkdir(parents=True, exist_ok=True)
    data = output / "installer-data"
    data.mkdir(exist_ok=True)
    parts = []
    digest = hashlib.sha256()
    with setup.open("rb") as source:
        while block := source.read(part_bytes):
            digest.update(block)
            name = f"{prefix}.{len(parts)+1:03}"
            (data / name).write_bytes(block)
            parts.append({"name": name, "bytes": len(block), "sha256": hashlib.sha256(block).hexdigest()})
    if not parts:
        raise ValueError("Installer empty")
    manifest = {"version": version, "file": setup.name, "bytes": setup.stat().st_size, "sha256": digest.hexdigest(), "parts": parts}
    (output / "installer-manifest.json").write_text(json.dumps(manifest, indent=2)+"\n")
    include.write_text(f'!define GOLD_PART_COUNT {len(parts)}\n!define GOLD_SETUP_SHA "{digest.hexdigest()}"\n!define GOLD_COPY_SOURCE "'+"+".join(p["name"] for p in parts)+'"\n')
    # Verify the exact bytes that the Windows launcher will concatenate.
    rebuilt = hashlib.sha256()
    for part in parts:
        with (data / part["name"]).open("rb") as source:
            while block := source.read(1024**2):
                rebuilt.update(block)
    if rebuilt.hexdigest() != digest.hexdigest():
        raise ValueError("Reconstructed installer hash differs")
    print(f"Verified offline package: {len(parts)} parts, {manifest['bytes']} bytes, SHA256 {digest.hexdigest()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("setup", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("include", type=Path)
    parser.add_argument("--version", default="2.0.0")
    parser.add_argument("--prefix", default="Gold-Edition-2.0")
    args = parser.parse_args()
    package(args.setup, args.output, args.include, version=args.version, prefix=args.prefix)
