# Module 02 — Instructor Guide

> **Instructor-only.** This guide contains answers, real validation observations, hint
> ladders, root causes, a reference solution and assessment guidance. Learners should use
> it only after recording their own predictions, evidence and reasoning in the
> [learner guide](README.md).

## 1. How to use this guide

- Release hints one level at a time, after the learner shows what they tried.
- Grade reasoning and evidence. Learners' values will differ from the validation values
  below, and should.
- Never give learners board output. No BeagleBone Black was available when this module
  was written.

### Validation platform

Every observation labelled **validated** comes from one workstation on 29 December 2026:

| Item | Value |
| --- | --- |
| Hardware as presented to Linux | Intel Core i7-11850H, x86-64, under the Microsoft hypervisor (WSL 2) |
| Kernel | `5.15.167.4-microsoft-standard-WSL2` |
| Host distribution | Ubuntu 22.04.5: glibc 2.35, coreutils 8.32, procps-ng 3.3.17 |
| Container | Ubuntu 24.04.5 project image: glibc 2.39, coreutils 9.4, procps-ng 4.0.4 |
| Docker | Docker Engine inside the WSL distribution; **cgroup v1** (`cgroupfs` driver). The host uses a hybrid layout: `/sys/fs/cgroup` is tmpfs, with cgroup2 only at `/sys/fs/cgroup/unified` |

### Validation status

| Item | Status |
| --- | --- |
| C code built with GCC (host and container) and Clang (container) using the project flags | Validated |
| `make test` (39 parser checks in 35 isolated cases, unit tests, both integration scripts, fault injection) on host and container | Validated |
| Every command in Experiments 2.1 and 2.2; Stage 4 tracing and fault injection; `cpu-list-count` | Validated on host and container |
| Experiment 2.3 with cgroup **v1** files | Validated |
| Experiment 2.3 with cgroup **v2** files (`cpu.max`, `cpuset.cpus.effective`, `memory.max`, `memory.current`, `memory.events`) | **Not validated.** No cgroup v2 environment was available; guidance follows the kernel documentation |
| coreutils 9.8+ `nproc` honouring cgroup v2 quotas | **Not validated**; from the coreutils 9.8 release notes |
| Docker Desktop, native Ubuntu host, Arm hosts | **Not tested** |
| BeagleBone Black (Experiment 2.4, board memory challenge) | **Not tested** |
| VS Code Dev Container startup | **Not tested**; container checks used `docker run` with the project image |

## 2. Facilitating a pilot

| Activity | Typical time |
| --- | --- |
| Stage 1 | 30 min |
| Stage 2 | 60 min |
| Experiments 2.1 and 2.2 | 2 h |
| Stage 4 (tracing, parser, breaking, challenge) | 2–2.5 h |
| Stage 5 (two or three scenarios) | 45–60 min |
| Stages 6 and 7, knowledge check | 45 min |
| **Essential total** | **about 7–8 h of learner time**, the estimate stated in the learner guide; check it against pilot timings |
| Experiment 2.3 | 1.5 h |
| CPU utilisation activity | 45 min |
| Experiment 2.4 and the board challenge | 1–2 h |

Issues to expect:

- `docker` is not available inside the Dev Container. Experiment 2.3 and the controlled
  steps of Scenarios A and C run from a host terminal.
- On cgroup v1, the v2 file names do not exist. That is an environment difference, not a
  learner error.
- Some distributions and runtimes mount `/tmp` as tmpfs. A file written there is stored in
  memory and, inside a container, is charged to the container's memory limit. Experiment
  2.2 Part C and Experiment 2.3 step 4 therefore require learners to check the directory
  with `stat -f -c %T` and `df -h` first, and to skip the write if no disk-backed directory
  is available. Do not let learners write the test file to tmpfs.
- On WSL 2 the boot `Memory:` line reported only 4124088K free of 16601724K physical: WSL
  starts small and adds memory later. Do not use WSL boot numbers to explain
  free-memory behaviour.
- The parser test harness runs each case in a child process. "CRASHED with signal 11"
  means the learner's parser crashed on that input.

## 3. Core model — the answer key

**CPUs**

- Linux schedules on **logical CPUs**: one per hardware thread. Every core has at least one
  hardware thread, and with SMT it has two or more, so a count of logical CPUs is not a
  count of cores. What Linux reports as a "package" on an SoC is platform-dependent.
- `possible`, `present` and `online` are kernel masks; online CPUs are a subset of present
  ones, which are a subset of possible ones. `offline` lists CPUs that are not online,
  including those above the kernel limit. The file is an empty line when there are none.
