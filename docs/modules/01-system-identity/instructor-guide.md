# Module 01 — Instructor Guide

> **Instructor-only.** This guide contains answers, likely diagnoses, a hint ladder, a
> reference solution and assessment guidance. Learners should use it only after they have
> recorded their own predictions, evidence and reasoning in the
> [learner guide](README.md).

## 1. How to use this guide

- Release hints one level at a time, and only after the learner shows what they tried.
- Grade reasoning and evidence, not whether outputs match this guide. Learners' values
  will differ from the captured values.
- **Captured values** in the learner guide come from one validation workstation: Windows
  with WSL 2 (kernel `5.15.167.4-microsoft-standard-WSL2`, x86-64), an Ubuntu 22.04.5 WSL
  distribution, Docker Engine installed inside that distribution, and the Ubuntu 24.04.5
  project image.
- **No BeagleBone Black output was captured** while this module was written. Never give
  learners board output; evaluate only what they captured from their own board.

### Validation status of this module

| Item | Status |
| --- | --- |
| All Part A, B and C commands; walkthrough commands; fault injection; `setarch` challenge; reference solution | Run on the WSL 2 Ubuntu 22.04 host and in the Ubuntu 24.04 project container |
| Reference solution compiled with GCC and Clang using the project flags | Done in the container (Clang) and on both systems (GCC) |
| Docker Desktop (macOS, Windows Hyper-V, Docker Desktop for Linux), native Ubuntu host, 64-bit Arm host | **Not tested**; the guidance relies on vendor documentation |
| VS Code Dev Container startup | **Not tested**; container checks used `docker run` with the project image |
| BeagleBone Black | **Not tested** |

## 2. Facilitating a pilot

| Stage | Typical time |
| --- | --- |
| 1 Understand | 20–30 min |
| 2 Explore | 40–60 min |
| 3 Experiment 01 | 60–90 min |
| 4 Build, including the coding challenge | 60–90 min |
| 5 Debug, including the independent challenge | 60–90 min |
| 6 Explain and 7 Reflect | about 30 min |
| Knowledge check | about 20 min |

Setup issues to expect:

- The container image is minimized, so `man` is unavailable; learners must use the online
  manual pages.
- On a native host, `strace` may need installing.
- The `docker` CLI is not available inside the Dev Container. Docker commands in
  Experiment 02 and Scenarios A and C run from a host terminal.
- `hostnamectl` is absent from the container. This is expected, not a fault.
- On WSL 2 the learner's "host" shell is itself a WSL 2 distribution running on a Linux
  kernel in a utility VM; it is not Windows.
- With Docker Desktop, even on Linux, containers use Docker Desktop's VM kernel, so a
  learner comparing a Linux host with a container may correctly see *different* kernels.
  Make sure they do not conclude that containers have their own kernels.
- `strace` and `setarch` worked inside the project container on the validation system. If
  a security profile blocks them elsewhere, accept **not tested** with the exact error.

## 3. Core model — the answer key

- **Five layers.** Kernel build identity (`sysname`, `release`, `version`) is fixed when the
  kernel is built. The runtime hostname (`nodename`) is set with `sethostname()` and stored
  per UTS namespace. The machine type (`machine`) comes from the kernel's architecture code.
  Distribution identity is the regular file `/etc/os-release`. Physical hardware identity
  needs hardware-specific evidence.
- **The `uname` data path.** A utility or program calls glibc `uname()`, which invokes the
  uname system call. In current kernels (`newuname` in `kernel/sys.c`), the kernel copies
  the caller's UTS-namespace identity into the user buffer and then adjusts the copy for
  the caller's personality: `UNAME26` rewrites `release` to `2.6.x`, and `PER_LINUX32`
  reports a 32-bit machine string. It returns `-EFAULT` if the buffer cannot be written.
- **The procfs path.** `/proc/sys/kernel/{ostype,osrelease,version,hostname,domainname}`
  read the caller's UTS-namespace data directly (`proc_do_uts_string` in
  `kernel/utsname_sysctl.c`) and are **not** affected by personality. `/proc/version`
  formats `sysname`, `release` and `version`, plus build user, host and compiler
  (`fs/proc/version.c`).
