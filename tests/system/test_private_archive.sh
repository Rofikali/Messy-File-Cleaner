#!/usr/bin/env bash
# PACKAGING-01: unpublished CPack TGZ round trip, disposable fixtures only.
set -euo pipefail
umask 077
cmake_bin=$1
cpack_bin=$2
build_dir=$3
built_binary=$4
config_file=$5
build_config=$6
version=$7
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
mkdir "$root/stage" "$root/out" "$root/extract" "$root/input" "$root/work"
DESTDIR= "$cmake_bin" --install "$build_dir" --prefix "$root/stage" --config "$build_config"
# Keep the existing install contract; this archive fixture additionally
# includes the known default config and no other source or test material.
mkdir -p "$root/stage/share/file-cleaner"
install -m 0644 "$config_file" "$root/stage/share/file-cleaner/default.conf"
export FC_PACKAGE_STAGE="$root/stage" FC_PACKAGE_OUT="$root/out" FC_PACKAGE_VERSION="$version"
cat > "$root/CPackConfig.cmake" <<'CPACK'
set(CPACK_GENERATOR "TGZ")
set(CPACK_PACKAGE_NAME "file-cleaner-preview-local")
set(CPACK_PACKAGE_VERSION "$ENV{FC_PACKAGE_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "file-cleaner-preview-local")
set(CPACK_PACKAGE_DESCRIPTION "Unpublished preview-only packaging test fixture")
set(CPACK_PACKAGE_DIRECTORY "$ENV{FC_PACKAGE_OUT}")
set(CPACK_INSTALLED_DIRECTORIES "$ENV{FC_PACKAGE_STAGE};/")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_PACKAGING_INSTALL_PREFIX "/")
CPACK
(
  cd "$root"
  DESTDIR= "$cpack_bin" --config "$root/CPackConfig.cmake" -G TGZ
)
archive="$root/out/file-cleaner-preview-local.tar.gz"
test -s "$archive"
# Only self-generated private archive; inspect before extraction. Require
# exact regular files/directories, never links or extra paths.
printf '%s\n' bin bin/file-cleaner share share/file-cleaner share/file-cleaner/default.conf > "$root/expected-tree"
tar -tzf "$archive" | sed 's:/$::' | LC_ALL=C sort > "$root/archive-tree"
cmp "$root/expected-tree" "$root/archive-tree"
tar -tvzf "$archive" > "$root/archive-types"
awk 'substr($0,1,1)!="d" && substr($0,1,1)!="-" {exit 1} END {if(NR!=5)exit 1}' "$root/archive-types"
tar --extract --gzip --file "$archive" --directory "$root/extract" --no-same-owner --no-same-permissions
find "$root/extract" -mindepth 1 -printf '%P\n' | LC_ALL=C sort > "$root/extracted-tree"
cmp "$root/expected-tree" "$root/extracted-tree"
binary="$root/extract/bin/file-cleaner"
config="$root/extract/share/file-cleaner/default.conf"
test -f "$binary" && test ! -L "$binary" && test -x "$binary"
test ! -u "$binary" && test ! -g "$binary"
test -f "$config" && test ! -L "$config"
cmp "$built_binary" "$binary"
cmp "$config_file" "$config"
printf 'archive preview fixture\n' > "$root/input/example.jpg"
cp "$root/input/example.jpg" "$root/source.expected"
(
  cd "$root/work"
  "$binary" "$root/input" --config "$config" --dry-run --once > "$root/preview.out" 2> "$root/preview.err"
  grep -q 'dry_run_moves=1' "$root/preview.err"
  rc=0
  "$binary" "$root/input" --config "$config" --once > "$root/refuse.out" 2> "$root/refuse.err" || rc=$?
  test "$rc" -eq 1
  grep -Fxq 'FS-01B: destructive operations disabled; use --dry-run.' "$root/refuse.err"
)
cmp "$root/input/example.jpg" "$root/source.expected"
test "$(find "$root/input" -mindepth 1 | wc -l)" -eq 1
test -z "$(find "$root/work" -mindepth 1 -print -quit)"
bash "$(dirname -- "$0")/../../scripts/tests/check_release_candidate_checksum.sh" "$archive"
bash "$(dirname -- "$0")/../../scripts/tests/check_private_build_identity.sh" "$build_dir" "$build_config" "$version" "$built_binary" "$archive" "$binary"
printf 'local_archive_sha256='
sha256sum "$archive" | cut -d ' ' -f 1
echo 'private_archive=PASS exact_members=PASS extracted_bytes=PASS preview=PASS destructive_refusal=PASS'