- Topology IDs are platform identifiers. `die_id`, `cluster_id` and others exist only
  where the architecture defines them; `thread_siblings_list` and `core_siblings_list`
  are deprecated names for `core_cpus_list` and `package_cpus_list`.
- **System-wide:** sysfs masks, `/proc/cpuinfo`, `lscpu`, `getconf` and
  `sysconf(_SC_NPROCESSORS_*)`. **Per process:** `sched_getaffinity()`, which is what
  `nproc` uses, and `Cpus_allowed_list`. **Per cgroup:** `cpuset.cpus.effective`, and
  `cpu.max` for time.
- A task may run only on CPUs that are online, in its cgroup's effective cpuset and in its
  affinity mask (CPU selection). A quota is a separate restriction: it limits CPU *time*
  per period, not which CPUs may be used (CPU bandwidth). Diagram 1 shows the two as
  separate branches.
- `_SC_NPROCESSORS_CONF` and `_SC_NPROCESSORS_ONLN` were added to POSIX in 2024. glibc
  reads sysfs: the `online` file for ONLN; a scan of `/sys/devices/system/cpu` (glibc 2.35)
  or the `possible` file (glibc 2.39) for CONF. When `online` cannot be opened, it falls
  back to counting `cpuN` lines in `/proc/stat`.

**Memory**

- `MemTotal` is the RAM the page allocator manages: physical memory minus reservations.
  The boot line `Memory: <free>K/<physical>K available (... <reserved>K reserved ...)`
  computes "reserved" as physical − managed − CMA (`mem_init_print_info()` in
  `mm/mm_init.c`).
- `sysinfo()` and `/proc/meminfo` use the same `si_meminfo()` counters: `totalram` is
  MemTotal, `freeram` is MemFree (`NR_FREE_PAGES`), `sharedram` is Shmem, and `bufferram`
  is Buffers. sysinfo(2)'s structure comment "Available memory size" for `freeram` is
  misleading.
- The kernel's `do_sysinfo()` converts values to bytes and sets `mem_unit` to 1 when RAM
  plus swap fits in `unsigned long`. Otherwise `mem_unit` stays at the page size, which
  happens on 32-bit systems with 4 GiB or more of RAM plus swap.
- "kB" in `/proc/meminfo` means 1024 bytes (`show_val_kb()` shifts page counts by
  `PAGE_SHIFT - 10`).
- `Cached` includes `Shmem` (tmpfs and shared memory), so the two must not be added.
  tmpfs and shared-memory pages are swap-backed: they cannot be dropped like clean file
  cache, only swapped out, and only if swap is available; without swap they generally stay
  resident until the data is released. `MemAvailable` (`si_mem_available()` in `mm/show_mem.c`) adds
  free pages minus reserves, part of the file LRU lists (which exclude swap-backed pages)
  and part of reclaimable slab. A learner who computes "available" as `MemFree` + `Cached`
  is wrong.
- glibc computes `_SC_PHYS_PAGES` and `_SC_AVPHYS_PAGES` from `sysinfo()`, so
  `_AVPHYS_PAGES` means free pages, **not** MemAvailable. Neither query is POSIX.
- `free` parses `/proc/meminfo`. Its "used" column is total − free − buff/cache in procps
  3.3.17, but total − available in procps 4.0.4 (both validated); "buff/cache" is
  Buffers + Cached + SReclaimable.
- Docker under cgroup v1 or v2 without a `/proc` virtualisation layer shows the machine's
  `/proc/meminfo` inside containers. The limit appears only in cgroup files.

## 4. Validation observations

**CPU (validated):**

| Observation | Host (glibc 2.35) | Container (glibc 2.39) |
| --- | --- | --- |
| `lscpu` | 16 CPUs, on-line 0-15, 2 threads/core, 8 cores/socket, 1 socket, hypervisor Microsoft | same |
| sysfs | `kernel_max` 255; possible, present, online `0-15`; offline empty | same |
| cpu0 topology | No `cluster_id`. `core_cpus_list` `0-1`; `package_cpus_list` `0-15` | same |
| Distinct (package, core) pairs | 8 | 8 |
| `getconf` CONF and ONLN | 16 and 16 | 16 and 16 |
| `nproc`, `nproc --all` | 16, 16 | 16, 16 |
| `taskset -c 0`: `nproc`, `getconf` ONLN | 1, 16 | 1, 16 |
| `OMP_NUM_THREADS=2 nproc` | 2 | 2 |
| `--cpuset-cpus=0,1 --cpus=0.5` | — | `lscpu` 16; `nproc` 2; `nproc --all` 16; `getconf` 16; `Cpus_allowed_list` `0-1`; v1 `cpu.cfs_quota_us` 50000, `cpu.cfs_period_us` 100000; `cpuset.effective_cpus` `0-1` |
| `taskset -c 0,2` inside a `0,1` cpuset | — | `Cpus_allowed_list` `0` |

