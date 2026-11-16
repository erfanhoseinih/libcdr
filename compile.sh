#!/bin/bash

 
BUILD_DIR="build"
INSTALL_PREFIX="${PWD}/${BUILD_DIR}"
TOOLS_DIR="${BUILD_DIR}/tools"

 
build_project() {
    echo "--- Building Project ---"
    rm -rf $BUILD_DIR
    mkdir -p $BUILD_DIR
    cmake . -B $BUILD_DIR -DCMAKE_INSTALL_PREFIX=$INSTALL_PREFIX -DBUILD_TESTS=OFF
    cmake --build $BUILD_DIR -j$(nproc)
    cmake --install $BUILD_DIR
    echo "--- Build Complete ---"
}

 
if [ "$1" == "-build" ]; then
    build_project

 
elif [ "$1" == "-run" ]; then
    
    if [ ! -d "$BUILD_DIR" ]; then
        build_project
    else
        cmake --build $BUILD_DIR -j$(nproc)  
        cmake --install $BUILD_DIR
    fi

    if [ -f "$BUILD_DIR/cdr_test" ]; then
        echo "--- Running Tests ---"
        ./$BUILD_DIR/cdr_test
    else
        echo "--- Tests skipped (BUILD_TESTS=OFF) ---"
    fi
 
    echo "--- Compiling main.c ---"
    
    gcc -O3 -Os -s main.c -o main \
        -I$INSTALL_PREFIX/include \
        -L$INSTALL_PREFIX/lib \
        -L$INSTALL_PREFIX/miniz \
        -lcdr \
        -lminiz \
        $(pkg-config --libs freetype2 fontconfig lcms2) \
        -lm -lrt -lpng


 
    ./main ./tests/assets/v26/3_shapes/rect_15.cdr
    # ./main ./tests/assets/v26/3_shapes/rect_15_2400_fill.cdr



elif [ "$1" == "-run-wasm" ]; then

    WASM_BUILD="build-wasm"
    WASM_DEPS="${PWD}/wasm-deps"
    WASM_PREFIX="${PWD}/${WASM_BUILD}"

    # # --- 1. lcms2 (فقط یک بار) ---
    # if [ ! -f "$WASM_DEPS/lib/liblcms2.a" ]; then
    #     echo "--- Building lcms2 for wasm ---"
    #     mkdir -p "$WASM_DEPS/src" "$WASM_DEPS/lib" "$WASM_DEPS/include"
    #     [ -d "$WASM_DEPS/src/Little-CMS" ] || \
    #         git clone --depth 1 https://github.com/mm2/Little-CMS.git "$WASM_DEPS/src/Little-CMS"
    #     pushd "$WASM_DEPS/src/Little-CMS" > /dev/null
    #     mkdir -p obj
    #     for f in src/*.c; do
    #         emcc -O3 -Iinclude -c "$f" -o "obj/$(basename "$f" .c).o" || exit 1
    #     done
    #     emar rcs "$WASM_DEPS/lib/liblcms2.a" obj/*.o
    #     cp include/lcms2.h include/lcms2_plugin.h "$WASM_DEPS/include/"
    #     popd > /dev/null
    # fi

    # # --- 2. خود libcdr + miniz ---
    # echo "--- Building libcdr (wasm) ---"
    # rm -rf "$WASM_BUILD"
    # emcmake cmake . -B "$WASM_BUILD" \
    #     -DCMAKE_BUILD_TYPE=Release \
    #     -DCMAKE_INSTALL_PREFIX="$WASM_PREFIX" \
    #     -DCDR_WASM_DEPS="$WASM_DEPS" \
    #     -DBUILD_TESTS=OFF || exit 1
    # cmake --build "$WASM_BUILD" -j$(nproc) || exit 1
    # cmake --install "$WASM_BUILD"

    # # --- 3. لینک main.c به wasm ---
    # echo "--- Linking main.c -> main.js/main.wasm ---"
emcc -O3 main-wasm.c -o cdr.js \
    -I"$WASM_PREFIX/include" -I"$WASM_DEPS/include" \
    -L"$WASM_PREFIX/lib" -L"$WASM_PREFIX/miniz" \
    -lcdr -lminiz "$WASM_DEPS/lib/liblcms2.a" \
    -sUSE_FREETYPE=1 -sUSE_LIBPNG=1 -sUSE_ZLIB=1 \
    -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=64MB -sSTACK_SIZE=2MB \
    -sEXPORTED_FUNCTIONS=_convert_cdr,_malloc,_free \
    -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,FS \
    -sFORCE_FILESYSTEM=1 \
    -sMODULARIZE=1 -sEXPORT_NAME=createCdrModule \
    -sENVIRONMENT=web,worker || exit 1
    # --- 4. اجرا با node ---
    # node main.js ./tests/assets/v26/3_shapes/rect_15.cdr


elif [ "$1" == "-tools" ]; then
 
    shift
    TOOL_NAME=$1
    shift
    if [ -f "$TOOLS_DIR/$TOOL_NAME" ]; then
        ./"$TOOLS_DIR/$TOOL_NAME" "$@"
    else
        echo "Error: Tool $TOOL_NAME not found in $TOOLS_DIR"
    fi

else
    echo "Usage: ./compile.sh {-build | -run | -tools <tool_name> [args]}"
fi
