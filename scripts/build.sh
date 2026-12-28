#!/usr/bin/env bash
set -eu

cd "$(dirname "$0")/.."
build_type="${BUILD_TYPE:-Debug}"

conan profile detect --exist-ok
conan install . -of build -s build_type="$build_type" -s compiler.cppstd=23 --build=missing
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake \
    -DCMAKE_BUILD_TYPE="$build_type" "$@"
cmake --build build