- **Hostnames.** glibc implements `gethostname()` by calling `uname()` (gethostname(2)), so
  the `hostname` utility makes a uname system call and does not open `/etc/hostname`.
  `/etc/hostname` is configuration that init or systemd applies with `sethostname()`.
- **`hostnamectl`** is a D-Bus client of `systemd-hostnamed`. The service combines
  `/etc/hostname`, the kernel hostname, `os-release`, `uname(2)` and hardware or firmware
  data.
- **GNU `uname -o`** makes no uname system call; the text is supplied by the utility.
  Ubuntu's `uname -p` and `-i` print the machine string. Other builds of GNU `uname` can
  report `unknown` for these options, and `-a` then omits them (uname(1)).
- **UTS namespaces** isolate only the hostname and the NIS domain name (uts_namespaces(7)).
  Docker gives each container its own UTS namespace and, by default, sets the hostname to
  the short container ID. On the validation system, `docker exec <id> hostname` printed the
  12-character ID.

## 4. Common misconceptions

| Misconception | Why it is wrong | Evidence that corrects it |
| --- | --- | --- |
| "`uname -a` is all kernel data." | The `-o` text comes from the utility; `-p` and `-i` depend on how the utility was built | `strace uname -o` shows no uname call |
| "`/etc/os-release` identifies the running kernel." | It is a regular file in the root filesystem | Container shows Ubuntu 24.04 alongside a WSL 2 kernel |
| "A container runs its distribution's kernel." | Containers share the kernel that runs the engine | Same `uname -r` as the host; `docker info` |
| "On Linux, Docker always shares the host kernel." | Docker Desktop for Linux runs a VM | `docker info` kernel compared with the host's `uname -r` |
| "The WSL 2 kernel is the Windows kernel." | WSL 2 runs a Linux kernel in a utility VM | `uname -r` contains `microsoft-standard-WSL2` |
| "`uname -m` identifies the board or CPU model." | It is a machine-type string, and a personality can change it | `setarch linux32 uname -m` prints `i686` on x86-64 |
| "`hostname` reads `/etc/hostname`." | glibc `gethostname()` calls `uname()` | `strace hostname` shows a uname call and no `openat` of that file |
| "`hostnamectl` is a fancier `hostname`." | It is a D-Bus client of a systemd service, aggregating several layers | Absent in the container while `hostname` works |
| "Every command is a system call." | Utilities, libc functions and system calls are different things | Part B traces |
| "procfs files are stored on disk." | They are generated when read | `stat -f` shows type `proc`; size 0 |
| "Two tools agree, so the value is verified." | Tools that share one system call share its failure modes | Under `setarch`, `system-info` and `uname` agree with each other but not with procfs |
| "`uname()` cannot fail, so the check is pointless." | The documented contract includes −1 and `EFAULT`; checking is cheap and portable | Fault injection exercises the branch |
| "A different hostname means a different kernel or machine." | The hostname is per UTS namespace | Same `uname -r`; different `readlink /proc/self/ns/uts` |

## 5. Stage answers and expected reasoning

### Stage 1 — predictions

Strong predictions state that `/etc/os-release` in the container comes from the image
(Ubuntu 24.04) while `uname -r` comes from the engine's kernel, so the two need not
match. They predict that the container hostname differs because the container has its own
UTS namespace, that `uname -m` gives only a machine type, and that `hostname` asks the
kernel. Award full credit for a wrong prediction with sound reasoning that the learner
later revises with evidence.

### Stage 2

**Activity 2.1:** `/proc/sys/kernel/osrelease` is on `proc`, and its size is 0 because the
content is generated when read. On Ubuntu, `/etc/os-release` is a link to
`../usr/lib/os-release` on a regular filesystem; it reported `overlayfs` in the container
and `ext2/ext3` on the WSL 2 host (`stat -f` reports ext4 as `ext2/ext3`). `hostnamectl`
is missing in the container.

