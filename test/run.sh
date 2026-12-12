#!/usr/bin/env bash
# Run every paired test and diff against test/expected.txt; the exit code
# must match the verdict too (0 VERIFIED, 1 FAILED, 2 UNKNOWN).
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
    output=$("$bin" "test/$name.dqdimacs" "test/$name.dqrat" 2>&1)
    code=$?
    actual=$(printf '%s\n' "$output" | awk '/^s /{print $2; exit}')
    case "$expected" in
        VERIFIED) expected_code=0 ;;
        UNKNOWN)  expected_code=2 ;;
        *)        expected_code=1 ;;
    esac
    if [ "$actual" = "$expected" ] && [ "$code" = "$expected_code" ]; then
        printf '  ok  %-40s %s\n' "$name" "$actual"
    else
        printf 'FAIL  %-40s got %s (exit %s), expected %s (exit %s)\n' \
            "$name" "$actual" "$code" "$expected" "$expected_code"
        fail=1
    fi
done < test/expected.txt

exit $fail
