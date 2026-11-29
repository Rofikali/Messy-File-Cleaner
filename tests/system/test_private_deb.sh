#!/usr/bin/env bash
# PACKAGING-01: local AMD64 Release DEB experiment; never install it with dpkg.
set -euo pipefail
umask 077
export LC_ALL=C
cmake_bin=$1
cpack_bin=$2
build_dir=$3
built_binary=$4
config_file=$5
build_config=$6
version=$7
test "$build_config" = Release
test "$(dpkg --print-architecture)" = amd64
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
mkdir "$root/stage" "$root/out" "$root/extract" "$root/control" "$root/input" "$root/work"
DESTDIR= "$cmake_bin" --install "$build_dir" --prefix "$root/stage/usr" --config "$build_config"
mkdir -p "$root/stage/usr/share/file-cleaner"
install -m 0644 "$config_file" "$root/stage/usr/share/file-cleaner/default.conf"
readelf -hW "$built_binary" > "$root/elf-header"
grep -q 'Machine:.*X86-64' "$root/elf-header"
readelf -dW "$built_binary" > "$root/elf-dynamic"
sed -n 's/.*(NEEDED).*\[\([^]]*\)\].*/\1/p' "$root/elf-dynamic" > "$root/needed"
printf 'libc.so.6\n' > "$root/expected-needed"
cmp "$root/expected-needed" "$root/needed"
export FC_PACKAGE_STAGE="$root/stage" FC_PACKAGE_OUT="$root/out" FC_PACKAGE_VERSION="$version"
cat > "$root/CPackConfig.cmake" <<'CPACK'
set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "file-cleaner-preview-local")
set(CPACK_PACKAGE_VERSION "$ENV{FC_PACKAGE_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "file-cleaner-preview-local")
set(CPACK_PACKAGE_DESCRIPTION "Unpublished preview-only packaging test fixture")
set(CPACK_PACKAGE_DIRECTORY "$ENV{FC_PACKAGE_OUT}")
set(CPACK_INSTALLED_DIRECTORIES "$ENV{FC_PACKAGE_STAGE};/")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY OFF)
set(CPACK_PACKAGING_INSTALL_PREFIX "/")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Local packaging test fixture")
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "libc6")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
CPACK
(
  cd "$root"
  DESTDIR= "$cpack_bin" --config "$root/CPackConfig.cmake" -G DEB
)
deb="$root/out/file-cleaner-preview-local.deb"
test -s "$deb"
test "$(dpkg-deb -f "$deb" Package)" = file-cleaner-preview-local
test "$(dpkg-deb -f "$deb" Version)" = "$version"
test "$(dpkg-deb -f "$deb" Architecture)" = amd64
test "$(dpkg-deb -f "$deb" Depends)" = libc6
dpkg-deb -e "$deb" "$root/control"
printf '%s\n' control md5sums > "$root/expected-control"
find "$root/control" -mindepth 1 -printf '%P\n' | sort > "$root/actual-control"
cmp "$root/expected-control" "$root/actual-control"
# Exact control tree excludes maintainer scripts; extraction does not invoke them.
dpkg-deb --fsys-tarfile "$deb" > "$root/data.tar"
printf '%s\n' usr usr/bin usr/bin/file-cleaner usr/share usr/share/file-cleaner usr/share/file-cleaner/default.conf > "$root/expected-tree"
tar -tf "$root/data.tar" | sed 's:^\./::; s:/$::' | sort > "$root/archive-tree"
cmp "$root/expected-tree" "$root/archive-tree"
tar -tvf "$root/data.tar" > "$root/archive-types"
awk 'substr($0,1,1)!="d" && substr($0,1,1)!="-" {exit 1} END {if(NR!=6)exit 1}' "$root/archive-types"
tar --extract --file "$root/data.tar" --directory "$root/extract" --no-same-owner --no-same-permissions
find "$root/extract" -mindepth 1 -printf '%P\n' | sort > "$root/extracted-tree"
cmp "$root/expected-tree" "$root/extracted-tree"
binary="$root/extract/usr/bin/file-cleaner"
config="$root/extract/usr/share/file-cleaner/default.conf"
test -f "$binary" && test ! -L "$binary" && test -x "$binary"
test ! -u "$binary" && test ! -g "$binary"
test -f "$config" && test ! -L "$config"
cmp "$built_binary" "$binary"
cmp "$config_file" "$config"
printf 'deb preview fixture\n' > "$root/input/example.jpg"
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
printf 'local_deb_sha256='
sha256sum "$deb" | cut -d ' ' -f 1
echo 'private_deb=PASS metadata=PASS no_maintainer_scripts=PASS extracted_bytes=PASS preview=PASS destructive_refusal=PASS'
