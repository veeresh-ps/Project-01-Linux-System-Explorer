# Module 02 Worksheet — CPU and Memory Inventory

| | |
| --- | --- |
| **Status** | Essential. Experiments 2.1 and 2.2, done in one Linux environment, complete the experiment requirement of [Module 02](modules/02-cpu-memory/README.md). |
| **Platforms** | Container-compatible, Ubuntu-host compatible and BeagleBone-compatible. Board-specific additions are in Module 02, Experiment 2.4. |
| **Time** | About 60 minutes for each experiment |
| **Answers** | Not in this worksheet. Record your own reasoning first. |

Before you start, read Module 02 Stages 1 and 2, record your Stage 1 predictions, and
create your evidence file:

```sh
mkdir -p evidence/local
cp evidence/templates/experiment.md evidence/local/experiment-02-container.md
```

Use `-host`, `-wsl`, `-vm` or `-beaglebone` instead of `-container` if you work
elsewhere. Record in the **Environment** section where the shell runs, the date, and
whether `OMP_NUM_THREADS` or `OMP_THREAD_LIMIT` is set (`env | grep OMP_`).

---

## Experiment 2.1 — CPU inventory

### Engineering question

How many logical CPUs does this system have, how many are online, how many may this
process use, and how are they arranged into cores and packages?

### Objective

- Record the configured, present and online CPUs and the processor details.
- Reconstruct the topology from sysfs and compare it with `lscpu`.
- Compare the system-wide view with the current process's view, and prove each mechanism.

### Prerequisites

- Module 02 Stages 1 and 2 read.
- `strace` available for Part D (it is in the Dev Container).

### Initial conditions

Do not change CPU affinity except where a step tells you to, and do not take CPUs offline.
No root access is needed.

### Predict first

- **P1.** Will `getconf _NPROCESSORS_ONLN`, `nproc` and the number of `processor` entries
  in `/proc/cpuinfo` all agree here? Why?
- **P2.** How many hardware threads per core do you expect, and how will you prove it from
  sysfs rather than from `lscpu`?
- **P3.** Under `taskset -c 0`, which of `nproc`, `getconf _NPROCESSORS_ONLN` and
  `Cpus_allowed_list` will change?
- **P4.** Which topology files do you expect to be missing on your architecture?

### Procedure

**Part A — system-wide inventory**

```sh
lscpu
lscpu -e=CPU,CORE,SOCKET,ONLINE
for f in kernel_max possible present online offline; do
    printf '%-10s [%s]\n' "$f" "$(cat /sys/devices/system/cpu/$f)"
done
getconf _NPROCESSORS_CONF
getconf _NPROCESSORS_ONLN
grep -c '^processor' /proc/cpuinfo
```

**Part B — topology from sysfs**

```sh
ls /sys/devices/system/cpu/cpu0/topology/
for cpu in /sys/devices/system/cpu/cpu[0-9]*; do
    t=$cpu/topology
    printf '%-6s package=%-3s core=%-3s core_cpus=%s\n' "${cpu##*/}" \
        "$(cat "$t/physical_package_id" 2>/dev/null || echo n/a)" \
        "$(cat "$t/core_id" 2>/dev/null || echo n/a)" \
        "$(cat "$t/core_cpus_list" 2>/dev/null || cat "$t/thread_siblings_list" 2>/dev/null || echo n/a)"
done
```

From this output, count by hand the distinct `(package, core)` pairs and the logical CPUs
in each pair.

**Part C — this process's view**

```sh
nproc
nproc --all
nproc --version | head -n 1
grep Cpus_allowed_list /proc/self/status
taskset -c 0 nproc
taskset -c 0 getconf _NPROCESSORS_ONLN
taskset -c 0 grep Cpus_allowed_list /proc/self/status
OMP_NUM_THREADS=1 nproc
```

**Part D — prove the mechanisms**

```sh
LC_ALL=C strace -f -e trace=openat,sched_getaffinity nproc
LC_ALL=C strace -f -e trace=openat,sched_getaffinity getconf _NPROCESSORS_ONLN
LC_ALL=C strace -f -e trace=openat,sched_getaffinity getconf _NPROCESSORS_CONF
```

Ignore the `openat` lines for `ld.so.cache` and `libc.so.6`; they belong to program
start-up.

### Observation table

| Question | Source | Your value, or exact error | System-wide or this process? |
| --- | --- | --- | --- |
| Architecture and model | `lscpu` | | |
| Possible, present, online, offline | sysfs | | |
| Configured CPUs | `getconf _NPROCESSORS_CONF` | | |
| Online CPUs | `getconf _NPROCESSORS_ONLN` | | |
| `processor` entries | `/proc/cpuinfo` | | |
| Threads per core, cores per socket, sockets | `lscpu` | | |
| Distinct cores counted by hand | sysfs Part B | | |
| Missing topology files | sysfs Part B | | |
| Available to this process | `nproc` | | |
| Installed | `nproc --all` | | |
| Allowed CPUs | `Cpus_allowed_list` | | |
| Under `taskset -c 0` | `nproc`, `getconf`, `Cpus_allowed_list` | | |
| With `OMP_NUM_THREADS=1` | `nproc` | | |
| Mechanism of each tool | Part D traces | | |

