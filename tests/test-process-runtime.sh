#!/bin/sh
# Module 03 integration test: compare the runtime and process reports of
# system-info with the running system. The test inspects only processes that
# it starts itself, compares with independent tools (ps, id, readlink) and
# with the kernel's own files, and never hard-codes machine-specific values.
set -eu

program=${1:?usage: test-process-runtime.sh path-to-system-info}
work=$(mktemp -d "${TMPDIR:-/tmp}/efa-process-test.XXXXXX")
children=""

cleanup()
{
    for child in $children; do
        kill -CONT "$child" 2>/dev/null || true
        kill "$child" 2>/dev/null || true
    done
    rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 1' INT TERM

fail()
{
    printf 'FAIL: %s\n' "$*" >&2
    exit 1
}

# field LABEL: the value of "LABEL: value" in $output.
field()
{
    printf '%s\n' "$output" | sed -n "s|^$1: ||p"
}

# run COMMAND...: set $output and $status without stopping on a non-zero exit.
run()
{
    set +e
    output=$("$@" 2>&1)
    status=$?
    set -e
}

expect_field()
{
    actual=$(field "$1")
    [ "$actual" = "$2" ] || fail "$3: $1: program reported <$actual>, expected <$2>"
}

expect_status()
{
    [ "$status" -eq "$1" ] || fail "$2: expected exit status $1, got $status"
}

trim()
{
    tr -d ' '
}

proc_state()
{
    sed -n 's/^State:[[:space:]]*//p' "/proc/$1/status" 2>/dev/null
}

# Wait until process $1 has finished execve() of program $2, or is in state $3.
wait_for_exec()
{
    tries=0
    until [ "$(readlink "/proc/$1/exe" 2>/dev/null)" = "$2" ]; do
        tries=$((tries + 1))
        [ "$tries" -lt 100 ] || fail "process $1 did not start $2"
        sleep 0.05
    done
}

wait_for_state()
{
    tries=0
    until proc_state "$1" | grep -q "^$2"; do
        tries=$((tries + 1))
        [ "$tries" -lt 100 ] || fail "process $1 did not reach state $2"
        sleep 0.05
    done
}

sleep_binary=$(readlink -f "$(command -v sleep)")

# --- System runtime -------------------------------------------------------

uptime_before=$(cut -d' ' -f1 /proc/uptime)
run "$program"
uptime_after=$(cut -d' ' -f1 /proc/uptime)
expect_status 0 "full report"

uptime_value=$(field "Uptime" | sed -n 's/^\([0-9][0-9]*\.[0-9][0-9]\) seconds$/\1/p')
[ -n "$uptime_value" ] || fail "Uptime: expected '<N.NN> seconds', got <$(field Uptime)>"
awk -v a="$uptime_before" -v b="$uptime_value" -v c="$uptime_after" 'BEGIN { exit !(a <= b && b <= c) }' \
    || fail "Uptime $uptime_value is not between two readings of /proc/uptime ($uptime_before, $uptime_after)"
field "Idle time" | grep -q '^[0-9][0-9]*\.[0-9][0-9] seconds (summed over all CPUs)$' \
    || fail "Idle time: unexpected format <$(field 'Idle time')>"
field "Load average (1, 5, 15 min)" | grep -q '^[0-9][0-9]*\.[0-9][0-9] [0-9][0-9]*\.[0-9][0-9] [0-9][0-9]*\.[0-9][0-9]$' \
    || fail "Load average: unexpected format <$(field 'Load average (1, 5, 15 min)')>"
entities=$(field "Scheduling entities (runnable/total)")
runnable=${entities%/*}
total=${entities#*/}
case "$runnable$total" in
    '' | *[!0-9]*) fail "Scheduling entities: unexpected format <$entities>" ;;
esac
# The program itself was running when it read /proc/loadavg.
[ "$runnable" -ge 1 ] && [ "$runnable" -le "$total" ] \
    || fail "Scheduling entities: expected 1 <= runnable <= total, got <$entities>"

# --- The program's own process --------------------------------------------

# The program is not the last command, so sh starts it as a child and $$ is its parent.
run sh -c '"$0"; echo "Shell PID: $$"' "$program"
expect_status 0 "self report"
self_pid=$(field "Process ID")
expect_field "Name" "system-info" "self"
expect_field "State" "R (running)" "self"
expect_field "Parent process ID" "$(field 'Shell PID')" "self"
expect_field "Threads" "1" "self"
expect_field "Real user ID" "$(id -ru)" "self"
expect_field "Effective user ID" "$(id -u)" "self"
expect_field "Command line" "$program" "self"
expect_field "Executable" "$(readlink -f "$program")" "self"
field "Resident memory" | grep -q '^[0-9][0-9]* bytes ([0-9][0-9]*\.[0-9] MiB)$' \
    || fail "self: Resident memory: unexpected format <$(field 'Resident memory')>"
