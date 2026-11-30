#!/bin/sh
# Exercise the actual Dockerfile RUN body with a private PATH of stubs.
# No real APT, list removal, network access or backoff sleep is performed.
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
trap 'exit 1' HUP INT TERM
mkdir "$tmp/bin"
extract_run() {
awk '
  /^RUN set -eu; / { if (++found != 1) exit 2; active=1; sub(/^RUN /,"") }
  active { print; if (substr($0,length($0),1) != "\\") active=0 }
  END { if (found != 1 || active) exit 2 }
' "$1" > "$tmp/run"
[ -s "$tmp/run" ]
/bin/sh -n "$tmp/run"
}
extract_run Dockerfile
cat > "$tmp/bin/stub" <<'STUB'
#!/bin/sh
set -eu
case "$0" in
    */apt-get)
        if [ "$#" -eq 3 ] && [ "$1" = -o ] &&
           [ "$2" = APT::Update::Error-Mode=any ] && [ "$3" = update ]; then
            n=0
            if [ -f "$STATE/updates" ]; then read -r n < "$STATE/updates"; fi
            n=$((n + 1))
            printf '%s\n' "$n" > "$STATE/updates"
            printf 'update\n' >> "$STATE/log"
            [ "$n" -ge "$SUCCESS_AT" ] || exit 100
            : > "$STATE/verified"
        elif [ "$#" -ge 5 ] && [ "$2" = install ] && [ "$3" = -y ] &&
             [ "$4" = --no-install-recommends ]; then
            operation=$1
            shift 4
            [ "$*" = "$EXPECTED_PACKAGES" ] || exit 94
            [ -f "$STATE/verified" ] || exit 93
            case "$operation" in
                --download-only)
                    n=0
                    if [ -f "$STATE/downloads" ]; then read -r n < "$STATE/downloads"; fi
                    n=$((n + 1))
                    printf '%s\n' "$n" > "$STATE/downloads"
                    printf 'download\n' >> "$STATE/log"
                    [ "$n" -ge "$DOWNLOAD_SUCCESS_AT" ] || exit 100
                    : > "$STATE/downloaded" ;;
                --no-download)
                    printf 'install\n' >> "$STATE/log"
                    [ -f "$STATE/downloaded" ] || exit 93
                    [ "$INSTALL_FAIL" -eq 0 ] || exit 100 ;;
                *) exit 94 ;;
            esac
        else
            printf 'unexpected-apt\n' >> "$STATE/log"
            exit 94
        fi ;;
    */rm)
        [ "$#" -ge 2 ] && [ "$1" = -rf ] || exit 95
        shift
        for arg do
            case "$arg" in /var/lib/apt/lists/*) ;; *) exit 95 ;; esac
        done
        n=0
        if [ -f "$STATE/clears" ]; then read -r n < "$STATE/clears"; fi
        n=$((n + 1))
        printf '%s\n' "$n" > "$STATE/clears"
        printf 'clear\n' >> "$STATE/log"
        [ "$n" -ne "$CLEAR_FAIL_AT" ] || exit 91
        # State models whether the current refresh succeeded. Do not use rm.
        if [ -f "$STATE/verified" ]; then : > "$STATE/cleared_after_verified"; fi
        ;;
    */sleep)
        [ "$#" -eq 1 ] || exit 96
        case "$1" in 2|4) printf 'sleep %s\n' "$1" >> "$STATE/log";; *) exit 96;; esac ;;
    *) exit 97 ;;
esac
STUB
chmod +x "$tmp/bin/stub"
for name in apt-get rm sleep; do ln -s stub "$tmp/bin/$name"; done
run_case() {
    name=$1; success=$2; download_success=$3; install_fail=$4; clear_fail=$5; expected_status=$6
    expected=$7
    state="$tmp/$image_case-$name"
    mkdir "$state"
    : > "$state/log"
    status=0
    # timeout and env resolve before the restricted child PATH is applied.
    timeout 10 env PATH="$tmp/bin" STATE="$state" SUCCESS_AT="$success" \
        DOWNLOAD_SUCCESS_AT="$download_success" INSTALL_FAIL="$install_fail" CLEAR_FAIL_AT="$clear_fail" \
        EXPECTED_PACKAGES="$expected_packages" \
        /bin/sh "$tmp/run" > "$state/output" 2>&1 || status=$?
    actual=$(cat "$state/log")
    if [ "$status" -ne "$expected_status" ] || [ "$actual" != "$expected" ]; then
        printf 'APT oracle %s: status %s expected %s\n%s\n' \
            "$name" "$status" "$expected_status" "$actual" >&2
        cat "$state/output" >&2
        exit 1
    fi
    printf 'apt_retry_case=%s PASS\n' "$name"
}
for image_case in production development; do
    case "$image_case" in
        production) extract_run Dockerfile; expected_packages='build-essential cmake ninja-build' ;;
        development) extract_run .devcontainer/Dockerfile; expected_packages='build-essential clang clang-format clang-tidy cmake cppcheck gdb git ninja-build pkg-config python3 python3-pip python3-venv' ;;
    esac
