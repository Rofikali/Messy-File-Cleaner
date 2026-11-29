#!/usr/bin/env bash
# GHCR-01: inspect the locally loaded image; never contact a registry.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 2
tag=$1
revision=$2
test "$tag" = messy-file-cleaner:ci
[[ "$revision" =~ ^[0-9a-f]{40}$ ]]
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
image_id=$(docker image inspect --format '{{.Id}}' "$tag")
[[ "$image_id" =~ ^sha256:[0-9a-f]{64}$ ]]
docker image inspect "$image_id" > "$root/inspect.json"
verify_identity() {
  jq -e --arg id "$image_id" --arg revision "$1" '
    length == 1 and (.[0] |
      .Id == $id and .Os == "linux" and .Architecture == "amd64" and
      (.RepoTags | index("messy-file-cleaner:ci") != null) and
      .Config.Labels["org.opencontainers.image.source"] ==
        "https://github.com/Rofikali/Messy-File-Cleaner" and
      .Config.Labels["org.opencontainers.image.revision"] == $revision and
      .Config.Labels["io.github.rofikali.release-status"] == "unpublished-preview")
  ' "$root/inspect.json" >/dev/null
}
verify_identity "$revision"
wrong=$(printf '0%.0s' {1..40})
if test "$wrong" = "$revision"; then wrong=$(printf '1%.0s' {1..40}); fi
if verify_identity "$wrong"; then
  echo 'Incorrect checkout identity accepted' >&2
  exit 1
fi
# Resolve the tag again to detect unexpected change during inspection.
test "$(docker image inspect --format '{{.Id}}' "$tag")" = "$image_id"
jq -c '.[0] | {Id,Os,Architecture,RepoTags,RepoDigests,
  labels:{source:.Config.Labels["org.opencontainers.image.source"],
          revision:.Config.Labels["org.opencontainers.image.revision"],
          release_status:.Config.Labels["io.github.rofikali.release-status"]}}' "$root/inspect.json"
echo 'local_oci_identity=PASS wrong_revision_rejected=PASS publication=NOT_AUTHORIZED'