**Memory (validated; values in kB unless stated):**

| Observation | Value |
| --- | --- |
| `MemTotal` | 16208208 kB = 16597204992 bytes = `sysinfo().totalram` = `_PHYS_PAGES` × 4096 |
| `mem_unit` | 1 |
| Boot line (host `dmesg`) | `Memory: 4124088K/16601724K available (18452K kernel code, 2648K rwdata, 9668K rodata, 2016K init, 1776K bss, 400560K reserved, 0K cma-reserved)` |
| `dmesg` in the container | `Operation not permitted` |
| `grep Cached` | also matches `SwapCached` |
| `free` "used" | 3.3.17: 2222784 = total − free − buffers − (Cached + SReclaimable); 4.0.4: total − available |
| Page cache, 256 MiB write on host | MemFree 13352444 → 13080816; MemAvailable 13638136 → 13632544; Cached 496804 → 759216; Shmem unchanged; after `rm`: MemFree 13350112, Cached 497436 |
| Container `--memory=256m` | `free -h` 15Gi total; MemTotal 16208208; v1 `memory.limit_in_bytes` 268435456 |
| Container `--memory=128m`, 300 MiB written | Usage held at 127 MiB; `memory.failcnt` rose from 0 to 18642 and then 49453; cache charged about 125 MiB; no process killed; MemTotal still the host's |

**Fault injection (validated):**

| Injection | Result |
| --- | --- |
| `sysinfo` `EFAULT` | Total, free and swap lines unavailable; available still printed; exit 1 |
| `-P /proc/meminfo` `openat` `ENOENT` | Available unavailable; the other lines printed; exit 1 |
| `getconf _NPROCESSORS_ONLN` with the 3rd `openat` failing | glibc falls back to `/proc/stat` and prints 16 (both glibc versions) |

## 5. Common misconceptions

| Misconception | Why it is wrong | Evidence that corrects it |
| --- | --- | --- |
| "16 CPUs means 16 cores." | SMT doubles the logical CPUs on this system | 8 distinct (package, core) pairs |
| "`nproc` is wrong because `lscpu` says more." | They answer different questions | `taskset -c 0` changes only `nproc` |
| "`getconf _NPROCESSORS_ONLN` is what my process can use." | It is system-wide | Same value under `taskset` |
| "`--cpus=0.5` means half a CPU is visible." | Quota limits time, not CPUs | Every CPU count stays the same |
| "`MemFree` is the memory I can still use." | The page cache is reclaimable | Page-cache experiment: MemAvailable stayed flat |
| "`freeram` / `_AVPHYS_PAGES` are MemAvailable." | Both are free pages | Part B rows 4 and 5 |
| "`free` and `/proc/meminfo` confirm each other." | `free` parses `/proc/meminfo` | `strace free` |
| "`sysinfo()` fields are bytes." | They are units of `mem_unit` | sysinfo(2); `test_memory_units.c` |
| "kB means 1000 bytes." | In `/proc/meminfo` it means 1024 | `MemTotal` × 1024 = `totalram` exactly |
| "A container sees its limit in `free`." | System-wide counters are not namespaced | Scenario C |
| "MemTotal is the DRAM on the board." | Reservations come first | Boot `Memory:` line |
| "Every topology file exists everywhere." | They are architecture-dependent | No `cluster_id` on the validation system |

## 6. Stage answers and expected reasoning

### Stage 1 predictions

1. Not necessarily; logical CPUs include SMT threads.
2. Yes; `/proc/cpuinfo` is architecture-dependent.
3. No; only online CPUs are scheduled.
4. Yes, through cpusets or affinity, and a quota can limit time as well.
5. Free memory has been used for the page cache, which can be reclaimed.
6. Firmware, device carve-outs, the kernel image and early reservations are excluded from
   MemTotal.
7. `free` reads the system-wide `/proc/meminfo`; the limit is a cgroup setting.

Give full credit for a wrong prediction that is reasoned and later corrected with evidence.

### Stage 2

