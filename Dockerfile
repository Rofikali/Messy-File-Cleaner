FROM ubuntu:24.04 AS build
ENV DEBIAN_FRONTEND=noninteractive
# CI-only alternate Ubuntu transport endpoint; preserve suites, components,
# signed-by keyring and APT authentication. Local builds retain base defaults.
ARG FC_CI_REGIONAL_APT=0
RUN case "$FC_CI_REGIONAL_APT" in \
    0) ;; \
    1) set -eu; changed=0; \
       for source in /etc/apt/sources.list /etc/apt/sources.list.d/ubuntu.sources; do \
           if [ -f "$source" ] && grep -Eq 'https?://(archive|security)\.ubuntu\.com/ubuntu([/[:space:]]|$)' "$source"; then \
               sed -i -E 's#https?://(archive|security)\.ubuntu\.com/ubuntu([/[:space:]]|$)#http://us-east-1.ec2.archive.ubuntu.com/ubuntu\2#g' "$source"; \
               changed=1; \
           fi; \
       done; \
       test "$changed" -eq 1 ;; \
    *) echo "Invalid FC_CI_REGIONAL_APT setting" >&2; exit 1 ;; \
    esac
# Mirror metadata can change during a fetch. Retry a clean authenticated
# index refresh and download-only acquisition, never a failed installation.
# Never consume a partial/stale index or retry dpkg after a failure.
RUN set -eu; \
    for attempt in 1 2 3; do \
        rm -rf /var/lib/apt/lists/*; \
        if apt-get -o APT::Update::Error-Mode=any update; then \
            break; \
        fi; \
        if [ "$attempt" -eq 3 ]; then \
            echo "APT index refresh failed after 3 attempts" >&2; \
            exit 1; \
        fi; \
        echo "APT index refresh failed; retry $attempt of 2" >&2; \
        sleep "$((attempt * 2))"; \
    done; \
    for attempt in 1 2 3; do \
        if apt-get --download-only install -y --no-install-recommends build-essential cmake ninja-build; then \
            break; \
        fi; \
        if [ "$attempt" -eq 3 ]; then \
            echo "APT package acquisition failed after 3 attempts" >&2; \
            exit 1; \
        fi; \
        echo "APT package acquisition failed; retry $attempt of 2" >&2; \
        sleep "$((attempt * 2))"; \
    done; \
    apt-get --no-download install -y --no-install-recommends build-essential cmake ninja-build; \
    rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ ./include/
COPY src/ ./src/
COPY configs/ ./configs/
RUN cmake -S . -B /build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DCMAKE_INSTALL_PREFIX=/usr/local && cmake --build /build --parallel && cmake --install /build

FROM ubuntu:24.04 AS runtime
ENV DEBIAN_FRONTEND=noninteractive
RUN groupadd --gid 10001 cleaner && useradd --uid 10001 --gid cleaner --create-home --shell /usr/sbin/nologin cleaner && install -d -o cleaner -g cleaner /output /output/journal
COPY --from=build /usr/local/bin/file-cleaner /usr/local/bin/file-cleaner
COPY --chown=cleaner:cleaner configs/ /app/configs/
ENV HOME=/home/cleaner
WORKDIR /output
USER cleaner:cleaner
ENTRYPOINT ["/usr/local/bin/file-cleaner"]
