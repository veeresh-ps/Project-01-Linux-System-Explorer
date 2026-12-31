# Module 01 — System Identity and Kernel Information

> **Engineering question:** How does a Linux system identify itself, and where does each
> piece of that identity actually come from?

You are given a shell on an unfamiliar Linux system: a board on your bench, a CI runner,
a colleague's container. A bug report says "fails on Ubuntu 24.04 with kernel 6.8 on the
Arm board". Before you debug anything, you need to know which kernel is really running,
which distribution is installed, what the system calls itself and which machine type the
kernel reports. Just as important, you need to know what none of those values can tell
you about the physical hardware. Engineers who skip this step test fixes on the wrong
kernel, report bugs against the wrong distribution, or "verify" a board they never
identified.

## Module at a glance

| | |
| --- | --- |
| **Essential path** | One Linux environment. The project's Ubuntu 24.04 Dev Container is recommended; a native Ubuntu host also works. About 4–6 hours. |
| **Optional extensions** | [Experiment 02](#experiment-02--compare-two-environments-optional) compares two environments. [Experiment 03](#experiment-03--beaglebone-black-optional-hardware) adds a real BeagleBone Black. Neither is required to complete the module. |
| **You will produce** | An experiment record, debugging logs, a small C program, a spoken explanation and a reflection. |
| **Instructor material** | Instructor-only [guide](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor/blob/main/docs/modules/01-system-identity/instructor-guide.md) (access restricted to instructors). Open it only after recording your own reasoning. |

| Stage | What you do | Evidence you keep |
| --- | --- | --- |
| 1 Understand | Build a model of five identity layers; predict | Annotated diagram, predictions |
| 2 Explore | Classify each interface; find key facts in the manuals | Classification notes, quotes |
| 3 Experiment | Experiment 01: collect, trace and cross-check | Completed worksheet |
| 4 Build | Trace the program, force its error path, write a cross-check | Answers, traces, program, test results |
| 5 Debug | Investigate three mismatches and one unguided challenge | Debugging logs, investigation report |
| 6 Explain | Teach the mechanism to another engineer | Diagram, explanation, answers to questions |
| 7 Reflect | Assess what you can now do on your own | Reflection |

## What you will be able to do

1. Classify any identity value as **kernel build identity**, **runtime hostname**,
   **machine architecture**, **distribution identity** or **physical hardware identity**,
   and state one thing it does not prove.
2. Name the kind of interface behind each tool (utility, C library function, system
   call, procfs file or regular file) and prove its mechanism with `strace`.
3. Trace `src/main.c` line by line, including its error path, and validate its output
   against an independent source.
4. Write a C program that cross-checks `uname()` against procfs and handles unavailable
   interfaces.
5. Investigate an identity mismatch from evidence and decide whether it is a layer
   difference, an environment boundary, a per-process view or a real defect.
6. Explain your findings to another engineer without overstating what you know about
   the hardware.

## Before you start

- **C:** structures, the `&` operator, return values, `errno` and `perror()`.
- **Shell:** run commands, read error messages, redirect output and edit a text file.
- **Tools:** the Dev Container already has `gcc`, `make`, `strace` and `setarch`. On a
  native Ubuntu host, install anything missing with `sudo apt install build-essential strace`.
- **Privileges:** you do not need root. Do not change the hostname or kernel settings.
- **Manual pages:** the container image is minimized and has no `man` pages. Use the
  online manual pages linked in each section.
- **Evidence:** keep your records in `evidence/local/`, which Git ignores. Command output
  contains hostnames, domain names and machine IDs; redact them before you share it.

```sh
mkdir -p evidence/local
cp evidence/templates/experiment.md evidence/local/experiment-01-container.md
```

Replace `-container` with `-host`, `-wsl`, `-vm` or `-beaglebone` to match where you work.

---

## Stage 1 — Understand: one system, five identities

"Identity" sounds like one fact. It is at least five, each owned by a different part of
the system and each changing for a different reason.

| Identity layer | Question it answers | Who sets the value | Typical evidence | What it does **not** prove |
| --- | --- | --- | --- | --- |
| Kernel build identity | Which kernel binary is running? | Fixed when that kernel was built | `uname -s`, `-r`, `-v`; `/proc/version` | Which distribution is installed; which board |
| Runtime hostname | What does this system or container call itself? | Set at runtime with `sethostname()` by init or systemd (often from `/etc/hostname`) or by a container runtime. Stored per UTS namespace | `hostname`, `uname -n` | The DNS name; which physical machine |
| Machine architecture | Which machine type does the kernel report to this process? | The kernel's architecture code | `uname -m` | Board, SoC, CPU model or revision |
| Distribution identity | Which OS userspace is installed in this root filesystem? | The distribution or image builder, as a file | `/etc/os-release` | Which kernel is running |
| Physical hardware identity | Which actual board, SoC, revision and serial number? | The manufacturer | Board markings, board ID EEPROM; a device tree is a software description of it | This is the layer the others cannot prove; no `uname` value identifies it |

The layers are related: a kernel built for 32-bit Arm reports an Arm machine type, and a
distribution normally ships its own kernel. They are still not interchangeable, and the
rest of this module trains you to keep them apart.

**Diagram 1 — Who sets each identity value**

```mermaid
flowchart TB
    subgraph IMG["Root filesystem image: host or container"]
        OSR["/etc/os-release<br/>distribution identity"]
        ETCH["/etc/hostname<br/>hostname configuration"]
    end
    subgraph KER["Running Linux kernel: one per machine or VM"]
        BUILD["sysname, release, version<br/>fixed when the kernel was built"]
        MACH["machine<br/>reported by the kernel's architecture code"]
        subgraph NS["UTS namespace: one per host or container"]
            NODE["nodename = runtime hostname"]
        end
    end
    subgraph HWB["Physical hardware"]
        BOARD["Board, SoC, revision, serial number"]
    end
    RT["Container runtime"]
    ETCH -.->|"read at boot by init or systemd,<br/>which calls sethostname()"| NODE
    RT -.->|"sets the hostname of the<br/>container's own UTS namespace"| NODE
    KER -->|"runs on"| HWB
```

Read the diagram as a set of predictions:

- Switching to a different container image changes `/etc/os-release` but not the kernel.
- Booting a different kernel changes `release` and `version` but not `/etc/os-release`.
- Each container normally has its own hostname, yet all containers on one engine share
  one kernel.
- Nothing inside the kernel box identifies the board.

### Where does a container's kernel come from?

A standard Linux container is a group of ordinary processes on an existing Linux kernel,
isolated with namespaces. It has its own root filesystem, and therefore its own
`/etc/os-release`. It usually has its own UTS namespace, and therefore its own hostname.
It does **not** boot a kernel of its own. Its kernel is whichever kernel runs the
container engine:

| How Docker is provided | Kernel that containers report |
| --- | --- |
| Docker Engine installed directly on a Linux host | The host's kernel |
| Docker Engine installed inside a WSL 2 distribution, or [Docker Desktop with the WSL 2 backend](https://docs.docker.com/desktop/features/wsl/) | The WSL 2 kernel, which [all WSL 2 distributions share](https://learn.microsoft.com/en-us/windows/wsl/about) |
| Docker Desktop on macOS or Windows (other backends), or [Docker Desktop for Linux](https://docs.docker.com/desktop/troubleshoot-and-support/faqs/linuxfaqs/) | The kernel of Docker Desktop's own Linux VM. This is not the macOS or Windows kernel, and not your Linux host's kernel |
| Docker Engine inside any Linux VM | That VM's kernel |

Sandboxed runtimes that give each container its own VM or a user-space kernel are
exceptions. If you are unsure what runs your containers, record what you know and what
you do not.

A container never emulates hardware. An Ubuntu container on an x86-64 PC is not a
BeagleBone Black, whatever image it runs.

### Stage 1 activity — model and predict

1. Copy Diagram 1 on paper or into your evidence file. Mark where each of these comes
   from in *your* environment: the release printed by `./build/system-info`, the
   `VERSION_ID` in `/etc/os-release`, and your shell's hostname.
2. In the **Prediction** section of your evidence file, answer each question with a
   reason:
   - In the Dev Container, will `/etc/os-release` and `uname -r` both point to
     Ubuntu 24.04?
   - Will the container's hostname match your computer's name?
   - Can `uname -m` tell you which computer you are using?
   - Does `hostname` read a file, ask the kernel or ask a service?

Predictions are assessed on reasoning, not on being right. Keep the wrong ones; they show
what changed in your understanding.

**Evidence:** an annotated diagram and four reasoned predictions.

---

## Stage 2 — Explore: what kind of interface is each tool?

### Vocabulary first

| Term | Meaning | Examples in this module | How to recognise it |
| --- | --- | --- | --- |
| Shell command line | Text you type; the shell finds and runs a program | `uname -r` | `type uname` shows what the shell will run |
| Userspace utility | An executable program | `uname`, `hostname`, `hostnamectl`, `cat`, `strace` | Manual section 1 or 8 |
| C library function | A function in libc that programs call | `uname()`, `gethostname()`, `fopen()` | Manual section 2 (system-call wrappers) or 3 |
| System call | A request from a process to the kernel | `uname`, `openat`, `read` | Visible with `strace` |
| procfs or sysctl file | A pseudo-file the kernel generates when you read it | `/proc/version`, `/proc/sys/kernel/osrelease` | Filesystem type `proc`; size 0 |
| Regular file | Data stored in a filesystem | `/etc/os-release` | An ordinary filesystem type, such as ext4 or overlayfs |

The name `uname` refers to three different things: a utility, a C library function and a
Linux system call. POSIX specifies the utility and the function, but not how they are
implemented. On Linux with glibc, the `uname()` function is a thin wrapper around a system
call of the same name, which is why its manual page, [uname(2)](https://man7.org/linux/man-pages/man2/uname.2.html),
is in section 2.

`strace` runs a program and prints each system call it makes to standard error. In this
module you use it to replace assumptions about mechanisms with evidence.

### Portable or Linux-specific?

| Guaranteed by POSIX | Linux-, glibc- or tool-specific |
| --- | --- |
| [`uname()`](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/functions/uname.html) fills a `struct utsname` with `sysname`, `nodename`, `release`, `version` and `machine` | `uname()` is a system call; glibc's wrapper invokes it |
| Returns a non-negative value on success, or −1 with `errno` set | Linux returns 0 on success; its only documented error is `EFAULT` |
| Member sizes and formats are implementation-defined | With glibc each member is a 65-byte array; values are NUL-terminated |
| The [`uname` utility](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/utilities/uname.html) supports `-a`, `-m`, `-n`, `-r`, `-s`, `-v` | GNU `-o`, `-p`, `-i`; the `hostname` and `hostnamectl` utilities; procfs; UTS namespaces; process personalities |

### Activity 2.1 — classify by evidence

```sh
type uname hostname hostnamectl
stat -f -c '%T  %n' /proc/sys/kernel/osrelease /etc/os-release
ls -l /etc/os-release /proc/sys/kernel/osrelease
```

`stat -f` reports the filesystem that holds a path, and `%T` prints its type. Record which
path lives on a `proc` filesystem, why a 0-byte file can still return text, what
`/etc/os-release` points to, and whether `hostnamectl` exists in your environment.

### Activity 2.2 — find it in the manual

Quote one sentence from each source into your evidence file, with its link:

1. [uname(2)](https://man7.org/linux/man-pages/man2/uname.2.html): which fields are built
   into the kernel, and which is configured at runtime?
2. [gethostname(2)](https://man7.org/linux/man-pages/man2/gethostname.2.html), section
   "C library/kernel differences": how does glibc implement `gethostname()`?
3. [proc_version(5)](https://man7.org/linux/man-pages/man5/proc_version.5.html): which
   three files does `/proc/version` include?
4. [os-release(5)](https://man7.org/linux/man-pages/man5/os-release.5.html): which of
   `/etc/os-release` and `/usr/lib/os-release` takes precedence?
5. [uts_namespaces(7)](https://man7.org/linux/man-pages/man7/uts_namespaces.7.html):
   which identifiers does a UTS namespace isolate?

### Interface reference

The kernel's identity data is the `struct utsname` that the uname system call returns.
Most interfaces in this module are different windows onto those fields:

| Field | Utility option | procfs file | Meaning | Value set by | Does not tell you |
| --- | --- | --- | --- | --- | --- |
| `sysname` | `uname -s` | `/proc/sys/kernel/ostype` | Kernel name: `Linux` on Linux | Kernel build | The distribution |
| `nodename` | `uname -n`, `hostname` | `/proc/sys/kernel/hostname` | Hostname of the caller's UTS namespace | `sethostname()` at runtime | The DNS name; the physical machine |
| `release` | `uname -r` | `/proc/sys/kernel/osrelease` | Kernel release: usually an upstream version plus a vendor or local suffix | Kernel build | The distribution version; the hardware |
| `version` | `uname -v` | `/proc/sys/kernel/version` | Build description: a build counter such as `#1`, selected build options such as `SMP` or `PREEMPT`, and the build time | Kernel build | The upstream version number, which is in `release` |
| `machine` | `uname -m` | — | Machine type reported to this process, for example `x86_64`, `aarch64` or `armv7l` | Kernel architecture code | Board, SoC, CPU model or revision |

- [uname(2)](https://man7.org/linux/man-pages/man2/uname.2.html) states that the kernel
  has the name, release, version and machine type built in, while `nodename` is
  configured. On 32-bit Arm the kernel composes the machine string at boot from the CPU
  architecture it detects ([`arch/arm/kernel/setup.c`](https://github.com/torvalds/linux/blob/master/arch/arm/kernel/setup.c)).
- The procfs files are described in [proc_sys_kernel(5)](https://man7.org/linux/man-pages/man5/proc_sys_kernel.5.html)
  and the kernel's [`/proc/sys/kernel` documentation](https://www.kernel.org/doc/html/latest/admin-guide/sysctl/kernel.html).
  `/proc/sys/kernel/hostname` can also *set* the hostname when written with privileges;
  in this module you only read it.
- glibc's `struct utsname` has a sixth member, `domainname` (the NIS domain name), which
  is visible only with `_GNU_SOURCE`. Stage 4 shows why the project build cannot see it.

The remaining interfaces do not map to a single field:

**`uname -a`** prints several fields on one line. [GNU `uname`](https://man7.org/linux/man-pages/man1/uname.1.html)
prints `-s -n -r -v -m`, then `-p` and `-i`, which are omitted when unknown (Ubuntu's build
prints the machine string for both), then `-o`. Not every field comes from the kernel;
Experiment 01 asks you to find out which one does not. Use `uname -a` for a quick
snapshot in a bug report; in scripts, use the individual options.

**`hostname`** prints the hostname of the current UTS namespace. On Ubuntu the utility
calls glibc's `gethostname()`, and on Linux glibc implements `gethostname()` by calling
`uname()` and copying `nodename` ([gethostname(2)](https://man7.org/linux/man-pages/man2/gethostname.2.html)).
Other implementations, such as the BusyBox applets common on small embedded images, may
differ, so check which one you are running with `type hostname`. Use `hostname` to confirm
which system or container a shell is in. Note that `hostname -f` and `hostname -d` query
name resolution (DNS or `/etc/hosts`), which is a different mechanism outside this module.

**`hostnamectl` (optional)** is a client of the systemd service `systemd-hostnamed`,
reached over D-Bus. It reports:

- the static hostname from `/etc/hostname`;
- the kernel's current (transient) hostname;
- the OS name from `os-release`;
- the kernel name, release and version as reported by `uname(2)`;
- hardware, firmware and virtualization details, when systemd can detect them
  ([org.freedesktop.hostname1](https://www.freedesktop.org/software/systemd/man/latest/org.freedesktop.hostname1.html)).

It therefore mixes several identity layers on one screen; for each line, ask which layer
it belongs to. It needs systemd and D-Bus, so it is not installed in the project container
and is often missing from minimal embedded images. "Unavailable" is a valid result; record
the exact message. Its output includes a machine ID and boot ID, so redact them before
sharing.

**`/etc/os-release`** is a regular file shipped with the distribution or written by an
image builder. Its key fields are `ID`, `VERSION_ID`, `VERSION_CODENAME` and `PRETTY_NAME`.
`/etc/os-release` takes precedence over `/usr/lib/os-release`; on Ubuntu the first is a
symbolic link to the second ([os-release(5)](https://man7.org/linux/man-pages/man5/os-release.5.html)).
The kernel never writes this file, so it changes when the root filesystem changes, not
when a different kernel boots. A custom embedded image can contain any text here, so treat
the file as the image's claim about itself. Use it to decide which package manager, library
versions and documentation apply.

**`/proc/version`** is generated by the kernel when it is read. It combines `ostype`,
`osrelease` and `version`, and adds who built the kernel and with which compiler
([proc_version(5)](https://man7.org/linux/man-pages/man5/proc_version.5.html)). The compiler
string matters when you must build kernel modules with a matching toolchain. The format is
written for people; scripts should read the individual sysctl files.

**`/proc/sys/kernel/*`** files (see the field table) are read with ordinary `open()` and
`read()` calls. The kernel generates their content from the same identity data that
`uname()` uses, for the reader's UTS namespace.

**Diagram 2 — How each tool reaches the data**

```mermaid
flowchart LR
    subgraph USER["Userspace"]
        direction TB
        APP["./build/system-info"]
        UN["uname utility"]
        HN["hostname utility"]
        CAT["cat"]
        HC["hostnamectl (optional)"]
        HD["systemd-hostnamed service"]
        subgraph LIBC["C library: glibc"]
            LU["uname()"]
            LG["gethostname()"]
            LIO["open() and read()"]
        end
    end
    subgraph KERNEL["Linux kernel"]
        direction TB
        SCU["uname system call"]
        SCF["openat and read system calls"]
        PROCFS["procfs and sysctl<br/>/proc/version<br/>/proc/sys/kernel/*"]
        UTS[("Identity data of the caller's<br/>UTS namespace")]
    end
    FILE[("/etc/os-release<br/>stored in the root filesystem")]

    APP --> LU
    UN --> LU
    HN --> LG --> LU
    LU --> SCU --> UTS
    CAT --> LIO --> SCF
    SCF --> PROCFS --> UTS
    SCF --> FILE
    HC -->|"D-Bus"| HD
    HD --> LU
    HD --> LIO
```

How to read it:

1. `system-info`, `uname` and `hostname` all end in the same system call. If they
   disagree, first suspect how each program asks and prints: options, formatting or a
   different binary on `PATH`.
2. The procfs files are a second, separate path to the same kernel data, which makes them
   useful for cross-checking.
3. `/etc/os-release` is stored data. The kernel delivers its bytes but never generates them
   from its identity data.
4. `hostnamectl` reads nothing itself; it asks a service that gathers values from several
   sources.

---

## Stage 3 — Experiment

### Experiment 01 — Identify one Linux system (essential)

Complete the [Experiment 01 worksheet](../../experiment-01-system-identity.md). It works in
any single Linux environment and has three parts:

- **A** — collect and classify every source;
- **B** — use `strace` to prove how each tool obtains its value;
- **C** — cross-check each kernel value against an independent path.

Experiment 01 in one environment satisfies the essential path. Experiments 02 and 03 are
optional extensions.

### Experiment 02 — Compare two environments (optional)

**Engineering question:** When two environments show different identity values, which
differences come from the root filesystem image, which from the UTS namespace and which
from a different kernel?

**Objective:** Compare two environments with the same commands, explain every match and
difference by layer, and test at least one explanation with a controlled change.

**Prerequisites:** Experiment 01 completed in at least one of the two environments.

**Environment:** Container-compatible and Ubuntu-host compatible. Suitable pairs:

- the Dev Container and the host shell that runs Docker;
- two WSL 2 distributions;
- a host and a Linux VM;
- two containers started from different images on the same engine, for example
  `ubuntu:24.04` and `debian:12`. This needs network access to pull an image.

**Initial conditions:** Record how each environment is provided. From a host terminal
where `docker` works (not inside the Dev Container), run:

```sh
docker info --format 'Engine OS: {{.OperatingSystem}} | Engine kernel: {{.KernelVersion}}'
```

If you do not know whether you use Docker Engine or Docker Desktop, or which backend,
write that down rather than guessing.

**Predictions:** For each item (`ID`/`VERSION_ID`, kernel release, kernel version,
machine, hostname), predict *same* or *different* and give the layer that justifies your
prediction.

**Procedure:**

1. In environment A, run this capture block and save its output:

   ```sh
   for cmd in 'uname -s' 'uname -n' 'uname -r' 'uname -v' 'uname -m' \
              'cat /proc/sys/kernel/osrelease' 'cat /proc/sys/kernel/hostname'; do
       printf '%-32s %s\n' "$cmd" "$($cmd 2>&1)"
   done
   grep -E '^(ID|VERSION_ID|PRETTY_NAME)=' /etc/os-release
   ```

2. Run the same block in environment B.
3. Make a controlled change to test the hostname hypothesis. From a host terminal, start a
   container with a hostname you choose and observe which values change:

   ```sh
   docker run --rm --hostname efa-test ubuntu:24.04 sh -c 'uname -n; uname -r; grep VERSION_ID /etc/os-release'
   ```

**Observation table:**

| Item | Environment A | Environment B | Same? | As predicted? | Layer that explains it |
| --- | --- | --- | --- | --- | --- |
| `ID` / `VERSION_ID` | | | | | |
| Kernel release | | | | | |
| Kernel version | | | | | |
| Machine | | | | | |
| Hostname | | | | | |
| Engine OS and kernel (`docker info`) | | | | | |

**Analysis questions:**

1. Which rows differ? For each, name the layer and the evidence.
2. Did the kernel release match? What does that tell you about where the container's
   kernel runs? Does `docker info` agree?
3. What sets the container's hostname? What did the controlled change prove, and what did
   it leave unchanged?
4. If the kernels differed, which boundary explains it: a VM, Docker Desktop's VM or a
   different machine?
5. What can you still not conclude about the hardware?

**Expected reasoning:** A complete analysis assigns every difference to one layer and
supports at least one assignment with a controlled change or a source outside both
environments. It separates "different image" from "different namespace" from "different
kernel", and it does not treat the second environment as evidence about hardware.

**Troubleshooting:**

- `docker: command not found` inside the Dev Container is expected; run Docker commands
  from the host terminal.
- If you get `permission denied` on the Docker socket, use the terminal where you
  normally run Docker. If that is not possible, mark that step **not tested**.
- If no second environment is available, skip this experiment; the essential path does
  not require it.

**Evidence to capture:** both raw captures, the `docker info` line, the controlled-change
output, the completed table and your conclusions. Label each capture with its platform.

**Completion criteria:** every row is explained by a layer; at least one explanation is
tested; unexplained differences are listed as open questions.

<details><summary>Hint 1</summary>

Sort the rows into three groups: comes from the image, comes from the kernel build, comes
from the namespace.

</details>
<details><summary>Hint 2</summary>

Ask "on which machine does the container engine run?" and answer it with `docker info`,
not with assumptions.

</details>
<details><summary>Hint 3</summary>

Compare the container's hostname with the `CONTAINER ID` column of `docker ps`.

</details>

### Experiment 03 — BeagleBone Black (optional hardware)

> **No board results are provided in this module, and none were validated while writing
> it.** Every value you record must come from your own board.

**Engineering question:** On a real embedded board, what does kernel identity tell you
about the hardware, and what additional evidence do you need to identify the board?

**Objective:** Repeat the Experiment 01 collection on a BeagleBone Black, collect
board-identity evidence separately, and explain what each source proves.

**Prerequisites:** Experiment 01 completed; a BeagleBone Black booted from a Debian image;
serial-console or SSH access; a way to copy text off the board.

**Platform:** BeagleBone-specific and optional. The official
[high-level specification](https://docs.beagleboard.org/boards/beaglebone/black/ch05.html)
describes the board: an AM335x processor, 512 MB DDR3L memory, eMMC storage, and a board
ID EEPROM that holds the board name, serial number and revision. A specification
describes the product, not the state of *your* board.

**Initial conditions:** Record the board revision as printed on the physical board, the
image file name and date you flashed, the boot source (eMMC or microSD) if you know it,
and how you connected.

**Predictions:** What will `uname -m` report, and what will it tell you about the board?
Will `/etc/os-release` name Debian? Will `hostnamectl` be available? Which source, if any,
will identify the board revision?

**Procedure:**

1. Run Experiment 01 Part A on the board. If `gcc` and `make` are installed, build and
   run `./build/system-info`. If they are not, record that as **not tested**;
   cross-compiling is outside this module. Run Part B only if `strace` is installed.
2. Collect board-identity evidence (read-only):

   ```sh
   tr -d '\0' < /proc/device-tree/model; echo
   tr '\0' '\n' < /proc/device-tree/compatible
   find /sys/bus/i2c/devices/ -name eeprom 2>/dev/null
   ```

   `/proc/device-tree` is the stable path to the device tree the kernel booted with
   ([kernel ABI](https://www.kernel.org/doc/Documentation/ABI/testing/sysfs-firmware-ofw)).
   Whether the board ID EEPROM is visible to Linux, and at which path, depends on the
   kernel and device tree. If you find it, inspect the first bytes with
   `sudo hexdump -C <path> | head -n 4` and record the path you used. It contains the
   serial number, so redact that before sharing.
3. If the image provides a build description file, such as `/etc/dogtag` on some
   BeagleBoard.org images, record it; otherwise record that it is absent.

**Observation table:**

| Evidence | Value, or exact error | Layer | What produced it | What could make it wrong |
| --- | --- | --- | --- | --- |
| Physical board marking | | | | |
| `uname -m` | | | | |
| `uname -r` | | | | |
| `/etc/os-release` | | | | |
| `/proc/device-tree/model` | | | | |
| Board ID EEPROM | | | | |
| `hostnamectl` | | | | |

**Analysis questions:**

1. Could a different board running the same image report the same `uname -a` line?
2. Who chose the device tree the kernel booted with? Could it describe a different board
   from the one in front of you?
3. Which source most directly reflects the physical board, and why?
4. Compare these results with your container or host results. Explain each difference by
   layer.

**Expected reasoning:** For each source, a complete analysis states who or what produced
the value and what would make it wrong (a different image, boot configuration or board).
It ranks the sources by how directly they reflect the physical board, with a
justification, and limits every hardware claim to the evidence collected.

**Troubleshooting:** If `/proc/device-tree` is missing, record it; the kernel may not use a
device tree, or procfs may be restricted. If the EEPROM is not found, record the search you
ran. If you have no network access, copy output from your serial-console log. Do not
install or reconfigure packages on the board just to make an optional tool work.

**Evidence to capture:** a board-labeled evidence file with the physical revision, image
details, date, raw outputs and the comparison with Experiment 01.

**Completion criteria:** the revision is recorded from the physical board; all outputs come
from that board on a stated date; every hardware claim is tied to hardware-specific
evidence; and you claim validation only for the commands you actually ran.

<details><summary>Hint 1</summary>

List what would change if you moved the same microSD card to a different board.

</details>
<details><summary>Hint 2</summary>

A device tree is chosen by the boot configuration. It describes the board it was written
for.

</details>

---

## Stage 4 — Build: trace the program, then extend it

### 4.1 Read the program like a reviewer

The identity part of [`src/main.c`](../../../src/main.c). Module 02 later adds CPU and
memory reporting after these lines; it does not change them.

```c
struct utsname system_info;

if (uname(&system_info) == -1) {
    perror("uname");
    return 1;
}

printf("Kernel system name: %s\n", system_info.sysname);
printf("UTS node name: %s\n", system_info.nodename);
printf("Kernel release: %s\n", system_info.release);
printf("Kernel version: %s\n", system_info.version);
printf("Machine architecture: %s\n", system_info.machine);

/* Module 02: the CPU and memory report follows here. */
```

**Diagram 3 — One call from the program to the kernel and back**

```mermaid
sequenceDiagram
    participant P as system-info main()
    participant L as glibc uname()
    participant K as Linux kernel
    P->>L: uname(&system_info)
    L->>K: uname system call with the address of system_info
    K->>K: copy the identity data for this process<br/>into the caller's buffer
    K-->>L: 0, or the EFAULT error if the address is invalid
    L-->>P: 0 on success, or -1 with errno set
    P->>P: printf each field, or perror() and return 1
```

Answer these in your evidence file by tracing the code, not by guessing:

- **W1.** Where does the memory for `system_info` live? Who writes the strings into it?
  Does the program allocate or free anything?
- **W2.** Why does the program pass `&system_info`? What does the kernel need in order to
  return the result?
- **W3.** POSIX promises a non-negative value on success, and Linux documents 0. Why is
  testing `== -1` correct for both? Would `!= 0` be equally portable?
- **W4.** Which error does uname(2) document, and can this program cause it as written?
- **W5.** On failure, what does `perror("uname")` print, and to which stream? Why does
  `main` return 1, and which part of this project notices? Read
  [`tests/test-system-info.sh`](../../../tests/test-system-info.sh).
- **W6.** Why is it safe to print each field with `%s`?
- **W7.** Map each output line to a `uname` option and a procfs file.
- **W8.** Copy `src/main.c` to `evidence/local/domainname.c` and add a line that prints
  `system_info.domainname`. Compile it with the project's flags, shown below. Read the
  error, find `CPPFLAGS` in the [Makefile](../../../Makefile), and explain the error. What
  does it teach you about relying on non-POSIX members in portable code?

```sh
cc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -Werror \
   evidence/local/domainname.c -o build/domainname
```

### 4.2 Watch the call and force the error path

```sh
make
strace -e trace=uname ./build/system-info
strace -v -e trace=uname -o build/uname-trace.txt ./build/system-info
cat build/uname-trace.txt
strace -e trace=uname -e inject=uname:error=EFAULT ./build/system-info
echo "exit status: $?"
```

`-v` prints the whole structure that the kernel returned, and `-o` writes the trace to a
file. `-e inject=uname:error=EFAULT` makes the system call fail on purpose, so you can run
the real error path without changing the code ([strace(1)](https://man7.org/linux/man-pages/man1/strace.1.html)).
The verbose trace includes your hostname and NIS domain name; redact them before sharing.

- **T1.** Which output comes from the kernel and which from `printf`? Compare the trace
  with the program's output field by field.
- **T2.** After the injected failure, which lines of `main` ran? Which exit status did the
  shell receive, and where did it come from?
- **T3.** Why is fault injection a better test of the error path than editing the code to
  pass an invalid pointer?
- **T4.** `make test` compares `system-info` with the `uname` utility, and both use the
  same system call. Which bugs can this test catch, and which can it never catch? What
  would be a more independent check?

### 4.3 Coding challenge — `release-check`

Write a new program; do not copy `src/main.c`. Put the source in
`evidence/local/release-check.c`, where Git ignores it and `make clean` does not delete it.

Requirements:

1. Call `uname()` and handle a failure.
2. Read the first line of `/proc/sys/kernel/osrelease` and remove the trailing newline.
3. Accept an optional path argument that replaces the default path, so that you can test
   unavailable sources.
4. Print both values, followed by `MATCH` or `MISMATCH`.
5. Exit with 0 for a match, 1 for a mismatch, and 2 if a source is unavailable or a call
   fails. Write error messages to standard error and name the failing source.
6. Compile cleanly with the project flags:

   ```sh
   cc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0 \
      evidence/local/release-check.c -o build/release-check
   ```

Run each test, then record the output and exit status:

| Condition | Command |
| --- | --- |
| Normal | `./build/release-check` |
| Missing source | `./build/release-check /nonexistent` |
| Empty source | `./build/release-check /dev/null` |
| `uname()` fails | `strace -e trace=uname -e inject=uname:error=EFAULT ./build/release-check` |

Then explain: Why is a procfs file a more independent witness than the `uname` utility?
Why must the newline be removed? What buffer size did you choose, and what happens if the
line is longer?

**Stretch:** compare `nodename` with `/proc/sys/kernel/hostname` using the same helper
function.

<details><summary>Hint 1</summary>

`fopen()`, `fgets()` and `fclose()` are enough to read one line.

</details>
<details><summary>Hint 2</summary>

`fgets()` returns `NULL` both at end of file and on a read error; `ferror()` tells them
apart.

</details>
<details><summary>Hint 3</summary>

`strcspn(line, "\n")` returns the index of the first newline, or the string length if there
is none.

</details>

---

## Stage 5 — Debug

Use the [debugging log template](../../../evidence/templates/debugging-log.md) for each
scenario. Write each hypothesis before you test it, and open the hints one at a time, only
after you have recorded what you tried.

Evidence marked **captured** was recorded while this module was validated on a Windows
workstation running WSL 2, with Docker Engine installed in the WSL Ubuntu distribution;
hostnames are redacted. Evidence marked **reported claim** is a constructed example, not
output from a real board.

### Scenario A — "Ubuntu 24.04, but the kernel is 5.15?"

**Symptom.** A teammate reports: "The project container is misconfigured. `/etc/os-release`
says Ubuntu 24.04, but `uname -r` shows a 5.15 kernel. Ubuntu 24.04 ships Linux 6.8."

**Initial evidence (captured, inside the project container):**

```text
$ grep -E '^(PRETTY_NAME|VERSION_ID)=' /etc/os-release
PRETTY_NAME="Ubuntu 24.04.5 LTS"
VERSION_ID="24.04"
$ uname -r
5.15.167.4-microsoft-standard-WSL2
```

**Investigate:**

1. Classify each value by layer.
2. Confirm the kernel release inside the container through an independent path.
3. Find out where the container engine runs. From a terminal *outside* the container, run
   `docker info --format 'Engine OS: {{.OperatingSystem}} | Engine kernel: {{.KernelVersion}}'`.
4. Decide whether this is a defect, and state what evidence would prove a real one.

**Answer before opening the hints:** Which value would change if the image were rebuilt
from `ubuntu:22.04`? Which would change if the host booted a different kernel? Is the
teammate's statement about Ubuntu 24.04's kernel relevant to a container?

<details><summary>Hint 1</summary>

One of these values comes from a file inside the image; the other comes from the kernel
the container runs on.

</details>
<details><summary>Hint 2</summary>

Look at the table "Where does a container's kernel come from?" in Stage 1.

</details>

### Scenario B — "armv7l, so it is a BeagleBone"

**Symptom.** A test report says: "Target verified as BeagleBone Black Rev C: `uname -m`
reports `armv7l`."

**Initial evidence (reported claim):** the single string `armv7l`, with no other
information about the target.

**Investigate:**

1. Using the field table and uname(2), state what `machine` encodes.
2. List other kinds of systems that could report the same string.
3. List the evidence that would support "BeagleBone Black" and, separately, "Rev C".
4. Rewrite the report's claim so that it states only what the evidence supports.

**Answer before opening the hints:** Could two different boards running the same image
produce identical `uname -a` output? What would a reviewer need to see before accepting
"Rev C"?

<details><summary>Hint 1</summary>

The string names an instruction-set family, not a product.

</details>
<details><summary>Hint 2</summary>

Revisions of the same board run the same kernel image. Where is a revision recorded?

</details>

### Scenario C — "My container has a different identity"

**Symptom.** "In the container, `hostname` prints a random hex string instead of my
computer's name, but `uname -r` matches my host exactly. Is the container using my host's
identity or its own?"

**Initial evidence (captured; the workstation name is redacted):**

| Source | Host shell (WSL 2, Ubuntu 22.04) | Project container (Ubuntu 24.04) |
| --- | --- | --- |
| `hostname` | `<workstation-name>` | `2ad481514092` |
| `uname -r` | `5.15.167.4-microsoft-standard-WSL2` | `5.15.167.4-microsoft-standard-WSL2` |
| `VERSION_ID` | `22.04` | `24.04` |
| `hostnamectl` | Runs and prints a report | `command not found` |

**Investigate:**

1. Sort the rows into *differs* and *same*, and assign each row a layer.
2. Identify the 12-character string by comparing it with `docker ps` in a host terminal.
3. Test your hypothesis with a controlled change:
   `docker run --rm --hostname efa-test ubuntu:24.04 sh -c 'uname -n; uname -r'`.
4. Run `readlink /proc/self/ns/uts` in both shells. According to
   [namespaces(7)](https://man7.org/linux/man-pages/man7/namespaces.7.html), what does a
   different value mean?
5. Decide which identity is shared and which belongs to the container.

**Answer before opening the hints:** Does a different hostname imply a different kernel?
Why does `hostnamectl` work on one side only, and does that difference say anything about
the kernel?

<details><summary>Hint 1</summary>

Hostname, kernel and distribution are three different layers; check each one separately.

</details>
<details><summary>Hint 2</summary>

`hostnamectl` depends on software installed in the root filesystem, not on the kernel.

</details>

### Independent challenge — a value that depends on the process

This challenge has no step-by-step guidance. Use the tools and sources from this module.

A build engineer reports: "On our x86-64 build server, a legacy packaging script prints
`i686` as the machine, and a vendor installer reports a kernel release starting with
`2.6`. The server runs a modern kernel. Is the kernel lying, or are our tools broken?"

You can reproduce the conditions those programs run under:

```sh
setarch linux32 ./build/system-info
setarch --uname-2.6 ./build/system-info
```

On a 64-bit Arm environment the first command shows a different 32-bit machine string. On
a 32-bit board such as the BeagleBone Black it has no visible effect; record what you
observe.

Deliver a short investigation report that:

1. explains what changed and where: in the utility, the C library, the kernel or the
   identity data itself;
2. shows, with evidence, which sources still report the real running kernel;
3. recommends how a diagnostic tool should detect and report this situation.

Support every claim with a command and its output, a trace line or a documentation quote.

---

## Stage 6 — Explain

Explain the module to another engineer in about three minutes, using only your diagram and
your own evidence. Cover:

1. the five identity layers, with one value from your evidence for each layer you could
   observe;
2. the path from `./build/system-info` to the kernel and back, and the path for
   `cat /proc/sys/kernel/osrelease`, using your `strace` evidence;
3. why an Ubuntu 24.04 container is neither running Ubuntu's kernel nor emulating a
   BeagleBone Black;
4. one surprising result and how you investigated it.

The listener asks you two follow-up questions; your instructor can supply them. If you work
alone, record yourself, play it back and check it against the four points.

**Evidence:** your final diagram, notes or recording, and the questions you were asked
with your answers.

---

## Stage 7 — Reflect

Copy the [reflection template](../../../evidence/templates/reflection.md) to
`evidence/local/reflection-01.md` and answer it. Also answer:

- Which Stage 1 prediction was wrong, and what evidence changed your mind?
- On an unfamiliar board, which identity source would you check first, and why?
- What did `strace` show you that reading documentation alone did not?
- Which parts of this module did you **not** test (platform, tool or board), and why?

---

## Knowledge check

Answer on your own and justify each answer with your evidence or a documentation source.

1. In one shell, `/etc/os-release` shows `VERSION_ID="24.04"` and `uname -r` prints
   `5.15.167.4-microsoft-standard-WSL2`. Which statement is best supported?
   - a) The system is misconfigured, because Ubuntu 24.04 must run a 6.x kernel.
   - b) The userspace is Ubuntu 24.04; the kernel is a different build, supplied by
     whatever runs this environment.
   - c) WSL2 is the name of the distribution.
   - d) `/etc/os-release` is out of date and should be regenerated.
2. `uname -m` prints `armv7l`. What does this establish?
   - a) The board is a BeagleBone Black.
   - b) The SoC is an AM335x.
   - c) The kernel reports a 32-bit ARMv7-family machine type to this process.
   - d) The distribution is Debian for the armhf architecture.
3. Which of these is a system call?
   - a) `uname -a`
   - b) the `uname()` function called in `src/main.c`
   - c) the `uname(...)` line in an `strace` trace
   - d) `/proc/sys/kernel/osrelease`
4. Your trace of `hostname` shows a `uname(...)` line and no `openat` of `/etc/hostname`.
   Name each component on the path from the utility to the value. If someone edits
   `/etc/hostname` without rebooting, what will `hostname` print, and why?
5. `uname -a` ends with `GNU/Linux`. Using trace evidence, explain where that text comes
   from and why it matters when you paste `uname -a` into a bug report.
6. In one environment, `uname -r` and `/proc/sys/kernel/osrelease` differ. Give three
   hypotheses and the evidence that would distinguish them.
7. A container shows a different hostname from its host but the same kernel release.
   Explain both observations, and name evidence that distinguishes "different UTS
   namespace" from "different kernel".
8. Why does `make test` not prove that the reported kernel identity is correct? What would
   make the check stronger?
9. Name two sources that could support the claim "this is a BeagleBone Black Rev C". For
   each, say what it proves and what could make it wrong.
10. Give two behaviours in this module that POSIX guarantees and two that are Linux-,
    glibc- or tool-specific.

---

## Assessment and completion

### Mapping to the project rubric

Module 01 uses the existing [100-point Project 01 rubric](../../assessments/rubric.md)
without changing its categories, weights or pass thresholds.

| Rubric category | Weight | Module 01 evidence |
| --- | ---: | --- |
| Conceptual understanding | 15 | Stage 1 model and predictions; knowledge check |
| System exploration | 15 | Stage 2 classification and manual quotes; Experiment 01 Part A |
| Experiments and evidence | 15 | Experiment 01 Parts B and C: predictions, traces, comparisons, conclusions |
| C implementation | 20 | Walkthrough answers W1–W8 and T1–T4; `release-check` source and test matrix |
| Debugging | 15 | Debugging logs for Scenarios A, B and C |
| Technical explanation | 10 | Stage 6 explanation and answers to follow-up questions |
| Independent challenge | 10 | Investigation report for the per-process challenge |

### Practical assessment

1. **Identity report:** a completed Experiment 01 record for one environment.
2. **Build demonstration:** live or recorded, build and run `system-info`, trace it, inject
   the failure and explain each line of output. Submit `release-check.c` with its test
   results.
3. **Debugging:** one debugging log for each of Scenarios A, B and C. Scenario C can be
   completed from the captured evidence plus your own environment.
4. **Independent challenge:** the investigation report.
5. **Explanation:** the Stage 6 teach-back.

Output alone is never enough. Each submission must explain *why* the values are what they
are and how you know.

### Completion gate

| Level | Required? | What it requires | What you may claim |
| --- | --- | --- | --- |
| **Essential** | Yes | Stages 1–7, Experiment 01, the coding challenge, all three debugging scenarios, the independent challenge and the knowledge check, all in **one** Linux environment | "Module 01 complete", with the environment named |
| **Comparison extension** | No | Experiment 02 | "Compared environment A and environment B" |
| **Hardware extension** | No | Experiment 03 with your own board evidence | "Observed on BeagleBone Black Rev *X* running *image*", for the commands you actually ran |

To pass, you need at least 70/100 overall, at least 14/20 for C implementation and at
least 10/15 for debugging, as defined in the rubric. In addition:

- every value in your evidence must come from a system you used, and unavailable sources
  must be recorded as unavailable;
- every mechanism claim must be backed by a trace or a documentation quote;
- you must never claim hardware validation without evidence from that hardware.

---

## References

| Topic | Sources |
| --- | --- |
| Portable behaviour | POSIX [`uname()`](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/functions/uname.html) and the [`uname` utility](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/utilities/uname.html) |
| Linux and glibc | [uname(2)](https://man7.org/linux/man-pages/man2/uname.2.html), [gethostname(2)](https://man7.org/linux/man-pages/man2/gethostname.2.html), [personality(2)](https://man7.org/linux/man-pages/man2/personality.2.html), [uts_namespaces(7)](https://man7.org/linux/man-pages/man7/uts_namespaces.7.html), [namespaces(7)](https://man7.org/linux/man-pages/man7/namespaces.7.html) |
| procfs | [proc_version(5)](https://man7.org/linux/man-pages/man5/proc_version.5.html), [proc_sys_kernel(5)](https://man7.org/linux/man-pages/man5/proc_sys_kernel.5.html), kernel [`/proc/sys/kernel` documentation](https://www.kernel.org/doc/html/latest/admin-guide/sysctl/kernel.html) |
| Utilities | GNU [uname(1)](https://man7.org/linux/man-pages/man1/uname.1.html), [hostname(1)](https://man7.org/linux/man-pages/man1/hostname.1.html), util-linux [setarch(8)](https://man7.org/linux/man-pages/man8/setarch.8.html), [strace(1)](https://man7.org/linux/man-pages/man1/strace.1.html) |
| systemd | [hostnamectl](https://www.freedesktop.org/software/systemd/man/latest/hostnamectl.html), [org.freedesktop.hostname1](https://www.freedesktop.org/software/systemd/man/latest/org.freedesktop.hostname1.html) |
| Distribution identity | [os-release(5)](https://man7.org/linux/man-pages/man5/os-release.5.html) |
| Containers and VMs | [WSL 2 architecture](https://learn.microsoft.com/en-us/windows/wsl/about), [Docker Desktop WSL 2 backend](https://docs.docker.com/desktop/features/wsl/), [Docker Desktop for Linux FAQ](https://docs.docker.com/desktop/troubleshoot-and-support/faqs/linuxfaqs/) |
| Hardware | [BeagleBone Black high-level specification](https://docs.beagleboard.org/boards/beaglebone/black/ch05.html), kernel [device-tree ABI](https://www.kernel.org/doc/Documentation/ABI/testing/sysfs-firmware-ofw) |
