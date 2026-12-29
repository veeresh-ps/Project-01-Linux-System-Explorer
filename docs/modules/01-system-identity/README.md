# Module 01 — System Identity and Kernel Information

**Engineering question:** How does a Linux system identify itself, and where does that
information come from?

**Scenario:** During board bring-up, a diagnostic report says one thing about the
operating system while package tools or boot logs suggest another. Before changing
software, you need to determine whether the evidence describes the physical board, the
running kernel, the distribution image, or only a container's userspace.

## Module map

- **Platform labels:** Container-compatible and Ubuntu-host compatible; BeagleBone
  comparison is optional and requires the physical board.
- **Estimated work:** 3–5 hours, excluding optional board access.
- **Evidence:** Preserve observations using [the experiment template](../../../evidence/templates/experiment.md)
  and reflection using [the reflection template](../../../evidence/templates/reflection.md).
- **Instructor solutions:** See the separate, instructor-only
  [guide](instructor-guide.md) after completing the learner activities.

## Measurable learning outcomes

By completion, the learner can:

1. Classify evidence as hardware, kernel, distribution, or userspace identity, and
   explain one limit of each source.
2. Collect and compare all nine listed commands/files on an available Linux environment,
   recording actual output and any unavailability without substituting guessed values.
3. Explain how `uname(1)`, `uname(2)`, `hostname`, `hostnamectl`, `/etc/os-release`, and
   procfs differ in source and mechanism.
4. Build and run the C identity program, map all five output fields to `struct utsname`,
   and verify them against independent `uname` options.
5. Investigate an identity mismatch using evidence and explain whether it is expected,
   an environment boundary, or a defect.
6. Deliver a short, evidence-backed explanation of the relationship among the
   application, C library, system call, kernel, and userspace image.

## Prerequisites

- Basic C: structures, function calls, `printf`, return values, and `perror`.
- Basic shell use: run commands, redirect/copy output, and inspect text files.
- The project opened in its Ubuntu 24.04 Dev Container, or a Linux host with GCC, Make,
  and the `uname` utility.
- Read-only access to `/proc` and `/etc/os-release`.
- No BeagleBone hardware or kernel-internals background is required for the baseline.

## Identity layers: keep the questions separate

| Identity | What it answers | Typical source | What it does not prove |
| --- | --- | --- | --- |
| Physical hardware | Which actual board, SoC, revision, or serial is present? | Board markings, manufacturer records, board-specific device data | `uname -m` alone does not identify a unique board |
| Running kernel | Which kernel interface and build are running? | `uname`, `struct utsname`, `/proc/version`, `/proc/sys/kernel/*` | It does not identify the distribution installed in a container |
| Distribution image | Which distribution userspace identifies itself as? | `/etc/os-release` | It does not report the currently running kernel build |
| Userspace environment | Which filesystem image, tools, libraries, services, and configuration are available? | Executables, package database, libraries, service manager, mounted filesystems | It is not necessarily the host's complete environment or hardware |

### Visual model — where the identity value comes from

```mermaid
flowchart LR
    HW["Physical board / CPU"] --> K["Linux kernel"]
    K --> UTS["UTS identity data"]
    K --> PROC["procfs views<br/>/proc/version<br/>/proc/sys/kernel/*"]
    UTS --> SC["uname system call"]
    SC --> LIBC["C library uname() wrapper"]
    LIBC --> APP["system-info C application"]
    UTS --> UTIL["uname userspace utility"]
    UTS --> HOST["hostname / gethostname"]
    HOSTD["hostnamectl userspace client"] --> DBUS["systemd-hostnamed / D-Bus<br/>(when available)"]
    DBUS --> UTS
    DIST["Userspace image files<br/>/etc/os-release"] --> OSREL["cat /etc/os-release"]
    BOX["Container boundary"] -. "isolates files and selected namespaces;<br/>not a separate kernel" .-> APP
    BOX -.-> DIST
```

