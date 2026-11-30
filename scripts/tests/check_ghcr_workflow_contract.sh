#!/usr/bin/env bash
# Narrow regression oracle for the existing Docker workflow, not a YAML
# security parser or an account-wide authorization boundary.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 1
workflow=$1
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
cat > "$root/expected-preamble" <<'EOF'
name: Docker image build and runtime smoke tests

on:
  pull_request:
    branches: ["main"]
  push:
    branches: ["main"]

permissions:
  contents: read

jobs:
  docker-build-and-smoke:
    runs-on: ubuntu-latest
    steps:
EOF
cat > "$root/expected-build" <<'EOF'
      - name: Build and load runtime image
        uses: docker/build-push-action@10e90e3645eae34f1e60eeb005ba3a3d33f178e8 # v6
        with:
          context: .
          build-args: FC_CI_REGIONAL_APT=1
          load: true
          push: false
          tags: messy-file-cleaner:ci
          labels: |
            org.opencontainers.image.source=https://github.com/Rofikali/Messy-File-Cleaner
            org.opencontainers.image.revision=${{ github.sha }}
            io.github.rofikali.release-status=unpublished-preview

EOF
check_workflow() {
  local candidate=$1
  awk '{print} /^    steps:$/ {exit}' "$candidate" > "$root/preamble"
  cmp -s "$root/expected-preamble" "$root/preamble" || return 1
  awk '
    /^      - name: Build and load runtime image$/ {active=1}
    active && /^      - name: / && $0!="      - name: Build and load runtime image" {exit}
    active {print}
  ' "$candidate" > "$root/build"
  cmp -s "$root/expected-build" "$root/build" || return 1
  test "$(grep -Fxc '          push: false' "$candidate")" -eq 1 || return 1
  test "$(grep -Fc 'docker/build-push-action@' "$candidate")" -eq 1 || return 1
  if grep -Eq 'docker/login-action@|packages:[[:space:]]*write|contents:[[:space:]]*write|id-token:[[:space:]]*write|permissions:[[:space:]]*write-all' "$candidate"; then
    return 1
  fi
}
check_workflow "$workflow"
for mutation in push load tag permission event exporter login mirror; do
  case "$mutation" in
    mirror) sed 's/FC_CI_REGIONAL_APT=1/FC_CI_REGIONAL_APT=2/' "$workflow" ;;
    push) sed 's/          push: false/          push: true/' "$workflow" ;;
    load) sed 's/          load: true/          load: false/' "$workflow" ;;
    tag) sed 's|tags: messy-file-cleaner:ci|tags: ghcr.io/rofikali/messy-file-cleaner:preview|' "$workflow" ;;
    permission) sed 's/  contents: read/  contents: write/' "$workflow" ;;
    event) sed 's/  pull_request:/  pull_request_target:/' "$workflow" ;;
    exporter) sed '/          push: false/a\          outputs: type=registry' "$workflow" ;;
    login) cat "$workflow"; printf '\n      - uses: docker/login-action@v3\n' ;;
  esac > "$root/changed.yml"
  if check_workflow "$root/changed.yml"; then
    echo "Unexpectedly accepted workflow mutation: $mutation" >&2
    exit 1
  fi
done
echo 'ghcr_workflow_contract=PASS negative_controls=8 scope=EXISTING_DOCKER_WORKFLOW_ONLY'
