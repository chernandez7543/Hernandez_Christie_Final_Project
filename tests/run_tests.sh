#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT HUP INT TERM
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Wpedantic -Werror main.cpp production.cpp -o "$test_dir/tracker"
for input in tests/*.in; do
    name=${input%.in}
    "$test_dir/tracker" < "$input" > "$test_dir/results"
    diff -u "$name.expected" "$test_dir/results"
    printf 'PASS %s\n' "${name##*/}"
done
