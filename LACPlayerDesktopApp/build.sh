#!/bin/bash

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_DIR/build"
APP="$BUILD_DIR/LACPlayer"

cd "$PROJECT_DIR"

configure() {
    echo "CMake configuration"
    local prefix="${CMAKE_PREFIX_PATH:-/home/$USER/Qt/6.12.0/gcc_64}"
    cmake -S . -B "$BUILD_DIR" -DCMAKE_PREFIX_PATH="$prefix" -DCMAKE_BUILD_TYPE=Debug
}

build() {
    echo "Application compilation"
    cmake --build "$BUILD_DIR" --parallel "$(nproc)"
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
    run)
        run
        ;;
    clean)
        clean
        ;;
    rebuild)
        rebuild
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
        echo "  run        Launch LACPlayer"
        echo "  clean      Remove the build directory"
        echo "  rebuild    Clean, configure and rebuild"
        exit 1
        ;;
esac