The diagram distinguishes a userspace program from the interfaces it reads. `uname` is
the name of both a userspace utility and a C/POSIX interface; those are not the same
thing. Likewise, reading a procfs file is a userspace `open`/`read` operation on a
kernel-provided pseudo-file, not a command that directly is a system call.

**Container boundary:** Docker containers share the Linux kernel provided by their
Docker daemon. On a native Linux host, that is the host kernel. With Docker Desktop or
WSL2, the daemon may run in a Linux VM, so `uname` describes that daemon's kernel, not
the macOS or Windows kernel. A container has its own userspace filesystem image and may
use a UTS namespace (for example, a different hostname). A container does **not** emulate
the BeagleBone Black or expose its physical hardware merely because its userspace is
Ubuntu.

## Stage 1 — Understand

### Learner activity

Annotate the visual model with these paths:

1. one kernel identity value used by the C program;
2. one value read from a procfs interface;
3. one distribution value read from `/etc/os-release`;
4. the point where a container's userspace differs from the shared kernel.

Before running commands, predict which values can differ between the Ubuntu 24.04
container and the Docker daemon's Linux environment. State what evidence would be needed
to identify an actual BeagleBone board.

### Expected evidence

- A labeled or annotated model.
- A written prediction with at least two expected comparisons and one limitation.

## Stage 2 — Explore

Complete [Experiment 01 — Identify the Linux system](../../experiment-01-system-identity.md)
in your available environment. Copy actual command output into evidence; do not treat
these instructions as a source of expected machine-specific output.

### Interfaces and provenance

| Interface | What it exposes and identity layer | Userspace API / kernel involvement | Limitations |
| --- | --- | --- | --- |
| `uname -a` | A concatenation of kernel name, nodename, release, version, machine, and implementation-specific optional fields; mostly kernel/UTS identity | GNU Coreutils `uname(1)` is a userspace utility; it obtains UTS fields through the OS interface, which are supplied by the kernel | `-a` is not a hardware inventory; optional processor/platform fields can be unknown or non-portable |
| `uname -r` | Kernel release string | Userspace `uname(1)` requests the release field supplied by the kernel | Not a distro version; container sees its daemon's Linux kernel |
| `uname -m` | Kernel-reported machine/hardware type string (commonly an architecture identifier) | Userspace `uname(1)` requests `utsname.machine`, supplied by the OS/kernel interface | Not a board model or serial number; ABI, architecture, emulation, and platform can affect interpretation |
| `hostname` | Current network node/host name | Userspace utility; commonly calls libc `gethostname()`. On glibc/Linux, `gethostname()` is implemented using `uname()` rather than a separate gethostname system call; the kernel's UTS namespace supplies the name | May differ between UTS namespaces; not physical hardware identity. Utility and libc implementations vary |
| `hostnamectl` | systemd's view of pretty, static, and transient hostname settings | Userspace client communicates with `systemd-hostnamed`, typically over D-Bus. The service may request a hostname change from the kernel; querying settings is not itself a syscall | Optional; may be absent or fail when systemd/its service bus is not running, especially in containers |
| `/etc/os-release` | Distribution and userspace image identification (`ID`, `VERSION_ID`, `PRETTY_NAME`, etc.) | A userspace data file, normally from the image/vendor. Programs read it using ordinary file operations (`open`/`read`); it is not supplied by the kernel | Not generated by `uname()` and does not identify the running kernel; values may be customized |
| `/proc/version` | Kernel version/build text, usually including build/compiler information | procfs pseudo-file generated by the running kernel; userspace reads it with file operations | Format is descriptive and kernel-dependent; not the distro release |
| `/proc/sys/kernel/ostype` | Kernel operating-system type string | Kernel sysctl value presented through procfs; userspace reads it with file operations; commonly corresponds to the `sysname` value | Not a distribution name; procfs may be restricted or unavailable |
| `/proc/sys/kernel/osrelease` | Kernel release string | Kernel sysctl value presented through procfs; userspace reads it with file operations; corresponds to the release reported by `uname` on Linux | Not a distro release; platform and namespace context affect what is visible |
| C `uname()` | `struct utsname` fields: `sysname`, `nodename`, `release`, `version`, `machine` | libc wrapper for the `uname(2)` interface; on Linux the wrapper invokes the kernel's uname system call | It reports kernel UTS values, not `/etc/os-release`; structure field sizes are implementation-defined |

