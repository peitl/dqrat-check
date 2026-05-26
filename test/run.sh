#!/usr/bin/env bash
# Run every paired test and diff against test/expected.txt.
# Exit 0 if all match, 1 otherwise.

set -u
cd "$(dirname "$0")/.."

bin=build/src/dqrat-check
if [ ! -x "$bin" ]; then
    echo "binary $bin not found — run 'cmake --build build -j2' first" >&2
    exit 2
fi

fail=0
while read -r name expected; do
    [ -z "$name" ] && continue
    actual=$("$bin" "test/$name.dqdimacs" "test/$name.dqrat" 2>&1 | awk '/^s /{print $2; exit}')
    if [ "$actual" = "$expected" ]; then
        printf '  ok  %-40s %s\n' "$name" "$actual"
    else
        printf 'FAIL  %-40s got %s, expected %s\n' "$name" "$actual" "$expected"
        fail=1
    fi
done < test/expected.txt

exit $fail