**Activity 2.2 quotations:**

1. uname(2): "The kernel has the name, release, version, and supported machine type built
   in. Conversely, the nodename field is configured by the administrator to match the
   network…"
2. gethostname(2): "The GNU C library does not employ the gethostname() system call;
   instead, it implements gethostname() as a library function that calls uname(2) and
   copies up to size bytes from the returned nodename field into name."
3. proc_version(5): "It includes the contents of /proc/sys/kernel/ostype,
   /proc/sys/kernel/osrelease, and /proc/sys/kernel/version."
4. os-release(5): "The file /etc/os-release takes precedence over /usr/lib/os-release."
5. uts_namespaces(7): "UTS namespaces provide isolation of two system identifiers: the
   hostname and the NIS domain name."

### Experiment 01

**Part A — classification**

| Source | Kind | Layer |
| --- | --- | --- |
| `uname -a` | utility | Mixed: kernel build (`-s -r -v`), hostname (`-n`), machine (`-m`), utility build (`-p -i -o`) |
| `uname -s`, `-r`, `-v` | utility | Kernel build |
| `uname -n`, `hostname` | utility | Runtime hostname |
| `uname -m` | utility | Machine architecture |
| `hostnamectl` | utility (D-Bus client) | Mixed |
| `/etc/os-release` | regular file | Distribution |
| `/proc/version` | procfs | Kernel build, plus builder and compiler |
| `/proc/sys/kernel/ostype`, `osrelease`, `version` | procfs | Kernel build |
| `/proc/sys/kernel/hostname` | procfs | Runtime hostname |
| `./build/system-info` | the learner's program | Kernel build, hostname and machine |

- **A1:** The distribution name appears in `/etc/os-release` (and in `hostnamectl` where it
  exists). The kernel release appears in `uname -r` and `-a`, `/proc/version`,
  `osrelease`, `system-info` and `hostnamectl`.
- **A2:** There is no required relationship. In a container they are unrelated. On a native
  Ubuntu host the kernel package belongs to the distribution, but `VERSION_ID` (for
  example, `24.04`) and the kernel release (an upstream version plus a suffix) are still
  different numbering schemes.
- **A3:** `hostnamectl` in the container.

**Part B — mechanisms (validated)**

| Command | Observed mechanism |
| --- | --- |
| `uname -r` | One `uname` call |
| `uname -o` | **No** `uname` call; the text is supplied by the utility |
| `hostname` | One `uname` call; no `openat` of `/etc/hostname` |
| `./build/system-info` | One `uname` call; since Module 02, also `openat` of CPU sysfs files and `/proc/meminfo` for the CPU and memory report |
| `cat /proc/sys/kernel/osrelease` | `openat("/proc/sys/kernel/osrelease")` |
| `cat /etc/os-release` | `openat("/etc/os-release")` |

Ubuntu's `uname -a` made three `uname` calls on the validation systems. That is an
implementation detail; do not grade on call counts.

- **B3:** `hostname` reports the kernel's current hostname. `/etc/hostname` is applied only
  when something calls `sethostname()`, such as init at boot. If the two differ, `hostname`
  shows the running value.
- **B4:** The procfs file is generated by the kernel on the `proc` filesystem;
  `/etc/os-release` is stored data on a regular filesystem.

**Part C:** Under normal conditions every kernel pair matches. `system-info` compared with
`uname`, and `hostname` compared with `uname -n`, share one mechanism. `uname` compared with
procfs uses independent paths through different kernel code. `VERSION_ID` compared with
`uname -r` crosses layers and is not comparable, so a mismatch is not a defect.

- **C2:** `/proc/version` adds the build user and host and the compiler and linker versions.
- **C4:** Physical hardware cannot be established, because it needs board-specific
  evidence.

Strong learners note that "independent" is relative: procfs and `uname()` read the same
stored data. Procfs therefore detects per-process adjustments, wrappers or a substituted
binary, but not a wrong value stored in the kernel.