field "Start time" | grep -q '^[0-9][0-9]*\.[0-9][0-9] seconds after boot$' \
    || fail "self: Start time: unexpected format <$(field 'Start time')>"
[ ! -e "/proc/$self_pid" ] || [ "$(readlink "/proc/$self_pid/exe" 2>/dev/null)" != "$(readlink -f "$program")" ] \
    || fail "self: process $self_pid still exists after the program exited"

# --- A sleeping process, compared with ps ---------------------------------

sleep 300 &
sleeper=$!
children="$children $sleeper"
wait_for_exec "$sleeper" "$sleep_binary"
wait_for_state "$sleeper" S

run "$program" --pid "$sleeper"
expect_status 0 "sleeping process"
expect_field "Process ID" "$sleeper" "sleeping process"
expect_field "Name" "$(ps -o comm= -p "$sleeper")" "sleeping process"
expect_field "State" "$(proc_state "$sleeper")" "sleeping process"
expect_field "Parent process ID" "$(ps -o ppid= -p "$sleeper" | trim)" "sleeping process"
expect_field "Parent process ID" "$$" "sleeping process"
expect_field "Threads" "$(ps -o nlwp= -p "$sleeper" | trim)" "sleeping process"
expect_field "Real user ID" "$(ps -o ruid= -p "$sleeper" | trim)" "sleeping process"
expect_field "Effective user ID" "$(ps -o euid= -p "$sleeper" | trim)" "sleeping process"
expect_field "Command line" "sleep 300" "sleeping process"
expect_field "Executable" "$sleep_binary" "sleeping process"
elapsed=$(field "Elapsed time" | sed -n 's/^\([0-9][0-9]*\)\.[0-9][0-9] seconds$/\1/p')
ps_elapsed=$(ps -o etimes= -p "$sleeper" | trim)
[ -n "$elapsed" ] || fail "sleeping process: Elapsed time: unexpected format <$(field 'Elapsed time')>"
[ $((elapsed - ps_elapsed)) -le 2 ] && [ $((ps_elapsed - elapsed)) -le 2 ] \
    || fail "sleeping process: Elapsed time $elapsed s differs from ps etimes $ps_elapsed s"

# --- Stopped ----------------------------------------------------------------

kill -STOP "$sleeper"
wait_for_state "$sleeper" T
run "$program" --pid "$sleeper"
expect_status 0 "stopped process"
expect_field "State" "T (stopped)" "stopped process"
kill -CONT "$sleeper"

# --- Command names that break naive parsers -------------------------------

