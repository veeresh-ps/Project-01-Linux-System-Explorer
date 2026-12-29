#!/bin/sh
set -eu

program=${1:?usage: test-system-info.sh path-to-system-info}
output=$("$program")

check_field()
{
    label=$1
    expected=$2
    actual=$(printf '%s\n' "$output" | sed -n "s/^${label}: //p")

    if [ "$actual" != "$expected" ]; then
        printf 'FAIL: %s: expected <%s>, got <%s>\n' "$label" "$expected" "$actual" >&2
        exit 1
    fi
}

check_field "Kernel system name" "$(uname -s)"
check_field "UTS node name" "$(uname -n)"
check_field "Kernel release" "$(uname -r)"
check_field "Kernel version" "$(uname -v)"
check_field "Machine architecture" "$(uname -m)"

printf '%s\n' "PASS: uname() fields match the independent uname utility"