**Evaluating evidence authenticity:**

- Values are consistent across sources in one environment; for example, `uname -r` equals
  `osrelease` and appears in `/proc/version`.
- The platform label matches the values. For example, WSL 2 kernels contain `microsoft`,
  and a default Docker hostname is 12 hexadecimal characters.
- Errors are recorded verbatim, and the `hostnamectl` result is present.
- Red flags:
  - output identical to this module's captured values from a different platform;
  - mechanism claims without trace lines;
  - board output without a revision or date;
  - an x86-64 machine string claimed as board evidence.

### Experiment 02

When the host and container share Docker Engine on Linux or in WSL 2:

- the kernel release, version and machine are the same;
- `/etc/os-release` differs, because it comes from the image;
- the hostname differs, because of the UTS namespace and the Docker default.

`--hostname efa-test` changes only `nodename`, which proves that the hostname is per-namespace
configuration and not part of the kernel build or the image. With Docker Desktop, the
container's kernel differs from the host's; the learner should attribute that difference
to Docker Desktop's VM using `docker info`. For two WSL 2 distributions, the kernel is shared;
accept any evidence-based explanation of the hostname. Do not award credit for treating the
second environment as hardware evidence.

### Experiment 03

Grade only with the learner's own board evidence. An AM335x is an ARMv7-A processor, so
expect a 32-bit Arm machine string, but accept whatever the learner actually captured and
check that it is plausible. Do not supply an expected string.

Rank board evidence like this:

1. **Physical markings and the board ID EEPROM** are written at manufacture. The official
   documentation notes that the EEPROM can be reprogrammed through a test point.
2. **The device-tree model** is a software description chosen by the boot configuration.
   Some bootloaders choose it from board-ID data, but learners should not assume this
   without checking their image.
3. **`uname`** reports the running kernel's architecture only.

Recording `/etc/dogtag` is optional.

### Stage 4 — walkthrough answers

- **W1.** `system_info` has automatic storage in `main`. The kernel copies the strings into
  it through the address passed to the call. Nothing is allocated or freed, and the storage
  ends when `main` returns.
- **W2.** C passes arguments by value. To return a structure, the function needs the
  structure's address, and the kernel writes into the caller's memory at that address.
- **W3.** POSIX defines −1 as the failure value and any non-negative value as success.
  `== -1` (or `< 0`) is correct on any conforming system. `!= 0` happens to work on Linux,
  but it would misreport a positive success value that POSIX permits.
- **W4.** `EFAULT` (the buffer is not valid). `&system_info` is always valid here, so the
  program cannot trigger the error normally; fault injection simulates it.
- **W5.** It prints `uname: Bad address` to standard error. Returning 1 gives a non-zero
  exit status. `tests/test-system-info.sh` runs `output=$("$program")` under `set -eu`, so
  the script exits with status 1, `make test` fails and `efa check` reports a failure. This
  was validated with a stub program and with fault injection under `sh`.
- **W6.** uname(2) states that the fields are NUL-terminated. The arrays are part of the
  structure, so there is no pointer to go stale.
- **W7.**

  | Output line | `uname` option | procfs file |
  | --- | --- | --- |
  | Kernel system name | `-s` | `ostype` |
  | UTS node name | `-n` | `hostname` |
  | Kernel release | `-r` | `osrelease` |
  | Kernel version | `-v` | `version` |
  | Machine architecture | `-m` | none |

- **W8.** The compiler reports `'struct utsname' has no member named 'domainname'; did you
  mean '__domainname'?`. The Makefile sets `-D_POSIX_C_SOURCE=200809L`, so glibc exposes
  only the POSIX member names; `domainname` needs `_GNU_SOURCE`. Feature-test macros
  control which non-standard names are visible. Portable code should avoid the member, or
  opt in explicitly and document the dependency on Linux and glibc.

**Tracing answers:**

- **T1.** The `uname({...}) = 0` line shows what the kernel returned; the labelled lines come
  from `printf`. They match field by field, except that `domainname` is not printed.
