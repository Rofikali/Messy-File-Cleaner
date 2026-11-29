#!/usr/bin/env bash
# GHCR-01: Docker save archive only, no registry manifest or publication.
set -Eeuo pipefail
trap 'echo "Archive verification failed at line $LINENO" >&2' ERR
umask 077
export LC_ALL=C
test "$#" -eq 1
tag=$1
test "$tag" = messy-file-cleaner:ci
image=$(docker image inspect --format '{{.Id}}' "$tag")
[[ "$image" =~ ^sha256:[0-9a-f]{64}$ ]]
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
(
  cd "$root"
  docker image inspect "$image" > before.json
  docker image save --output candidate.tar "$tag"
  test -s candidate.tar
  sha256sum candidate.tar > SHA256SUMS
  sha256sum --check --strict SHA256SUMS
  # Only a disposable copy is modified; do not load the modified archive.
  cp -- candidate.tar changed.tar
  printf 'tamper-control\n' >> changed.tar
  sed 's/  candidate.tar$/  changed.tar/' SHA256SUMS > changed.sum
  if sha256sum --check --strict changed.sum > changed.log 2>&1; then
    echo 'Modified archive accepted' >&2
    exit 1
  fi
  grep -Fxq 'changed.tar: FAILED' changed.log
  echo "archive_tamper_rejected=PASS"
  rm -- changed.tar
  # Never extract arbitrary paths; stream only validated named members.
  tar -tf candidate.tar > members
  member_once() {
    test "$(grep -Fxc -- "$1" members)" -eq 1
  }
  member_once manifest.json
  tar -xOf candidate.tar manifest.json > manifest.json
  jq -e --arg tag "$tag" '
    type=="array" and length==1 and (.[0] |
      (.RepoTags | type=="array" and (index($tag)!=null or index("docker.io/library/"+$tag)!=null or index("library/"+$tag)!=null)) and
      (.Config | test("^([0-9a-f]{64}\\.json|blobs/sha256/[0-9a-f]{64})$")) and
      (.Layers | type=="array" and length>0 and
       all(.[]; test("^([0-9a-f]{64}/layer\\.tar|blobs/sha256/[0-9a-f]{64})$"))))
  ' manifest.json >/dev/null
  config=$(jq -r '.[0].Config' manifest.json)
  echo "archive_selected_config=$config"
  member_once "$config"
  tar -xOf candidate.tar "$config" > config.json
  digest=$(sha256sum config.json | cut -d ' ' -f 1)
  config_digest="sha256:$digest"
  echo "local_image_id=$image archive_config_digest=$config_digest"
  # Modern containerd image stores identify an index or manifest, rather
  # than the image config. Require a cryptographic chain in the saved blobs.
  if test "$config_digest" = "$image"; then
    echo 'archive_identity_kind=legacy_config'
  else
    read_blob() {
      local wanted=$1 output=$2 path
      [[ "$wanted" =~ ^sha256:[0-9a-f]{64}$ ]]
      path="blobs/sha256/${wanted#sha256:}"
      member_once "$path"
      tar -xOf candidate.tar "$path" > "$output"
      test "sha256:$(sha256sum "$output" | cut -d ' ' -f 1)" = "$wanted"
    }
    read_blob "$image" target.json
    if jq -e '.schemaVersion==2 and (.manifests|type=="array")' target.json >/dev/null; then
      platform_digest=$(jq -er '
        [.manifests[] | select(.platform.os=="linux" and .platform.architecture=="amd64")] |
        if length==1 then .[0].digest else error("expected exactly one runnable AMD64 manifest") end
      ' target.json)
      read_blob "$platform_digest" platform.json
      echo "archive_identity_kind=index platform_manifest_digest=$platform_digest"
    else
      cp target.json platform.json
      echo "archive_identity_kind=manifest platform_manifest_digest=$image"
    fi
    jq -e --arg config "$config_digest" '
      .schemaVersion==2 and .config.digest==$config and
      (.layers|type=="array" and length>0 and all(.[]; .digest|test("^sha256:[0-9a-f]{64}$")))
    ' platform.json >/dev/null
    jq -r '.layers[].digest' platform.json > platform-layer-digests
    jq -r '.[0].Layers[]' manifest.json > archive-layer-paths
    # Match each stored blob to the authenticated platform descriptor.
    sed 's/^sha256:/blobs\/sha256\//' platform-layer-digests > platform-layer-paths
    cmp platform-layer-paths archive-layer-paths
    echo 'archive_descriptor_chain=PASS'
  fi
  jq -e '.os=="linux" and .architecture=="amd64" and
    .rootfs.type=="layers" and (.rootfs.diff_ids|type=="array" and length>0 and
    all(.[]; test("^sha256:[0-9a-f]{64}$")))' config.json >/dev/null
  jq -r '.rootfs.diff_ids[]' config.json > expected-diffids
  jq -r '.[0].RootFS.Layers[]' before.json > inspected-diffids
  cmp expected-diffids inspected-diffids
  jq -r '.[0].Layers[]' manifest.json > layers
  test "$(wc -l < layers)" -eq "$(wc -l < expected-diffids)"
  : > actual-diffids
  while IFS= read -r layer; do
    member_once "$layer"
    tar -xOf candidate.tar "$layer" > layer.bytes
    if test -f platform-layer-digests; then
      test "sha256:$(sha256sum layer.bytes | cut -d ' ' -f 1)" = "sha256:${layer##*/}"
    fi
    magic=$(od -An -N2 -tx1 layer.bytes | tr -d ' \n')
    if test "$magic" = 1f8b; then
      digest=$(gzip -dc layer.bytes | sha256sum | cut -d ' ' -f 1)
    else
      # Raw tar layers supported; other compression fails the digest oracle.
      digest=$(sha256sum layer.bytes | cut -d ' ' -f 1)
    fi
    printf 'sha256:%s\n' "$digest" >> actual-diffids
    rm -- layer.bytes
  done < layers
  cmp expected-diffids actual-diffids
  sha256sum --check --strict SHA256SUMS
  docker image load --input candidate.tar
  test "$(docker image inspect --format '{{.Id}}' "$tag")" = "$image"
  docker image inspect "$tag" > after.json
  jq -S '.[0] | {Id,Os,Architecture,Config,RootFS}' before.json > before-identity
  jq -S '.[0] | {Id,Os,Architecture,Config,RootFS}' after.json > after-identity
  cmp before-identity after-identity
  printf 'local_docker_archive_bytes='
  wc -c < candidate.tar
  printf 'local_docker_archive_sha256='
  cut -d ' ' -f 1 SHA256SUMS
  printf 'local_docker_archive_layer_count='
  wc -l < layers
  echo 'local_docker_archive=PASS tamper_rejected=PASS config_digest=PASS ordered_diffids=PASS reload_identity=PASS'
)
