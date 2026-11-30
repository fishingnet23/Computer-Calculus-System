
#!/usr/bin/env bash
set -euo pipefail

echo "Initializing Git submodules..."
git submodule update --init --recursive

if [ ! -f third_party/emsdk/emsdk ]; then
    echo "ERROR: Emscripten SDK submodule was not initialized."
    exit 1
fi

echo "Installing Emscripten..."
./third_party/emsdk/emsdk install latest
./third_party/emsdk/emsdk activate latest

# make emscripten available in future interactive terminals
WORKSPACE="$(git rev-parse --show-toplevel)"
EMSDK_ENV="$WORKSPACE/third_party/emsdk/emsdk_env.sh"

if ! grep -Fq "$EMSDK_ENV" ~/.bashrc; then
    echo "source \"$EMSDK_ENV\" >/dev/null 2>&1" >> ~/.bashrc
fi

echo "Development environment initialized."
