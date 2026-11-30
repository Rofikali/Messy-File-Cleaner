# Reproducible Codespaces/development environment.
# Keep this image separate from the minimal production runtime image.
FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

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

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        clang \
        clang-format \
        clang-tidy \
        cmake \
        cppcheck \
        gdb \
        git \
        ninja-build \
        pkg-config \
        python3 \
        python3-pip \
        python3-venv \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /workspaces/Messy-File-Cleaner
