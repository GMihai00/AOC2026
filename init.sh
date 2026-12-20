#!/usr/bin/env bash

if [[ ${BASH_SOURCE[0]} == "$0" ]]; then
    printf 'Load the shortcuts with: source ./init.sh\n' >&2
    exit 1
fi

_aoc2026_root=$(CDPATH= cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P) || return 1

newday() {
    if [[ $# -ne 1 || ! $1 =~ ^[1-9][0-9]*$ ]]; then
        printf 'Usage: newday <positive day number>\n' >&2
        return 1
    fi

    local day="day$1"
    local directory="$_aoc2026_root/$day"
    local template="$_aoc2026_root/templates/day"
    local cmake_list="$_aoc2026_root/CMakeLists.txt"

    if [[ ! -f "$cmake_list" || ! -r "$cmake_list" || ! -w "$cmake_list" ]]; then
        printf 'Cannot update %s\n' "$cmake_list" >&2
        return 1
    fi

    if grep -Eq "^[[:space:]]*add_subdirectory[[:space:]]*\\([[:space:]]*\"?$day\"?([[:space:]]|\\))" "$cmake_list"; then
        printf '%s is already registered in %s\n' "$day" "$cmake_list" >&2
        return 1
    elif [[ $? -ne 1 ]]; then
        return 1
    fi

    local dependency_line='^add_dependencies\(hello_cmake( [^)]*)?\)$'
    local dependency_count
    if ! dependency_count=$(grep -Ec "$dependency_line" "$cmake_list") ||
        [[ "$dependency_count" != 1 ]]; then
        printf 'Expected one single-line add_dependencies(hello_cmake ...) in %s\n' "$cmake_list" >&2
        return 1
    fi

    mkdir -- "$directory" || return 1
    if ! cp -- "$template/sol.cpp" "$directory/sol.cpp" ||
        ! sed "s/@DAY@/$1/g" "$template/sol.hpp" > "$directory/sol.hpp" ||
        ! sed "s/@DAY@/$1/g" "$template/CMakeLists.txt" > "$directory/CMakeLists.txt" ||
        ! sed -Ei "s/$dependency_line/add_subdirectory($day)\\nadd_dependencies(hello_cmake\\1 $day)/" "$cmake_list"; then
        rm -f -- "$directory/sol.cpp" "$directory/sol.hpp" "$directory/CMakeLists.txt"
        rmdir -- "$directory"
        return 1
    fi

    printf 'Created %s. Build it with: build %s\n' "$day" "$1"
}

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