### Important command/API distinction

- `uname -r` is a userspace command invocation. The utility obtains a field via the
  operating system interface and prints it.
- `uname()` is a C library function specified by POSIX and documented by Linux as
  `uname(2)`. On Linux, libc wraps the uname system call.
- `/proc/version` is a file-like kernel interface. `cat` is a userspace program using
  file operations; `cat` is not itself a system call.
- On glibc/Linux, the `gethostname()` C library function obtains the name using
  `uname()`; do not assume the `hostname` utility makes a distinct kernel syscall.
- `hostnamectl` is a systemd client; it is not another spelling of the uname syscall.

## Stage 3 — Experiment

Complete these in order. **Before each procedure**, record a prediction. For every run,
save actual output and platform details. Use the experiment evidence template; include
the date, kernel, distribution, architecture, and whether the terminal is container,
host, WSL2, or board.

Use the numbered hints in order, and only after recording what you tried or observed.

### Experiment 01 — Map one environment

- **Objective:** Classify the required interfaces in one real environment.
- **Platform:** Container-compatible; also works on Ubuntu host and BeagleBone Linux.
- **Required tools:** `uname`, `hostname`, `cat`; `hostnamectl` is optional.
- **Initial conditions:** Use a read-only shell. Do not change hostname or kernel state.
- **Prediction:** Before running the worksheet, predict which source identifies the
  distribution and which identifies the running kernel.
- **Procedure:** Run every command in the linked Experiment 01 worksheet. Build and run
  the C application after Stage 4, then append its output to this evidence.
- **Actual observation:** Save command output verbatim, including an explicit note for
  an unavailable command/file. Never replace unavailable output with a guess.
- **Analysis:** Fill the observation table, map C output fields to `uname` options, and
  compare `/proc/sys/kernel/osrelease` with `uname -r`.
- **Conclusion:** Explain which identity layers were observed and what could not be
  established.
- **Evidence to retain:** A completed experiment template plus raw output.
- **Troubleshooting:** If `hostnamectl` is unavailable or reports no bus/service, record
  that as an environment limitation and use `hostname`; do not install systemd merely
  for this experiment. If a procfs path is absent, record the error and platform.

**Progressive hints**

1. Group each source by the system layer that owns it before comparing values.
2. `os-release` is a userspace file; procfs is kernel-provided.
3. The values answer different questions; disagreement is not automatically a defect.

### Experiment 02 — Compare the Ubuntu 24.04 container and Ubuntu host

- **Objective:** Identify which observations come from the container userspace, which
  reflect the kernel used by the Docker daemon, and which may be isolated by namespace.
- **Platform:** Container-compatible plus an Ubuntu host shell. If no Ubuntu host is
  available, mark the host half **not tested**; do not substitute a different system
  silently.
- **Required tools:** Same as Experiment 01; Docker/Dev Container for the container
  run.
- **Initial conditions:** Record Docker host type. On Docker Desktop or WSL2, distinguish
  the Linux daemon/VM kernel from Windows/macOS itself.
- **Prediction:** Predict whether `/etc/os-release`, kernel release, and hostname will
  necessarily match across the two shells. Explain each prediction.
- **Procedure:** Collect the Experiment 01 command set first in the Ubuntu 24.04
  container, then in an Ubuntu host shell. If Docker's daemon runs directly on that
  host, compare the kernel observations as one kernel boundary. With Docker Desktop or
  WSL2, record the daemon's Linux VM kernel separately; do not assume the Ubuntu shell
  and daemon share a kernel.