### Analysis questions

- **2.1-1.** How many physical cores and how many threads per core does your evidence
  support? Which sources agree? If you are in a VM or WSL 2, what are you actually
  describing?
- **2.1-2.** Did `possible`, `present` and `online` differ? What would each kind of
  difference mean?
- **2.1-3.** Under `taskset -c 0`, which values changed and which did not? Use your Part D
  traces to explain why.
- **2.1-4.** Which topology files are missing on your system, and what must code that
  reads them do?
- **2.1-5.** Which `/proc/cpuinfo` fields would you expect to be different on another
  architecture? Cite [proc_cpuinfo(5)](https://man7.org/linux/man-pages/man5/proc_cpuinfo.5.html).
- **2.1-6.** A build system must choose how many parallel jobs to run. Which number
  should it use, and what could still make that number too high?

---

## Experiment 2.2 — Memory inventory

### Engineering question

How much memory does Linux manage here, how much is unused, how much could new
applications obtain, and how do the tools derive their numbers?

### Objective

- Compare `free`, `/proc/meminfo`, `sysinfo()` and `sysconf()` on your system.
- Convert units from your own readings and find which tool computes what.
- Observe the page cache moving memory between categories in a safe, controlled change.

### Prerequisites

- Experiment 2.1 completed.
- `make` builds `./build/system-info`.
- At least 300 MiB free in a disk-backed directory; Part C shows how to check one.

### Initial conditions

Memory values change between reads. Run the commands of each part close together, and
compare dynamic values only within one part. `MemTotal` and `SwapTotal` do not change
while the system runs.

### Predict first

- **P5.** Will `free -b` show exactly `MemTotal × 1024` as its total?
- **P6.** Is `getconf _AVPHYS_PAGES` × page size closer to `MemFree` or to `MemAvailable`?
- **P7.** If you write a 256 MiB file, which of `MemFree`, `MemAvailable` and `Cached` will
  change, and by roughly how much?

### Procedure

**Part A — collect**

```sh
free -b
free -h
free --version | head -n 1
grep -E '^(MemTotal|MemFree|MemAvailable|Buffers|Cached|Shmem|Slab|SReclaimable|SwapTotal|SwapFree):' /proc/meminfo
getconf PAGESIZE
getconf _PHYS_PAGES
getconf _AVPHYS_PAGES
make
./build/system-info
strace -v -e trace=sysinfo -o build/sysinfo-trace.txt ./build/system-info > /dev/null
cat build/sysinfo-trace.txt
```

The verbose trace shows the raw `struct sysinfo`: uptime, load averages, `totalram`,
`freeram`, `sharedram`, `bufferram`, `totalswap`, `freeswap`, the process count, the
high-memory fields and `mem_unit`. For this experiment you need the memory fields and
`mem_unit`.

**Part B — calculate from your own values**

| # | Calculation | Your numbers | Result | Matches what? |
| --- | --- | --- | --- | --- |
| 1 | `MemTotal` kB × 1024 | | | `free -b` total? `system-info` "Memory total"? |
| 2 | `MemTotal` in MiB and GiB, to two decimals | | | `free -h`? |
| 3 | `_PHYS_PAGES` × `PAGESIZE` | | | `MemTotal` in bytes? |
| 4 | `_AVPHYS_PAGES` × `PAGESIZE` | | | `MemFree` or `MemAvailable`? |
| 5 | `freeram` × `mem_unit` (from the trace) | | | Which `/proc/meminfo` field? |
| 6 | `Buffers` + `Cached` + `SReclaimable` | | | `free` "buff/cache"? |
| 7a | `MemTotal` − `MemAvailable` | | | `free` "used"? |
| 7b | `MemTotal` − `MemFree` − `Buffers` − `Cached` − `SReclaimable` | | | `free` "used"? |
| 8 | `MemFree` and `MemAvailable` as % of `MemTotal` | | | — |

Rows 7a and 7b are two formulas that different procps versions have used for "used".
Find out which one your `free` uses.

**Part C — a controlled change: the page cache**

The test file must go on a disk-backed filesystem. On `tmpfs` (or `ramfs`) the file itself
is stored in memory, so you would be measuring something else and using 256 MiB of RAM.
Check the directory first, and do not assume that any directory is disk-backed:

```sh
dir=/tmp                     # candidate directory for the test file
stat -f -c %T "$dir"         # must not be tmpfs or ramfs
df -h "$dir"                 # needs at least 300 MiB available
```

If `/tmp` fails either check, try another directory you can write to, such as your home
directory or the project's `build/` directory, and run both checks on it. If no directory
passes, skip Part C and record the reason.

```sh
snap() { grep -E '^(MemFree|MemAvailable|Cached|Shmem):' /proc/meminfo | tr -s ' ' | tr '\n' ' '; echo; }
snap
dd if=/dev/zero of="$dir/efa-cache-test.bin" bs=1M count=256 status=none && sync
snap
cat "$dir/efa-cache-test.bin" > /dev/null
snap
rm "$dir/efa-cache-test.bin"
snap
```

| Moment | `MemFree` | `MemAvailable` | `Cached` | `Shmem` |
| --- | --- | --- | --- | --- |
| Before | | | | |
| After writing 256 MiB | | | | |
| After reading it | | | | |
| After deleting it | | | | |

### Analysis questions

- **2.2-1.** Which values are direct counters and which are estimates? Which are optional
  on some kernels?
- **2.2-2.** Explain the Part C changes. Would an alert on low `MemFree` have been right to
  fire?
- **2.2-3.** Which of `free`, `/proc/meminfo` and `sysinfo()` are independent of each
  other? Use Module 02 Diagram 3.
- **2.2-4.** Which `free` columns are read directly and which are derived? Which formula
  did your version use for "used"?
- **2.2-5.** What `mem_unit` did your system report? Why could a 32-bit board report a
  different value, and what happens to code that ignores it?
- **2.2-6.** Name one thing about memory that none of these interfaces can tell you.

---

## Conclusion

For each experiment, write one conclusion your evidence supports, one limitation of that
conclusion, and the rows or trace lines it relies on.

## Expected reasoning

This section describes what a complete analysis contains, not what the answers are:

- every number is labelled as system-wide, per-cgroup or per-process, and as a counter, an
  estimate or a derived value;
- every claim about a mechanism is backed by a trace line or a documentation quote;
- unit conversions are shown with their working, and binary (MiB, GiB) and decimal (MB, GB)
  units are kept apart;
- differences between tools are explained by what each tool asks, not dismissed as errors;
- tools that share a source are not treated as independent confirmation;
- missing interfaces are recorded as observations;
- no conclusion is drawn about physical hardware from these interfaces alone.

## Troubleshooting

| Symptom | Likely cause | What to do |
| --- | --- | --- |
| `lscpu: command not found` | util-linux is not installed, which is common on minimal images | Use sysfs and `/proc/cpuinfo`; record the absence |
| `taskset: failed to set pid ...'s affinity: Invalid argument` | CPU 0 is not in this process's allowed set | Choose a CPU from `Cpus_allowed_list` |
| A topology file or directory is missing | The architecture does not provide it | Record it; this is an expected observation |
| `strace: command not found`, or `Operation not permitted` | Not installed, or tracing is restricted | Use the Dev Container, or mark Part D not tested with the exact message |
| `free` shows different columns | A different procps version or implementation | Record `free --version` and compare with `/proc/meminfo` |
| `MemAvailable` is missing | Kernel older than 3.14 | Record it; `system-info` reports it as unavailable |
| `stat -f -c %T` reports `tmpfs` or `ramfs` | The directory is memory-backed: a file there counts in `Shmem` and `Cached` and occupies RAM | Do not write the test file there; check another directory, or skip Part C |
| `dd: No space left on device` | Not enough free space | Use `count=64` and scale your expectations |

## Evidence to keep

- Predictions P1–P7, written before you ran the commands.
- Raw output, traces and your completed tables.
- Answers, conclusions and environment details.

## Completion criteria

- [ ] Predictions were recorded before each experiment.
- [ ] Every observation-table row has a value or an exact error.
- [ ] Each tool's mechanism is supported by a trace line, or the part is marked not tested.
- [ ] All Part B calculations show their working.
- [ ] The Part C changes are explained.
- [ ] Each experiment has a supported conclusion and a stated limitation.

## Progressive hints

Open these one at a time, and only after you have recorded what you tried.

<details><summary>Hint 1 — counting cores</summary>

Logical CPUs with the same `physical_package_id` and `core_id` are hardware threads of
one core. Their `core_cpus_list` shows the group.

</details>
<details><summary>Hint 2 — taskset</summary>

Look at which system call each tool made in Part D. Which call asks about the calling
process?

</details>
<details><summary>Hint 3 — _AVPHYS_PAGES</summary>

Trace `getconf _AVPHYS_PAGES` with `strace -e trace=sysinfo`, then compare the result
with Part B row 5.

</details>
<details><summary>Hint 4 — the page cache</summary>

`MemAvailable` counts most of the page cache as available. Which values moved together,
and which stayed still?

</details>
