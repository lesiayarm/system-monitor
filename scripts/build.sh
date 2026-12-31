#!/usr/bin/env bash
set -eu

cd "$(dirname "$0")/.."
build_type="${BUILD_TYPE:-Debug}"

conan profile detect --exist-ok

if [ "${CONAN_BOOTSTRAP:-1}" = 1 ]; then
    recipe_dir=$(mktemp -d)
    trap 'rm -rf "$recipe_dir"' EXIT

    for library in thread_pool system_info; do
        git -c advice.detachedHead=false clone --quiet --depth 1 --branch v0.1.0 \
            "https://github.com/lesiayarm/$library.git" "$recipe_dir/$library"
        conan export "$recipe_dir/$library" --user=lesiayarm --channel=stable
    done
fi

conan install . -of build -s build_type="$build_type" -s compiler.cppstd=23 \
    -c tools.build:skip_test=True --build=missing
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=conan_toolchain.cmake \
    -DCMAKE_BUILD_TYPE="$build_type" "$@"
cmake --build build
