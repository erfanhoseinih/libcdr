#!/bin/bash

# مسیرهای پروژه
BUILD_DIR="build-gnu"
INSTALL_PREFIX="${PWD}/${BUILD_DIR}"
TOOLS_DIR="${BUILD_DIR}/tools"

# تابع بیلد پروژه
build_project() {
    echo "--- Building Project ---"
    rm -rf $BUILD_DIR
    mkdir -p $BUILD_DIR
    cmake . -B $BUILD_DIR -DCMAKE_INSTALL_PREFIX=$INSTALL_PREFIX
    cmake --build $BUILD_DIR -j$(nproc)
    cmake --install $BUILD_DIR
    echo "--- Build Complete ---"
}

# اگر آرگومان -build باشد
if [ "$1" == "-build" ]; then
    build_project

# اگر آرگومان -run باشد
elif [ "$1" == "-run" ]; then
    # بررسی اینکه آیا بیلد وجود دارد یا خیر (اگر نبود بیلد کن)
    if [ ! -d "$BUILD_DIR" ]; then
        build_project
    else
        cmake --build $BUILD_DIR -j$(nproc)
        cmake --install $BUILD_DIR
    fi

    echo "--- Running Tests ---"
    ./$BUILD_DIR/cdr_test

    # کامپایل برنامه اصلی شما (main.c)
    echo "--- Compiling main.c ---"
    gcc -O3 main.c -o main -L$INSTALL_PREFIX/lib -I$INSTALL_PREFIX/include -L$INSTALL_PREFIX/miniz  -lcdr -lminiz -lm -lrt
    ./main

    # حالا می‌توانید به راحتی ابزارهای دیگر را هم تست کنید
    # مثلاً:
    # ./$TOOLS_DIR/cdr2svg input.cdr output.svg
    
elif [ "$1" == "-tools" ]; then
    # دسترسی سریع به ابزارها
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
