
FROM mcr.microsoft.com/devcontainers/cpp:debian12

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    clang \
    lld \
    ninja-build \
    cmake \
    ccache \
    libboost-dev \
    pkg-config \
    python3 \
    python3-pip \
    python3-venv \
    clang-format \
    clang-tidy \
    gdb \
    git \
    curl \
    ca-certificates \
    xz-utils \
    unzip \
    file \
    && rm -rf /var/lib/apt/lists/*

ENV CC=clang
ENV CXX=clang++
ENV CCACHE_DIR=/home/vscode/.cache/ccache