- **Actual observation:** Save separate raw output files and platform labels. Record
  both successful and unavailable `hostnamectl` results.
- **Analysis:** Compare container and host columns; explain each match or difference by
  its source, namespace, or daemon boundary. Do not infer hardware identity from
  `uname -m`.
- **Conclusion:** State which values indicate the container image and which indicate
  the kernel actually serving its processes.
- **Evidence to retain:** Two experiment evidence records and a comparison table with
  no missing platform labels.
- **Troubleshooting:** If you cannot run a host shell on the same daemon's Linux host,
  record that comparison as not tested. With Docker Desktop/WSL2, `uname` may describe
  a VM kernel rather than the Windows/macOS kernel.

**Progressive hints**

1. Compare `/etc/os-release` separately from the `uname` and procfs values.
2. Containers isolate a filesystem image; they do not normally boot an independent
   Linux kernel.
3. Hostname can be isolated by a UTS namespace even while the kernel is shared.

### Experiment 03 — Compare a BeagleBone Black, if available

- **Objective:** Repeat the observations on the actual board and explain what system
  identity can and cannot tell you about the physical hardware.
- **Platform:** **BeagleBone-specific; optional.** Complete only when connected to the
  real board. No board output is supplied by this module.
- **Required tools:** SSH or local board console; commands from Experiment 01.
- **Initial conditions:** Record the board revision from physical markings or
  trustworthy inventory. Record the Debian image/version and kernel release as observed.
- **Prediction:** Predict which data describe the Debian userspace, which describe its
  running kernel, and whether architecture text will uniquely identify the board.
- **Procedure:** Connect to the board and run the Experiment 01 command set. Record any
  missing command or procfs path. Identify the board model/revision using the physical
  board or official board-specific information, not `uname -m`.
- **Actual observation:** Capture your own board's output and timestamp. Do not paste
  another learner's, tutorial's, or container's output.
- **Analysis:** Compare with your container/host runs and explain each difference using
  evidence. Note that kernel build options, distribution image, and board revision may
  vary.
- **Conclusion:** State what the board observations establish and what would require
  another interface or hardware inspection.
- **Evidence to retain:** A board-labeled evidence file and the source of the board
  revision/model identification. Redact network details if sharing publicly.
- **Troubleshooting:** If the board is unavailable, mark the experiment **not tested**.
  If `hostnamectl` is absent, record it; do not install or reconfigure the board just
  to make that command available.

**Progressive hints**

1. Keep the physical board identity separate from the kernel's machine string.
2. Compare the same sources used on the container, but retain the board label on every
   file.
3. Use official board documentation for hardware specifications, not as evidence of
   what your particular running image reported.

## Stage 4 — Build

### C implementation walkthrough

The project already contains the first working implementation in `src/main.c`; this
module teaches the learner to trace, validate, and explain it rather than replace it
with a second framework.

1. Before opening the source, write pseudocode for asking the operating system for the
   kernel identity and reporting an error if that request fails.
2. Inspect `struct utsname` in `<sys/utsname.h>` and map `sysname`, `nodename`,
   `release`, `version`, and `machine` to the program's output.
3. Follow `uname(&system_info)`: the libc function returns `-1` on failure and sets
   `errno`; `perror("uname")` reports the reason, and the program exits nonzero.
4. Build and run:

   ```sh
   make clean
   make
   ./build/system-info
   make test
   ```

5. Compare each field with `uname -s`, `uname -n`, `uname -r`, `uname -v`, and
   `uname -m`. `make test` performs these checks automatically against the independent
   `uname` utility.

The C library provides the application-facing wrapper; the Linux kernel provides the
current UTS data through its uname system call. The `uname` executable is a separate
userspace utility that obtains and formats the corresponding information. The code
uses fixed arrays inside `struct utsname` and prints them as null-terminated strings;
it does not allocate memory or parse a command's output.

