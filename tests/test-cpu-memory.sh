#!/bin/sh
# Module 02 integration test: compare the CPU and memory report of system-info
# with the running system's own interfaces. No machine-specific values are
# hard-coded; only relationships and independent readings are checked.
set -eu

program=${1:?usage: test-cpu-memory.sh path-to-system-info}
output=$("$program")

fail()
{
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

value()
{
    printf '%s\n' "$output" | sed -n "s/^$1: //p"
}

# Extract N from a line of the form "N bytes (X MiB)"; empty if not in that form.
bytes_of()
{
    value "$1" | sed -n 's/^\([0-9][0-9]*\) bytes ([0-9][0-9]*\.[0-9] MiB)$/\1/p'
}

meminfo_kb()
{
    awk -v field="$1:" '$1 == field && $3 == "kB" { print $2 }' /proc/meminfo
}

expect_equal()
{
    [ "$2" = "$3" ] || fail "$1: program reported <$2>, expected <$3>"
}

expect_bytes()
{
    [ -n "$(bytes_of "$1")" ] || fail "$1: expected '<N> bytes (<X.Y> MiB)', got <$(value "$1")>"
}

# CPU: getconf calls the same sysconf() queries, so this checks the program's
# wiring and labels, not the kernel's answer.
expect_equal "Logical CPUs configured" "$(value 'Logical CPUs configured')" "$(getconf _NPROCESSORS_CONF)"
expect_equal "Logical CPUs online" "$(value 'Logical CPUs online')" "$(getconf _NPROCESSORS_ONLN)"
expect_equal "Page size" "$(value 'Page size')" "$(getconf PAGESIZE) bytes"

# Memory totals do not change while the system runs, so they can be compared
# exactly with /proc/meminfo ("kB" there means 1024 bytes).
for label in "Memory total" "Memory free" "Swap total" "Swap free"; do
    expect_bytes "$label"
done
expect_equal "Memory total" "$(bytes_of 'Memory total')" "$(( $(meminfo_kb MemTotal) * 1024 ))"
expect_equal "Swap total" "$(bytes_of 'Swap total')" "$(( $(meminfo_kb SwapTotal) * 1024 ))"

# Free values change between reads; check only that they are within their totals.
[ "$(bytes_of 'Memory free')" -le "$(bytes_of 'Memory total')" ] || fail "Memory free exceeds Memory total"
[ "$(bytes_of 'Swap free')" -le "$(bytes_of 'Swap total')" ] || fail "Swap free exceeds Swap total"

if [ -n "$(meminfo_kb MemAvailable)" ]; then
    expect_bytes "Memory available"
    [ "$(bytes_of 'Memory available')" -le "$(bytes_of 'Memory total')" ] || fail "Memory available exceeds Memory total"
else
    case "$(value 'Memory available')" in
        unavailable*) ;;
        *) fail "Memory available: kernel has no MemAvailable but program reported <$(value 'Memory available')>" ;;
    esac
fi

# Error paths, using strace fault injection when strace is usable here.
if command -v strace >/dev/null 2>&1 && strace -o /dev/null true >/dev/null 2>&1; then
    set +e
    injected=$(strace -o /dev/null -e trace=sysinfo -e inject=sysinfo:error=EFAULT "$program")
    injected_status=$?
    set -e
    [ "$injected_status" -eq 1 ] || fail "sysinfo failure: expected exit status 1, got $injected_status"
    printf '%s\n' "$injected" | grep -q '^Memory total: unavailable (sysinfo: ' \
        || fail "sysinfo failure: 'Memory total' is not reported as unavailable"
    printf '%s\n' "$injected" | grep -q '^Logical CPUs online: [0-9]' \
        || fail "sysinfo failure: CPU report was not preserved"

    set +e
    injected=$(strace -o /dev/null -P /proc/meminfo -e trace=openat -e inject=openat:error=ENOENT "$program")
    injected_status=$?
    set -e
    [ "$injected_status" -eq 1 ] || fail "/proc/meminfo open failure: expected exit status 1, got $injected_status"
    printf '%s\n' "$injected" | grep -q '^Memory available: unavailable (/proc/meminfo: ' \
        || fail "/proc/meminfo open failure: 'Memory available' is not reported as unavailable"
    printf '%s\n' "$injected" | grep -q '^Memory total: [0-9]' \
        || fail "/proc/meminfo open failure: sysinfo() values were not preserved"
    fault_note="fault injection checked"
else
    fault_note="SKIPPED fault injection: strace is not usable here"
fi

printf 'PASS: CPU and memory report matches the running system (%s)\n' "$fault_note"