The learner should notice `SwapCached` in the `grep Cached` output. In the unit drill,
`free -b` matches MemTotal × 1024 exactly on the validation system. `Gi` is 2³⁰ bytes, and
GB (10⁹) is about 7.4 % smaller per unit. Learners should identify MemAvailable as an
estimate, and MemAvailable and the topology files as optional.

### Experiment 2.1

Predictions P2, P3 and P4 are answered by 2.1-1, 2.1-3 and 2.1-4 below; grade them on
reasoning.

- **P1/2.1-1:** On the validation system everything reports 16 online CPUs; 8 cores ×
  2 threads, as presented by the hypervisor. A strong answer says that a VM's topology is
  what the hypervisor presents, not physical evidence of the host.
- **2.1-2:** possible > present means hotplug slots; present > online means CPUs offline.
  Neither occurred on the validation system.
- **2.1-3:** `nproc` and `Cpus_allowed_list` changed, while `getconf` did not. The traces
  show `sched_getaffinity` for `nproc`, and an `openat` of `/sys/devices/system/cpu/online`
  for `getconf`.
- **2.1-4:** Code must test for each file and handle its absence; `cluster_id` was absent.
- **2.1-5:** x86 has `core id`, `siblings` and `flags`; other architectures use different
  fields. Accept a correct citation of proc_cpuinfo(5).
- **2.1-6:** Use the CPUs available to the process (`nproc` or affinity), and adjust for a
  cgroup quota if there is one. Memory or I/O may also limit useful parallelism.

### Experiment 2.2

- **P5:** Exact match: 16597204992 on the validation system.
- **P6/row 4:** Close to MemFree, because glibc uses `freeram`.
- **Row 5:** `freeram` × `mem_unit` matches MemFree.
- **Row 6:** "buff/cache" ≈ Buffers + Cached + SReclaimable.
- **Row 7:** 3.3.17 uses formula 7b; 4.x uses 7a.
- **P7/2.2-2:** Cached rises by about the file size and MemFree falls by about the same,
  while MemAvailable barely moves. Deleting the file reverses it. An alert on MemFree would
  be a false alarm.
- **2.2-1:** MemAvailable is an estimate; most other fields are counters. MemAvailable and
  some fields are optional.
- **2.2-3:** None of the three is independent; they share kernel counters.
- **2.2-4:** "total", "free", "shared" and "available" are read directly; "used" and
  "buff/cache" are derived.
- **2.2-5:** `mem_unit` was 1 here. On a 32-bit system whose RAM plus swap does not fit in
  32 bits, `mem_unit` is the page size, and code that ignores it underreports by a factor
  of 4096.
- **2.2-6:** For example, physical DRAM capacity or the container's limit.

### Experiment 2.3

**Validated on cgroup v1:** the cpuset is visible to `nproc` and `Cpus_allowed_list` only.
The quota (`cpu.cfs_quota_us` 50000 per 100000 µs) is invisible to coreutils 9.4 `nproc`
and to every CPU count. All memory interfaces show the host, and only
`memory.limit_in_bytes` shows the limit. When more file data was written than the limit
allowed, the cgroup's page cache was reclaimed at the limit, `failcnt` rose, and nothing
was killed, because clean page cache is reclaimable.

**Expected on cgroup v2 (not validated):** `cpu.max` shows `50000 100000`,
`cpuset.cpus.effective` shows `0-1`, `memory.max` shows `268435456`, and the `max`
counter in `memory.events` rises during the controlled change. With coreutils 9.8 or
later, `nproc` may report fewer CPUs because of the quota. If a learner's cgroup v2
results differ from this, investigate with them; do not mark them wrong.

The commands in step 3 assume the container's own cgroup files appear directly under
`/sys/fs/cgroup`, which holds for the documented Docker setup. On a host, in a nested
hierarchy or under another runtime, the learner must resolve the path: take the cgroup
path from `/proc/self/cgroup`, remove the mount's root (field 4 of the cgroup line in
`/proc/self/mountinfo`), and look under the mount point. The rule is valid only when the
mount root is an ancestor of the cgroup path in the same visible hierarchy; cgroup
namespaces and bind-mounted subtrees can break it. If the paths cannot be matched, the
learner should report the location as unresolved rather than construct a guessed path.
On the validation system (v1),
both the cgroup path and the mount root were `/docker/<id>`, so the files were directly
under each controller's mount point. A "No such file" result at the example path is not
proof that the interface is absent.

Good answers to "how should a program size itself" check affinity, then the cgroup CPU
quota and the memory limit, and fall back to system-wide values only when no limit is set.
`system-info` itself does none of this: it reports a system-wide kernel view only, and
learners should say so when they compare it with the cgroup files.

