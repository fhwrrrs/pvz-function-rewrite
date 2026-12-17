#!/usr/bin/env python3
"""Check the reviewed source blobs, even when the checkout is SHA-1 instead of SHA-256."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess

parser = argparse.ArgumentParser()
parser.add_argument("--print-fingerprint", action="store_true",
                    help="compute the raw tracked content ID for a locally reviewed baseline")
args = parser.parse_args()
rev = subprocess.check_output(["git", "rev-parse", "--verify", "HEAD"]).decode("ascii").strip()
expected = os.environ.get("EXPECTED_REVISION", rev)
if rev != expected:
    raise SystemExit(f"Unexpected source checkout: got {rev}, expected {expected}")
if subprocess.run(["git", "diff", "--quiet", rev, "--"], check=False).returncode:
    raise SystemExit("Build requires a clean committed checkout.")
rows = subprocess.check_output(["git", "ls-tree", "-rz", "--full-tree", rev]).split(b"\0")
digest = hashlib.sha256()
with subprocess.Popen(["git", "cat-file", "--batch"], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as cat:
    for row in rows:
        if not row:
            continue
        attrs, path = row.split(b"\t", 1)
        if path.startswith((b".github/", b"ci/pvz-dual/")):
            continue
        mode, kind, oid = attrs.split()
        if kind != b"blob":
            raise SystemExit(f"Unsupported non-blob Git tree entry: {path!r}")
        cat.stdin.write(oid + b"\n")
        cat.stdin.flush()
        header = cat.stdout.readline().split()
        if len(header) != 3 or header[:2] != [oid, b"blob"]:
            raise SystemExit(f"Cannot read tracked blob {path!r}")
        size = int(header[2])
        data = cat.stdout.read(size)
        if len(data) != size or cat.stdout.read(1) != b"\n":
            raise SystemExit(f"Unexpected end of tracked blob {path!r}")
        digest.update(mode + b"\t" + path + b"\0" + hashlib.sha256(data).digest())
    cat.stdin.close()
    if cat.wait() != 0:
        raise SystemExit("Cannot read tracked Git blobs.")
fingerprint = digest.hexdigest()
if args.print_fingerprint:
    print(fingerprint)
else:
    reviewed = Path(__file__).with_name("upstream-tree.sha256").read_text(encoding="ascii").strip()
    if fingerprint != reviewed:
        raise SystemExit("Tracked source differs from the reviewed upstream content. Review and rebase first.")
    print(f"Verified source {rev}; reviewed content SHA-256 {fingerprint}")
