# Module 03 — Instructor Guide

> **Instructor-only.** This guide contains answers, real validation observations, hint
> ladders, root causes, a reference solution and assessment guidance. Learners should use
> it only after recording their own predictions, evidence and reasoning in the
> [learner guide](README.md) and the [worksheet](../../experiment-03-processes-runtime.md).

## 1. How to use this guide

- Release hints one level at a time, after the learner shows what they tried.
- Grade reasoning and evidence. Learners' PIDs, names and values will differ from the
  validation values below, and should.
- Never give learners board output. No BeagleBone Black was available when this module
  was written.
- Safety: learners must signal only processes they started. Intervene if anyone proposes
  `kill`, `pkill` or `killall` on processes they did not start, or `sudo` to get around an
  inspection error.

### Validation platform

Every observation labelled **validated** or **captured** comes from one workstation on
30 December 2026:

| Item | Value |
| --- | --- |
| Hardware as presented to Linux | x86-64, 16 logical CPUs, under the Microsoft hypervisor (WSL 2) |
| Kernel | `5.15.167.4-microsoft-standard-WSL2`; `CLK_TCK` 100 |
| Host distribution | Ubuntu 22.04.5: glibc 2.35, procps-ng 3.3.17, psmisc 23.4, strace 5.16, Python 3.10 |
| Container | Ubuntu 24.04.5 project image: glibc 2.39, procps-ng 4.0.4, psmisc 23.7, strace 6.8, running as the non-root `vscode` user |
| Docker | Docker Engine inside the WSL distribution, default security profile |

WSL 2 runs each distribution in its own PID namespace on a shared kernel. On the host
distribution, PID 1 was `systemd`, PID 2 was the WSL `init-systemd(Ub` process, and no
kernel threads were visible. A native Ubuntu host shows `kthreadd` as PID 2 and many
kernel threads.

### Validation status

| Item | Status |
| --- | --- |
| C code built with GCC (host and container) and Clang (container) using the project flags | Validated |
| `make test` on host and container: 35 meminfo parser cases, memory unit tests, 38 `stat` parser cases, 52 process and runtime unit checks, three integration scripts with `strace` fault injection | Validated |
| Integration check for another user's process (`/proc/1/exe` denied) | Validated on the host. **Skipped by design** in the container, where every process belongs to the learner |
| Every command block of the worksheet (Experiments 3.1–3.5), and the Stage 2, milestone-check, Stage 4.4, Experiment 3.7 and Scenario D blocks of the learner guide | Executed as written with `bash` on host and container |
| Experiment 3.6 (Docker commands) | Validated from the WSL host |
| Scenarios A–D evidence | Captured; Scenario B in a container with a `docker exec -u root` process |
| `proc-ancestry` reference solution (section 8) | Validated: GCC on host, Clang in the container, all pass-criteria rows |
| Behaviour of a `/proc/PID` directory descriptor after the process exits | Validated: `ESRCH` from `openat()` and `read()`; `ENOENT` when opening the path again |
| Native Ubuntu host: kernel threads, the `I` state, `kthreadd` as PID 2 | **Not tested.** No native host was available |
| A `D` state on demand | **Not demonstrated.** Creating one safely needs root or special hardware |
| `hidepid` mount options | **Not tested**; guidance follows proc(5) |
| VS Code Dev Container startup and its process tree | **Not tested.** Checks used `docker run` and `docker exec` with the project image. The claim that a Dev Container terminal's ancestry ends at a PPID-0 process that is not PID 1 is inferred from `docker exec` behaviour |
| BeagleBone Black (Experiment 3.8) | **Not tested** |
| Pilot learner timings | **Not measured**; the times below are estimates |
| GitHub Actions workflow `.github/workflows/ci.yml` | **Not yet run on GitHub.** Checked with `actionlint` (0 errors). The steps of both jobs were executed locally: the host job in a fresh `ubuntu:24.04` container as a non-root user (GCC 13.3 and Clang 18.1, all tests passing including the permission check), and the image job exactly as written |

## 2. Facilitating a pilot

| Activity | Typical time (estimate) |
| --- | --- |
| Stage 1 including the opening challenge | 45 min |
| Stage 2 | 75 min |
| Experiments 3.1–3.5 | 2.5 h |
| Stage 4: Milestones 1–5 | 1.5 h |
| Stage 4: Milestone 6 parser, W and T questions | 1–1.5 h |
| Stage 4: `proc-ancestry` | 45 min |
| Stage 5 (two scenarios) | 45–60 min |
| Stages 6 and 7, knowledge check | 60 min |
| **Essential total** | **about 10 h of learner time**: the rows above add up to 9 h 30 min – 10 h 15 min, including `proc-ancestry`. This is the estimate stated in the learner guide; check it against pilot timings |
| Experiments 3.6 and 3.7 | 45 min each |
| Experiment 3.8 | 1–2 h |

Issues to expect:

- **`pstree` missing.** Containers built before Module 03 lack `psmisc`. The fix is
  *Dev Containers: Rebuild Container*.
