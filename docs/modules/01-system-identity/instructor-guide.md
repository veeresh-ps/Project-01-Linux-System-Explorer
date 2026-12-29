# Module 01 — Instructor Guide

**Instructor-only:** This document contains answer explanations, likely diagnoses, and
assessment guidance. Do not direct learners here before they complete the prediction,
investigation, and knowledge check in the learner guide.

## Expected conceptual model

- **Hardware identity** is a fact about the physical board/SoC/revision. `uname -m`
  reports a machine type string; it does not uniquely identify a board or serial.
- **Kernel identity** comes from the running kernel's UTS information and related
  procfs views. `uname -r`, `uname -v`, `/proc/version`, and the kernel sysctl files
  describe kernel values/build details.
- **Distribution identity** comes from userspace data such as `/etc/os-release`; that
  file can identify the container image even though the kernel is shared.
- **Userspace environment identity** includes its filesystem, utilities, C library,
  services, and configuration. It can differ from both the hardware and kernel.
- `uname(1)` is a userspace utility; `uname(2)` is the documented interface; C
  `uname()` is a libc wrapper that invokes the Linux kernel interface. `cat` uses file
  operations to read procfs; `hostnamectl` is a systemd client, not a syscall.
- Linux UTS namespaces can isolate hostname and NIS domain name. A container commonly
  has its own hostname while sharing the daemon's kernel.
- On Docker Desktop/WSL2, distinguish the Linux daemon/VM kernel from Windows or macOS.
  Do not call it the native Windows/macOS kernel.

## Experiment guidance and expected analysis

Never provide a made-up BeagleBone command output. Review only the student's recorded
output and platform label.

### Experiment 01

The student should classify the actual values and retain them. On Linux, `uname -r`
should correspond to `/proc/sys/kernel/osrelease`; `uname -s` normally corresponds to
`/proc/sys/kernel/ostype`; `uname -v` is related to kernel version/build information
shown by `/proc/version`. Treat exact formatting and behavior as platform observations,
not universal output strings.

`hostname` and `uname -n` normally agree on Linux, but students should report what they
observed. `hostnamectl` may be missing or unable to contact systemd-hostnamed/D-Bus in
the container. That is a valid environment result, not a reason to require systemd in
the image.

### Experiment 02

When container and Ubuntu host use the same Linux daemon/kernel, kernel release and
kernel version data are expected to describe the same running kernel. Do not expect
distribution filesystems to match: `/etc/os-release` belongs to each userspace image.
Hostname may differ when the container uses a separate UTS namespace. If the student
compares unrelated hosts or a different Docker daemon, equality is not expected.

### Experiment 03

This is optional and is graded only when direct board evidence exists. Check that the
student labels exact board revision, OS image, kernel output, date, and source. The
official board document can establish specifications, not that a specific board
reported a particular runtime value. If unavailable, **not tested** is the correct
status.

## Knowledge-check answer explanations

1. **No.** `uname -m` reports the machine/hardware-type identifier provided through
   `struct utsname.machine`. It is useful for architecture context but not a unique SoC,
   board revision, or serial identity.
2. They describe different layers. `/etc/os-release` is a userspace identification
   file; `uname -r` describes the kernel serving the process. A container can use an
   Ubuntu userspace image with the Docker daemon's kernel.
3. **No.** `uname -a` invokes the `uname` userspace utility with its all-fields option.
   The utility obtains values through the OS interface; Linux C `uname()` is a libc
   wrapper around the uname system call.
4. `hostname` is a utility that prints/sets a host name and on Linux commonly calls
   libc `gethostname()`. With glibc/Linux, that library function obtains the name using
   `uname()` rather than a separate gethostname syscall. `hostnamectl` is a systemd
   client that can present pretty/static/transient names through systemd-hostnamed.
   The client or service/bus may not exist in a minimal container.
5. `/etc/os-release` is a userspace file. `/proc/version` and `/proc/sys/kernel/*`
   are kernel-provided procfs interfaces. Commands such as `cat`, `uname`, and
   `hostnamectl` are userspace programs.
6. First confirm the same environment and collect exact values, platform, namespace,
   and timestamps; repeat both reads; inspect procfs availability and compare `uname`
   C output or `uname -r`. Record any environment boundary before concluding a defect.
   The normal Linux expectation is that release values correspond, but diagnosis must
   use measured evidence.
7. Answers vary. Award credit only when the learner cites their own output, accurately
   classifies the sources, and explains the platform context.

## Debugging scenario solutions

### Scenario A — Different release strings

Likely root cause: the comparison is between a distribution release (`/etc/os-release`)
and a running kernel release (`uname -r` / `/proc/sys/kernel/osrelease`). In a container,
the userspace distribution can differ from the shared daemon kernel. Verify by comparing
the two kernel sources, collecting `/proc/version`, and labeling the Docker/host
boundary. If the two kernel sources disagree in the same environment, ask the learner
to reproduce and gather exact evidence before escalating.

### Scenario B — Machine architecture mistaken for board identity

Likely root cause: overinterpreting `struct utsname.machine`. It identifies a
machine/architecture class, not a unique board. Correct the statement to match the
evidence or require direct board markings/inventory or a board-specific supported
identification source. A container or emulator further weakens an inference about
physical hardware.

## Assessment notes

Use the shared 100-point rubric without changing category weights or pass thresholds.
Evidence quality matters across experiments, implementation, debugging, and explanation.
Do not award full points for a pasted output or build success without a correct source
explanation. Do not require board-specific work for baseline completion; do not award
BeagleBone validation credit without actual board evidence.

For the scratch challenge, check that the learner:

- includes `<sys/utsname.h>` and calls `uname()` with a valid `struct utsname`;
- handles the `-1` return path and emits a useful error;
- prints the requested fields safely as strings;
- compiles with the repository's warning flags;
- compares values with independent `uname -r` and `uname -m` output.

Do not require a separate production C module: the existing single-file feature is
appropriately small for this project stage.
