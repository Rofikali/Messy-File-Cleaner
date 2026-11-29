#!/usr/bin/env bash
# GHCR-01: validate actual default-user runtime with explicit hardening flags.
set -euo pipefail
umask 077
export LC_ALL=C
test "$#" -eq 1
test "$1" = messy-file-cleaner:ci
image=$(docker image inspect --format '{{.Id}}' "$1")
[[ "$image" =~ ^sha256:[0-9a-f]{64}$ ]]
root=$(mktemp -d)
trap 'rm -rf -- "$root"' EXIT
docker image inspect "$image" > "$root/image.json"
jq -e 'length==1 and (.[0].Config |
  .User=="cleaner:cleaner" and .WorkingDir=="/output" and
  .Entrypoint==["/usr/local/bin/file-cleaner"])' "$root/image.json" >/dev/null
# No --user override: actual configured image user must be non-root.
flags=(--rm --pull never --network none --read-only --cap-drop ALL
  --security-opt no-new-privileges --pids-limit 128 --memory 512m
  --tmpfs /tmp:rw,noexec,nosuid,nodev,size=16m)
docker run "${flags[@]}" --entrypoint /bin/sh "$image" -eu -c '
  test "$(id -u)" = 10001
  test "$(id -g)" = 10001
  test "$(pwd)" = /output
  awk "
    /^Cap(Inh|Prm|Eff|Bnd|Amb):/ { if (\$2 !~ /^0+$/) exit 1; caps++ }
    /^NoNewPrivs:/ { if (\$2 != 1) exit 1; nnp++ }
    /^Seccomp:/ { if (\$2 != 2) exit 1; sec++ }
    END { if (caps!=5 || nnp!=1 || sec!=1) exit 1 }
  " /proc/self/status
  awk "\$5==\"/\" {n++; if (\$6 !~ /(^|,)ro(,|$)/) exit 1}
       END {if(n!=1) exit 1}" /proc/self/mountinfo
  awk "\$5==\"/tmp\" {n++; if (\$6 !~ /(^|,)rw(,|$)/ ||
       \$6 !~ /(^|,)nosuid(,|$)/ || \$6 !~ /(^|,)nodev(,|$)/ ||
       \$6 !~ /(^|,)noexec(,|$)/) exit 1} END {if(n!=1) exit 1}" /proc/self/mountinfo
  awk -F: "NR>2 {gsub(/[[:space:]]/,\"\",\$1); if (\$1!=\"lo\") exit 1; n++}
    END {if(n!=1) exit 1}" /proc/net/dev
  if (printf x > /output/.fc-security-probe) 2>/dev/null; then
    echo "read-only root write unexpectedly succeeded" >&2; exit 1
  fi
  printf x > /tmp/fc-security-probe
  test "$(cat /tmp/fc-security-probe)" = x
  rm /tmp/fc-security-probe
  echo "runtime_uid=10001 runtime_gid=10001 capabilities=ZERO no_new_privs=1 seccomp=FILTER root=RO tmp=HARDENED network=LO_ONLY"
'
# Source fixture can be read by UID 10001, never writable through the bind.
mkdir "$root/input"
chmod 0755 "$root/input"
printf 'private runtime fixture\n' > "$root/input/example.jpg"
chmod 0644 "$root/input/example.jpg"
cp "$root/input/example.jpg" "$root/source.expected"
docker run "${flags[@]}" \
  --mount "type=bind,src=$root/input,dst=/input,readonly" "$image" \
  /input --config /app/configs/default.conf --dry-run --once > "$root/preview.log" 2>&1
grep -Eq '(^|[[:space:]])dry_run_moves=1([[:space:]]|$)' "$root/preview.log"
rc=0
docker run "${flags[@]}" \
  --mount "type=bind,src=$root/input,dst=/input,readonly" "$image" \
  /input --config /app/configs/default.conf --once > "$root/refusal.log" 2>&1 || rc=$?
test "$rc" -eq 1
grep -Fxq 'FS-01B: destructive operations disabled; use --dry-run.' "$root/refusal.log"
cmp "$root/input/example.jpg" "$root/source.expected"
test "$(find "$root/input" -mindepth 1 | wc -l)" -eq 1
echo 'local_container_security=PASS default_user=PASS hardened_runtime=PASS preview=PASS destructive_refusal=PASS'
