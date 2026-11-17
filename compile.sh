#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$ROOT"

BUILD_LINUX="build/linux"
BUILD_WASM="build/wasm"
DIST_LINUX="dist/linux"
DIST_WASM="dist/wasm"
JOBS="$(nproc)"

# ------------------------------------------------------------
# Linux
# ------------------------------------------------------------

configure_linux() {
    cmake -S . -B "$BUILD_LINUX" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$ROOT/$BUILD_LINUX/install" \
        -DBUILD_TESTS="${BUILD_TESTS:-OFF}"
}

build_linux() {          # $1 = clean | incremental
    echo "--- Building (linux) ---"
    [ "${1:-}" = "clean" ] && rm -rf "$BUILD_LINUX"
    [ -f "$BUILD_LINUX/CMakeCache.txt" ] || configure_linux
    cmake --build "$BUILD_LINUX" -j"$JOBS"
    cmake --install "$BUILD_LINUX"
    echo "--- Build complete ---"
}

compile_main_linux() {
    echo "--- Compiling main.c ---"
    local prefix="$ROOT/$BUILD_LINUX/install"
    local miniz lcms2
    miniz="$(find "$BUILD_LINUX/libs" -name 'libminiz.a' | head -n1)"
    lcms2="$(find "$BUILD_LINUX/libs" -name 'liblcms2.a' | head -n1)"
    [ -n "$miniz" ] && [ -n "$lcms2" ] || { echo "static libs not found" >&2; exit 1; }

    gcc -O3 -s "$DIST_LINUX/main.c" -o "$DIST_LINUX/main" \
        -I"$prefix/include" \
        "$prefix/lib/libcdr.a" "$miniz" "$lcms2" \
        $(pkg-config --libs freetype2 fontconfig libpng) \
        -lm -lrt -lpthread
}

run_tests() {
    local t="$BUILD_LINUX/cdr_test"
    if [ -x "$t" ]; then
        echo "--- Running tests ---"
        "$t"
    else
        echo "--- Tests skipped (configure with BUILD_TESTS=ON) ---"
    fi
}

# ------------------------------------------------------------
# WASM
# ------------------------------------------------------------
build_wasm() {
    echo "--- Building (wasm) ---"
    rm -rf "$BUILD_WASM"
    emcmake cmake -S . -B "$BUILD_WASM" \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX="$ROOT/$BUILD_WASM/install" \
        -DBUILD_TESTS=OFF
    cmake --build "$BUILD_WASM" -j"$JOBS"
    cmake --install "$BUILD_WASM"

    echo "--- Linking main-wasm.c ---"
    local prefix="$ROOT/$BUILD_WASM/install"
    local miniz lcms2
    miniz="$(find "$BUILD_WASM/libs" -name 'libminiz.a' | head -n1)"
    lcms2="$(find "$BUILD_WASM/libs" -name 'liblcms2.a' | head -n1)"
    [ -n "$miniz" ] && [ -n "$lcms2" ] || { echo "wasm static libs not found" >&2; exit 1; }

    mkdir -p "$DIST_WASM"
    emcc -O3 "$DIST_WASM/main-wasm.c" -o "$DIST_WASM/cdr.js" \
        -I"$prefix/include" \
        "$prefix/lib/libcdr.a" "$miniz" "$lcms2" \
        -sUSE_FREETYPE=1 -sUSE_LIBPNG=1 -sUSE_ZLIB=1 \
        -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=2MB \
        -sEXPORTED_FUNCTIONS=_convert_cdr,_malloc,_free \
        -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS \
        -sFORCE_FILESYSTEM=1 \
        -sMODULARIZE=1 -sEXPORT_NAME=createCdrModule \
        -sENVIRONMENT=web,worker
}

# ------------------------------------------------------------
# Tools
# ------------------------------------------------------------

run_tool() {
    local name="${1:-}"; shift || true
    local path="$BUILD_LINUX/tools/$name"
    if [ -z "$name" ] || [ ! -x "$path" ]; then
        echo "Error: tool '$name' not found in $BUILD_LINUX/tools" >&2
        exit 1
    fi
    "$path" "$@"
}

usage() {
    cat <<EOF
Usage: ./compile.sh <command>

  -build              clean build (linux)
  -run                incremental build, run tests, compile dist/linux/main
  -test               run dist/linux/main on the sample file
  -run-wasm           build wasm and produce dist/wasm/cdr.js
  -tools <name> ...   run a tool from $BUILD_LINUX/tools
EOF
}

case "${1:-}" in
    -build)    build_linux clean ;;
    -run)      build_linux incremental; run_tests; compile_main_linux ;;
    -test)     "$DIST_LINUX/main" ./tests/assets/v26/3_shapes/rect_15.cdr ;;
    -run-wasm) build_wasm ;;
    -tools)    shift; run_tool "$@" ;;
    *)         usage ;;
esac