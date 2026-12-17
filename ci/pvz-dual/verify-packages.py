#!/usr/bin/env python3
"""Verify executable-only packages against the current Git checkout; never extract or run them."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import stat
import struct
import subprocess
import tarfile
import zipfile

WINDOWS = {"LawnProject.exe", "README-WINDOWS.txt", "LICENSE.txt", "MTRand-NOTICE.txt", "BUILDINFO.txt"}
LINUX = {"pvz-linux", "run.sh", "README.zh-CN.md", "LICENSE.txt", "MTRand-NOTICE.txt",
         "BUILDINFO.txt", "SHA256SUMS"}
LINUX_ROOT = "pvz-linux-x86_64"
MIB = 1024 * 1024


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check_entry(found, allowed, name, size, executable):
    require(name in allowed and name not in found, f"Unexpected or duplicate archive entry: {name!r}")
    require(0 < size <= (64 if name == executable else 1) * MIB, f"Invalid member size: {name!r}")


def read_windows(path):
    found = {}
    with zipfile.ZipFile(path) as archive:
        for member in archive.infolist():
            name = member.filename
            check_entry(found, WINDOWS, name, member.file_size, "LawnProject.exe")
            mode = stat.S_IFMT(member.external_attr >> 16)
            require(mode in (0, stat.S_IFREG) and not member.is_dir(), f"Not a regular ZIP entry: {name!r}")
            found[name] = archive.read(member)
    require(found.keys() == WINDOWS, f"Missing Windows entries: {sorted(WINDOWS - found.keys())}")
    return found


def read_linux(path):
    found = {}
    root_seen = False
    with tarfile.open(path, "r:gz") as archive:
        for member in archive:
            if member.name == LINUX_ROOT and member.isdir() and not root_seen:
                root_seen = True
                continue
            require(member.name.startswith(LINUX_ROOT + "/") and member.isfile() and not member.issparse(),
                    f"Not a regular package entry: {member.name!r}")
            name = member.name[len(LINUX_ROOT) + 1:]
            check_entry(found, LINUX, name, member.size, "pvz-linux")
            if name in ("pvz-linux", "run.sh"):
                require(member.mode & 0o111, f"Not executable: {name}")
            with archive.extractfile(member) as stream:
                found[name] = stream.read()
    require(root_seen and found.keys() == LINUX,
            f"Missing Linux package directory or entries: {sorted(LINUX - found.keys())}")
    return found


def digest(data):
    return hashlib.sha256(data).hexdigest()


def buildinfo(data):
    values = {}
    for line in data.decode("utf-8-sig").splitlines():
        key, equals, value = line.partition("=")
        require(key and equals and value and key not in values, f"Invalid BUILDINFO line: {line!r}")
        values[key] = value
    return values


def git(*args):
    return subprocess.check_output(["git", *args])


def pe_imports(data, pe):
    """Read PE32 import module names by RVA; never load an executable."""
    count, = struct.unpack_from("<H", data, pe + 6)
    optsize, = struct.unpack_from("<H", data, pe + 20)
    opt = pe + 24
    sections = opt + optsize
    require(optsize >= 112 and count <= 96 and sections + 40 * count <= len(data), "Malformed PE32 tables")
    ndirs, = struct.unpack_from("<I", data, opt + 92)
    require(ndirs >= 2, "PE32 has no import directory")
    import_rva, import_size = struct.unpack_from("<II", data, opt + 104)

    def file_offset(rva, remaining):
        for i in range(count):
            start = sections + 40 * i
            _, vma, rawsize, raw = struct.unpack_from("<IIII", data, start + 8)
            distance = rva - vma
            if 0 <= distance and distance + remaining <= rawsize and raw + distance + remaining <= len(data):
                return raw + distance
        raise ValueError("Malformed PE32 import RVA")

    require(import_rva and 20 <= import_size <= 20_000, "PE32 import directory is malformed")
    offset = file_offset(import_rva, import_size)
    names = []
    for entry in range(0, import_size - 19, 20):
        fields = struct.unpack_from("<IIIII", data, offset + entry)
        if fields == (0, 0, 0, 0, 0):
            require(bool(names), "PE32 import directory is empty")
            return sorted(names)
        name_start = file_offset(fields[3], 1)
        name_end = data.find(b"\0", name_start, min(name_start + 256, len(data)))
        require(name_end > name_start, "Malformed PE32 DLL name")
        names.append(data[name_start:name_end].decode("ascii"))
    raise ValueError("PE32 import directory lacks a terminator")


def verify(path, platform, expected, archive_sha256):
    revision = expected["source_commit"]
    extension = "zip" if platform == "windows-x86" else "tar.gz"
    require(path.name == f"pvz-{platform}-{revision}.{extension}", f"Wrong archive filename: {path.name!r}")
    require(0 < path.stat().st_size <= 64 * MIB, f"{platform}: invalid archive size")
    actual_hash = digest(path.read_bytes())
    if archive_sha256:
        require(actual_hash == archive_sha256.lower(), f"{platform}: archive SHA-256 mismatch")
    files = read_windows(path) if platform == "windows-x86" else read_linux(path)
    info = buildinfo(files["BUILDINFO.txt"])
    for key, value in {**expected, "platform": platform}.items():
        require(info.get(key) == value, f"{platform}: BUILDINFO {key} does not match expected provenance")
    if platform == "windows-x86":
        exe = files["LawnProject.exe"]
        require(len(exe) >= 64 and exe[:2] == b"MZ", "Windows program lacks an MZ header")
        offset, = struct.unpack_from("<I", exe, 0x3C)
        require(64 <= offset <= len(exe) - 26 and exe[offset:offset + 6] == b"PE\0\0\x4c\x01",
                "Windows program is not an x86 PE")
        flags, magic = struct.unpack_from("<HH", exe, offset + 22)
        require(flags & 0x0002 and not (flags & 0x2000) and magic == 0x010B,
                "Windows program is not a PE32 executable")
        require(info.get("build") == "msbuild PlantsVsZombies.sln /p:Configuration=Release /p:Platform=x86"
                and (info.get("configuration"), info.get("optimization"), info.get("runtime_library"))
                == ("Release", "/O2", "/MT"), "Windows archive must contain the optimized Release application")
        imports = pe_imports(exe, offset)
        reject = re.compile(r"(?i)^(?:ucrtbased|msvcr\d+d|msvcp\d+d|vcruntime\w*d)\.dll$")
        require(not any(reject.fullmatch(name) for name in imports), "Unexpected debug CRT import")
        print(f"Windows PE imports: {', '.join(imports)}")
        require(info.get("executable_sha256") == digest(exe), "Windows program SHA-256 mismatch")
    else:
        exe = files["pvz-linux"]
        require(len(exe) >= 64 and exe[:7] == b"\x7fELF\x02\x01\x01"
                and struct.unpack_from("<HH", exe, 16) in ((2, 62), (3, 62)),
                "Linux program is not a little-endian x86-64 ELF executable")
        require(info.get("linux_patch_sha256") == digest(git("show", "HEAD:ci/pvz-dual/linux/pvz-linux.patch")),
                "Linux patch hash does not match the checked-out tree")
        require(files["SHA256SUMS"] == f"{digest(exe)}  pvz-linux\n".encode("ascii"),
                "Linux program SHA-256 mismatch")
    print(f"OK {platform}: {len(files)} approved files; archive SHA-256 {actual_hash}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--windows", type=Path, help="Windows ZIP")
    parser.add_argument("--linux", type=Path, help="Linux tar.gz")
    parser.add_argument("--windows-sha256", help="Expected Windows archive digest from GitHub Actions")
    parser.add_argument("--linux-sha256", help="Expected Linux archive digest from GitHub Actions")
    args = parser.parse_args()
    if not args.windows and not args.linux:
        parser.error("specify --windows and/or --linux; use both before publishing")
    paths = {key: getattr(args, key).resolve() for key in ("windows", "linux") if getattr(args, key)}
    digests = {"windows": args.windows_sha256, "linux": args.linux_sha256}
    for key, sha in digests.items():
        if sha and (key not in paths or not re.fullmatch(r"[0-9a-fA-F]{64}", sha)):
            parser.error(f"--{key}-sha256 requires its archive and a 64-digit SHA-256")
    root = Path(os.fsdecode(git("rev-parse", "--show-toplevel").rstrip(b"\r\n")))
    os.chdir(root)
    head = git("rev-parse", "HEAD").decode("ascii").strip()
    require(head == os.environ.get("EXPECTED_REVISION", head), "Unexpected checkout revision")
    expected = {
        "source_commit": head,
        "source_tree": git("rev-parse", "HEAD^{tree}").decode("ascii").strip(),
        "reviewed_source_sha256": git("show", "HEAD:ci/pvz-dual/upstream-tree.sha256").decode("ascii").strip(),
    }
    for key, target in (("windows", "windows-x86"), ("linux", "linux-x86_64")):
        if key in paths:
            verify(paths[key], target, expected, digests[key])
    print(f"Build commit {expected['source_commit']}; checkout {head}; shared tree {expected['source_tree']}")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, EOFError, RuntimeError, struct.error, zipfile.BadZipFile, tarfile.TarError,
            subprocess.CalledProcessError) as error:
        raise SystemExit(f"Package verification failed: {error}") from None
