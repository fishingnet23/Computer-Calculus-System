
#!/usr/bin/env bash
set -euo pipefail

WORKSPACE="$(git rev-parse --show-toplevel)"
cd "$WORKSPACE"

echo "Initializing CAS development environment"

echo "Initializing Git submodules..."
git submodule update --init --recursive

SOURCE_EMSDK="$WORKSPACE/third_party/emsdk"
EMSDK_ROOT="$HOME/.emsdk"

EMSDK_VERSION="sdk-releases-9146b21a8350e85c9934cf570f7a6ceb7470623b-64bit"

if [ ! -f "$SOURCE_EMSDK/emsdk" ]; then
    echo "ERROR: Emscripten SDK submodule is missing."
    exit 1
fi

echo "Preparing container-local Emscripten installation..."

# Normalize the launcher before executing it.
sed -i 's/\r$//' "$SOURCE_EMSDK/emsdk"

mkdir -p "$EMSDK_ROOT"

tar --exclude=.git -C "$SOURCE_EMSDK" -cf - . \
    | tar -C "$EMSDK_ROOT" -xf -

sed -i 's/\r$//' "$EMSDK_ROOT/emsdk"
sed -i 's/\r$//' "$EMSDK_ROOT/emsdk_env.sh"

chmod +x "$EMSDK_ROOT/emsdk"

echo "Checking Emscripten installation..."


if [ ! -x "$EMSDK_ROOT/upstream/emscripten/emcc" ]; then
    echo "Incomplete SDK detected. Repairing..."

    "$EMSDK_ROOT/emsdk" uninstall "$EMSDK_VERSION" || true

    rm -rf "$EMSDK_ROOT/upstream"
fi

echo "Installing Emscripten SDK: $EMSDK_VERSION"

"$EMSDK_ROOT/emsdk" install "$EMSDK_VERSION"
"$EMSDK_ROOT/emsdk" activate "$EMSDK_VERSION"

echo "Activating Emscripten environment..."
source "$EMSDK_ROOT/emsdk_env.sh"

# Verify the exact executable expected by CMake.
if [ ! -x "$EMSDK_ROOT/upstream/emscripten/emcc" ]; then
    echo "ERROR: Emscripten compiler is missing."
    find "$EMSDK_ROOT/upstream" -maxdepth 3 -name 'emcc*' -print || true
    exit 1
fi

echo "Emscripten version:"
"$EMSDK_ROOT/upstream/emscripten/emcc" --version

# Make Emscripten available in future interactive terminals.
BASHRC_LINE='source "$HOME/.emsdk/emsdk_env.sh" >/dev/null 2>&1'

if ! grep -Fqx "$BASHRC_LINE" "$HOME/.bashrc"; then
    echo "$BASHRC_LINE" >> "$HOME/.bashrc"
fi

echo "Checking native toolchain..."

clang++ --version
ninja --version
cmake --version

echo "========================================"
echo "Development environment initialized."
echo "========================================"
