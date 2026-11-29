#!/usr/bin/env bash
# GHCR-01: local evidence contract, NOT an authorization or universal policy engine.
set -euo pipefail
umask 077
test "$#" -eq 1
policy=$1
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
check_policy() {
  jq -e '
    .schema_version == 1 and
    .target == "ghcr.io/rofikali/messy-file-cleaner" and
    .mode == "LOCAL_ONLY" and .publication_authorized == false and
    .maximum_authorized_incremental_spend_inr == 0 and
    .required_gates == {
      exact_release_version:"BLOCKED", owner_release_approval:"BLOCKED",
      license_redistribution:"BLOCKED", filesystem_safety_acceptance:"BLOCKED",
      clean_target_acceptance:"BLOCKED", trusted_provenance:"BLOCKED",
      registry_access_and_visibility:"UNVERIFIED", account_billing_and_budget:"UNVERIFIED"
    } and
    .publication_workflow == "NOT_IMPLEMENTED" and
    .registry_authentication == "NOT_AUTHORIZED" and
    .visibility == "NOT_VERIFIED" and
    has("approval_evidence") and .approval_evidence == null
  ' "$1" >/dev/null
}
check_policy "$policy"
# Negative controls are private copies, not actual permission changes.
for mutation in '.publication_authorized=true' '.mode="PUBLISH"' \
  '.maximum_authorized_incremental_spend_inr=1' \
  '.required_gates.owner_release_approval="APPROVED"' \
  'del(.required_gates.account_billing_and_budget)' \
  '.registry_authentication="AUTHORIZED"' '.visibility="PUBLIC"' \
  '.approval_evidence="unverified"'; do
  jq "$mutation" "$policy" > "$root/changed.json"
  if check_policy "$root/changed.json"; then
    echo "Unexpectedly accepted policy mutation: $mutation" >&2
    exit 1
  fi
done
echo 'ghcr_local_policy=PASS negative_controls=8 publication=BLOCKED spend_authorization_inr=0'