### CPU utilisation activity

- Counters are cumulative since boot, so utilisation needs the difference between two
  samples divided by the elapsed ticks.
- `account_guest_time()` in `kernel/sched/cputime.c` adds guest time to `user` (or `nice`)
  as well as to `guest`, so summing all columns counts it twice.
- proc_stat(5) calls `iowait` unreliable: the CPU is idle while a task waits for I/O, and
  the value can even decrease.
- `steal` is time the hypervisor gave to other guests.
- The totals are summed over all CPUs, so 1 % of 16 CPUs is about 16 % of one CPU.

The validation system, idle, showed 16 busy and 1589 idle ticks over 1 s with
`CLK_TCK` 100 and 16 CPUs.

### Experiment 2.4

Grade only with board evidence. The AM335x is a single Cortex-A8 core, so expect one
logical CPU and an Arm-specific `/proc/cpuinfo`, but accept what the learner actually
captured and check that it is plausible. Expect MemTotal below 512 MiB. A strong answer
accounts for part of the gap with the boot `Memory:` line (kernel code, data, reserved,
CMA) and any `reserved-memory` nodes, and labels any remainder as unexplained. On a 32-bit
board, `mem_unit` is likely to be 1, because RAM plus swap is usually far below 4 GiB.
The learner must report what they observed rather than this expectation.

## 7. Build answers

### Walkthrough W1–W8

- **W1.** `sysconf()` returns −1 for both errors and indeterminate values, and leaves
  `errno` unchanged for the latter. Without clearing it, a stale `errno` from an earlier
  call would turn "indeterminate" into a false error.
- **W2.** An indeterminate value is a valid answer from the system ("cannot tell"), not a
  failure of the request.
- **W3.** `sysconf()` exposes CPU counts portably (POSIX.1-2024). `sysinfo()` gives typed
  totals with no parsing. MemAvailable exists only in `/proc/meminfo`. All three are
  system-wide sources: the program reports a kernel view of the system, not the process's
  effective budget (affinity, cpuset, CPU quota and memory limit are not reported).
- **W4.** The fields are counts of `mem_unit` bytes. With `mem_unit` 1, ignoring it is
  invisible; the unit test exercises `mem_unit` 4096, 0 and overflow directly.
- **W5.** Multiplying first could overflow before the check, which for unsigned values
  silently wraps.
- **W6.** A missing MemAvailable prints "unavailable (MemAvailable is not reported by this
  kernel)" and exit status 0 (optional field). An `fopen` failure prints the `errno` text,
  and the exit status becomes 1, because a source failed.
- **W7.** Only `uname: <error>` is printed, then `main` returns 1. Keeping it preserves
  Module 01's fault-injection lesson and its tests.
- **W8.** It matches MemFree. Evidence: `freeram` × `mem_unit` from the trace equals MemFree
  × 1024 within snapshot drift, and the kernel source sets it from `NR_FREE_PAGES`.

### Guided parser — evaluation

A passing `make test-meminfo MEMINFO_IMPL=...` is necessary but not sufficient. Also check:

- the parser is the learner's own work: it differs in structure from `src/meminfo.c`, and
  the learner can explain each branch;
- `make clean test MEMINFO_IMPL=...` passes, so the parser works inside the program;
- the written design comparison is sound. Typical differences: `strtoull()` with
  sign checks instead of a digit loop; reading with `getline()`; stopping at the first
  match instead of detecting duplicates.

As a check of the tests' discriminating power, a naive `strstr()` and `sscanf("%llu")`
parser failed **19 of 35** cases during validation, including a crash on the line without
a colon.

Common mistakes:

- substring matching, so that `SwapCached` matches `Cached`;
- `strtoull()` accepting `-5` and wrapping it;
- forgetting the unit check;
- writing `*bytes` before validation is complete;
- re-reading the tail of an overlong line as a new line;
- returning "not found" on a read error.

### Breaking it — T1–T4

- **T1.** See the fault-injection table in section 4. A good diagnostic tool reports
  every source it can and signals failure with its exit status.
- **T2.** glibc falls back to `/proc/stat`. A library API can hide several sources and
  fallbacks, so trace before you assume.
- **T3.** On the validation host: the CPU directory scan (CONF), the `online` file (ONLN),
  a `sysinfo` call and `/proc/meminfo`. Page size uses no system call, because it comes
  from the auxiliary vector.