run_case first 1 1 0 0 0 'clear
update
download
install
clear'
run_case second 2 1 0 0 0 'clear
update
sleep 2
clear
update
download
install
clear'
run_case third 3 1 0 0 0 'clear
update
sleep 2
clear
update
sleep 4
clear
update
download
install
clear'
run_case exhausted 4 1 0 0 1 'clear
update
sleep 2
clear
update
sleep 4
clear
update'
run_case download_second 1 2 0 0 0 'clear
update
download
sleep 2
download
install
clear'
run_case download_third 1 3 0 0 0 'clear
update
download
sleep 2
download
sleep 4
download
install
clear'
run_case download_exhausted 1 4 0 0 1 'clear
update
download
sleep 2
download
sleep 4
download'
run_case install_failure 1 1 1 0 100 'clear
update
download
install'
run_case initial_cleanup_failure 1 1 0 1 91 'clear'
run_case final_cleanup_failure 1 1 0 2 91 'clear
update
download
install
clear'
printf 'apt_retry_image=%s PASS cases=10\n' "$image_case"
done
printf 'apt_retry_oracle=PASS cases=20 images=2 refresh_success=6 refresh_exhaustion=2 download_success=4 download_exhaustion=2 install_failure=2 cleanup_failure=4\n'

# Run the identical CI mirror-selection blocks against private APT fixtures.
# No network, root access or actual /etc/apt mutation.
for image in Dockerfile .devcontainer/Dockerfile; do
    awk '
      /^RUN case "\$FC_CI_REGIONAL_APT" in / { if (++found != 1) exit 2; active=1; sub(/^RUN /,"") }
      active { print; if (substr($0,length($0),1) != "\\") active=0 }
      END { if (found != 1 || active) exit 2 }
    ' "$image" > "$tmp/mirror-run"
    mkdir -p "$tmp/apt/sources.list.d"
    sed "s|/etc/apt/|$tmp/apt/|g" "$tmp/mirror-run" > "$tmp/mirror-fixture"
    /bin/sh -n "$tmp/mirror-fixture"
    cat > "$tmp/apt/sources.list.d/ubuntu.sources" <<'SOURCES'
Types: deb
URIs: http://archive.ubuntu.com/ubuntu/
Suites: noble noble-updates noble-backports
Components: main universe
Signed-By: /usr/share/keyrings/ubuntu-archive-keyring.gpg

Types: deb
URIs: http://security.ubuntu.com/ubuntu/
Suites: noble-security
Components: main universe
Signed-By: /usr/share/keyrings/ubuntu-archive-keyring.gpg
SOURCES
    cp "$tmp/apt/sources.list.d/ubuntu.sources" "$tmp/original"
    FC_CI_REGIONAL_APT=0 /bin/sh "$tmp/mirror-fixture"
    cmp "$tmp/original" "$tmp/apt/sources.list.d/ubuntu.sources"
    if FC_CI_REGIONAL_APT=2 /bin/sh "$tmp/mirror-fixture"; then exit 1; fi
    cmp "$tmp/original" "$tmp/apt/sources.list.d/ubuntu.sources"
    FC_CI_REGIONAL_APT=1 /bin/sh "$tmp/mirror-fixture"
    sed -E 's#http://(archive|security)\.ubuntu\.com/ubuntu/#http://us-east-1.ec2.archive.ubuntu.com/ubuntu/#g' "$tmp/original" > "$tmp/expected"
    cmp "$tmp/expected" "$tmp/apt/sources.list.d/ubuntu.sources"
    # Unknown source layout must fail rather than silently claiming recovery.
    if FC_CI_REGIONAL_APT=1 /bin/sh "$tmp/mirror-fixture"; then exit 1; fi
    rm -f "$tmp/apt/sources.list.d/ubuntu.sources"
    printf 'ci_regional_apt=%s PASS\n' "$image"
done
