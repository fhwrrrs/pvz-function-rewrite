#!/usr/bin/env bash
set -euo pipefail

[[ $# == 1 ]] || { echo 'Usage: package.sh OUTPUT_DIRECTORY' >&2; exit 2; }
out=$(mkdir -p -- "$1" && cd -- "$1" && pwd -P)
cd -- "$(git -C "$(dirname -- "$0")" rev-parse --show-toplevel)"
repo=$PWD
revision=$(git rev-parse --verify HEAD)
[[ $revision == "${EXPECTED_REVISION:-$revision}" ]] || { echo 'Unexpected checkout revision.' >&2; exit 1; }
python3 ci/pvz-dual/verify-source.py
reviewed=$(tr -d '\r\n' < ci/pvz-dual/upstream-tree.sha256)
[[ $(uname -s) == Linux && $(uname -m) == x86_64 ]] || { echo 'This job packages native Linux x86-64 only.' >&2; exit 1; }
patch="$repo/ci/pvz-dual/linux/pvz-linux.patch"
read -r patch_hash _ < <(sha256sum "$patch")
[[ $patch_hash == '0166defe09bb8ae0bd09fbd6355401a42f9eb46b4d2a085da93667a0a69c21b8' ]] || {
  echo 'Linux patch checksum does not match the reviewed port.' >&2; exit 1;
}
archive="$out/pvz-linux-x86_64-$revision.tar.gz"
[[ ! -e $archive ]] || { echo "Archive already exists: $archive" >&2; exit 1; }

# Only the temporary snapshot below is patched, never the checkout.
scratch=$(mktemp -d "${RUNNER_TEMP:-${TMPDIR:-/tmp}}/pvz-linux-build.XXXXXXXX")
src="$scratch/src"
package="$scratch/pvz-linux-x86_64"
mkdir "$src" "$package"
git archive --format=tar "$revision" | tar -xf - -C "$src"
(
  unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
  export GIT_CEILING_DIRECTORIES="$scratch"
  cd -- "$src"
  git apply --check --whitespace=error "$patch"
  git apply --whitespace=error "$patch"
  make -j"${BUILD_JOBS:-4}" SDL_ROOT="${SDL_ROOT:-}"
)
strip --strip-debug -o "$package/pvz-linux" "$src/pvz-linux"
LC_ALL=C readelf --file-header "$package/pvz-linux" | grep -F 'Advanced Micro Devices X86-64'
install -m 0755 ci/pvz-dual/linux/run.sh "$package/run.sh"
install -m 0644 ci/pvz-dual/linux/README-LINUX.zh-CN.md "$package/README.zh-CN.md"
install -m 0644 LICENSE.txt "$package/LICENSE.txt"
sed -n '1,/^\*\//p' SexyAppFramework/MTRand.cpp > "$package/MTRand-NOTICE.txt"
{
  printf 'source_commit=%s\n' "$revision"
  printf 'source_tree=%s\n' "$(git rev-parse "$revision^{tree}")"
  printf 'reviewed_source_sha256=%s\n' "$reviewed"
  printf 'linux_patch_sha256=%s\n' "$patch_hash"
  printf 'platform=linux-x86_64\n'
  printf 'runner_os=%s\n' "${RUNNER_OS:-local Linux}"
  printf 'compiler=%s\n' "$(g++ -dumpfullversion)"
} > "$package/BUILDINFO.txt"
(cd -- "$package" && sha256sum pvz-linux > SHA256SUMS)
epoch=$(git show -s --format=%ct "$revision")
tar --sort=name --mtime="@$epoch" --owner=0 --group=0 --numeric-owner -C "$scratch" -cf - pvz-linux-x86_64 |
  gzip -n > "$archive"
sha256sum "$archive"
