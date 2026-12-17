"""Export an exact release commit with an explicit inventory. Python stdlib only."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import zipfile


def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ref", required=True, help="Final release tag or full commit")
    parser.add_argument("--output", type=Path, required=True, help="Directory outside the source tree")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    output = args.output.resolve()
    if output.is_relative_to(root):
        parser.error("Source archives must be outside the source tree")
    commit = git(root, "rev-parse", args.ref + "^{commit}").decode().strip()
    files = {}
    for record in git(root, "ls-tree", "-rz", "--full-tree", commit).split(b"\0"):
        if not record:
            continue
        meta, name = record.split(b"\t", 1)
        mode, kind, oid = meta.split()
        if mode not in (b"100644", b"100755") or kind != b"blob":
            raise ValueError("Submodules/symlinks require explicit source packaging support")
        data = git(root, "cat-file", "blob", oid.decode())
        if data.startswith(b"version https://git-lfs.github.com/spec/v1"):
            raise ValueError("Unresolved LFS source input")
        files[name.decode("utf-8")] = data
    inventory = json.loads(files["packaging/source-files.json"])
    if set(inventory) != set(files) or len(inventory) != len(set(inventory)):
        raise ValueError("Declared source inventory differs from release commit")
    # Read raw blobs, so export-ignore/working-tree attributes cannot omit inputs.
    version = re.search(rb"project\(CharacterRotation VERSION ([0-9.]+)", files["CMakeLists.txt"])[1].decode()
    prefix = f"character-rotation-{version}-source/"
    output.mkdir(parents=True, exist_ok=True)
    archive = output / f"character-rotation-{version}-source.zip"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for name in sorted(files):
            info = zipfile.ZipInfo(prefix + name, (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            z.writestr(info, files[name])
    with zipfile.ZipFile(archive) as z:
        assert len(z.namelist()) == len(files)
        assert all(z.read(prefix + name) == data for name, data in files.items())
    print(json.dumps({"commit": commit, "version": version, "files": len(files), "archive": archive.name}))


if __name__ == "__main__":
    main()