- **T2.** The call returned −1 with `errno` set to `EFAULT`. The `if` branch ran, `perror`
  printed, and `main` returned 1 without running any `printf`. strace exits with the traced
  program's status, so the shell sees 1.
- **T3.** Fault injection exercises the unmodified binary and its real code path. It avoids
  undefined behaviour and compiler diagnostics from a deliberately invalid pointer, and it
  is repeatable.
- **T4.** The test catches swapped or mislabelled fields, missing lines and formatting
  errors. It cannot catch anything that affects both programs equally: the same system
  call, the same personality, the same environment. A procfs comparison or an external
  record is more independent.

### Coding challenge — reference solution

This solution was validated with GCC and Clang using the project flags, both on the host
and in the container.

```c
/*
 * Module 01 coding challenge - instructor reference solution.
 * Compare the release reported by uname() with the procfs view of the
 * running kernel's release.
 */

#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>

#define DEFAULT_PATH "/proc/sys/kernel/osrelease"

/* Read the first line of path into line without its trailing newline. */
static int read_first_line(const char *path, char *line, size_t size)
{
    FILE *file = fopen(path, "r");

    if (file == NULL) {
        perror(path);
        return -1;
    }

    if (fgets(line, (int)size, file) == NULL) {
        if (ferror(file)) {
            perror(path);
        } else {
            fprintf(stderr, "%s: file is empty\n", path);
        }
        fclose(file);
        return -1;
    }

    fclose(file);
    line[strcspn(line, "\n")] = '\0';
    return 0;
}

int main(int argc, char *argv[])
{
    const char *path = (argc > 1) ? argv[1] : DEFAULT_PATH;
    struct utsname system_info;
    char proc_release[256];

    if (uname(&system_info) == -1) {
        perror("uname");
        return 2;
    }

    if (read_first_line(path, proc_release, sizeof proc_release) == -1) {
        return 2;
    }

    printf("uname() release: %s\n", system_info.release);
    printf("%s: %s\n", path, proc_release);

    if (strcmp(system_info.release, proc_release) != 0) {
        printf("Result: MISMATCH\n");
        return 1;
    }

    printf("Result: MATCH\n");
    return 0;
}
```

Behaviour observed on the validation systems:

| Condition | Output | Exit status |
| --- | --- | --- |
| Normal | Both releases, then `Result: MATCH` | 0 |
| `/nonexistent` | `/nonexistent: No such file or directory` | 2 |
| `/dev/null` | `/dev/null: file is empty` | 2 |
| Injected `EFAULT` | `uname: Bad address` | 2 |
| Run under `setarch --uname-2.6` (instructor check only) | `2.6.75.4-…` compared with `5.15.167.4-…`, then `Result: MISMATCH` | 1 |

**Evaluation checklist:**

- A `uname()` failure gives exit status 2 and a message on standard error.
- Failures of `fopen` and `fgets` are handled, and the failing path is named.
- The newline is removed safely, without `strlen(line) - 1` on an empty string.
- The buffer size is justified, and the learner explains what happens on truncation.
  (With glibc, `release` is 65 bytes, so a 65-byte buffer leaves the newline unread; a
  learner who notices this deserves credit.)
- Strings are compared with `strcmp`.
- The file is closed on every path after a successful `fopen`.
- The exit statuses match the specification, and the program compiles cleanly with the
  project flags.
- The test matrix contains the actual outputs.

Common mistakes: comparing arrays with `==`; leaving the newline in place; printing errors
to standard output; treating every `NULL` from `fgets` as a read error; copying `main.c`
instead of designing a new program.

## 6. Debugging scenarios

### Scenario A — "Ubuntu 24.04, but the kernel is 5.15?"

- **Hint ladder:**
  1. Classify each value.
  2. Read `/proc/sys/kernel/osrelease` as an independent path.
  3. Run `docker info` outside the container.
  4. Ubuntu 24.04 shipping a 6.8 kernel applies to systems that boot Ubuntu's kernel.