- **Everything belongs to the learner in the Dev Container.** The image's `USER` is
  `vscode`, so `/proc/1/exe` is readable there. Scenario B needs a host terminal or a root
  process started with `docker exec -u root`.
- **Orphans are not always adopted by PID 1.** On the WSL host, the orphans of Experiment
  3.2 were adopted by `Relay(2054)`, a child subreaper. On desktop sessions,
  `systemd --user` is commonly a subreaper. In the validation container, `bash` as PID 1
  adopted them. All are correct; the learner must explain the one observed.
- **The container's PID 1 has PPID 0**, and so has every `docker exec` process. Learners
  often call this a bug.
- **`$$` inside `( )`.** Learners expect it to change. It does not: `$$` is defined as
  the PID of the shell, not of the subshell (`$BASHPID` in bash gives the subshell's PID).
- **procps versions differ.** Traces of `ps -ef` opened `stat`, `status` and `cmdline`
  with procps-ng 3.3.17, and additionally `environ` and `ctty` with 4.0.4. `pgrep`
  opened `status` and `cmdline` with 3.3.17, and `stat`, `status`, `cmdline`, `cgroup` and
  `ctty` with 4.0.4. Accept any list that matches the learner's own trace.
- **Name comparisons for unusual names.** In Milestone 2, `pex` reads `Name:` from
  `status`, which the kernel escapes (a newline appears as `\n`), whereas `system-info`
  takes the name from `stat` and prints `\012`. The `compare` helper will show a difference
  for such names. That is expected, and a good discussion point.
- **Busy loops left running.** `jobs -l` and `kill` by PID. Remind learners that killing a
  parent does not kill its children.

## 3. Core model — the answer key

- **Program, process, thread.** A program is a file. A process is an executing instance
  with its own PID, address space, credentials and file descriptors. Threads are tasks that
  share one process's memory and descriptors; each has a TID. `getpid()` returns the thread
  group ID, so it is the same in every thread. `/proc/PID/task/TID` holds per-thread
  views. A TID can be opened as `/proc/TID`, although `ls /proc` does not list it
  (validated).
- **PID and PPID.** A PID identifies a process while it exists and is reused afterwards.
  PPID 0 means the kernel's own initial processes, or a parent outside the reader's PID
  namespace ([getppid(2)](https://man7.org/linux/man-pages/man2/getppid.2.html), NOTES).
- **States.** As listed in proc_pid_stat(5) and printed by `fs/proc/array.c`:
  `R (running)` (including runnable), `S (sleeping)`, `D (disk sleep)`, `T (stopped)`,
  `t (tracing stop)`, `X (dead)`, `Z (zombie)`, `P (parked)`, `I (idle)`. The `I` state
  (Linux 4.14) lets idle kernel threads wait without being shown as `D` or counted in the
  load average.
- **procfs.** A virtual filesystem whose files are generated by kernel code when they are
  read; `stat(2)` reports size 0. The format is the ABI; `struct task_struct` is not.
- **`stat` compared with `status`.** `stat` is one line of numbered fields for programs
  (`ps` uses it); the command name is printed raw with `%.64s` from a 64-byte buffer, so it
  can contain spaces, parentheses and newlines, and kernel threads can have names longer
  than 15 bytes. `status` is labelled and escapes the name. UIDs appear only in `status`.
- **`comm`, `cmdline` and `exe`.** `comm` is a per-thread name of at most 15 bytes for
  ordinary tasks. `execve()` sets it from the last component of the path passed to it, so
  a symbolic link's own name is used. `prctl(PR_SET_NAME)` changes the name of the
  calling thread only. Writing `/proc/self/task/TID/comm` can also change the name of
  another thread in the same thread group; a process outside that thread group cannot
  rename the thread this way ([proc_pid_comm(5)](https://man7.org/linux/man-pages/man5/proc_pid_comm.5.html)).
  `cmdline` is `argv` as stored in the process's memory: `argv[0]` is chosen by the caller
  (`exec -a`) and can be overwritten later. `exe` is the file the kernel loaded, with
  symbolic links resolved. Only `exe` identifies the program, and it needs ptrace access.
- **Access.** `stat`, `status` and `cmdline` are normally readable by all users. `exe`,
  `fd/`, `environ` and others need a ptrace access mode check
  (`PTRACE_MODE_READ_FSCREDS`); some `stat` fields read as 0 without it. The `hidepid`
  mount option can deny or hide other users' `/proc/PID` entirely.
- **Runtime.** `/proc/uptime` is boot-time including suspend (`ktime_get_boottime_ts64()`
  plus the time-namespace offset) and idle time summed over all possible CPUs
  (`fs/proc/uptime.c`). `/proc/loadavg`: exponentially damped averages of runnable plus
  uninterruptible tasks, not normalised by CPU count; the fourth field counts scheduling
  entities (threads); in a container the averages and counts are system-wide, while the
  last-PID field belongs to the reader's PID namespace (captured: `2/563 8` inside,
  `1/545 32141` on the host). `sysinfo().procs` equalled the `loadavg` total (500 = 500)
  and so counts threads, not processes, despite its comment.
- **Tools.** `ps` lists `/proc` with `getdents64()` and reads per-PID files; `ps aux`
  `%CPU` is lifetime CPU time divided by elapsed time ([ps(1)](https://man7.org/linux/man-pages/man1/ps.1.html));
  `top` uses deltas over its refresh interval; `uptime` reads `/proc/uptime` and
  `/proc/loadavg` (traced in both procps versions).

## 4. Validation observations

Directory descriptor after exit (small C program, host):

| Moment | `openat(dirfd, "stat")` | `readlinkat(dirfd, "exe")` | `cmdline` |
| --- | --- | --- | --- |
| alive | readable | ok | readable |
| zombie (killed, not reaped) | readable, state `Z` | `ENOENT` | 0 bytes |
| reaped | `ESRCH` | — | `ESRCH` |
| `open("/proc/PID")` again after reaping | `ENOENT` | | |
| `read()` on a `stat` descriptor opened before the reap | `ESRCH` | | |

`comm`, `cmdline` and `exe` (validated on host and container): `exec -a my-fake-name sleep`
kept `comm` `sleep`, with `argv[0]` `my-fake-name`; starting `sleep` through a link named
`linkname-is-long-xyz` gave `comm` `linkname-is-lon` and `exe` `/usr/bin/sleep`;
`prctl(PR_SET_NAME, "renamed-by-prctl")` gave `comm` `renamed-by-prct`, which `pgrep`
matched, while `exe` stayed the Python interpreter; a thread renamed itself
`worker-thread` while the main thread stayed `python3`; writing another process's
`/proc/PID/comm` as the same user failed with `EINVAL`.

Other observations:

- **Deleted executable:** `/proc/PID/exe` read `/tmp/m3exp/mysleep (deleted)`.
- **Wall-clock start time:** `btime + starttime / CLK_TCK` matched `ps -o lstart` to the
  second.
- **Idle and uptime:** idle/uptime was 15.9 on a 16-CPU system that was mostly idle.
- **Process counter:** 100 runs of `/bin/true` raised `processes` by 102 in the container
  (system-wide counter; other activity adds to it).
- **Load:** two unpinned busy loops for 60 s raised the 1-minute load from 0.12 to 1.31,
  with 12 % system-wide utilisation (2 of 16 CPUs). Four loops pinned to CPU 0 for 65 s
  raised it from 0.56 to 3.08, with 6 % utilisation and 24.9 `%CPU` each (Scenario D).
- **Python target (Experiment 3.4, container):** `Name: python3`, first argument `python3`,
  `exe` `/usr/bin/python3.12`; `Threads: 4`; four `task/` entries; TID 86 not listed by
  `ls /proc` but `/proc/86` exists with `Tgid: 84`; descriptor 3 pointed to
  `/usr/lib/os-release`, because `/etc/os-release` is a symbolic link (Module 01).
- **Test discrimination.** A naive `sscanf("%ld (%63[^)]) %c %ld ...")` parser failed 20 of
  38 parser cases, and the real program built with it failed the integration test at the
  `x) S (y` process. The Scenario C `strtok()` parser failed 25 of 38.

## 5. Common misconceptions and how to detect them

| Misconception | Typical evidence in a submission | Corrective question |
| --- | --- | --- |
| Program = process | "sleep is PID 4242" | "What is PID 4242 after you start a second sleep?" |
| PID is permanent | Scripts that store PIDs for later use | "What would your script do after PID reuse?" |
| `/proc` is on disk | "The file says size 0, so it is empty" | "Then where did `wc -c` get its bytes?" |
| `R` means busy | Diagnosing CPU problems from one `ps` snapshot | "What does `R` mean for the `grep` that reads its own status?" |
| Load = CPU % | "Load 3 on 16 CPUs means 300 %" | "What does the load count, and is it divided by anything?" |
| Snapshots stay true | Combining fields from several reads without comment | "What could change between your two reads?" |
| `kill -9` removes zombies | Logs that "killed the zombie" | "What does a signal do to a process that has already exited?" |

## 6. Stage answers and expected reasoning

### Opening challenge

Count the numeric directories in `/proc` (`ls /proc | grep -c '^[0-9]'`); read `Name:`,
`Uid:` and `PPid:` in each `status`; the shell is the process whose PID equals `$$`, or the
parent of `/proc/self`; uptime is `/proc/uptime`; the `Pid:` line changes because each
`cat` is a new process and `/proc/self` follows the reader. Learners who count threads, or
who forget that `ls` itself was a process, earn credit if they notice it later.

### Stage 1 predictions

1. Two processes running one program: same executable, name and command line; different
   PIDs, start times and possibly states.
2. No: `$$` is the shell; `/proc/self` in `cat` is `cat`.
3. The shell (`$$`), unless the shell `exec`s the command.
4. What it obtained, then "exited during inspection", with a failure exit status.
5. In the Dev Container: the container's first process, with PPID 0.
6. `S`: it is waiting for input.
7. 4.0 on 4 CPUs is about fully loaded on average; on 1 CPU it means about four tasks
   competing for one CPU, or waiting in `D`. Strong answers add that load alone cannot
   distinguish CPU demand from I/O waits.

### Stage 2

- `grep ... /proc/self/status` shows `grep`'s own status. `$$` does not change in a
  subshell because the shell defines it as the PID of the invoking shell.
- `getpid()` cannot fail; `getppid()` returns 0 across PID namespaces; with glibc 2.25 and
  later every call is a system call (Milestone 1 trace shows each call).
- `stat` vs `status`: `status` is easier for people; `stat` is easier to parse *if* you
  follow the last-`)` rule, gives the related fields in one read, and has a fixed numeric
  layout that `ps` relies on.

### Experiment 3.1

Validated (container, shell as PID 1): `grep` read its own status (PID 11, PPID 1);
`readlink /proc/self` printed 12 then 13; the child shell printed `$$=14`; `whoami-pid`
reported different PIDs on each run and the shell as its parent. Under `strace`, the
program's parent was `strace`, which is itself a good discussion point. A strong
explanation classifies `$$` (shell variable), `getpid()` (system call), `/proc/self`
(procfs magic link resolved per reader).

### Experiment 3.2

Expected: `sh` has the two `sleep`s as children; after `kill "$parent"`, the `sleep`s
survive with a new PPID, the adopting process being PID 1, a subreaper, or the
container's PID 1 (validated: `Relay(2054)` on the WSL host; `bash` PID 1 in the
container). `ps -o pid,ppid,comm -p 1` shows PPID 0. A strong answer explains that the
children did not receive a signal, why they were re-parented, and recognises a subreaper.

### Experiment 3.3

Validated: `S` with 0.0 `%CPU` for `sleep`; `T (stopped)` after `SIGSTOP`, back to `S`
after `SIGCONT`; the busy loop showed `R` in five of five samples on an idle 16-CPU
system (on a loaded or single-CPU system some samples may still show `R`, since `R`
includes runnable); `grep` sees itself as `R`; the zombie had state `Z`, `Threads: 1`, no
`VmRSS`, a 0-byte `cmdline` and an `exe` that `readlink` could not read (`ENOENT`);
`kill -9` left it unchanged; ending its parent removed it. Look for: state is
instantaneous; zombies hold only a PID and exit status; the fix is the parent.

### Experiment 3.4

See the Python observation in section 4. Expected disagreements: the executable resolves
the `python3` symbolic link; the file descriptor resolves `/etc/os-release`; threads appear
in `task/`, not in `ls /proc`; fields 14 and 15 (`utime`, `stime`) of the busy loop grew by
about 100 ticks per second while field 3 stayed `R`. A strong answer notes that agreement
with `ps` checks parsing, not kernel data, and that no procfs read gives an atomic snapshot
of a whole process, although `stat` gives several fields from one read.

### Experiment 3.5

Validated: idle/uptime 15.9 with 16 CPUs; boot time from `btime` matched `uptime -s`;
`processes` rose by 102 for 100 programs; load rose gradually (0.12, 0.54, 0.86, 1.11, 1.31
over 60 s) with 12 % utilisation. The load rises slowly because it is an exponentially
damped average recalculated about every 5 seconds. In a container, all of these are
system-wide values.

### Experiments 3.6–3.8

- **3.6:** see section 3. PPID 0 for `docker exec` processes: their parent is outside the
  container's PID namespace. The `root` `sleep` is the process whose `exe` and `fd` the
  `vscode` user cannot inspect.
- **3.7:** `awk '{print $14}'` is safe only because `sh` has no space in its name. The
  measured value was 99 % of one CPU, while `ps` showed 100 `%CPU` (lifetime average of a
  process that was busy its whole life). For a multi-threaded process the result can exceed
  100 %.
- **3.8:** accept only board evidence. Expect a single Cortex-A8 CPU: `nproc` 1, so a load
  of 1.0 means the CPU was busy on average.

## 7. Build answers

### Milestones — evaluation

| Milestone | Must show | Common mistakes |
| --- | --- | --- |
| 1 | Parent equals the shell's PID; explanation that both calls always succeed; one `getpid` system call per call (glibc 2.35 and 2.39) | Checking `getpid() < 0`; claiming the C library caches PIDs on current glibc |
| 2 | Labels matched at line start; strict PID validation with exit 2; missing process gives exit 1 | `strstr()`; `atoi()` accepting `12abc`; reading `Uid:` as one number |
| 3 | `read()` loop and byte count; `\040` inside arguments; truncation marker; empty file handled | Treating the buffer as a string; replacing every `'\0'` with a space so that the last one becomes a trailing space; ignoring a missing final `'\0'` |
| 4 | Uses the length returned by `readlink()`; distinguishes `EACCES`, `ENOENT` and `ESRCH`; `(deleted)` observed | Printing an unterminated buffer; treating `EACCES` as a crash or a fatal error |
| 5 | Values between two readings; formats as specified | Using `float`; ignoring malformed input |
| 6 | Own parser passing 38 cases; whole program built with it; two design differences argued | Copying `src/proc_stat.c`; `strtok()`; `sscanf("%s")` for the name |

A parser copied from `src/proc_stat.c` earns no implementation credit. Typical legitimate
differences: using `strtol()`/`strtoull()` with explicit sign and `endptr` checks instead
of a digit loop; scanning the fields with an index array; using `memrchr()`-style search
on a length instead of `strrchr()`.

### W1–W8

- **W1.** With full paths, the process could exit between two opens and its PID be reused,
  so the report could mix two different processes. A directory descriptor stays bound to
  the original process; after it exits, `openat()` and `read()` fail with `ESRCH`
  (validated), never silently reading another process.
- **W2.** `stat` gives state, PPID, threads and start time from one read, in the format
  `ps` uses; it has no UIDs, which only `status` provides.
- **W3.** procfs files report size 0 and are generated on read; only end-of-file marks
  their end. When the buffer is full, the function tries to read one more byte: if it gets
  one, the file was truncated.
- **W4.** Exit status 0: `exe` permission denied, `exe` missing (zombie, kernel thread),
  empty command line, missing `VmRSS`. These are correct answers about the process.
  Exit status 1: no such process, `ESRCH` from any file, malformed `stat`, missing `Uid:`
  line, unreadable `/proc/uptime`, `sysconf()` failure, any other error. `ESRCH` means the
  report is incomplete and possibly inconsistent; a permission denial is the system's
  policy, reported accurately.
- **W5.** `VmRSS:<TAB><blanks>N kB` has exactly the `/proc/meminfo` line form, and the
  parser matches fields by exact name and skips overlong lines such as long `Groups:`
  lists. The man pages describe `VmRSS` as inaccurate because of a kernel scalability
  optimisation, and point to `smaps_rollup` for accurate values.
- **W6.** `strtod()` depends on the locale's decimal separator and accepts signs, spaces,
  `inf`, `nan` and hexadecimal; binary floating point cannot represent most two-decimal
  values exactly, so printing can change the last digit.
- **W7.** `starttime × 100 / CLK_TCK` gives hundredths of a second after boot; elapsed time
  is the current uptime minus that. `sysconf()` returns −1 on failure. Hard-coding 100 is a
  classic bug; a wrong rate scales the start time, and may make it later than the uptime,
  which the program reports as unavailable.
- **W8.** It must work for any PID, and using `stat` keeps the PPID consistent with the
  other fields from the same read.

### T1–T4

- **T1.** `readlinkat` `ESRCH`: only `Executable` changed (`process exited during
  inspection`), exit 1. `/proc/uptime` `EACCES`: `Uptime`, `Idle time` and the process's
  `Elapsed time` unavailable, load averages kept, exit 1. Degrade field by field and
  signal failure: the right behaviour.
- **T2.** `system-info --pid`: `openat("/proc/PID", O_DIRECTORY)`, then `openat()`
  relative to it for `stat`, `status` (read twice: once for UIDs, once for `VmRSS` after
  `fseek()`), `cmdline`, `readlinkat()` for `exe`, and `/proc/uptime`. No `getdents64()`:
  it does not list `/proc`. `ps` needs `getdents64()` to discover PIDs.
- **T3.** Injection forces the error path at a chosen system call, deterministically. It
  does not prove that the real kernel returns that error at that point (the directory
  descriptor experiment shows that separately), nor the timing of real races.
- **T4.** Agreement with `ps` proves that the program parses and labels the same procfs
  data as independent code. It cannot detect wrong kernel data, or a misunderstanding that
  both share. Sources that do not depend on procfs: `$$` and `$!` (the shell's own record
  of PIDs from `fork()`), `id -ru` and `id -u` (system calls), `readlink -f` of the program
  file (filesystem), the command line and process names that the test itself chose, and
  the exit statuses.

### Stretch — wall-clock start time

`btime + starttime / CLK_TCK`. Up to a second off, because `btime` is whole seconds and the
division truncates. `btime` is derived from the current wall clock minus the time since
boot, so if the clock is stepped (manually or by NTP) the computed start time moves too.

## 8. Independent challenge — reference solution

`proc-ancestry` is **essential**: it is required for completion and supplies the evidence
for the rubric's Independent challenge category. A learner who skips it cannot score in
that category and has not completed the module.

Validated with GCC (host) and Clang (container) using the project flags, with
`src/proc_stat.c` as the parser. It produced every pass-criteria result; the chain ended at
`systemd` (PID 1, PPID 0) on the WSL host and at the container's PID 1 in the container.

```c
/*
 * proc-ancestry: print a process and its ancestors, one per line, from
 * /proc/PID/stat, up to the process whose parent is 0.
 */

#include "proc_stat.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define MAX_DEPTH 1024
#define STAT_SIZE 2048

static int parse_pid(const char *text, long *pid)
{
    long value = 0;

    if (*text == '\0') {
        return -1;
    }
    for (; *text != '\0'; text++) {
        if (*text < '0' || *text > '9' || value > (INT_MAX - (*text - '0')) / 10) {
            return -1;
        }
        value = value * 10 + (*text - '0');
    }
    if (value == 0) {
        return -1;
    }
    *pid = value;
    return 0;
}

/* Read /proc/PID/stat into text. Returns 0 or an errno value. */
static int read_stat(long pid, char *text, size_t size)
{
    char path[64];
    size_t used;
    FILE *stream;

    snprintf(path, sizeof path, "/proc/%ld/stat", pid);
    stream = fopen(path, "r");
    if (stream == NULL) {
        return errno;
    }
    used = fread(text, 1, size - 1, stream);
    if (ferror(stream)) {
        int error = errno;

        fclose(stream);
        return error != 0 ? error : EIO;
    }
    fclose(stream);
    text[used] = '\0';
    if (used == size - 1 || strlen(text) != used) {
        return EOVERFLOW;
    }
    return 0;
}

static void print_name(const char *name)
{
    for (; *name != '\0'; name++) {
        unsigned char c = (unsigned char)*name;

        if (c < 0x20 || c == 0x7f || c == '\\') {
            printf("\\%03o", (unsigned int)c);
        } else {
            putchar(c);
        }
    }
}

int main(int argc, char *argv[])
{
    long visited[MAX_DEPTH];
    long pid = (long)getpid();
    int depth;

    if (argc > 2 || (argc == 2 && parse_pid(argv[1], &pid) != 0)) {
        fprintf(stderr, "usage: proc-ancestry [PID]  (PID: decimal, 1 to %d)\n", INT_MAX);
        return 2;
    }

    for (depth = 0; depth < MAX_DEPTH; depth++) {
        char text[STAT_SIZE];
        struct proc_stat fields;
        enum proc_stat_status status;
        int error;
        int i;

        for (i = 0; i < depth; i++) {
            if (visited[i] == pid) {
                fprintf(stderr, "proc-ancestry: process %ld appears twice; the processes changed while being read\n", pid);
                return 1;
            }
        }
        visited[depth] = pid;

        error = read_stat(pid, text, sizeof text);
        if (error != 0) {
            fprintf(stderr, "proc-ancestry: process %ld: %s\n", pid,
                    (error == ENOENT || error == ESRCH) ? "no longer exists" : strerror(error));
            return 1;
        }

        status = proc_stat_parse(text, &fields);
        if (status != PROC_STAT_OK || fields.pid != pid) {
            fprintf(stderr, "proc-ancestry: /proc/%ld/stat: %s\n", pid,
                    status != PROC_STAT_OK ? proc_stat_status_text(status) : "reports another PID");
            return 1;
        }

        printf("%ld %ld %c ", fields.pid, fields.ppid, fields.state);
        print_name(fields.comm);
        putchar('\n');

        if (fields.ppid == 0) {
            return 0;
        }
        pid = fields.ppid;
    }

    fprintf(stderr, "proc-ancestry: more than %d ancestors\n", MAX_DEPTH);
    return 1;
}
```

Grading (10 points):

- 4 — every pass-criteria row, with evidence;
- 2 — uses the learner's own parser and never splits `stat` on spaces;
- 2 — robust failure handling: exited process, loop guard, usage errors on standard error;
- 2 — explanation of where the chain ends on host and container, and of PPID 0.

Deduct heavily for a program that loops forever, crashes, or prints a chain that ends
before PPID 0 without an error.

## 9. Debugging scenarios

### Scenario A — "The process disappeared"

- **Hint ladder:** look at ELAPSED and at the command (`sh -c 'sleep 2'`); reproduce with a
  short-lived process; think about PID reuse and the directory descriptor.
- **Root cause:** none in procfs. The PID was valid when `pgrep` ran (`ps` showed it,
  ELAPSED 0); the process exited about 2 seconds later, before `ls` ran.
- **Corrective action:** treat "no such process" as a normal outcome meaning "the process
  is gone". Identify a process by more than its PID: record its start time (field 22) with
  the PID and compare both later, or hold a directory descriptor (or a pidfd, Linux 5.3 and
  later) for the duration of the inspection. Never retry the same PID later: it may then
  belong to another process.
- **Verification:** reproduce with `sh -c 'sleep 2' &`; `system-info --pid` reports
  `no such process` with exit status 1.
- **Common incorrect conclusions:** "procfs is broken"; "`pgrep` returned a wrong PID";
  "retry until the directory appears".

### Scenario B — "Permission denied for some processes"

- **Hint ladder:** different files have different access rules; read proc_pid_exe(5);
  consider what `exe` and `fd/` could reveal about a root daemon.
- **Root cause:** a deliberate protection. Reading `exe` and the `fd/` directory requires a
  ptrace access mode check (`PTRACE_MODE_READ_FSCREDS`), which an unprivileged user passes
  only for processes with matching credentials. `status`, `stat` and `cmdline` are readable
  by everyone by default. Process 7 runs as UID 0; the shell runs as UID 1001.
- **With `hidepid`:** `hidepid=1` (or `noaccess`) would also deny `status` and `cmdline` of
  other users' processes; `hidepid=2` (or `invisible`) would hide the `/proc/PID` directory
  itself, so the tool would report "no such process" for a process that exists.
- **Corrective action:** report `unavailable (permission denied)` for the affected fields,
  keep the rest, and do not treat it as a tool failure (W4). Never "fix" this with `sudo`.
- **Verification:** `readlink /proc/1/exe` on a host fails as an unprivileged user, while
  the same command on one's own process succeeds; `system-info --pid 1` on the host prints
  `Executable: unavailable (exe: permission denied)` with exit status 0 (validated).
- **Common incorrect conclusions:** "procfs is inconsistent"; "the file is corrupt"; "run
  the tool as root".

### Scenario C — "Our tool reports nonsense for one process"

- **Hint ladder:** count the spaces in the name; number the fields of the real `stat` line;
  `strtol()` returns 0 when there is no number.
- **Root cause:** `strtok()` split the name `my app` into two tokens, so every later field
  shifted by one: the state came from `app)` (`a`), the PPID from `S` (0, unchecked), the
  thread count from field 19, the nice value (0), and the start time from field 21, which
  is always 0 since Linux 2.6.17, so the elapsed time equals the uptime. The name was cut to
  `my`. The parser returns `PROC_STAT_OK` and never validates, so the program exits with
  status 0: a silent error.
- **Captured test result:** 13 cases passed, 25 failed: five name cases (`') S ('`, a
  space, a final `)`, `((sd-pam))`, a newline), the 64-byte name that it should reject,
  and all 19 validation cases (malformed text, separators, signs, overflow). It happens to
  pass the empty and 63-byte names.
- **Corrective action:** locate the name with the last `)`, then parse each later field
  strictly, checking every conversion; or replace the code with a parser that meets the
  project's contract.
- **Verification:** `make test-proc-stat` with the fixed parser; `system-info --pid` for
  `my app` and `x) S (y` processes agrees with `ps`; then `make clean all` to rebuild with
  the reference parser.
- **Common incorrect conclusions:** "the kernel's `stat` is corrupted"; "add a special case
  for spaces"; "use `sscanf("%s")`".

### Scenario D — "Load average 3 means the CPU is overloaded"

- **Hint ladder:** what the load counts and what it is not divided by; per-CPU utilisation;
  four tasks on CPU 0.
- **Root cause:** a misinterpretation. The load average counts runnable (and
  uninterruptible) tasks. Four busy tasks pinned to CPU 0 make the load climb towards 4,
  while the other 15 CPUs are idle: system-wide utilisation was 6 %, and each task got a
  quarter of one CPU (`%CPU` 24.9). One CPU was saturated because of the CPU affinity, not
  because the server was too small.
- **Other high-load, idle-CPU case:** many tasks in `D`, for example waiting for slow or
  failing storage or an unreachable network file system; `procs_blocked` would be high.
- **Corrective action:** compare the load with `nproc`; measure utilisation over an
  interval, per CPU; check `procs_blocked` and per-process states; check affinity and
  cpusets (Module 02).
- **Verification:** the reproduction gives a load near 4 with low system-wide utilisation;
  removing the `taskset` lets the four loops spread over four CPUs. The learner command
  pins to the first CPU in `Cpus_allowed_list`, not to CPU 0: under `--cpuset-cpus=2,3`,
  `taskset -c 0` failed with `Invalid argument`, while the learner command pinned all
  four loops to CPU 2 (validated). On a 1-CPU system there is no idle CPU to contrast;
  accept an explanation instead.
- **Common incorrect conclusions:** "load 3 = 300 %"; "buy a bigger server"; "the server
  needs more memory".

## 10. Knowledge-check answers

1. **b.** a confuses processes and threads; c and d confuse a program with a process.
2. Four directories, one per thread including the main thread; `getpid()` returns the same
   value, the thread group ID, in every thread; `gettid()` differs.
3. `$$` is the shell (500). `/proc/self` resolves for the reader, `grep`, a child process
   (512).
4. 0: its parent, the container runtime, is outside the container's PID namespace
   (getppid(2), NOTES).
5. No: a zombie has already exited, so signals have no effect. Its parent must call
   `wait()`, or exit so that PID 1 or a subreaper adopts and reaps it. Fix or end the
   parent.
6. Nothing reliable: a state is instantaneous. Use CPU time (`utime` and `stime`) over an
   interval.
7. The name in field 2 can contain spaces and parentheses. `my app` shifts every later
   field by one, so the state becomes `a` and the PPID is wrong; a name containing `) S (`
   fools a parser that stops at the first `)`.
8. Arguments are separated by `'\0'`, so a C string ends at the first argument; arguments
   may contain spaces; and the content may lack a final `'\0'` if the process changed it.
9. `exe` requires a ptrace access mode check, `status` does not. Report the field as
   unavailable (permission denied), keep the other fields, and do not fail.
10. `ps` `%CPU` is total CPU time divided by the process's lifetime: a process that was busy
    for half its life and is now asleep shows about 50 %.
11. The board: 1.0 on 1 CPU means fully used on average; 8.0 on 32 CPUs is about a quarter.
    You also need utilisation over an interval, the number of `D` tasks, the distribution
    over CPUs (affinity), and the trend across the 1, 5 and 15 minute values.
12. Not impossible: idle time is summed over all CPUs. 15000 / 1000 means about 15 CPUs'
    worth of idle time, consistent with a mostly idle system of 16 or more CPUs. On a
    single-CPU system it would be impossible.
13. With 2 CPUs and `procs_running 1` (likely the reader itself), a load of about 4 comes
    mostly from the 4 blocked tasks in `D`, not from CPU demand. It has lasted about
    15 minutes (all three averages are similar). Process 812 is in `D` with a low lifetime
    `%CPU`. Hypotheses: a storage stall (slow or failing flash, a full or remounted file
    system, a hung network file system) or a driver problem; process 812 may be a victim
    rather than the cause. Next commands, for example: repeated
    `grep State /proc/812/status` over time; `ps -eo pid,stat,wchan:32,comm` filtered for
    `D`; `cat /proc/812/wchan`; `vmstat 1` or two samples of the `iowait` column of
    `/proc/stat`; `dmesg` for I/O errors. Cannot conclude: that 812 causes the problem,
    that the CPUs are busy, or anything about the trend beyond what the averages imply.

## 11. Explain stage — follow-up questions

Choose two:

- "Your `ps` shows PID 1 with PPID 0. Is that an error?"
- "If I run `cat /proc/self/status` twice, why does the PID change?"
- "Why does `ps` need to parse field 2 so carefully? Show me a name that would break it."
- "Your tool printed `permission denied` but exited with status 0. Justify that."
- "Load average 2 on this machine: busy or not? What else do you need?"
- "How do you know your C program and `ps` are not both wrong?"

A strong answer cites the learner's own evidence and separates the kernel's data, the
interface, and the tool's interpretation. A weak answer recites commands.

## 12. Assessment guidance

The categories and weights come from the [Project 01 rubric](../../assessments/rubric.md)
and are unchanged.

| Category (points) | Strong (about full marks) | Adequate (about 70 %) | Insufficient (below 50 %) |
| --- | --- | --- | --- |
| Conceptual (15) | Program, process, thread, PID reuse, PPID 0, states and load all correct | Minor confusion, corrected | "Process = program"; "R = busy" |
| Exploration (15) | Every interface classified with a cross-check; traces support claims about `ps` | One or two unsupported claims | Commands without interpretation |
| Experiments (15) | Predictions first; all five experiments with observations, explanations and independent verification | Thin analysis in one or two | Copied output, no predictions |
| C implementation (20) | Milestones 1–6 pass; own parser passes all 38 cases and runs in `system-info`; W1–W8 and T1–T4 correct | Parser passes with minor robustness gaps, or some W answers weak | Parser copied, crashes, or splits on spaces |
| Debugging (15) | Scenario C and another, hypothesis-driven, reproduced and verified | One scenario thin | Conclusions without evidence |
| Explanation (10) | Clear diagram with real values; demonstration in time; follow-ups answered | Mostly clear, with prompting | Confuses interface, tool and kernel |
| Independent challenge (10) | See section 8 | | |

The pass thresholds are unchanged: 70/100 overall, 14/20 for C and 10/15 for debugging.
Do not award C marks for a program that merely compiles and prints values.

## 13. Narration script for a demonstration video (about 4 minutes)

Record on your own system and use your real values. The values in brackets are from the
validation system; do not present them as universal.

1. **The question** *(screen: an empty terminal)*. "Something on this device is slow, and
   I know nothing about it. What is running, and how do I know?"
2. **Processes are numbers in /proc** *(screen: `ls /proc | head`, then `sleep 600 &` and
   `ps -o pid,ppid,stat,comm -p $!`)*. "Every running process is a directory named by its
   PID. This sleep is [PID 4242], its parent is my shell, and it is sleeping: state S."
3. **Where ps gets it** *(screen: the `strace ... ps -ef` summary)*. "ps lists /proc with
   getdents64 and reads stat, status and cmdline for every PID. It is just a reader."
4. **Why parsing matters** *(screen: a process named `x) S (y`; `cat /proc/PID/stat`;
   then the colleague's parser output)*. "The name is chosen by whoever named the file.
   Split this line on spaces and the state becomes 'a' and the parent becomes 0, with exit
   status 0. The name ends at the last parenthesis."
5. **My tool** *(screen: `./build/system-info --pid PID`, then the readlinkat fault
   injection)*. "My program opens the process directory once, so it can never read another
   process by mistake. When the process vanishes mid-inspection, it reports what it got
   and fails loudly."
6. **Runtime** *(screen: four pinned busy loops, `cat /proc/loadavg`, `nproc`)*. "Load
   [3.08] on [16] CPUs, and the machine is [6 %] busy. Load counts waiting tasks; it is
   not a percentage."