- **T4.** `getconf` uses the same `sysconf()`, so it checks wiring only. `/proc/meminfo`
  shares counters with `sysinfo()`, so it detects unit and scaling bugs but not wrong
  kernel counters.

## 8. Independent challenge — reference solution

Validated with GCC and Clang using the project flags; it produced the learner pass-table
results exactly on host and container.

```c
/*
 * Module 02 independent challenge - instructor reference solution.
 * Count the CPUs in a Linux cpulist, such as /sys/devices/system/cpu/online.
 */

#include <stdio.h>
#include <string.h>

#define DEFAULT_PATH "/sys/devices/system/cpu/online"
#define MAX_CPU_NUMBER 1048575UL
#define LINE_BUFFER_SIZE 8192

/* Parse one decimal CPU number at *p and advance *p past it. */
static const char *parse_cpu_number(const char **p, unsigned long *number)
{
    unsigned long value = 0;

    if (**p < '0' || **p > '9') {
        return "expected a CPU number";
    }
    while (**p >= '0' && **p <= '9') {
        value = value * 10 + (unsigned long)(**p - '0');
        if (value > MAX_CPU_NUMBER) {
            return "CPU number is too large";
        }
        (*p)++;
    }

    *number = value;
    return NULL;
}

/* Count CPUs in "N" and "N-M" entries separated by commas, in increasing order. */
static int count_cpulist(const char *text, unsigned long *count, const char **problem)
{
    const char *p = text;
    unsigned long total = 0;
    unsigned long next_allowed = 0;

    if (*p == '\0') {
        *count = 0;
        return 0;
    }

    for (;;) {
        unsigned long start;
        unsigned long end;

        *problem = parse_cpu_number(&p, &start);
        if (*problem != NULL) {
            return -1;
        }
        end = start;
        if (*p == '-') {
            p++;
            *problem = parse_cpu_number(&p, &end);
            if (*problem != NULL) {
                return -1;
            }
            if (end < start) {
                *problem = "range ends before it starts";
                return -1;
            }
        }
        if (start < next_allowed) {
            *problem = "entries overlap or are not in increasing order";
            return -1;
        }

        total += end - start + 1;
        next_allowed = end + 1;

        if (*p == '\0') {
            break;
        }
        if (*p != ',') {
            *problem = "unexpected character";
            return -1;
        }
        p++;
    }

    *count = total;
    return 0;
}

int main(int argc, char *argv[])
{
    const char *path = (argc > 1) ? argv[1] : DEFAULT_PATH;
    char line[LINE_BUFFER_SIZE];
    const char *problem = NULL;
    unsigned long count = 0;
    size_t length;
    FILE *file;

    file = fopen(path, "r");
    if (file == NULL) {
        perror(path);
        return 2;
    }

    if (fgets(line, sizeof line, file) == NULL) {
        if (ferror(file)) {
            perror(path);
            fclose(file);
            return 2;
        }
        line[0] = '\0';
    }
    fclose(file);

    length = strlen(line);
    if (length > 0 && line[length - 1] == '\n') {
        line[length - 1] = '\0';
    } else if (length == sizeof line - 1) {
        fprintf(stderr, "%s: line is too long\n", path);
        return 2;
    }

    if (count_cpulist(line, &count, &problem) != 0) {
        fprintf(stderr, "%s: malformed CPU list: %s\n", path, problem);
        return 2;
    }

    printf("%s: %lu CPU(s)\n", path, count);
    return 0;
}
```

**Real-interface results (validated):**

| Source | Host | Container with `--cpuset-cpus=0,1` |
| --- | --- | --- |
| `online`, `possible`, `present` | 16 each | 16 each |
| `offline` | 0 | 0 |
| `Cpus_allowed_list` | 16 | 2 |
| `taskset -c 0,2` `Cpus_allowed_list` | 2 | 1 (CPU 2 is outside the cpuset) |
| cgroup v1 `cpuset.effective_cpus` | 16 | 2 |

**Scoring (10 points):**

- 4 — all pass-table cases correct, including the error cases;
- 3 — robustness: overflow is impossible, the long-line case is handled, no crash, clear
  messages;
- 3 — the real-interface explanation separates system-wide from per-process counts.

The stretch task is a bonus only within the 10 points. Deduct heavily for a parser that
accepts overlapping or unordered entries, or that crashes.

## 9. Debugging scenarios

### Scenario A — "`lscpu` shows more CPUs than `nproc`"

- **Hint ladder:**
  1. Read both manual pages.
  2. Compare `Cpus_allowed_list` with `online`.
  3. Run `taskset -c 0 nproc`.
  4. Check `OMP_NUM_THREADS`.
  5. Read the cgroup cpuset file.