- **Root cause:** none; this is expected behaviour. `VERSION_ID` comes from the image, and
  `uname -r` comes from the kernel that runs the engine. On the validation system, that is
  the WSL 2 kernel, because Docker Engine runs inside the WSL Ubuntu distribution
  (`docker info` reported Engine OS "Ubuntu 22.04.5 LTS" with the WSL 2 kernel).
- **Verification:**
  - `osrelease` equals `uname -r`;
  - the kernel in `docker info` equals the container's `uname -r`;
  - the host shell shows the same release;
  - optionally, running `ubuntu:22.04` changes `VERSION_ID` but not `uname -r`.
- **What would be a real defect:** `uname -r` differing from `osrelease` in the same process
  context with no personality or wrapper involved, or a standard container reporting a
  kernel different from `docker info`.
- **Common incorrect conclusions:** "rebuild the container to fix the kernel"; "edit
  `/etc/os-release`"; "install a `linux-image` package in the container" (this does not
  change the running kernel); "WSL2 is the distribution".

### Scenario B — "armv7l, so it is a BeagleBone"

- **Hint ladder:**
  1. The string names an instruction-set family.
  2. Other boards and emulators use the same family.
  3. Revisions run identical images.
  4. Revisions are recorded on the board and in its EEPROM.
- **Root cause:** an overclaim. `machine` is the machine type that the kernel reports to
  the process. `armv7l` denotes a little-endian ARMv7 32-bit environment, which covers
  many Cortex-A cores and boards, other AM335x boards and emulated ARMv7 machines.
  Identical images on different board revisions produce identical `uname` output.
- **Evidence needed:** for "BeagleBone Black", physical markings or the board name in the
  board ID EEPROM; the device-tree model is supporting software evidence. For "Rev C", the
  board marking or the revision field in the EEPROM.
- **Corrected claim:** "The target's kernel reports machine type `armv7l` (32-bit ARMv7).
  Board model and revision were not verified."
- **Common incorrect conclusions:** "`armv7l` means Cortex-A8"; "`armv7l` means AM335x";
  "`armv7l` means Debian armhf".

### Scenario C — "My container has a different identity"

- **Hint ladder:**
  1. Check each layer separately.
  2. Compare the hostname with `docker ps`.
  3. Run `--hostname` as a controlled change.
  4. Compare `readlink /proc/self/ns/uts`.
  5. `hostnamectl` depends on installed software.
- **Root cause:** none; this is expected behaviour. The container has its own UTS
  namespace, and Docker set its hostname to the short container ID. It has its own root
  filesystem, hence a different `VERSION_ID` and no systemd, so no `hostnamectl`. It
  shares the kernel, hence the same release.
- **Verification:** the `--hostname` run changes only `nodename`; the UTS namespace links
  differ (namespaces(7)); the procfs release values are identical; `docker info` reports
  the same kernel. On WSL 2 the host shell is itself not in the initial UTS namespace
  (validation showed `uts:[4026532256]` on the host and `uts:[4026532266]` in the
  container). Only the comparison between the two matters.
- **Common incorrect conclusions:** "a different hostname means a different kernel"; "the
  container is a VM"; "a missing `hostnamectl` means the kernel lacks hostname support";
  "the container copied the host's identity".

### Independent challenge — a value that depends on the process

- **What changed:** the process personality (execution domain flags). `setarch` sets it
  with personality(2), and the program it runs inherits it. The uname system call adjusts
  its copy of the identity for the caller: `PER_LINUX32` produces `i686` on x86-64, and
  `UNAME26` produces a `2.6.x` release. The utility, libc and the stored identity data
  are unchanged. setarch(8) states that the execution domain "currently only affects the
  output of uname -m", and that `--uname-2.6` makes the program "see a kernel version
  number beginning with 2.6". personality(2) describes flags "that cause the kernel to
  modify the behavior of certain system calls".
- **Evidence that the kernel returned the adjusted value:**
  - `setarch linux32 strace -v -e trace=uname ./build/system-info` shows
    `machine="i686"` in the system call result;
  - `setarch linux32 cat /proc/self/personality` prints `00000008`;
  - `setarch --uname-2.6 cat /proc/self/personality` prints `00020000`.
