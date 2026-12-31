# Module 02 — CPU and Memory Information

> **Engineering question:** What processing and memory resources does this Linux system,
> and this process, actually have, and how do you know?

A build runs slowly in CI, so you raise the thread count to match the CPUs reported by
`lscpu`, and it gets slower. A board in the field reports almost no free RAM, and someone
opens a ticket for a memory leak. A container reports 16 GiB of memory and is killed at
256 MiB. Each mistake comes from reading one number and assuming it answers a different
question. Before you tune, debug or report anything, you need to know which resources
exist, which are online, which this process may use, and what the numbers actually
measure.

Module 01 taught you to classify identity by layer and to prove mechanisms with `strace`.
This module applies the same discipline to CPUs and memory.

## Module at a glance

| | |
| --- | --- |
| **Essential path** | One Linux environment; the Ubuntu 24.04 Dev Container is recommended. About 7–8 hours. |
| **Advanced extensions** | [Experiment 2.3](#experiment-23--resource-visibility-in-containers-advanced) containers and resource controls (about 1.5 hours); [CPU utilisation](#advanced-activity--cpu-utilisation-from-two-samples) from `/proc/stat` (about 45 minutes); [Experiment 2.4](#experiment-24--beaglebone-black-optional-hardware) BeagleBone Black (1–2 hours); the [board memory challenge](#advanced-challenge--embedded-board-memory-discrepancy). None is required to complete the module. |
| **You will produce** | An experiment record, a `/proc/meminfo` parser that passes the project's tests, a CPU-list program, debugging logs, a spoken explanation and a reflection. |
| **Instructor material** | Instructor-only [guide](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor/blob/main/docs/modules/02-cpu-memory/instructor-guide.md) (access restricted to instructors). Open it only after recording your own reasoning. |

| Stage | What you do | Evidence you keep |
| --- | --- | --- |
| 1 Understand | Build CPU and memory models; predict | Two annotated diagrams, predictions |
| 2 Explore | Investigate CPU and memory interfaces and their mechanisms | Notes, traces, unit conversions |
| 3 Experiment | Experiments 2.1 and 2.2: CPU and memory inventory | Completed worksheet |
| 4 Build | Trace the new code, implement the parser, break the program on purpose, solve a coding challenge | Answers, passing tests, challenge results |
| 5 Debug | Investigate three resource mismatches | Debugging logs |
| 6 Explain | Teach CPU topology, memory state and resource visibility | Diagram, explanation, demonstration |
| 7 Reflect | Assess what you can now do alone | Reflection |

## What you will be able to do

1. Explain the chain from physical package to cores, hardware threads, logical CPUs,
   online CPUs, CPUs allowed for a process and CPU-time quotas, and name an interface for
   each link.
2. Inventory CPUs with `lscpu`, `nproc`, `getconf`, `/proc/cpuinfo` and sysfs, and explain
   every difference between them as a system-wide or a per-process view.
3. Interpret `MemTotal`, `MemFree`, `MemAvailable`, `Buffers`, `Cached`, `SReclaimable`,
   `Shmem` and swap, convert units without error, and judge memory pressure from more than
   one number.
4. Use `sysconf()` with correct `errno` handling, `sysinfo()` with `mem_unit`, and a
   `/proc/meminfo` parser that survives malformed input.
5. Parse the kernel's CPU-list format and determine the CPUs available to a process.
6. Diagnose a CPU-count mismatch and a memory-interpretation problem from evidence, and
   explain why a container's limits do not appear in `/proc/meminfo`.
7. Explain why a board's usable RAM is smaller than its physical DRAM without claiming
   more than your evidence shows.

## Before you start

- **Module 01** completed: the identity layers, `strace`, fault injection and the idea of
  independent sources are used throughout.
- **C:** pointers to structures, `errno`, unsigned overflow, `fopen()` and `fgets()`.
- **Tools:** check that the Dev Container provides everything:
  `command -v lscpu nproc getconf free taskset strace`. On a minimal embedded image some
  of these may be missing; record that rather than installing them in a hurry.
- **Privileges:** no root access is needed for the essential path.
- **Evidence:** keep records in `evidence/local/`, which Git ignores.

```sh
mkdir -p evidence/local
cp evidence/templates/experiment.md evidence/local/experiment-02-container.md
```

Replace `-container` with `-host`, `-wsl`, `-vm` or `-beaglebone` to match where you work.

---

## Stage 1 — Understand: what resources does a Linux system have?

### CPUs: from silicon to "what this process may use"

| Term | Meaning | How Linux shows it |
| --- | --- | --- |
| Package (socket) | A physical processor chip, which on PCs and servers usually sits in a socket. In an SoC the CPU cores share one chip with memory controllers and peripherals, and how Linux reports "packages" for it depends on the platform | `physical_package_id`; `lscpu` "Socket(s)" |
| Core | An execution unit inside a package | `core_id`; "Core(s) per socket" |
| Hardware thread | An instruction stream that a core executes. Every core has at least one; with SMT (for example, Intel Hyper-Threading) a core runs two or more at the same time, and they share the core's execution resources | `core_cpus_list`; "Thread(s) per core" |
| Logical CPU | What the Linux scheduler runs tasks on: one per hardware thread, so one per core without SMT | `/sys/devices/system/cpu/cpuN`; `processor` entries in `/proc/cpuinfo` |
| Architecture | The instruction set, such as x86-64, ARMv7 or AArch64 | Module 01: `uname -m` |
| Model | A specific processor design | Architecture-specific fields in `/proc/cpuinfo` |
| Topology | How logical CPUs map onto threads, cores, clusters, dies and packages | `/sys/devices/system/cpu/cpuN/topology/` |

**Diagram 1 — CPU topology and CPU availability**

```mermaid
flowchart TB
    subgraph TOPO["Topology presented to Linux"]
        direction TB
        PKG["Processor package (socket),<br/>or the CPU cores of an SoC"]
        CORE["Cores"]
        THR["Hardware threads:<br/>one per core, or more with SMT"]
        LCPU["Linux logical CPUs: cpu0, cpu1, ...<br/>possible, present, online"]
        PKG --> CORE --> THR --> LCPU
    end
    subgraph SEL["A. CPU selection: which CPUs a task may run on"]
        direction TB
        ONL["CPUs online in the system"]
        CPUSET["Effective cgroup cpuset"]
        AFF["Task affinity mask"]
        ELIG["Eligible CPUs:<br/>allowed by all three"]
        ONL --> ELIG
        CPUSET --> ELIG
        AFF --> ELIG
    end
    subgraph BW["B. CPU bandwidth: how much CPU time"]
        QUOTA["cgroup CPU quota:<br/>CPU time per period;<br/>does not choose CPUs"]
    end
    LCPU --> SEL
    LCPU --> BW
    HV["Hypervisor (in a VM)"] -.->|"defines the topology the guest sees"| TOPO
    HP["CPU hotplug"] -.->|"takes CPUs online or offline"| ONL
```

The topology describes what exists. After it come two separate kinds of restriction: **A**
decides *which* CPUs a task may run on, and **B** limits *how much* CPU time it may use.
Each box answers a different question, so each gives a different count:

- **How many logical CPUs exist?** Not the number of physical cores: with SMT, one core
  appears as two or more logical CPUs.
- **How many are online?** The kernel can take CPUs offline, and numbering can then have
  gaps, such as `0-1,3`. A number like `cpu3` is a kernel index, not a physical location.
- **How many may this process use?** A task may run only on CPUs that are online, inside
  its cgroup's effective cpuset, and in its own affinity mask. Affinity and cpusets can
  restrict a process, or a whole container, to a subset of the online CPUs.
- **How much CPU time may it consume?** A quota limits time, not CPUs. A container can be
  allowed to run on eight CPUs and still receive only half of one CPU's time.

Two further cautions. In a virtual machine, `lscpu` reports the topology the hypervisor
presents, which usually differs from the physical host ([lscpu(1)](https://man7.org/linux/man-pages/man1/lscpu.1.html)).
And `/proc/cpuinfo` is "a collection of CPU and system architecture dependent items"
([proc_cpuinfo(5)](https://man7.org/linux/man-pages/man5/proc_cpuinfo.5.html)), so an Arm
board and an x86 PC show different fields; never assume one architecture's layout.

### Memory: from DRAM chips to "available"

**Diagram 2 — Linux memory-state model**

```mermaid
flowchart TB
    DRAM["Physical DRAM on the board or host"]
    DRAM --> RSV["Reserved: firmware, device carve-outs,<br/>kernel image, early boot allocations"]
    DRAM --> TOTAL["Managed by Linux = MemTotal"]
    TOTAL --> FREE["Unused pages<br/>MemFree"]
    TOTAL --> CACHE["Page cache and buffers<br/>Cached (includes Shmem), Buffers"]
    TOTAL --> SLAB["Kernel slab caches<br/>Slab = SReclaimable + SUnreclaim"]
    TOTAL --> OTHER["Application memory and<br/>other kernel use"]
    AVAIL["MemAvailable: the kernel's estimate of memory<br/>for new applications without swapping"]
    FREE --> AVAIL
    CACHE -.->|"reclaimable part"| AVAIL
    SLAB -.->|"SReclaimable part"| AVAIL
    SWAP["Swap: space on storage, not RAM<br/>SwapTotal, SwapFree"]
    CG["Container memory limit (cgroup):<br/>an accounting boundary, not DRAM"]
    CG -.->|"caps memory charged to a group of tasks"| OTHER
    CG -.-> CACHE
```

- **`MemTotal` is not the DRAM on the box.** It is "physical RAM minus a few reserved bits
  and the kernel binary code" ([kernel `/proc` documentation](https://docs.kernel.org/filesystems/proc.html)).
  Firmware, devices, the kernel image and early boot allocations take their share first.
- **Unused memory is wasted memory.** Linux keeps recently read file data in the page
  cache. `MemFree` falls as the cache grows, yet most of that cache can be reclaimed the
  moment applications need memory.
- **`Cached` is not all cheap to drop, and it already includes `Shmem`.** `Shmem` (tmpfs
  and shared memory) is reported on its own line but is also counted inside `Cached`, so
  never add the two. Clean file cache can be discarded and re-read from disk; tmpfs and
  shared-memory pages have no file on disk to fall back on. When swap is available, the
  kernel can move eligible pages to it; without swap, they generally stay in RAM until the
  data is deleted or released.
- **`MemAvailable` is an estimate**, calculated by the kernel from free memory, reclaimable
  cache and slab, and the reserves it keeps for itself. It counts only the file-backed
  part of the page cache, and only part of that, so do not compute "available" as
  `MemFree` + `Cached`. It exists since Linux 3.14.
- **Swap is not RAM.** It is storage that the kernel can move rarely used pages to.
- **A container limit is accounting, not hardware.** It caps how much memory a group of
  tasks may be charged for, whatever the machine contains.

Linux manages memory in **pages**: 4096 bytes on most systems; check yours with
`getconf PAGESIZE`. `/proc/meminfo` reports page counts converted to "kB", and in that file
**kB means 1024 bytes**: the kernel shifts page counts into 1024-byte units before
printing them.

### Stage 1 activity — model and predict

Copy both diagrams into your evidence file, then answer each question with a reason
before you run any commands:

1. If a system reports four logical CPUs, does it necessarily have four physical cores?
2. Can `/proc/cpuinfo` look different on Arm and on x86?
3. If a CPU is present but offline, can software run on it?
4. Can a container have access to fewer CPUs than its host?
5. Why could `MemFree` be low while `MemAvailable` remains high?
6. Why could a board with 512 MB of physical DRAM report less usable RAM?
7. Why might `free -h` in a container show more memory than the container's limit?

Predictions are assessed on reasoning, not on being right. Keep the wrong ones.

**Evidence:** two annotated diagrams and seven reasoned predictions.

---

## Stage 2 — Explore: discover the actual interfaces

### Investigation A — CPU discovery

```sh
lscpu
nproc
nproc --all
getconf _NPROCESSORS_ONLN
getconf _NPROCESSORS_CONF
head -n 30 /proc/cpuinfo
grep -c '^processor' /proc/cpuinfo
for f in possible present online offline; do
    printf '%-9s [%s]\n' "$f" "$(cat /sys/devices/system/cpu/$f)"
done
ls /sys/devices/system/cpu/cpu0/topology/
grep Cpus_allowed_list /proc/self/status
```

The `possible`, `present`, `online` and `offline` files use the kernel's **CPU-list
format**: comma-separated numbers and ranges, such as `0-3,6`. `offline` is often an empty
line. Their meanings ([kernel CPU topology documentation](https://docs.kernel.org/admin-guide/cputopology.html)):

| File | Contains |
| --- | --- |
| `possible` | CPUs that have been allocated resources and could be brought online if present |
| `present` | CPUs identified as present in the system |
| `online` | CPUs that are online and being scheduled |
| `offline` | CPUs that are not online, because they were taken offline or exceed the kernel's limit |

In the topology directory, list what exists before reading anything. Files such as
`die_id` and `cluster_id` are created only on architectures that provide them, and the
validation system for this module has no `cluster_id`. `thread_siblings_list` and
`core_siblings_list` are older names for `core_cpus_list` and `package_cpus_list`
([sysfs CPU ABI](https://docs.kernel.org/admin-guide/abi-stable.html)). IDs are
"architecture and platform dependent" identifiers, not physical positions.

For every command, answer in your evidence file: What does this number count? Is it
system-wide, or about the current process? Where does the value come from? Which
conclusion is impossible from it?

### Investigation B — Memory discovery

```sh
free -h
free -b
free --version
grep -E '^(MemTotal|MemFree|MemAvailable|Buffers|Cached|Shmem|Slab|SReclaimable|SwapTotal|SwapFree):' /proc/meminfo
getconf PAGESIZE
```

Notice the pattern `^Name:`: it anchors on the start of the line and the colon. Run
`grep Cached /proc/meminfo` and see what else it matches. Parsing by substring is a real
source of bugs, and Stage 4 tests for it.

**Unit drill.** From *your* `MemTotal` line, calculate the value in bytes, MiB
(÷ 1,048,576) and GiB (÷ 1,073,741,824). Then compare: does `free -b` show exactly your
bytes value? What does `free -h` mean by `Gi`, and why would "GB" (10⁹ bytes) differ by
about 7 %? Mixing kB, KiB, MB and MiB turns into real errors in buffer sizes, device-tree
memory ranges and capacity planning.

For each value, answer: Is it a measurement or an estimate? Is it optional on some
kernels? Why is low `MemFree` alone not a sign of trouble?

### Interface reference

**CPU interfaces**

| Interface | Type | Reports | Mechanism | Does not prove | Cross-check and platform notes |
| --- | --- | --- | --- | --- | --- |
| `lscpu` | util-linux utility | Architecture, counts, topology, model, caches, virtualization | Reads sysfs and `/proc/cpuinfo` | The physical host topology, in a VM | Terminal output format may change; use `lscpu -e` or `-p` for scripts. Often absent on minimal images |
| `nproc` | coreutils utility | "Processing units available to the current process" | `sched_getaffinity()`; honours `OMP_NUM_THREADS` and `OMP_THREAD_LIMIT`; coreutils 9.8 and later also honour cgroup v2 CPU quotas | How many CPUs exist | Check `nproc --version`; compare with `Cpus_allowed_list` |
| `nproc --all` | coreutils utility | "Installed processors", ignoring affinity, OpenMP variables and quotas | `sysconf(_SC_NPROCESSORS_CONF)` | That every counted CPU is online | Compare with `possible` and `present` |
| `getconf _NPROCESSORS_*` and `sysconf()` | C library function | Configured and online processors | glibc reads sysfs CPU files, with fallbacks; the files differ between glibc versions | What this process may use | `_NPROCESSORS_CONF` and `_NPROCESSORS_ONLN` were added to POSIX in 2024 ([sysconf](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/functions/sysconf.html)) |
| `/proc/cpuinfo` | procfs | One block per logical CPU; fields depend on architecture | Generated by architecture code when read | Common fields across architectures | x86 shows `core id`, `siblings`; other architectures differ |
| `/sys/devices/system/cpu/{possible,present,online,offline}` | sysfs | CPU masks in CPU-list format | Kernel CPU masks | CPUs available to a process | `getconf _NPROCESSORS_ONLN`; `lscpu` "On-line CPU(s) list" |
| `cpuN/topology/*` | sysfs | Package, die, cluster and core IDs; sibling lists | Architecture topology code | Physical location; files may be missing | `lscpu -e=CPU,CORE,SOCKET,ONLINE` |
| `Cpus_allowed_list` in `/proc/self/status` | procfs | CPUs this process may run on | The task's affinity mask | CPU-time limits | `nproc`, `taskset -p $$` ([proc_pid_status(5)](https://man7.org/linux/man-pages/man5/proc_pid_status.5.html)) |
| cgroup `cpuset.cpus.effective`, `cpu.max` | cgroup v2 files | CPUs granted to a cgroup; CPU-time limit per period | cgroup controllers | Anything about hardware | cgroup v2 only; see [Experiment 2.3](#experiment-23--resource-visibility-in-containers-advanced) |

**Memory interfaces**

| Interface | Type | Reports | Mechanism | Does not prove | Cross-check and platform notes |
| --- | --- | --- | --- | --- | --- |
| `free` | procps utility | Total, used, free, shared, buff/cache, available for RAM and swap | Parses `/proc/meminfo` | Anything `/proc/meminfo` cannot; it is not an independent source | The `used` column formula depends on the procps version ([free(1)](https://man7.org/linux/man-pages/man1/free.1.html)) |
| `/proc/meminfo` | procfs | Named memory counters in kB (1024 bytes) | Generated by the kernel when read | Physical DRAM; container limits | Fields depend on kernel version and configuration ([proc_meminfo(5)](https://man7.org/linux/man-pages/man5/proc_meminfo.5.html)) |
| `sysinfo()` | Linux system call | `totalram`, `freeram`, `sharedram`, `bufferram`, `totalswap`, `freeswap`, each in units of `mem_unit` bytes | Fills the structure from the same kernel counters as `/proc/meminfo` | `MemAvailable`, which it does not provide | Linux-specific ([sysinfo(2)](https://man7.org/linux/man-pages/man2/sysinfo.2.html)) |
| `sysconf(_SC_PAGESIZE)` | C library function (POSIX) | Page size in bytes | The kernel supplies it at program start ([getauxval(3)](https://man7.org/linux/man-pages/man3/getauxval.3.html), `AT_PAGESZ`) | Memory size | `getconf PAGESIZE` |
| `sysconf(_SC_PHYS_PAGES)`, `sysconf(_SC_AVPHYS_PAGES)` | C library function (GNU extension, not POSIX) | Total and "available" pages | glibc computes them from `sysinfo()` | That "available" means `MemAvailable`; investigate this in Experiment 2.2 | The product with the page size can overflow ([sysconf(3)](https://man7.org/linux/man-pages/man3/sysconf.3.html)) |
| cgroup `memory.max`, `memory.current`, `memory.stat`, `memory.events` | cgroup v2 files | Limit, current charge, breakdown, limit events | Memory controller | Physical memory | cgroup v2 only; see Experiment 2.3 |
| `/proc/zoneinfo`, `/proc/buddyinfo`, `vmstat` | procfs and utility | Per-zone detail, free-block sizes, activity over time | Kernel memory-management statistics | — | Optional, for curious learners |

**Diagram 3 — Data paths from tools and APIs to kernel information**

```mermaid
flowchart LR
    subgraph USER["Userspace"]
        direction TB
        LSCPU["lscpu"]
        NPROC["nproc"]
        GETCONF["getconf"]
        FREE["free"]
        APP["./build/system-info"]
        subgraph LIBC["C library: glibc"]
            SYSCONF["sysconf()"]
            AFF["sched_getaffinity()"]
            SINFO["sysinfo()"]
            FIO["open() and read()"]
        end
    end
    subgraph KERNEL["Linux kernel"]
        direction TB
        SYSFS["sysfs<br/>/sys/devices/system/cpu/..."]
        PROC["procfs<br/>/proc/cpuinfo, /proc/stat,<br/>/proc/meminfo"]
        CGFS["cgroup files<br/>/sys/fs/cgroup/..."]
        SC["sched_getaffinity and sysinfo<br/>system calls"]
        CPUS[("CPU masks and topology")]
        TASK[("CPUs allowed for this task")]
        MEM[("Memory counters")]
        LIMITS[("Resource-control limits")]
    end
    LSCPU --> FIO
    FREE --> FIO
    GETCONF --> SYSCONF
    APP --> SYSCONF
    APP --> SINFO
    APP --> FIO
    NPROC --> AFF
    SYSCONF -->|"CPU counts"| FIO
    SYSCONF -->|"page counts"| SINFO
    AFF --> SC
    SINFO --> SC
    SC --> TASK
    SC --> MEM
    FIO --> SYSFS --> CPUS
    FIO --> PROC
    PROC --> CPUS
    PROC --> MEM
    FIO --> CGFS --> LIMITS
```

How to read it:

1. `getconf` and the CPU counts in `system-info` use the same `sysconf()` calls and the
   same files. If they agree, that proves the program is wired correctly, not that the
   kernel's answer is right.
2. `nproc` asks a different question through a per-task system call. A difference between
   `nproc` and `getconf` is information, not a contradiction.
3. `free`, `/proc/meminfo` and `sysinfo()` all draw on the same kernel memory counters.
   They are related views, not independent proofs.
4. Resource-control limits live in separate cgroup files. None of the system-wide
   interfaces above shows them.

---

## Stage 3 — Experiment

### Experiments 2.1 and 2.2 — CPU and memory inventory (essential)

Complete the [Module 02 experiment worksheet](../../experiment-02-cpu-memory.md) in one
Linux environment:

- **Experiment 2.1 — CPU inventory:** record configured, present, online and allowed CPUs
  and the topology, and explain every difference between the tools.
- **Experiment 2.2 — Memory inventory:** compare `free`, `/proc/meminfo`, `sysinfo()` and
  `sysconf()`, do the unit calculations on your own values, and watch the page cache move
  memory between categories in a safe, controlled change.

These two experiments in one environment satisfy the essential path.

### Experiment 2.3 — Resource visibility in containers (advanced)

**Engineering question:** When a container has CPU and memory limits, which interfaces
show the limits, which show the whole machine, and how can a program inside the container
find out?

**Objective:** Apply limits you choose, observe every interface inside the container, and
explain which interfaces see the limits.

**Prerequisites:** Experiments 2.1 and 2.2; a host terminal where `docker` works. The
`docker` command is not available inside the Dev Container.

**Environment:** Container-compatible. Results depend on the cgroup version, the
container runtime and the coreutils version, so record all three.

**Initial conditions:** From the host terminal, record:

```sh
docker info --format 'cgroup v{{.CgroupVersion}}, driver {{.CgroupDriver}}, kernel {{.KernelVersion}}'
```

**Predictions:** With `--cpuset-cpus=0,1 --cpus=0.5 --memory=256m`, what will each of
these report inside the container: `lscpu`, `nproc`, `getconf _NPROCESSORS_ONLN`,
`free -h`, `/proc/meminfo` `MemTotal`, and the cgroup files?

**Procedure:**

1. Start a limited container with the project directory mounted. Choose CPU numbers that
   exist on your host:

   ```sh
   docker run --rm -it --cpuset-cpus=0,1 --cpus=0.5 --memory=256m \
     --user "$(id -u):$(id -g)" -v "$PWD:/workspaces/linux-system-explorer" \
     -w /workspaces/linux-system-explorer efa-linux-explorer bash
   ```

   If you built the image under another name, use that name.

2. Inside the container, repeat the Experiment 2.1 and 2.2 commands and run
   `make && ./build/system-info`.
3. Identify the cgroup version, then read the limit files:

   ```sh
   stat -f -c %T /sys/fs/cgroup        # cgroup2fs means cgroup v2; tmpfs means v1 or hybrid
   cat /proc/self/cgroup
   if [ "$(stat -f -c %T /sys/fs/cgroup)" = cgroup2fs ]; then
       for f in cpu.max cpuset.cpus.effective memory.max memory.current; do
           printf '%-24s %s\n' "$f" "$(cat /sys/fs/cgroup/$f 2>&1)"
       done
       cat /sys/fs/cgroup/memory.events
   else
       for f in cpu/cpu.cfs_quota_us cpu/cpu.cfs_period_us cpuset/cpuset.effective_cpus \
                memory/memory.limit_in_bytes memory/memory.usage_in_bytes memory/memory.failcnt; do
           printf '%-34s %s\n' "$f" "$(cat /sys/fs/cgroup/$f 2>&1)"
       done
   fi
   ```

   These commands assume that the container's own cgroup files appear directly under
   `/sys/fs/cgroup`, as they do in the documented Docker setup. `/proc/self/cgroup` shows
   which cgroup the process belongs to, and `/proc/self/mountinfo` shows where each cgroup
   filesystem is mounted and which directory of that hierarchy forms the mount's root (its
   fourth field). On a host, in a nested hierarchy or under another runtime, the controller
   files can be in a subdirectory: remove the mount's root from the start of the cgroup path,
   then look in that remaining path under the mount point. This simple rule works only when
   the mount's root is an ancestor of the cgroup path in the same visible hierarchy; cgroup
   namespaces and bind-mounted subtrees can break it. If the two paths do not match that
   way, do not guess a path: record that the location could not be resolved from the
   available information. If a file is missing at the path shown, check this before
   concluding that the interface does not exist.

4. **Controlled change:** inside the container, create a 300 MiB file, read it, and watch
   the cgroup's memory charge and the kernel's system-wide counters. Delete the file
   afterwards.

   **Safety check first.** The file must go on a disk-backed filesystem. On `tmpfs` (or
   `ramfs`) the file itself is stored in memory and is charged to the container: with a
   256 MiB limit, a 300 MiB file there can push the container into its memory limit or an
   out-of-memory kill. Do not assume that any directory is disk-backed; check it:

   ```sh
   dir=/tmp                     # candidate directory for the test file
   stat -f -c %T "$dir"         # must not be tmpfs or ramfs
   df -h "$dir"                 # needs at least 400 MiB available
   ```

   If `/tmp` fails either check, try another directory you can write to, such as the
   project's `build/` directory, and run both checks on it. If no directory passes, skip
   this step and record "not performed: no disk-backed directory with enough space".

   ```sh
   dd if=/dev/zero of="$dir/efa-cache.bin" bs=1M count=300 status=none
   cat "$dir/efa-cache.bin" > /dev/null
   # re-read the memory files from step 3 and MemTotal, Cached from /proc/meminfo
   rm "$dir/efa-cache.bin"
   ```

**Observation table:**

| Interface | Inside the limited container | On the host | Shows the limit? |
| --- | --- | --- | --- |
| `lscpu` CPU(s) and on-line list | | | |
| `nproc` | | | |
| `getconf _NPROCESSORS_ONLN` | | | |
| `Cpus_allowed_list` | | | |
| CPU quota file | | | |
| `free -h` total | | | |
| `MemTotal` | | | |
| Memory limit file | | | |
| Memory charge before and after the 300 MiB file | | | |

**Analysis questions:**

1. Which interfaces reported the cpuset, which reported the quota, and which reported
   neither? Use Diagram 3 to explain why.
2. Did `nproc` reflect `--cpus=0.5`? Check `nproc --version` and the
   [nproc(1)](https://man7.org/linux/man-pages/man1/nproc.1.html) description.
3. Why does `/proc/meminfo` inside the container describe the whole machine?
4. What happened to the cgroup's memory charge when you wrote more file data than the
   limit? Was any process killed? Why or why not?
5. How should a program inside a container size its thread pool and caches?

**Expected reasoning:** A complete analysis separates system-wide interfaces from
per-process and per-cgroup interfaces, explains each observation with its mechanism, and
states the cgroup version and tool versions that the conclusions depend on. It does not
assume that a container has its own kernel, and it does not generalise one runtime's
behaviour to every runtime.

**Troubleshooting:**

- `--cpuset-cpus` fails if a listed CPU does not exist; choose CPUs from your host's
  `online` list.
- On cgroup v1 the v2 file names do not exist; record the v1 files and the version as an
  environment difference. You do not need to study cgroup v1 further.
- Some runtimes, such as those that provide a per-container view of `/proc/meminfo`, may
  show different results. Record what you observe.

**Evidence to capture:** the `docker info` line, the container's outputs, the host's
outputs, the cgroup files before and after the controlled change, and your analysis.

**Completion criteria:** every row has a value and an explanation, and your conclusions
name the cgroup version and tool versions.

<details><summary>Hint 1</summary>

Group the interfaces by whose view they report: the machine's, the cgroup's or this
process's.

</details>
<details><summary>Hint 2</summary>

Look at Diagram 3. Which arrows lead to the resource-control limits?

</details>

### Advanced activity — CPU utilisation from two samples

CPU utilisation is a rate, so one reading of a counter cannot give it. `/proc/stat` holds
cumulative counters in units of `USER_HZ`; check the value with `getconf CLK_TCK`
([proc_stat(5)](https://man7.org/linux/man-pages/man5/proc_stat.5.html)). The first line
sums all CPUs: `user nice system idle iowait irq softirq steal guest guest_nice`.

```sh
read -r _ u1 n1 s1 i1 w1 q1 sq1 st1 _ < /proc/stat
sleep 1
read -r _ u2 n2 s2 i2 w2 q2 sq2 st2 _ < /proc/stat
busy=$(( (u2-u1) + (n2-n1) + (s2-s1) + (q2-q1) + (sq2-sq1) + (st2-st1) ))
idle=$(( (i2-i1) + (w2-w1) ))
echo "busy=$busy idle=$idle ticks"
```

Run it while idle, then again while a CPU-heavy command runs in another terminal. Explain:

- Why are two samples needed?
- Why does the calculation ignore the `guest` and `guest_nice` columns? (Look for how the
  kernel accounts guest time.)
- Why does proc_stat(5) call `iowait` unreliable, and why is it counted as idle here?
- What does `steal` mean on a VM, and what would a high value tell you?
- What do the totals represent on a 16-CPU system compared with a single CPU?

Per-process CPU usage belongs to Module 03.

### Experiment 2.4 — BeagleBone Black (optional hardware)

> **No board results are provided in this module, and none were validated while writing
> it.** Every value you record must come from your own board.

**Engineering question:** What do the CPU and memory interfaces of a real embedded board
report, and why does its usable memory differ from its specification?

**Objective:** Run Experiments 2.1 and 2.2 on a BeagleBone Black, compare the board with
your development environment, and explain the gap between physical DRAM and `MemTotal`.

**Prerequisites:** Experiments 2.1 and 2.2 completed elsewhere; a BeagleBone Black with a
Debian image; serial-console or SSH access.

**Platform:** BeagleBone-specific and optional. The official
[high-level specification](https://docs.beagleboard.org/boards/beaglebone/black/ch05.html)
lists 512 MB of DDR3L memory and an AM335x processor. The specification describes the
product, not your board's running state.

**Initial conditions:** Record the board model and revision from the physical board, the
image name and date, `uname -r`, and the date of observation.

**Predictions:** How many logical CPUs will Linux report? Which topology files will exist?
Will `MemTotal` equal 512 MiB? If not, by roughly how much will it differ, and why?

**Procedure:**

1. Run the Experiment 2.1 and 2.2 commands; some tools may be missing, so record that.
2. Save the complete `/proc/cpuinfo` and list every file under
   `/sys/devices/system/cpu/cpu0/topology/`.
3. Investigate where memory went, using only read-only commands:

   ```sh
   dmesg | grep -i -E 'Memory:|reserved'     # may need sudo if dmesg is restricted
   cat /proc/cmdline                          # look for mem= or cma= options
   ls /proc/device-tree/reserved-memory 2>/dev/null
   grep -i -E '^Cma(Total|Free):' /proc/meminfo
   ```

   The kernel's boot line has the form
   `Memory: <free>K/<physical>K available (... <reserved>K reserved, <cma>K cma-reserved)`,
   where "reserved" is physical memory that the page allocator does not manage.

**Observation table:**

| Evidence | Board value, or exact error | Development environment value | Explanation |
| --- | --- | --- | --- |
| Logical CPUs and online list | | | |
| Topology files present | | | |
| `/proc/cpuinfo` fields (names only) | | | |
| `MemTotal` | | | |
| Physical memory in the boot `Memory:` line | | | |
| Reserved and CMA-reserved in that line | | | |
| `reserved-memory` nodes, if any | | | |
| `mem_unit` from `strace -v -e trace=sysinfo ./build/system-info` | | | |

**Analysis questions:**

1. Which `/proc/cpuinfo` fields exist on the board but not on x86, and the reverse?
2. Account for the difference between 512 MiB and `MemTotal` with the evidence you found.
   Which part can you explain, and which part remains unexplained?
3. Is the board 32-bit? What does that mean for `unsigned long` in `struct sysinfo`, and
   for code that ignores `mem_unit`?

**Expected reasoning:** Every claim about where memory went is backed by a specific line
of evidence. Unexplained amounts are reported as unexplained, not guessed.

**Troubleshooting:** If `dmesg` is restricted, try `sudo dmesg` or record the restriction.
If the boot messages have scrolled out of the kernel log, record that; do not substitute
another board's numbers.

**Evidence to capture:** a board-labelled evidence file with every output and the
comparison table.

**Completion criteria:** board identity and date are recorded, every hardware claim is
supported by board evidence, and validation is claimed only for commands actually run.

---

## Stage 4 — Build: extend Linux System Explorer

The project already contains a working CPU and memory report, so the tool works for
everyone. Your build work is to understand each design decision, re-implement the most
error-prone part yourself against the same tests, swap your version into the program,
break the program deliberately, and then solve a new problem on your own.

### 4.1 Read the design

```text
src/main.c          identity (Module 01), then calls the two reports below
src/cpu_info.c      logical CPU counts and page size      sysconf()
src/memory_info.c   memory and swap                       sysinfo() and /proc/meminfo
src/meminfo.c       find one named field in /proc/meminfo text
tests/              fixtures and tests for each part
```

Run `make && ./build/system-info`. The new lines have this form, with values from your
own system:

```text
Logical CPUs configured: <count>
Logical CPUs online: <count>
Page size: <bytes> bytes

Memory total: <bytes> bytes (<MiB> MiB)
Memory free: <bytes> bytes (<MiB> MiB)
Memory available: <bytes> bytes (<MiB> MiB)
Swap total: <bytes> bytes (<MiB> MiB)
Swap free: <bytes> bytes (<MiB> MiB)
```

This is a **system-wide (kernel) view**: what `sysconf()`, `sysinfo()` and
`/proc/meminfo` report about the whole system. The program does not calculate the
resource budget of the current process. It does not report the process's CPU affinity,
the effective cgroup cpuset, the cgroup CPU quota or the cgroup memory limit. So the
online CPU count is not necessarily the number of CPUs your process can use, and inside a
container the memory values are not necessarily the container's allowance; Experiment 2.3
shows the difference.

Each source was chosen for a reason. Look at the difference between:

- **calling a library function:** `sysconf()`, which may read files for you;
- **making a Linux system call** through a thin wrapper: `sysinfo()`;
- **reading a kernel-generated pseudo-file** and parsing it yourself: `/proc/meminfo`;
- **calculating a derived value:** bytes from `count × mem_unit`, or MiB from bytes.

Read [`src/cpu_info.c`](../../../src/cpu_info.c) and
[`src/memory_info.c`](../../../src/memory_info.c), but **not yet** `src/meminfo.c`.
Answer by tracing the code:

- **W1.** Why does `query_sysconf()` set `errno = 0` before calling `sysconf()`? What
  would be reported wrongly without it? ([sysconf(3)](https://man7.org/linux/man-pages/man3/sysconf.3.html), RETURN VALUE)
- **W2.** `query_sysconf()` has three outcomes. Why is "unavailable" not treated as an
  error, while an `errno` value is?
- **W3.** Why does the program use `sysconf()` for CPU counts, `sysinfo()` for totals and
  swap, and `/proc/meminfo` only for `MemAvailable`?
- **W4.** Why does `sysinfo_to_bytes()` multiply by `mem_unit`? Your 64-bit system probably
  reports `mem_unit=1`, so how could a bug here go unnoticed? How does
  [`tests/test_memory_units.c`](../../../tests/test_memory_units.c) catch it anyway?
- **W5.** Why does the overflow check compare `count > UINT64_MAX / unit` instead of
  multiplying first and checking afterwards?
- **W6.** Trace what happens when the kernel has no `MemAvailable`, and when
  `/proc/meminfo` cannot be opened. Which case changes the exit status, and why?
- **W7.** If `uname()` fails, which lines are printed? Why was the Module 01 behaviour kept?
- **W8.** "Memory free" comes from `sysinfo().freeram`. The structure comment in
  sysinfo(2) calls it "Available memory size". Which `/proc/meminfo` field does it really
  match? Prove it with numbers from your system.

### 4.2 Guided implementation — your own `/proc/meminfo` parser

You will re-implement `meminfo_find_bytes()` from its contract and its tests, without
looking at `src/meminfo.c`, and then build the whole program with your version.

1. Read the contract in [`src/meminfo.h`](../../../src/meminfo.h) and the case table at the
   top of [`tests/test_meminfo.c`](../../../tests/test_meminfo.c). The fixtures in
   `tests/fixtures/meminfo/` are the specification.
2. Create `evidence/local/meminfo.c` with `#include "meminfo.h"` and implement
   `meminfo_find_bytes()` and `meminfo_status_text()`. Start by returning
   `MEMINFO_NOT_FOUND` from every call.
3. Run the tests against your file, and make them pass one group at a time:

   ```sh
   make test-meminfo MEMINFO_IMPL=evidence/local/meminfo.c
   ```

   1. Match the exact field name at the start of a line, followed by `:`. Prefixes,
      different case and `SwapCached` must not match.
   2. Parse the digits yourself, and detect overflow before it happens.
   3. Require the unit `kB`, and reject anything after it.
   4. Detect a duplicated field, and lines too long for your buffer.
   5. Report a read error, leave `*bytes` unchanged on every failure, and never crash.
4. Build and test the whole program with your parser, then run it:

   ```sh
   make clean test MEMINFO_IMPL=evidence/local/meminfo.c
   ./build/system-info
   ```

5. Only now read [`src/meminfo.c`](../../../src/meminfo.c). Record two design differences
   from yours and argue which is better, and why.

The test harness runs each case in a separate process, so a crash is reported as a
failure of that case instead of stopping the run. Treat a crash as the most serious
failure: a diagnostic tool must never crash on unexpected input.

<details><summary>Hint 1 — matching</summary>

Compare `strlen(name)` characters, then check that the next character is `:`.

</details>
<details><summary>Hint 2 — numbers</summary>

Before computing `value * 10 + digit`, check whether `value > (UINT64_MAX - digit) / 10`.
`strtoull()` accepts a leading `-` and wraps it, so a hand-written loop is easier to get
right here.

</details>
<details><summary>Hint 3 — long lines</summary>

If `fgets()` returns a line without `\n` and the stream is not at end of file, the line
was longer than your buffer. Read and discard characters up to the next newline.

</details>

### 4.3 Break it on purpose

Make each source fail without changing the code:

```sh
strace -o /dev/null -e trace=sysinfo -e inject=sysinfo:error=EFAULT ./build/system-info
echo "exit status: $?"
strace -o /dev/null -P /proc/meminfo -e trace=openat -e inject=openat:error=ENOENT ./build/system-info
echo "exit status: $?"
LC_ALL=C strace -f -e trace=openat,sched_getaffinity,sysinfo ./build/system-info > /dev/null
```

`-P path` limits tracing, and therefore injection, to system calls that use that path.

Now make the CPU-online file fail for `getconf`, and watch what the C library does next.
First count which `openat` call opens `/sys/devices/system/cpu/online`, then fail exactly
that call:

```sh
LC_ALL=C strace -f -e trace=openat getconf _NPROCESSORS_ONLN
LC_ALL=C strace -f -e trace=openat -e inject=openat:error=EACCES:when=3 getconf _NPROCESSORS_ONLN
```

Replace `3` with the position you counted; `when=N` injects the failure into the Nth
matching call only.

- **T1.** For each injected failure, which lines changed, which stayed correct, and what
  was the exit status? Is that the behaviour you want from a diagnostic tool?
- **T2.** When `/sys/devices/system/cpu/online` cannot be opened, `getconf` still prints a
  number. Find in the trace where it came from instead. What does that teach you about
  treating a library API as a single source?
- **T3.** List every file and system call that `system-info` used to produce its report.
  Which source supplied each output line?
- **T4.** `make test` compares the CPU counts with `getconf` and the total memory with
  `/proc/meminfo`. For each comparison, is it an independent check? What would each one
  fail to detect?

### 4.4 Independent coding challenge — `cpu-list-count`

Many kernel interfaces use the CPU-list format: `online`, `offline`, `possible`,
`Cpus_allowed_list` and the cgroup `cpuset` files. Write a program that counts the CPUs in
such a list, without help from the guided code.

The challenge covers only the simple notation defined in requirement 2: single numbers,
ranges and comma-separated combinations of them, which is what these interfaces print.
Some other kernel interfaces, such as certain boot parameters, also accept extended forms
such as grouped ranges (`100-2000:2/25`) or `N` for the last CPU; your program does not
need to handle them, and should not claim to.

Put the source in `evidence/local/cpu-list-count.c`. Requirements:

1. `cpu-list-count [FILE]` reads the first line of `FILE`, by default
   `/sys/devices/system/cpu/online`.
2. Accept comma-separated entries of the form `N` or `N-M`, where `N` and `M` are decimal
   numbers, and an optional trailing newline. An empty line or empty file means 0 CPUs.
3. Reject, with exit status 2 and a message on standard error that names the file and
   the problem: an empty entry, a range whose end is below its start, entries that overlap
   or are not in increasing order, characters other than digits, `-` and `,`, and CPU
   numbers above 1048575.
4. Exit with status 2 if the file cannot be opened or read.
5. On success, print `FILE: N CPU(s)` and exit with status 0.
6. Compile cleanly with the project flags:

   ```sh
   cc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0 \
      evidence/local/cpu-list-count.c -o build/cpu-list-count
   ```

**Pass criteria** — create each input with `printf '%s\n' 'INPUT' > /tmp/list.txt`:

| Input | Expected result |
| --- | --- |
| `0-15` | 16, exit 0 |
| `0` | 1, exit 0 |
| `0-1,3` | 3, exit 0 |
| `0,2,4-7` | 6, exit 0 |
| *(empty line)* | 0, exit 0 |
| `3-1` | error, exit 2 |
| `0-3,2-5` | error, exit 2 |
| `2,1` | error, exit 2 |
| `1,,2` | error, exit 2 |
| `0-` | error, exit 2 |
| `a` | error, exit 2 |
| `1048576` | error, exit 2 |
| a file that does not exist | error, exit 2 |

Then use your program on real interfaces: `online`, `possible`, `present`, `offline`,
`Cpus_allowed_list` (save it with `grep Cpus_allowed_list /proc/self/status | cut -f2 > /tmp/allowed.txt`),
and the same under `taskset -c 0`. Explain each count: which ones describe the system and
which describe a process?

**Stretch:** count the distinct `(physical_package_id, core_id)` pairs over the online
CPUs, using your parser to walk the online list, and compare the result with `lscpu`.

---

## Stage 5 — Debug

Use the [debugging log template](../../../evidence/templates/debugging-log.md) for each
scenario. Write each hypothesis before you test it, and open hints one at a time.

Evidence marked **captured** was recorded while this module was validated on a Windows
workstation (WSL 2, x86-64, Docker Engine in the WSL Ubuntu distribution, cgroup v1).
Evidence marked **constructed** is an illustrative example, not output from a real device.

### Scenario A — "`lscpu` shows more CPUs than `nproc`"

**Symptom.** "Our build script uses `nproc` and starts 2 jobs, but `lscpu` says the machine
has 16 CPUs. Is `nproc` broken, or is the CPU topology wrong?"

**Initial evidence (captured, inside a container):**

```text
$ lscpu | grep -E '^(CPU\(s\)|On-line CPU\(s\) list):'
CPU(s):                               16
On-line CPU(s) list:                  0-15
$ nproc
2
$ nproc --all
16
$ getconf _NPROCESSORS_ONLN
16
```

**Investigate:**

1. Write down what each tool counts, according to its manual page.
2. Compare `grep Cpus_allowed_list /proc/self/status` with the sysfs `online` file.
3. Check for environment variables that change `nproc`: `env | grep OMP_`.
4. Find out how the environment was started and whether a cgroup restricts CPUs or CPU
   time (Experiment 2.3, step 3).
5. Reproduce the symptom in your own environment with a controlled change.

**Answer before the hints:** Which tool answers "how many CPUs may this build use"? Could
the two tools ever both be "right"? What would a CPU-time quota change, and which tool
would notice it?

<details><summary>Hint 1</summary>

One tool asks about the system, the other about the calling process.

</details>
<details><summary>Hint 2</summary>

`taskset -c 0 nproc` changes only one of the two answers. Try it.

</details>

### Scenario B — "Free memory looks low"

**Symptom.** "Linux has almost no free RAM. The device must be running out of memory;
please find the leak."

**Initial evidence (constructed):**

```text
MemTotal:         500000 kB
MemFree:           18000 kB
MemAvailable:     310000 kB
Buffers:           12000 kB
Cached:           280000 kB
SReclaimable:      15000 kB
SwapTotal:             0 kB
SwapFree:              0 kB
```

**Investigate:**

1. Calculate each value as a percentage of `MemTotal`.
2. Using the definitions from Stage 2, decide which of the values describe memory that
   applications could obtain.
3. Reproduce the mechanism on your own system with the controlled page-cache change from
   Experiment 2.2.
4. Decide what further evidence over time would indicate a real problem.

**Answer before the hints:** What would happen to `MemFree` and `MemAvailable` if the
device read a large file? Would that indicate a leak? Which values would you watch to
detect a real leak?

<details><summary>Hint 1</summary>

Compare `MemFree` with `MemAvailable`, and ask what makes up the difference.

</details>
<details><summary>Hint 2</summary>

A single snapshot cannot show a trend.

</details>

### Scenario C — "The container reports more memory than its limit"

**Symptom.** "Our container is limited to 256 MiB, but `free` inside it shows 15 GiB. Is
the limit being ignored?"

**Initial evidence (captured, inside `docker run --memory=256m`):**

```text
$ free -h | head -2
               total        used        free      shared  buff/cache   available
Mem:            15Gi       2.6Gi        12Gi       3.8Mi       640Mi        12Gi
$ grep MemTotal /proc/meminfo
MemTotal:       16208208 kB
$ cat /sys/fs/cgroup/memory/memory.limit_in_bytes
268435456
```

**Investigate:**

1. Identify the cgroup version, and find the limit and the current charge for this
   container.
2. Using Diagram 3, explain where `free` gets its numbers and where the limit is stored.
3. Make a controlled change: write a file larger than the limit inside the container, and
   watch the charge and the limit-event counter (Experiment 2.3, step 4, including its
   safety check: never write the file to tmpfs).
4. State what a program inside the container should read to learn its memory budget.

**Answer before the hints:** Is the limit being ignored, or just not shown? Which of
`free`, `/proc/meminfo`, `sysinfo()` and the cgroup files would you trust for "how much
memory may this container use", and why?

<details><summary>Hint 1</summary>

`free` and `/proc/meminfo` report the kernel's system-wide counters.

</details>
<details><summary>Hint 2</summary>

Containers share the kernel (Module 01). What would the kernel have to do to show each
container a different `MemTotal`?

</details>

### Advanced challenge — embedded board memory discrepancy

A board specification lists 512 MB of DRAM, but Linux reports a noticeably smaller
`MemTotal`. Investigate the possible causes on a real board (Experiment 2.4) or on your
own system's boot log: firmware reservations, the kernel image, device-tree
`reserved-memory` regions, contiguous-memory (CMA) areas and boot options such as `mem=`.
Accept a conclusion only when a specific line of evidence supports it, and report any
remainder as unexplained.

---

## Stage 6 — Explain

Without reading this guide, give three short explanations to another engineer, using your
diagrams and your own evidence:

1. **CPU topology (about 3 minutes):** packages, cores, threads, logical CPUs, online CPUs
   and allowed CPUs on your system, and why `nproc` and `lscpu` can both be right.
2. **Memory state (about 3 minutes):** `MemTotal` compared with DRAM, `MemFree` compared
   with `MemAvailable`, and what the page-cache experiment showed.
3. **Resource visibility (diagram-based):** walk through Diagram 3 and explain which
   interfaces see container limits.

Then demonstrate `system-info`: run it, inject one failure, and explain the output line by
line. The listener asks two follow-up questions, which your instructor can supply. If you
work alone, record yourself and check against the four parts.

**Evidence:** diagrams, notes or a recording, and the follow-up questions with your
answers.

---

## Stage 7 — Reflect

Copy the [reflection template](../../../evidence/templates/reflection.md) to
`evidence/local/reflection-02.md` and answer it. Also answer, with references to your
evidence:

- What did you believe about CPU counts and free memory before this module?
- Which experiment changed your understanding most?
- Which discrepancy did you investigate, and what was its cause?
- What C functionality did you implement, and which test failure taught you most?
- What would you check first on an unfamiliar embedded board, and in which order?
- What did you **not** test (cgroup version, board, architecture), and why?

---

## Knowledge check

Answer on your own, and justify each answer with evidence or a documentation source.

1. A system reports 8 logical CPUs. Which statement is supported?
   - a) It has 8 physical cores.
   - b) It has 8 CPUs that Linux can schedule on, which may be cores or hardware threads.
   - c) Every process on it can use 8 CPUs.
   - d) It has 8 sockets.
2. `nproc` prints 2 and `getconf _NPROCESSORS_ONLN` prints 16 in the same shell. Which
   explanation fits?
   - a) One of the tools is broken.
   - b) 14 CPUs are offline.
   - c) The process's affinity or cpuset allows 2 of the 16 online CPUs.
   - d) The container has its own kernel with 2 CPUs.
3. A container has `cpu.max` of `50000 100000` and `cpuset.cpus.effective` of `0-3`. What
   may its tasks use?
4. Your system shows `MemFree` at 5 % of `MemTotal` and `MemAvailable` at 60 %. Is it short
   of memory? What would you check next?
5. Which of these are independent of each other: `free`, `/proc/meminfo`, `sysinfo()`?
   Explain with Diagram 3.
6. Does `sysinfo().freeram` mean the same as `MemAvailable`? Does `_SC_AVPHYS_PAGES`?
   Give evidence.
7. A program prints `totalram` from `sysinfo()` directly as bytes. On which systems is that
   wrong, and why does it work on most 64-bit PCs?
8. `/proc/meminfo` says `MemTotal: 2048 kB`. How many bytes is that, and what mistake
   gives 2,048,000?
9. Why can a board with 512 MB of DRAM report a smaller `MemTotal`? Name two causes and
   the evidence that would confirm each.
10. A container shows `MemTotal` of 15 GiB and has `memory.max` of `268435456`. How much
    memory may it use, and why do the two values differ?
11. Why must `errno` be set to 0 before `sysconf()`? Give one name for which -1 is not an
    error.
12. Why does CPU utilisation need two samples of `/proc/stat`, and why must guest time not
    be added to user time?

---

## Assessment and completion

### Mapping to the project rubric

Module 02 uses the existing [100-point Project 01 rubric](../../assessments/rubric.md)
without changing its categories, weights or pass thresholds.

| Rubric category | Weight | Module 02 evidence |
| --- | ---: | --- |
| Conceptual understanding | 15 | Stage 1 diagrams and predictions; knowledge check |
| System exploration | 15 | Stage 2 investigations, unit drill and interface notes |
| Experiments and evidence | 15 | Experiments 2.1 and 2.2: predictions, observations, calculations, analysis |
| C implementation | 20 | Answers W1–W8 and T1–T4; your parser passing `make test-meminfo` and `make clean test`; design comparison |
| Debugging | 15 | Debugging logs for Scenario A (CPU) and Scenario B or C (memory) |
| Technical explanation | 10 | Stage 6 explanations and demonstration |
| Independent challenge | 10 | `cpu-list-count`: pass criteria, real-interface results and explanation |

### Practical assessment

1. **Resource report:** completed Experiments 2.1 and 2.2 for one environment.
2. **Build demonstration:** your parser passing the tests, the program built with it,
   one injected failure explained, and your design comparison.
3. **Debugging:** at least one CPU scenario (A) and one memory scenario (B or C), each
   with a reproduction in your own environment.
4. **Independent challenge:** `cpu-list-count` with its pass-criteria results and the
   real-interface comparison.
5. **Explanation:** the Stage 6 teach-back.

A program that compiles and prints numbers earns little on its own. Each submission must
explain what the numbers mean, where they came from and what they cannot tell you.

### Completion gate

| Level | Required? | What it requires | What you may claim |
| --- | --- | --- | --- |
| **Essential** | Yes | Stages 1–7, Experiments 2.1 and 2.2, the guided parser, the coding challenge, Scenario A and Scenario B or C, and the knowledge check, all in **one** Linux environment | "Module 02 complete", with the environment named |
| **Containers** | No | Experiment 2.3 | "Investigated resource visibility under cgroup v*N*" |
| **CPU utilisation** | No | The advanced activity | "Measured CPU utilisation from /proc/stat" |
| **Hardware** | No | Experiment 2.4 and the board memory challenge with your own board evidence | "Observed on BeagleBone Black Rev *X* running *image*", for the commands you ran |

To pass, you need at least 70/100 overall, 14/20 for C implementation and 10/15 for
debugging, as defined in the rubric. In addition:

- every value must come from a system you used, and unavailable interfaces must be
  recorded as unavailable;
- every claim about a mechanism must be backed by a trace, a test or a documentation quote;
- no hardware claim may be made without evidence from that hardware.

---

## References

| Topic | Sources |
| --- | --- |
| CPU tools | [lscpu(1)](https://man7.org/linux/man-pages/man1/lscpu.1.html), [nproc(1)](https://man7.org/linux/man-pages/man1/nproc.1.html), [taskset(1)](https://man7.org/linux/man-pages/man1/taskset.1.html) |
| CPU interfaces | [proc_cpuinfo(5)](https://man7.org/linux/man-pages/man5/proc_cpuinfo.5.html), [proc_stat(5)](https://man7.org/linux/man-pages/man5/proc_stat.5.html), [proc_pid_status(5)](https://man7.org/linux/man-pages/man5/proc_pid_status.5.html), kernel [CPU topology](https://docs.kernel.org/admin-guide/cputopology.html) |
| Memory | [proc_meminfo(5)](https://man7.org/linux/man-pages/man5/proc_meminfo.5.html), kernel [`/proc` documentation](https://docs.kernel.org/filesystems/proc.html), [free(1)](https://man7.org/linux/man-pages/man1/free.1.html) |
| C APIs | [sysconf(3)](https://man7.org/linux/man-pages/man3/sysconf.3.html), POSIX [sysconf()](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/functions/sysconf.html), [sysinfo(2)](https://man7.org/linux/man-pages/man2/sysinfo.2.html), [getauxval(3)](https://man7.org/linux/man-pages/man3/getauxval.3.html) |
| Resource controls | kernel [cgroup v2](https://docs.kernel.org/admin-guide/cgroup-v2.html) |
| Hardware | [BeagleBone Black documentation](https://docs.beagleboard.org/boards/beaglebone/black/) |
