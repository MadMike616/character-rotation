"""Check release archives and write provenance/checksums. Python stdlib only.

Run only after clean-export build and external binary verification; see BUILD.md.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import zipfile


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--source-zip", type=Path, required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--verification", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[1]
    build, output = args.build.resolve(), args.output.resolve()
    if output.is_relative_to(source) or build.is_relative_to(source):
        parser.error("Build and release output must be outside source")
    if not re.fullmatch(r"[0-9a-f]{40}", args.commit):
        parser.error("Supply the full final release commit")
    provenance = json.loads((build / "build-provenance.json").read_text())
    version = provenance["version"]
    assert provenance["target"] == {"os": "windows", "arch": "x64", "configuration": "Release"}
    source_zip = args.source_zip.resolve()
    assert source_zip.name == f"character-rotation-{version}-source.zip"
    files = json.loads((source / "packaging/source-files.json").read_text())
    prefix = f"character-rotation-{version}-source/"
    with zipfile.ZipFile(source_zip) as z:
        assert set(z.namelist()) == {prefix + f for f in files}
        assert all(z.read(prefix + f) == (source / f).read_bytes() for f in files)
    dll = build / "d2rl-character-rotation.dll"
    runtime = build / f"character-rotation-{version}-windows-x64.zip"
    docs = json.loads((source / "packaging/runtime-files.json").read_text())
    expected = {"d2rloader/plugins/" + dll.name: dll}
    expected.update({"d2rloader/plugins/character-rotation/" + name: source / name for name in docs})
    with zipfile.ZipFile(runtime) as z:
        names = [name for name in z.namelist() if not name.endswith("/")]
        assert len(names) == len(expected) and set(names) == set(expected)
        assert all(z.read(name) == path.read_bytes() for name, path in expected.items())
    verification = json.loads(args.verification.read_text())
    for field in ("clean_source_build", "public_tests", "binary_metadata", "runtime_inventory"):
        assert verification[field]["status"] == "passed", field
    # Verification evidence is public text, never raw build logs or local paths.
    assert not re.search(r"[A-Za-z]:[\\/]|/Users/|/home/", json.dumps(verification))
    output.mkdir(parents=True, exist_ok=True)
    payloads = []
    for artifact in (dll, runtime, source_zip):
        destination = output / artifact.name
        if artifact != destination:
            shutil.copyfile(artifact, destination)
        payloads.append({"filename": destination.name, "bytes": destination.stat().st_size, "sha256": sha(destination)})
    manifest = {
        "schema_version": 1,
        "plugin_id": "character-rotation",
        "version": version,
        "source": {"repository": "https://github.com/MadMike616/character-rotation", "tag": "v" + version, "commit": args.commit},
        "target": provenance["target"],
        "sdk": provenance["sdk"],
        "toolchain": {**provenance["toolchain"], "release_python": __import__("platform").python_version()},
        "dependencies": [{"name": "D2RLoader/PluginSDK", "repository": "https://github.com/D2RLoader/PluginSDK.git", "revision": provenance["sdk"]["revision"], "restore": "CMake FetchContent (Git)", "license": "MIT"}],
        "artifacts": payloads,
        "verification": verification,
        "checksum_index": {"filename": "SHA256SUMS.txt", "scope": "Every other published asset, including this manifest. The index is not self-hashed to avoid a hash cycle."}
    }
    manifest_path = output / "release-manifest.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8", newline="\n")
    assets = [output / a["filename"] for a in payloads] + [manifest_path]
    sums = output / "SHA256SUMS.txt"
    sums.write_text("".join(f"{sha(p)}  {p.name}\n" for p in assets), encoding="utf-8", newline="\n")
    for line in sums.read_text().splitlines():
        digest, name = line.split("  ", 1)
        assert sha(output / name) == digest
    print(json.dumps({"version": version, "assets": [p.name for p in assets] + [sums.name]}))


if __name__ == "__main__":
    main()
