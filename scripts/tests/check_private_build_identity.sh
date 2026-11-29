#!/usr/bin/env bash
# Test-only observation, not a signed provenance statement.
set -euo pipefail
export LC_ALL=C
test "$#" -eq 6
build_dir=$1
config=$2
version=$3
binary=$4
artifact=$5
extracted_binary=$6
identity="$build_dir/private-build-identity-$config.txt"
test -s "$identity"
# Require exactly the generated fields, in order, with constrained values.
awk -v version="$version" -v config="$config" '
  NR==1 {if($0!="version=" version) exit 1}
  NR==2 {if($0!="configuration=" config) exit 1}
  NR==3 {if($0 !~ /^c_standard=(11|17|23)$/) exit 1}
  NR==4 {if($0 !~ /^compiler_id=[A-Za-z0-9_+-]+$/) exit 1}
  NR==5 {if($0 !~ /^compiler_version=[A-Za-z0-9.+_-]+$/) exit 1}
  NR==6 {if($0!="source_revision=UNAVAILABLE" && ($0 !~ /^source_revision=[0-9a-f]+$/ || (length($0)!=56 && length($0)!=80))) exit 1}
  END {if(NR!=6) exit 1}
' "$identity"
source_dir=$(cd "$(dirname -- "$0")/../.." && pwd -P)
recorded=$(sed -n 's/^source_revision=//p' "$identity")
if test "$recorded" != UNAVAILABLE; then
  actual=$(git -C "$source_dir" rev-parse --verify HEAD)
  test "$actual" = "$recorded"
  # Tracked changes are not acceptable for this identified observation.
  git -C "$source_dir" diff --quiet HEAD --
  echo 'tracked_checkout=UNCHANGED'
else
  echo 'tracked_checkout=NOT_VERIFIED'
fi
cmp "$binary" "$extracted_binary"
echo 'Private candidate build identity (not signed):'
cat "$identity"
printf 'binary_sha256='
sha256sum "$binary" | cut -d ' ' -f 1
printf 'candidate_sha256='
sha256sum "$artifact" | cut -d ' ' -f 1
echo 'candidate_identity=PASS'
