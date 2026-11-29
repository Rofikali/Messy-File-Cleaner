#!/usr/bin/env bash
# RELEASE-PIPELINE-01: disposable key and local evidence only.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 3
evidence=$(cd -- "$1" && pwd -P)
image=$2
revision=$3
[[ "$image" =~ ^sha256:[0-9a-f]{64}$ ]]
[[ "$revision" =~ ^[0-9a-f]{40}$ ]]
command -v openssl >/dev/null
command -v jq >/dev/null
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
for name in file-cleaner installed-packages package-notices runtime.spdx.json; do
  test -f "$evidence/$name" && test ! -L "$evidence/$name" && test -s "$evidence/$name"
  cp -- "$evidence/$name" "$root/$name"
done
(
  cd "$root"
  sha256sum file-cleaner installed-packages package-notices runtime.spdx.json > SHA256SUMS
  jq -Rn --arg image "$image" --arg revision "$revision" '
    [inputs | capture("^(?<sha256>[0-9a-f]{64})  (?<name>[a-zA-Z0-9.-]+)$")] as $subjects |
    if ($subjects | length)!=4 then error("incomplete subjects") else
      {schema:"fc-private-evidence-v1",trust:"EPHEMERAL_TEST_ONLY",
       local_image_config_id:$image,checkout_revision:$revision,subjects:$subjects}
    end' < SHA256SUMS > statement.json
  jq -e --arg image "$image" --arg revision "$revision" '
    .trust=="EPHEMERAL_TEST_ONLY" and .local_image_config_id==$image and .checkout_revision==$revision and
    ([.subjects[].name] == ["file-cleaner","installed-packages","package-notices","runtime.spdx.json"])
  ' statement.json >/dev/null
  jq -r '.subjects[] | .sha256 + "  " + .name' statement.json > statement-checksums
  cmp SHA256SUMS statement-checksums
  sha256sum --check --strict statement-checksums
  # Do not sign contradictory records, even when their bytes hash correctly.
  binary_digest=$(sha256sum file-cleaner | cut -d ' ' -f 1)
  verify_sbom_binding() {
    jq -e --arg image "$1" --arg revision "$2" --arg binary "$3" '
      ([.packages[] | select(.SPDXID=="SPDXRef-Image") | .comment] ==
        ["local_image_config_id="+$image+"; checkout_revision="+$revision]) and
      ([.packages[] | select(.SPDXID=="SPDXRef-Executable") | .checksums] ==
        [[{"algorithm":"SHA256","checksumValue":$binary}]])
    ' runtime.spdx.json >/dev/null
  }
  verify_sbom_binding "$image" "$revision" "$binary_digest"
  # Validly formatted but inconsistent identity values must be rejected.
  wrong_revision=$(printf '0%.0s' {1..40})
  if test "$revision" = "$wrong_revision"; then wrong_revision=$(printf '1%.0s' {1..40}); fi
  wrong_digest=$(printf '0%.0s' {1..64})
  if test "$binary_digest" = "$wrong_digest"; then wrong_digest=$(printf '1%.0s' {1..64}); fi
  wrong_image="sha256:$(printf '0%.0s' {1..64})"
  if test "$image" = "$wrong_image"; then wrong_image="sha256:$(printf '1%.0s' {1..64})"; fi
  for kind in revision binary image; do
    case "$kind" in
      revision) args=("$image" "$wrong_revision" "$binary_digest") ;;
      binary) args=("$image" "$revision" "$wrong_digest") ;;
      image) args=("$wrong_image" "$revision" "$binary_digest") ;;
    esac
    if verify_sbom_binding "${args[@]}"; then
      echo "Inconsistent SBOM $kind accepted" >&2; exit 1
    fi
  done
  jq -r '.packages[] | select(.SPDXID | startswith("SPDXRef-Dpkg-")) | .sourceInfo' runtime.spdx.json > sbom-notice-rows
  cmp package-notices sbom-notice-rows
  cut -f1-3 package-notices > notice-identities
  cmp installed-packages notice-identities
  echo 'private_evidence_binding=PASS wrong_revision_rejected=PASS wrong_binary_rejected=PASS wrong_image_rejected=PASS inventory_coverage=PASS'
  openssl genpkey -algorithm ED25519 -out test-key.pem
  openssl pkey -in test-key.pem -pubout -out test-public.pem
  openssl pkeyutl -sign -inkey test-key.pem -rawin -in statement.json -out statement.sig
  openssl pkeyutl -verify -pubin -inkey test-public.pem -rawin -in statement.json -sigfile statement.sig
  openssl genpkey -algorithm ED25519 -out wrong-key.pem
  openssl pkey -in wrong-key.pem -pubout -out wrong-public.pem
  if openssl pkeyutl -verify -pubin -inkey wrong-public.pem -rawin -in statement.json -sigfile statement.sig > wrong-key.log 2>&1; then
    echo 'Wrong key accepted' >&2; exit 1
  fi
  cp statement.json changed-statement.json
  printf ' ' >> changed-statement.json
  if openssl pkeyutl -verify -pubin -inkey test-public.pem -rawin -in changed-statement.json -sigfile statement.sig > changed-statement.log 2>&1; then
    echo 'Modified statement accepted' >&2; exit 1
  fi
  # A valid signature alone cannot detect changed subjects unless rehashed.
  printf 'tamper-control\n' >> runtime.spdx.json
  if sha256sum --check --strict statement-checksums > changed-subject.log 2>&1; then
    echo 'Modified subject accepted' >&2; exit 1
  fi
  grep -Fxq 'runtime.spdx.json: FAILED' changed-subject.log
  cp -- "$evidence/runtime.spdx.json" runtime.spdx.json
  sha256sum --check --strict statement-checksums
  printf 'private_statement_sha256='
  sha256sum statement.json | cut -d ' ' -f 1
  echo 'private_signature=PASS wrong_key_rejected=PASS modified_statement_rejected=PASS modified_subject_rejected=PASS trust=EPHEMERAL_TEST_ONLY'
)
# No keys or signatures are retained or uploaded.