### Independent implementation challenge

Without copying `src/main.c`, write a small scratch program under the ignored `build/`
directory that calls `uname()` and prints the kernel release and machine fields. Compile
it with the project's warning flags. Compare its two values with `uname -r` and
`uname -m`. Do not add this scratch program to the production build. Copy the source and
comparison into your evidence submission before cleaning the build directory.

## Stage 5 — Debug

Investigate each scenario before opening the instructor guide.

For each one, record your hypothesis first and reveal the hints one at a time only after
documenting the investigation step you tried.

### Scenario A — The reported releases disagree

- **Symptom:** A developer sees one version in `/etc/os-release` and a different
  version from `uname -r`.
- **Context:** The application is running in the Ubuntu Dev Container.
- **Expected behaviour:** Determine whether the report is defective or whether the
  values identify different layers.
- **Available evidence:** The exact command output, `./build/system-info`, and the
  container/host labels from Experiment 02.
- **Investigation objective:** Trace the provenance of each version and decide what
  additional comparison would confirm the interpretation.
- **Suggested commands:** `uname -r`, `cat /proc/sys/kernel/osrelease`,
  `cat /etc/os-release`, `cat /proc/version`, and `docker info`/the host terminal if
  available.
- **Learner task:** State a testable hypothesis, cite matching evidence, and explain
  why the distribution's release does or does not predict the running kernel release.
- **Expected evidence:** A concise debugging record with hypothesis, observations,
  conclusion, and independent verification.
- **Progressive hints:** First label each value's source. Next check which values track
  the running kernel. Finally check whether the container has its own kernel.

### Scenario B — Architecture output is treated as a board model

- **Symptom:** A report says `uname -m` is an architecture string, and a reviewer
  concludes that a particular board model has been proven.
- **Context:** The report came from a container, a virtual machine, or an embedded
  target.
- **Expected behaviour:** The engineer must distinguish machine architecture from
  unique hardware identity.
- **Available evidence:** `uname -m`, platform label, board markings/inventory if
  available, and official hardware documentation.
- **Investigation objective:** Decide what the architecture value establishes and what
  evidence is still needed for a board/revision claim.
- **Suggested commands:** `uname -m`, `uname -a`; for a real board, use board-specific
  identification sources documented for that image/hardware.
- **Learner task:** Rewrite the claim so it is limited to the evidence, or collect
  direct board evidence to support the stronger claim.
- **Expected evidence:** An evidence-backed corrected statement and a source for any
  hardware-specific claim.
- **Progressive hints:** Architecture is not a serial number. Container and emulation
  boundaries matter. Verify a physical board using board-specific evidence.

## Stage 6 — Explain

### Learner activity

Give a 2–3 minute verbal explanation to a peer, instructor, or recording:

1. Name the source of one kernel value and one distribution value.
2. Trace the C program's request from its libc wrapper to the kernel and back.
3. Explain why the container's Ubuntu userspace does not imply a separately running
   Ubuntu kernel or BeagleBone emulation.
4. Describe one result that would be surprising and how you would investigate it.

Use your annotated diagram while speaking. A live explanation is sufficient; recording
is optional.

### Expected evidence

- A brief explanation observed by a peer/instructor or a short recording if useful.
- A final annotated diagram and a reference to the command/evidence that supports each
  claim.

## Stage 7 — Reflect

Copy the [reflection template](../../../evidence/templates/reflection.md) and answer
with references to your actual evidence:

- What can you now do independently?
- Which experiment changed your understanding of containers or kernel identity?
- Which debugging hypothesis did you test?
- What did the C application establish, and what did it not establish?
- What remains unclear?
- Which comparison was not tested because the platform was unavailable?

## Knowledge check

Answer independently and explain your reasoning. Do not use the instructor guide until
your answers and evidence are recorded.

