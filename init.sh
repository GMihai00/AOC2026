#!/usr/bin/env bash

if [[ ${BASH_SOURCE[0]} == "$0" ]]; then
    printf 'Load the shortcuts with: source ./init.sh\n' >&2
    exit 1
fi

_aoc2026_root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P) || return 1

build() {
    if [[ ${1:-} =~ ^[1-9][0-9]*$ ]]; then
        set -- --target "day$1" "${@:2}"
    fi

    cmake -S "$_aoc2026_root" -B "$_aoc2026_root/build" &&
        cmake --build "$_aoc2026_root/build" "$@"
}

run() {
    local executable="$_aoc2026_root/build/hello_cmake"
    if [[ ! -x "$executable" ]]; then
        printf 'Executable not found. Run build first.\n' >&2
        return 1
    fi
    "$executable" "$@"
}