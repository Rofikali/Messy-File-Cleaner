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
# GCC may omit unused -lm, whereas Clang may retain it. Both SONAMEs
# must map to libc6 on this Debian-family AMD64 test host.
echo 'Direct ELF NEEDED entries:'
cat "$root/needed"
validate_needed() {
  awk '$0=="libc.so.6" {c++; next}
       $0=="libm.so.6" {m++; next}
       {bad=1}
       END {exit (bad || c!=1 || m>1)}' "$1"
}
# Positive and negative controls for the narrow dependency oracle.
printf 'libc.so.6\n' > "$root/needed-control"
validate_needed "$root/needed-control"
printf 'libm.so.6\nlibc.so.6\n' > "$root/needed-control"
validate_needed "$root/needed-control"
for invalid in 'libm.so.6' 'libc.so.6\nlibssl.so.3' 'libc.so.6\nlibc.so.6' 'libc.so.6\nlibm.so.6\nlibm.so.6'; do
  printf '%b\n' "$invalid" > "$root/needed-control"
  if validate_needed "$root/needed-control"; then
    echo "Dependency oracle accepted invalid control" >&2
    exit 1
  fi
done
validate_needed "$root/needed"
dpkg-query -L libc6:amd64 > "$root/libc6-files"
while IFS= read -r soname; do
  awk -F / -v name="$soname" '$NF==name {found=1} END {exit !found}' "$root/libc6-files"
done < "$root/needed"
echo 'Direct dependency names matched installed libc6:amd64 package file list.'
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
bash "$(dirname -- "$0")/../../scripts/tests/check_release_candidate_checksum.sh" "$deb"
bash "$(dirname -- "$0")/../../scripts/tests/check_private_build_identity.sh" "$build_dir" "$build_config" "$version" "$built_binary" "$deb" "$binary"
printf 'local_deb_sha256='
sha256sum "$deb" | cut -d ' ' -f 1
echo 'private_deb=PASS metadata=PASS no_maintainer_scripts=PASS extracted_bytes=PASS preview=PASS destructive_refusal=PASS'

# Private dpkg database and payload root. No configure/apt/dependency
# override, no maintainer scripts, no triggers and no host installation.
pkg=file-cleaner-preview-local
private_root="$root/dpkg-root"
admin="$private_root/var/lib/dpkg"
mkdir -p "$admin"
: > "$admin/status"
private_dpkg() {
  dpkg --root="$private_root" --admindir="$admin" --force-not-root --no-triggers "$@"
}
private_status() {
  dpkg-query --admindir="$admin" -W -f='${db:Status-Abbrev}|${Version}\n' "$pkg"
}
# Exercise the actual unpacked payload, not just the extracted copy.
verify_private_preview() {
  local label=$1 binary="$private_root/usr/bin/file-cleaner"
  local config="$private_root/usr/share/file-cleaner/default.conf"
  local fixture="$root/lifecycle-$label" rc=0
  mkdir -p "$fixture/input" "$fixture/work"
  printf 'private lifecycle fixture\n' > "$fixture/input/example.jpg"
  cp "$fixture/input/example.jpg" "$fixture/expected"
  test -f "$binary" && test ! -L "$binary" && test -x "$binary"
  test ! -u "$binary" && test ! -g "$binary"
  test -f "$config" && test ! -L "$config"
  (
    cd "$fixture/work"
    "$binary" "$fixture/input" --config "$config" --dry-run --once > "$fixture/preview.out" 2> "$fixture/preview.err"
    grep -Eq '(^|[[:space:]])dry_run_moves=1([[:space:]]|$)' "$fixture/preview.err"
    "$binary" "$fixture/input" --config "$config" --once > "$fixture/refuse.out" 2> "$fixture/refuse.err" || rc=$?
    test "$rc" -eq 1
    grep -Fxq 'FS-01B: destructive operations disabled; use --dry-run.' "$fixture/refuse.err"
  )
  cmp "$fixture/input/example.jpg" "$fixture/expected"
  test "$(find "$fixture/input" -mindepth 1 | wc -l)" -eq 1
  test -z "$(find "$fixture/work" -mindepth 1 -print -quit)"
  printf 'private_dpkg_payload_%s=PASS\n' "$label"
}

private_dpkg --unpack "$deb"
test "$(private_status)" = "iU |$version"
cmp "$built_binary" "$private_root/usr/bin/file-cleaner"
cmp "$config_file" "$private_root/usr/share/file-cleaner/default.conf"
verify_private_preview initial
# Strictly newer local fixture with changed config, not a project release.
upgrade_version="$version+local1"
dpkg --compare-versions "$upgrade_version" gt "$version"
mkdir "$root/upgrade-out" "$root/upgrade-control"
printf '\n' >> "$root/stage/usr/share/file-cleaner/default.conf"
export FC_PACKAGE_OUT="$root/upgrade-out" FC_PACKAGE_VERSION="$upgrade_version"
(
  cd "$root"
  DESTDIR= "$cpack_bin" --config "$root/CPackConfig.cmake" -G DEB
)
upgrade="$root/upgrade-out/file-cleaner-preview-local.deb"
test -s "$upgrade"
test "$(dpkg-deb -f "$upgrade" Package)" = "$pkg"
test "$(dpkg-deb -f "$upgrade" Version)" = "$upgrade_version"
test "$(dpkg-deb -f "$upgrade" Architecture)" = amd64
test "$(dpkg-deb -f "$upgrade" Depends)" = libc6
dpkg-deb -e "$upgrade" "$root/upgrade-control"
find "$root/upgrade-control" -mindepth 1 -printf '%P\n' | sort > "$root/upgrade-control-tree"
cmp "$root/expected-control" "$root/upgrade-control-tree"
dpkg-deb --fsys-tarfile "$upgrade" > "$root/upgrade-data.tar"
tar -tf "$root/upgrade-data.tar" | sed 's:^\./::; s:/$::' | sort > "$root/upgrade-tree"
cmp "$root/expected-tree" "$root/upgrade-tree"
tar -tvf "$root/upgrade-data.tar" > "$root/upgrade-types"
awk 'substr($0,1,1)!="d" && substr($0,1,1)!="-" {exit 1} END {if(NR!=6)exit 1}' "$root/upgrade-types"
private_dpkg --unpack "$upgrade"
test "$(private_status)" = "iU |$upgrade_version"
cmp "$built_binary" "$private_root/usr/bin/file-cleaner"
cmp "$root/stage/usr/share/file-cleaner/default.conf" "$private_root/usr/share/file-cleaner/default.conf"
if cmp -s "$config_file" "$private_root/usr/share/file-cleaner/default.conf"; then
  echo 'Upgrade payload did not change' >&2
  exit 1
fi
verify_private_preview upgraded
private_dpkg --remove "$pkg"
test ! -e "$private_root/usr/bin/file-cleaner"
test ! -e "$private_root/usr/share/file-cleaner/default.conf"
if private_status > "$root/removed-status" 2> "$root/removed-query.err"; then
  echo 'Package unexpectedly remained in private database' >&2
  exit 1
fi
if test -d "$private_root/usr"; then
  test -z "$(find "$private_root/usr" -type f -print -quit)"
fi
cmp "$root/input/example.jpg" "$root/source.expected"
echo 'private_dpkg_lifecycle=PASS unpack=PASS upgrade_unpack=PASS remove=PASS configured=NO'