1. Does `uname -m` uniquely identify an SoC or board model? What does it establish?
2. Why can `/etc/os-release` name Ubuntu while `uname -r` reports a kernel build
   associated with another environment?
3. Is `uname -a` a system call? Identify the utility and the underlying interface.
4. What is the distinction between `hostname` and `hostnamectl`, and why may one be
   available while the other is not?
5. Which sources in this module are userspace files, and which expose kernel-provided
   data?
6. If `uname -r` and `/proc/sys/kernel/osrelease` disagree in the same Linux
   environment, what evidence would you collect before calling it a bug?
7. Interpret your own Experiment 02 results: name one match and one difference, and
   explain each from its source and platform context.

## Practical assessment

Use the existing [100-point Project 01 rubric](../../assessments/rubric.md) unchanged.
Module evidence should map to its existing categories and weights:

| Rubric category | Module 01 evidence |
| --- | --- |
| Conceptual understanding — 15 | Identity-layer model and accurate knowledge-check explanations |
| System exploration — 15 | Source/provenance table for all required commands/files |
| Experiments and evidence — 15 | Actual, platform-labeled records, predictions, comparisons, and conclusions |
| C implementation — 20 | `uname()` walkthrough, successful build, independent field comparisons, scratch challenge |
| Debugging — 15 | Evidence-based resolution of a mismatch and an overclaim scenario |
| Technical explanation — 10 | Verbal explanation and annotated data-flow diagram |
| Independent challenge — 10 | Transfer the analysis to a second environment or a new identity mismatch |

### Observable pass criteria

- Score at least **70/100**, including at least **14/20** for C implementation and
  **10/15** for debugging, per the shared rubric.
- Correctly distinguish all four identity layers in the model and assessment response.
- Retain actual evidence from at least one environment; mark unavailable platforms as
  **not tested**.
- Build and pass the field-comparison test.
- Independently justify one debugging conclusion with evidence.
- Never claim BeagleBone validation without actual board evidence.

The independent challenge asks the learner to explain a new mismatch or repeat the
comparison on another available environment. Output alone, copied answers, or a
successful build without explanation is not a pass.

## Completion criteria

The module is complete when the learner has:

- completed the visual model and prediction;
- completed Experiment 01 and at least one platform comparison, with actual evidence;
- built and tested the C application and independently explained all five fields;
- reasoned through both debugging scenarios;
- completed the knowledge check, practical assessment, verbal explanation, and
  reflection;
- clearly marked Ubuntu-host or BeagleBone work as not tested when unavailable.

## Authoritative references

- [uname(1), Linux manual page](https://man7.org/linux/man-pages/man1/uname.1.html)
- [uname(2), Linux manual page](https://man7.org/linux/man-pages/man2/uname.2.html)
- [POSIX uname() function, Issue 8 / 2024](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/functions/uname.html)
- [hostname(1), Linux manual page](https://man7.org/linux/man-pages/man1/hostname.1.html)
- [gethostname(2), Linux manual page](https://man7.org/linux/man-pages/man2/gethostname.2.html)
- [hostnamectl, systemd manual](https://www.freedesktop.org/software/systemd/man/latest/hostnamectl.html)
- [os-release(5), Linux manual page](https://man7.org/linux/man-pages/man5/os-release.5.html)
- [proc(5), Linux manual page](https://man7.org/linux/man-pages/man5/proc.5.html)
- [UTS namespaces(7), Linux manual page](https://man7.org/linux/man-pages/man7/uts_namespaces.7.html)
- [Linux kernel documentation: `/proc/sys/kernel`](https://www.kernel.org/doc/html/latest/admin-guide/sysctl/kernel.html)
- [BeagleBone Black high-level specifications](https://docs.beagleboard.org/boards/beaglebone/black/ch05.html)

The BeagleBone reference documents board specifications; it does not provide or
substitute for observations from a learner's specific board.