- **Sources that still report the real kernel:** `/proc/sys/kernel/osrelease` and
  `/proc/version`, which are unaffected; `release-check` reports `MISMATCH` (exit 1) under
  `--uname-2.6`. There is no procfs file for `machine`. The learner should detect the
  personality through `/proc/self/personality` and report `machine` as "as reported to
  this process".
- **Recommendation:** a diagnostic tool should cross-check `uname()` against procfs, report
  a non-default personality, and label per-process values as such.
- **Platform notes:** validated on x86-64 (`i686`, `2.6.75.4-microsoft-standard-WSL2`). The
  strings depend on the architecture and kernel version. `linux32` has no visible effect
  on a 32-bit board. This was not validated on 64-bit Arm or on a BeagleBone.
- **Scoring (10 points):**
  - 4 — mechanism located in the kernel's handling of the call, supported by a trace;
  - 3 — real sources identified with evidence;
  - 3 — a sound, testable recommendation.

## 7. Knowledge-check answers

1. **b.** `VERSION_ID` comes from the image; `uname -r` comes from the kernel that runs the
   environment (here, WSL 2). Option a assumes a container boots its distribution's kernel.
   Option c confuses a kernel suffix with a distribution. Option d treats a layer
   difference as a fault.
2. **c.** The string reports a machine type only. Options a and b are overclaims. Option d
   conflates the kernel's machine type with the userspace package architecture.
3. **c.** Option a is a utility invocation, option b is a libc wrapper and option d is a
   procfs file.
4. The path is: `hostname` utility → glibc `gethostname()` → glibc `uname()` → uname system
   call → the kernel's UTS data for that namespace. Editing `/etc/hostname` does not change
   the running hostname until something calls `sethostname()`, for example at boot.
   `hostname` therefore prints the old value. systemd-hostnamed documents that manual file
   edits need manual reloading.
5. A trace of `uname -o` shows no uname call, so the utility supplies the text. Fields from
   `-o`, `-p` and `-i` depend on how the utility was built, so a bug report should include
   `uname -srvm` (or `/proc/version`) and `/etc/os-release` separately.
6. Possible hypotheses and how to test them:
   - A different `uname` binary, alias or shell function: check with `type -a uname` and
     `/usr/bin/uname -r`.
   - A per-process personality: check `/proc/self/personality` and `strace -v`.
   - The two reads ran in different contexts (host compared with `docker exec`), or under a
     sandboxed runtime: record where each command ran.
   - A kernel defect is the last hypothesis, considered only after the others are excluded.
7. A different UTS namespace explains the hostname; a shared kernel explains the release.
   Evidence: `readlink /proc/self/ns/uts` differs, while `osrelease` and the build string
   in `/proc/version` are identical, and `docker info` reports the same kernel.
8. Both programs use the same system call in the same context, so they agree even when the
   value is adjusted per process. The test checks only formatting and field mapping. It is
   stronger to compare with procfs, check the personality, or compare with an external
   record.
9. Possible sources:
   - **Physical markings:** prove what is printed on the board, but you must confirm you
     are connected to that board.
   - **The board ID EEPROM:** proves the manufacturer's record, but it is reprogrammable,
     and its Linux path varies.
   - **The device-tree model:** supporting evidence only, because the boot configuration
     chooses the device tree.
   - **`uname`** is not acceptable evidence of the board.
10. POSIX guarantees `uname()` and its five members, the −1 or non-negative return
    convention, `gethostname()`, and the utility options `-a -m -n -r -s -v`. Specific to
    Linux, glibc or particular tools: the uname system call, glibc's `gethostname()` via
    `uname()`, procfs and sysctl files, UTS namespaces, personalities, the GNU options
    `-o -p -i`, `hostnamectl`, glibc's 65-byte fields and the GNU `domainname` member.

## 8. Explain stage — follow-up questions for the listener

Choose two of these questions:

