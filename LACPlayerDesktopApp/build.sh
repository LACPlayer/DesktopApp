#!/bin/bash

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build"
APP="$BUILD_DIR/LACPlayer"

cd "$PROJECT_DIR"

configure() {
    echo "CMake configuration"
    local prefix="${CMAKE_PREFIX_PATH:-/home/$USER/Qt/6.12.0/gcc_64}"
    cmake -S . -B "$BUILD_DIR"  \
        -DCMAKE_PREFIX_PATH="$prefix"   \
        -DCMAKE_BUILD_TYPE=Debug    \
        -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
}

build() {
    echo "Application compilation"
    cmake --build "$BUILD_DIR" --parallel "$(nproc)"
}


format() {
    echo "Formatting C++ files"
    find . \( -name '*.cpp' -o -name '*.hpp' -o -name '*.h' \) -not -path './build/*' -exec clang-format-22 -i {} +
}

tidy() {
    if [ ! -f "$BUILD_DIR/compile_commands.json" ]; then
        configure
    fi

    local -a sources=()
    mapfile -d '' -t sources < <(
        find "$PROJECT_DIR/src" -type f -name '*.cpp' -print0
    )

    if [ "${#sources[@]}" -eq 0 ]; then
        echo "No C++ source files found"
        return 0
    fi

    echo "Running clang-tidy-22"
    clang-tidy-22 -p "$BUILD_DIR" "${sources[@]}"
}

run() {
    if [ ! -f "$APP" ]; then
        echo "Please build the application first: ./build.sh all"
        exit 1
    fi

    echo "Launching application"
    "$APP"
}

clean() {
    echo "Cleaning build directory"
    rm -rf "$BUILD_DIR"
}

rebuild() {
    clean
    configure
    build
}

fix_returns() {
    configure
    build

    echo "Converting function signatures to trailing return types"

    local -a sources=()
    mapfile -d '' -t sources < <(
        find "$PROJECT_DIR/src" -type f -name '*.cpp' -print0
    )

    if [ "${#sources[@]}" -eq 0 ]; then
        echo "No C++ source files found"
        return 0
    fi

    clang-tidy-22 \
        -p "$BUILD_DIR" \
        --extra-arg="--gcc-install-dir=/usr/lib/gcc/x86_64-linux-gnu/13" \
        --checks='-*,modernize-use-trailing-return-type' \
        --warnings-as-errors='-*' \
        --header-filter='(^|/)(src|includes)/' \
        --fix \
        "${sources[@]}"
}

case "$1" in
    configure)
        configure
        ;;
    build)
        build
        ;;
    all)
        clean
        configure
        build
        ;;
    format)
        format
        ;;
    tidy)
        tidy
        ;;
    lint)
        format
        tidy
        ;;
    run)
        run
        ;;
    clean)
        clean
        ;;
    rebuild)
        rebuild
        ;;
    fix-returns)
        fix_returns
        ;;
    *)
        echo "LACPlayer Build System"
        echo ""
        echo "Usage: ./build.sh [command]"
        echo ""
        echo "Available commands:"
        echo "  configure  Configure the CMake project"
        echo "  build      Build the application"
        echo "  all        Configure and build the application"
        echo "  format     Format C++ files with clang-format-22"
        echo "  tidy       Run clang-tidy on all .cpp files"
        echo "  lint       Run format and tidy"
        echo "  run        Launch LACPlayer"
        echo "  clean      Remove the build directory"
        echo "  rebuild    Clean, configure and rebuild"
        exit 1
        ;;
esac