ln -s "$sleep_binary" "$work/x) S (y"
"$work/x) S (y" 300 &
odd=$!
children="$children $odd"
wait_for_exec "$odd" "$sleep_binary"
wait_for_state "$odd" S
run "$program" --pid "$odd"
expect_status 0 "name with ') S ('"
expect_field "Name" "x) S (y" "name with ') S ('"
expect_field "State" "S (sleeping)" "name with ') S ('"
expect_field "Parent process ID" "$$" "name with ') S ('"
expect_field "Command line" "$(printf '%s' "$work/x) S (y" | sed 's/ /\\040/g') 300" "name with ') S ('"

newline_name=$(printf 'n\nl')
ln -s "$sleep_binary" "$work/$newline_name"
"$work/$newline_name" 300 &
newline_pid=$!
children="$children $newline_pid"
wait_for_exec "$newline_pid" "$sleep_binary"
run "$program" --pid "$newline_pid"
expect_status 0 "name with a newline"
expect_field "Name" 'n\012l' "name with a newline"
expect_field "Parent process ID" "$$" "name with a newline"

# --- Zombie -----------------------------------------------------------------

# The subshell starts a short sleep, then becomes "sleep 300", which never
# calls wait(): the short sleep stays a zombie until its parent exits.
(sleep 0.2 & exec sleep 300) &
holder=$!
children="$children $holder"
wait_for_exec "$holder" "$sleep_binary"
tries=0
zombie=""
until [ -n "$zombie" ]; do
    for candidate in $(ps -o pid= --ppid "$holder"); do
        if proc_state "$candidate" | grep -q '^Z'; then
            zombie=$candidate
        fi
    done
    tries=$((tries + 1))
    [ -n "$zombie" ] || [ "$tries" -lt 100 ] || fail "no zombie child of $holder appeared"
    [ -n "$zombie" ] || sleep 0.05
done
run "$program" --pid "$zombie"
expect_status 0 "zombie"
expect_field "State" "Z (zombie)" "zombie"
expect_field "Parent process ID" "$holder" "zombie"
expect_field "Command line" "unavailable (empty: kernel threads and zombies have none)" "zombie"
expect_field "Executable" "unavailable (no executable: kernel thread or zombie)" "zombie"
expect_field "Resident memory" "unavailable (no user address space: kernel thread or zombie)" "zombie"

# --- Threads ----------------------------------------------------------------

if command -v python3 >/dev/null 2>&1; then
    python3 -c 'import threading, time
for _ in range(3):
    threading.Thread(target=time.sleep, args=(300,), daemon=True).start()
time.sleep(300)' &
    threaded=$!
    children="$children $threaded"
    tries=0
    until grep -q '^Threads:[[:space:]]*4$' "/proc/$threaded/status" 2>/dev/null; do
        tries=$((tries + 1))
        [ "$tries" -lt 100 ] || fail "python3 did not start 3 threads"
        sleep 0.05
    done
    run "$program" --pid "$threaded"
    expect_status 0 "threads"
    expect_field "Threads" "4" "threads"
    expect_field "Threads" "$(ps -o nlwp= -p "$threaded" | trim)" "threads"
    thread_note="threads checked"
else
    thread_note="SKIPPED threads: python3 is not installed"
fi

# --- A process that no longer exists ----------------------------------------

sleep 0 &
gone=$!
wait "$gone" || true
run "$program" --pid "$gone"
expect_status 1 "exited process"
expect_field "Process" "unavailable (no such process: /proc/$gone does not exist)" "exited process"

# --- Invalid usage ----------------------------------------------------------

for argument in abc 0 -1 +5 '' ' 7' 2147483648 99999999999999999999; do
    run "$program" --pid "$argument"
    expect_status 2 "--pid '$argument'"
done
run "$program" --pid
expect_status 2 "--pid without a value"
run "$program" --pid 1 extra
expect_status 2 "extra argument"
run "$program" --verbose
expect_status 2 "unknown option"
run "$program" --help
expect_status 0 "--help"
[ "$output" = "usage: system-info [--pid PID]" ] || fail "--help: unexpected output <$output>"

# --- Permission -------------------------------------------------------------

if [ "$(id -u)" != 0 ] && [ "$(stat -c %u /proc/1)" != "$(id -u)" ]; then
    run "$program" --pid 1
    expect_status 0 "another user's process"
    expect_field "Executable" "unavailable (exe: permission denied)" "another user's process"
    [ -n "$(field 'Name')" ] || fail "another user's process: Name is missing"
    permission_note="permission checked"
else
    permission_note="SKIPPED permission: PID 1 belongs to this user, or running as root"
fi

# --- Error paths, using strace fault injection when strace is usable ------

if command -v strace >/dev/null 2>&1 && strace -o /dev/null true >/dev/null 2>&1; then
    run strace -o /dev/null -e trace=readlinkat -e inject=readlinkat:error=ESRCH "$program" --pid "$sleeper"
    expect_status 1 "process exits before readlinkat"
    expect_field "Executable" "unavailable (exe: process exited during inspection)" "process exits before readlinkat"
    expect_field "Name" "sleep" "process exits before readlinkat"

    run strace -o /dev/null -P /proc/uptime -e trace=openat -e inject=openat:error=EACCES "$program"
    expect_status 1 "/proc/uptime cannot be opened"
    expect_field "Uptime" "unavailable (/proc/uptime: Permission denied)" "/proc/uptime cannot be opened"
    expect_field "Elapsed time" "unavailable (/proc/uptime: Permission denied)" "/proc/uptime cannot be opened"
    field "Load average (1, 5, 15 min)" | grep -q '^[0-9]' \
        || fail "/proc/uptime cannot be opened: load average was not preserved"
    fault_note="fault injection checked"
else
    fault_note="SKIPPED fault injection: strace is not usable here"
fi

printf 'PASS: process and runtime report matches the running system (%s; %s; %s)\n' \
    "$thread_note" "$permission_note" "$fault_note"
