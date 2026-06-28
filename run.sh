#!/usr/bin/env bash
set -euo pipefail

BUILD_DIR="build"
TARGET="mini-redis"
TEST_TARGET="tests"
BUILD_TYPE="${BUILD_TYPE:-Debug}"
JOBS="${JOBS:-$(nproc)}"

usage() {
    echo "Usage: $0 <command>"
    echo ""
    echo "Commands:"
    echo "  run     Build and run the server"
    echo "  test    Build and run the test suite"
    echo "  clean   Delete build directory and rebuild from scratch"
    echo ""
    echo "Env vars:"
    echo "  BUILD_TYPE  CMake build type (default: Debug)"
    echo "  JOBS        Parallel jobs (default: nproc)"
}

build() {
    cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
    cmake --build "$BUILD_DIR" --parallel "$JOBS"
}

case "${1:-}" in
    run)
        build
        echo ""
        exec "./$BUILD_DIR/src/$TARGET" "${@:2}"
        ;;
    test)
        build
        echo ""
        exec "./$BUILD_DIR/tests/$TEST_TARGET"
        ;;
    clean)
        echo "Removing $BUILD_DIR..."
        rm -rf "$BUILD_DIR"
        build
        ;;
    *)
        usage
        exit 1
        ;;
esac