- **Root cause:** none; both tools are correct. The captured evidence comes from a
  container started with `--cpuset-cpus=0,1`. `lscpu` and `getconf` report the system's
  online CPUs, while `nproc` reports the process's affinity (`sched_getaffinity`).
- **Diagnostic action:** use `nproc` (or the affinity mask) for job counts, and check the
  cgroup CPU quota separately.
- **Verification:** `Cpus_allowed_list` shows `0-1`, and the cgroup cpuset file shows
  `0-1`. A controlled run with `taskset` reproduces the symptom.
- **Common incorrect conclusions:** "nproc is broken"; "14 CPUs are offline"; "the
  container has its own kernel"; "`--cpus` hides CPUs".

### Scenario B — "Free memory looks low"

- **Hint ladder:**
  1. Calculate percentages.
  2. Compare MemFree with MemAvailable.
  3. Reproduce with the page-cache experiment.
  4. Consider trends.
- **Root cause:** none from this evidence. MemFree is 3.6 % but MemAvailable is 62 %;
  Cached (56 %) holds most of the difference, and most of it is reclaimable page cache. A
  strong answer notes that this depends on how much of `Cached` is `Shmem`, which the
  evidence does not show, and that `MemAvailable` already accounts for that.
- **Diagnostic action:** monitor MemAvailable and swap activity over time, and look for
  steady growth of a process's memory (Module 03) or of `SUnreclaim`. Out-of-memory events
  in the kernel log would show real pressure.
- **Verification:** the page-cache experiment reproduces low MemFree with MemAvailable
  unchanged.
- **Common incorrect conclusions:** "a leak"; "drop caches to fix it"; "add swap"; "Cached
  is memory used by applications".

### Scenario C — "The container reports more memory than its limit"

- **Hint ladder:**
  1. `free` reads `/proc/meminfo`.
  2. The kernel is shared, so its system-wide counters are too.
  3. Find the cgroup limit file.
  4. Run the controlled 300 MiB write.
- **Root cause:** none; the limit is enforced but not shown by system-wide interfaces.
  The captured evidence: `free` 15Gi, MemTotal 16208208 kB, v1 `memory.limit_in_bytes`
  268435456.
- **Diagnostic action:** a program inside the container should read `memory.max` (v2), or
  the v1 equivalent, and use the smaller of the limit and the system values.
- **Verification:** the controlled write in a 128 MiB container held usage at 127 MiB,
  and `failcnt` (v1) or the `max` count in `memory.events` (v2) rose.
- **Common incorrect conclusions:** "the limit is ignored"; "the container has its own
  RAM"; "`sysinfo()` will show the limit".

### Advanced challenge — embedded board memory discrepancy

Accept explanations only with evidence: the boot `Memory:` line (kernel code, data,
reserved, CMA), `reserved-memory` nodes, `CmaTotal`, or `mem=` on the kernel command line.
On the validation system, physical 16601724K − reserved 400560K = 16201164K, which is
within about 7 MB of MemTotal 16208208 kB; the remainder is plausibly init memory freed
after boot (2016K) and other late releases. That is an x86 VM example, not board data.

## 10. Knowledge-check answers

1. **b.** a ignores SMT; c ignores affinity and cpusets; d confuses sockets with CPUs.
2. **c.** a and b are disproved by `getconf` (16 online); d contradicts kernel sharing.
3. Any of CPUs 0–3, up to 50 ms of CPU time per 100 ms period, which on average is half of
   one CPU, spread over those CPUs.
4. Not from this snapshot: 60 % is available. Check MemAvailable over time, swap activity,
   and out-of-memory events.
5. None: `free` parses `/proc/meminfo`, and both share counters with `sysinfo()`.
6. No and no. `freeram` and `_AVPHYS_PAGES` are both free pages (MemFree). Evidence:
   Experiment 2.2 rows 4 and 5, and the kernel's `si_meminfo()`.
7. On systems where RAM plus swap does not fit in `unsigned long` bytes (32-bit with
   ≥ 4 GiB), `mem_unit` is the page size. On 64-bit systems the kernel normalises it to 1.
8. 2048 × 1024 = 2,097,152 bytes. Treating kB as 1000 gives 2,048,000.
9. For example: the kernel image and early reservations (boot `Memory:` line);
   device-tree `reserved-memory` or CMA regions (`/proc/device-tree`, `CmaTotal`); a
   `mem=` boot option (`/proc/cmdline`).
