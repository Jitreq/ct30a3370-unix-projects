FROM mcr.microsoft.com/devcontainers/base:ubuntu-24.04

ENV DEBIAN_FRONTEND=noninteractive

# The devcontainers base image already provides the vscode user, git, and sudo.
USER root

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        bats \
        build-essential \
        ca-certificates \
        clang \
        clang-format \
        clangd \
        gdb \
        lldb \
        valgrind \
        xmake \
    && rm -rf /var/lib/apt/lists/*
