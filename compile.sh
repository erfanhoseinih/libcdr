#!/bin/bash

 
BUILD_DIR="build-gnu"
INSTALL_PREFIX="${PWD}/${BUILD_DIR}"
TOOLS_DIR="${BUILD_DIR}/tools"

 
build_project() {
    echo "--- Building Project ---"
    rm -rf $BUILD_DIR
    mkdir -p $BUILD_DIR
    cmake . -B $BUILD_DIR -DCMAKE_INSTALL_PREFIX=$INSTALL_PREFIX
    cmake --build $BUILD_DIR -j$(nproc)
    cmake --install $BUILD_DIR
    echo "--- Build Complete ---"
}

 
if [ "$1" == "-build" ]; then
    build_project

 
elif [ "$1" == "-run" ]; then
    
    # if [ ! -d "$BUILD_DIR" ]; then
    #     build_project
    # else
    #     cmake --build $BUILD_DIR -j$(nproc)
    #     cmake --install $BUILD_DIR
    # fi

    # echo "--- Running Tests ---"
    # ./$BUILD_DIR/cdr_test

 
    # echo "--- Compiling main.c ---"
    
    # gcc -O3 -Os -s main.c -o main \
    #     -I$INSTALL_PREFIX/include \
    #     -L$INSTALL_PREFIX/lib \
    #     -L$INSTALL_PREFIX/miniz \
    #     -lcdr \
    #     -lminiz \
    #     $(pkg-config --libs freetype2 fontconfig) \
    #     -lm -lrt

    ./main ./tests/data/assets/v26/3_shapes/curve.cdr
 
    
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