10. At most 256 MiB is charged to it. `MemTotal` is the system-wide counter; the limit is a
    cgroup setting.
11. −1 can mean an unsupported option or an indeterminate limit, with `errno` unchanged.
    Validated examples: `_SC_XOPEN_STREAMS` and `_SC_TRACE` returned −1 with `errno` 0 on
    both validation systems; `_SC_CHILD_MAX` returned −1 with `errno` 0 in the container
    (no process limit set) but 63286 on the host. An invalid name returned −1 with
    `EINVAL`. Accept any example the learner demonstrates.
12. The counters are cumulative, so a rate needs a difference. Guest time is already
    included in user or nice (`account_guest_time()`).

## 11. Explain stage — follow-up questions

Choose two of these questions:

- "Can the number of online CPUs differ from the number of physical cores? Show me with
  your evidence."
- "Can a container use several CPUs and still be CPU-time limited? Which file shows it?"
- "Why is `MemAvailable` more useful than `MemFree` for deciding whether to start a job?"
- "Does `sysinfo().freeram` mean the same as `MemAvailable`? Prove it."
- "Why can a board's reported RAM be lower than its DRAM? What evidence would you collect?"
- "Your test compares `system-info` with `getconf`. What does that comparison not prove?"

A strong answer names whose view each number represents (system, cgroup or process),
cites the learner's own evidence, and states the limits. A weak answer recites commands.

## 12. Assessment guidance

The categories and weights come from the [Project 01 rubric](../../assessments/rubric.md)
and are unchanged.

| Category (points) | Strong (about full marks) | Adequate (about 70 %) | Insufficient (below 50 %) |
| --- | --- | --- | --- |
| Conceptual (15) | CPU chain and memory model correct; container limits understood | Minor confusion, corrected | "CPUs = cores" or "MemFree = available" |
| Exploration (15) | Every interface classified by type, mechanism and view; unit drill correct | One or two misclassifications | Commands without interpretation |
| Experiments (15) | Predictions first; traces support mechanisms; calculations shown; Part C explained | Calculations present, thin analysis | Copied output, no analysis |
| C implementation (20) | W1–W8 and T1–T4 correct; own parser passes all cases; sound design comparison | Parser passes with minor robustness gaps | Parser copied, crashes, or the program cannot be built with it |
| Debugging (15) | Scenario A and B or C hypothesis-driven, reproduced and verified | One scenario thin | Conclusions without evidence |
| Explanation (10) | Clear, evidence-cited; follow-up questions answered | Mostly clear, with prompting | Confuses views or layers |
| Independent challenge (10) | See section 8 | | |

The pass thresholds are unchanged: 70/100 overall, 14/20 for C and 10/15 for debugging.
Do not award C marks for a program that merely compiles and prints numbers. A parser
copied from `src/meminfo.c` earns no implementation credit for that part.

## 13. Narration script for a demonstration video (about 4 minutes)

Record on your own system and use your real values. The values in brackets below are from
the validation system; do not present them as universal.

1. **CPU topology** *(screen: `lscpu`, then the Part B topology loop)*. "lscpu says 16 CPUs
   [validation system]. But look at the topology: CPUs 0 and 1 share a core. This is 8
   cores with 2 hardware threads each, as presented by the hypervisor. 'CPU' in Linux
   means logical CPU."
2. **System versus process** *(screen: `nproc`, then `taskset -c 0 nproc`, then
   `taskset -c 0 getconf _NPROCESSORS_ONLN`)*. "Same machine, different answers. nproc asks
   which CPUs this process may use; getconf asks how many are online. When they differ,
   ask which question you need answered."
3. **Memory state** *(screen: the Experiment 2.2 Part C snapshots)*. "I write a 256 MiB
   file. MemFree drops by about 265 MiB, Cached rises by 256, and MemAvailable barely moves
   [validation system]. Low free memory is the page cache doing its job, not a leak."
4. **Container limits** *(screen: `free -h` and the cgroup limit file inside a limited
   container)*. "This container is limited to 256 MiB, yet free shows the whole machine.
   free reads system-wide counters; the limit lives in the cgroup. A program that sizes
   itself from /proc/meminfo inside a container will get it wrong."
5. **The C application** *(screen: `./build/system-info`, then the `sysinfo` fault
   injection)*. "Each line comes from a deliberately chosen source: sysconf for CPUs,
   sysinfo scaled by mem_unit for totals, and /proc/meminfo, parsed by field name, for
   MemAvailable. When I make sysinfo fail, the tool still reports what it can and returns
   a failure status."