- "If the container were rebuilt from Debian, which of your values would change?"
- "Show me the trace line that proves `hostname` asks the kernel."
- "Why is `uname -a` not enough for a board bring-up report?"
- "Your procfs value and `uname` agree. Does that prove the kernel is correct?"
- "What would you need before writing 'BeagleBone Black Rev C' in a report?"
- "Under `setarch linux32`, which values change, and where does the change happen?"
- "Why does `hostnamectl` work on your host but not in the container?"

A strong explanation names the layer for every value, cites the learner's own evidence,
distinguishes utility, library function, system call and procfs, and states the limits. A
weak explanation recites commands or conflates the kernel and the distribution.

## 9. Assessment guidance

The categories and weights come from the [Project 01 rubric](../../assessments/rubric.md)
and are unchanged.

| Category (points) | Strong (about full marks) | Adequate (about 70%) | Insufficient (below 50%) |
| --- | --- | --- | --- |
| Conceptual (15) | All five layers and their limits are correct in the model and the knowledge check; predictions are reasoned | One layer is slightly confused, then corrected | Kernel and distribution are conflated, or `uname -m` is treated as board identity |
| Exploration (15) | All sources run; kinds correct; quotations accurate; unavailable sources recorded verbatim | One or two kinds are wrong | Values are guessed or missing |
| Experiments (15) | Predictions come first; every mechanism is traced; independence is analysed | Traces are present, but the independence analysis is thin | Output without analysis or traces |
| C implementation (20) | W1–W8 and T1–T4 are correct; `release-check` meets every requirement, with a complete matrix and an explanation of independence | Minor gaps, such as the empty-file case | Does not compile with the flags, has no error handling, or is copied from `main.c` |
| Debugging (15) | Hypothesis-driven logs with verification for A, B and C; alternatives ruled out | One scenario lacks verification | Jumps to conclusions |
| Explanation (10) | Accurate, evidence-cited, with follow-up questions answered | Mostly accurate, with prompting | Recites commands; layers confused |
| Independent challenge (10) | See the scoring in section 6 | | |

The pass criteria are unchanged: at least 70/100 overall, at least 14/20 for C and at least
10/15 for debugging. Essential completion requires only one environment. Award no credit
for hardware validation without board evidence. Fabricated or copied output invalidates
the affected component.

## 10. Narration script for a demonstration video (about 3 minutes)

Use your own environment and redact identifiers. Do not present the values on screen as
universal.

1. **Why identity comes first** *(screen: a terminal on an unfamiliar system)*. "Before I
   debug anything on a new system, I find out what it is. Not one answer, but five: the
   kernel build, the hostname, the machine type, the distribution, and the actual hardware.
   Mixing them up is how people test fixes on the wrong kernel."
2. **Two layers that look like one** *(screen: `grep VERSION_ID /etc/os-release`, then
   `uname -r`, inside the container)*. "This container says Ubuntu 24.04, but the kernel
   release isn't an Ubuntu 24.04 kernel. Is it broken? No. This file came from the
   container image. This release came from the kernel that runs the container engine.
   Different layers, different owners."
3. **Proving the mechanism** *(screen: `strace -e trace=uname hostname`, then
   `strace -e trace=uname uname -o`)*. "Don't assume, trace. `hostname` asks the kernel
   through the uname system call; it never opens `/etc/hostname`. And `uname -o` makes no
   system call at all: 'GNU/Linux' comes from the program, not the kernel."
4. **Investigating something unexpected** *(screen: `setarch linux32 uname -m`, then
   `setarch --uname-2.6 uname -r` beside `cat /proc/sys/kernel/osrelease`)*. "Now the
   machine type and release changed, but nothing about the computer did. When two of my
   sources disagree, I look for a second, independent path. Here procfs still shows the
   real release; the kernel adjusts what uname reports to this one process."
5. **Close** *(screen: Diagram 2)*. "So: classify every value by layer, prove how you got it,
   and confirm it through an independent path. And never claim you've identified a board
   from `uname` alone."
