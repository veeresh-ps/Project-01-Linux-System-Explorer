# Module 03 — Processes and Runtime Information

> **Engineering question:** How can an engineer investigate what is running inside a Linux
> system, and understand how the kernel exposes process and runtime information to user
> space?

You are handed an embedded Linux device that is already running. Customers report that it
"sometimes takes several seconds to respond". You have a serial console or SSH shell, no
documentation, and nobody who remembers how the software was installed. Before you can
fix anything you must answer basic questions with evidence: What is running? Which
process started which? Which program is that process really executing, with which
arguments and as which user? Is it working, waiting or stuck? How long has the system
been up, and is it busy?

Tools such as `ps` and `top` give answers, but they are only readers of information that
the kernel publishes. In this module you find out where that information comes from,
what it really means, when it can mislead you, and how to collect it yourself in C. That
is what lets you investigate a board whose image has no `ps` at all, or write a monitoring
feature into your own product.

**Revision and new learning.** This module reuses what you already know and adds one new
area:

| Already known — reinforced here | New in this module |
| --- | --- |
| Module 01: the layers of a Linux system; a container shares the host kernel; proving a mechanism with `strace`; fault injection | Program, process and thread; PID, PPID and UIDs; the process hierarchy; process states |
| Module 02: independent sources; procfs files generated on read; `sysconf()` and `errno`; kB means 1024 bytes; `/proc/stat` CPU counters; system-wide compared with per-process views | `/proc/PID/` and its files; how `ps`, `pgrep` and `top` get their data; uptime and load average; robust parsing of `/proc/PID/stat` and `/proc/PID/cmdline` |

## Module at a glance

| | |
| --- | --- |
| **Essential path** | One Linux environment; the Ubuntu 24.04 Dev Container is recommended. About 10 hours (9 h 30 min to 10 h 15 min), including the `proc-ancestry` challenge. |
| **Advanced extensions** | [Experiment 3.6](#experiment-36--processes-inside-a-container-advanced) PID namespaces in containers (about 45 minutes); [Experiment 3.7](#experiment-37--per-process-cpu-usage-advanced) per-process CPU usage (about 45 minutes); [Experiment 3.8](#experiment-38--beaglebone-black-optional-hardware) BeagleBone Black (1–2 hours); the [start-time stretch task](#stretch--wall-clock-start-time). None is required to complete the module. |
| **You will produce** | A process model, an experiment record, your own process explorer in C, your own `/proc/PID/stat` parser that passes the project's tests, a `proc-ancestry` program, debugging logs, a demonstration and a reflection. |
| **Instructor material** | Instructor-only [guide](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor/blob/main/docs/modules/03-processes-runtime/instructor-guide.md) (access restricted to instructors). Open it only after recording your own reasoning. |

| Stage | What you do | Evidence you keep |
| --- | --- | --- |
| 1 Understand | Investigate `/proc` without any tools, then build a process model | Opening-challenge notes, annotated diagrams, predictions |
| 2 Explore | Investigate process tools and procfs interfaces, and prove where each gets its data | Interface notes, traces |
| 3 Experiment | Experiments 3.1–3.5: identity, hierarchy, states, procfs, runtime | Completed worksheet |
| 4 Build | Write a process explorer in six milestones, trace the reference design, break it, solve the `proc-ancestry` challenge | Source, passing tests, answers, challenge results |
| 5 Debug | Investigate four realistic misreadings and failures | Debugging logs |
| 6 Explain | Explain the mechanism and give a 3–5 minute demonstration | Diagram, explanation, demonstration |
| 7 Reflect | Assess what you can now do alone | Reflection and competency self-assessment |

**Progress missions.** Each stage unlocks the next. Tick a mission only when its evidence
exists in `evidence/local/`:

- [ ] **M-Recon:** you listed what is running without using `ps` (Stage 1).
- [ ] **M-Sources:** you proved, with a trace, where `ps` gets its data (Stage 2).
- [ ] **M-Witness:** you observed sleeping, stopped and zombie processes, and explained each (Stage 3).
- [ ] **M-Builder:** your process explorer and your `stat` parser pass their checks (Stage 4).
- [ ] **M-Independent:** your `proc-ancestry` program meets every pass criterion, built
  without step-by-step guidance (Stage 4).
- [ ] **M-Detective:** you solved two debugging scenarios with evidence (Stage 5).
- [ ] **M-Teacher:** you demonstrated the mechanism to someone else (Stage 6).

## What you will be able to do

| # | Outcome | You must understand | You must perform | Evidence of competence | Assessed by |
| --- | --- | --- | --- | --- | --- |
| 1 | Distinguish a program, a process and a thread | A program is a file; a process is a running instance with its own identity and resources; threads are scheduled tasks that share one process | Start one program twice and one program with several threads; identify each in `/proc` | Annotated Diagram 1; Experiment 3.1 and 3.4 records | Stage 1 activity; knowledge check 1–2 |
| 2 | Investigate process identity, hierarchy and state | PID, PPID, real and effective UID; how processes form a tree; what each state letter means, and that state is not CPU usage | Build a controlled hierarchy; create sleeping, stopped and zombie processes; trace the ancestry of your shell | Experiments 3.1–3.3; `proc-ancestry` output | Worksheet analysis; knowledge check 3–6 |
| 3 | Explore process-specific and system-wide runtime information in procfs | procfs files are generated by the kernel when read; `stat` compared with `status`; uptime, idle time and load average | Read `status`, `stat`, `cmdline`, `exe`, `fd`, `/proc/uptime`, `/proc/loadavg` and `/proc/stat`, and correlate them | Experiments 3.4 and 3.5; interface notes | Worksheet; evidence-interpretation task |
| 4 | Explain how user-space tools obtain process information | `ps`, `pgrep`, `top` and `uptime` read procfs; the set of files depends on the tool version | Trace a tool with `strace` and name every file it read | Stage 2 traces | Stage 2 notes; Stage 6 explanation |
| 5 | Implement a process inspection utility in C | System calls (`getpid()`, `openat()`, `read()`, `readlinkat()`), the C library, and procfs formats | Write the six milestones; parse `/proc/PID/stat` robustly against the project's tests | `make test-proc-stat` and `make clean test` with your parser; milestone checks | Rubric C implementation |
| 6 | Diagnose process-inspection failures from evidence | Processes exit between reads; ptrace access checks; parsing bugs; load average is not CPU utilisation | Reproduce and explain at least two of the Stage 5 scenarios | Debugging logs | Rubric debugging |

## Before you start

- **Modules 01 and 02** completed. You will use `strace`, fault injection, independent
  sources and the system-wide compared with per-process distinction throughout.
- **C:** structures, pointers to buffers, `errno`, `fopen()`/`fgets()`, and the difference
  between a string and a buffer with a length.
- **Tools:** check that your environment provides everything:

  ```sh
  command -v ps pgrep pstree top uptime strace python3
  ```

  The project's Dev Container image includes all of them; `pstree` comes from the `psmisc`
  package. If your container was built before Module 03, rebuild it (VS Code: **Dev
  Containers: Rebuild Container**). On a minimal embedded image, some tools may be missing
  or be reduced BusyBox versions; record that rather than installing them in a hurry.
- **Privileges:** no root access is needed. You inspect and signal only processes that you
  started yourself. **Never stop or kill a process that you did not start.**
- **Evidence:** keep records in `evidence/local/`, which Git ignores because process lists
  contain user names, paths and command lines.

```sh
mkdir -p evidence/local
cp evidence/templates/experiment.md evidence/local/experiment-03-container.md
```

Replace `-container` with `-host`, `-wsl`, `-vm` or `-beaglebone` to match where you work.

**Terminal output in this guide is illustrative.** Unless an example is marked
**captured**, it shows the form of the output only. Captured examples come from the
validation system described in the instructor guide; your PIDs, names and values will
differ, and they should.

---

## Stage 1 — Understand: what is running, and how do you know?

### Opening challenge — investigate before you are told

Do this **before** reading the rest of Stage 1. Use only `ls`, `cat`, `tr` and `readlink`,
no `ps`, `top` or `pgrep`. You have 15 minutes.

```sh
ls /proc
ls /proc/self
cat /proc/self/status
```

Write down in your evidence file:

1. How many running processes do you think this system has? How did you count?
2. Pick three numbered directories. For each, find out which program is running and who
   started it.
3. Which process is your shell? How can you be sure?
4. One file under `/proc` tells you how long the system has been running. Find it.
5. Run `cat /proc/self/status` twice. Why does the `Pid:` line change?

Do not worry about being wrong. You will return to these answers in Stage 7 and compare
them with what you have learned.

### Program, process and thread

A **program** is a file on storage, such as `/usr/bin/sleep`: instructions and data in an
executable format (ELF on Linux). It does nothing by itself.

A **process** is a program being executed. The kernel gives it an identity (a **PID**),
memory, credentials (user IDs), a current directory, open files, and at least one thread
of execution. Run the same program twice and you get two processes with two PIDs.

A **thread** is a sequence of execution that the kernel schedules. Every process has at
least one thread. The threads of one process share its memory and open files, but each has
its own thread ID (TID) and its own state. On Linux the kernel schedules threads; it calls
each schedulable entity a **task**. A single-threaded process is one task, and its TID
equals its PID.

**Diagram 1 — One program, two processes**

```mermaid
flowchart LR
    FILE["Program file on storage<br/>/usr/bin/sleep<br/>(ELF executable)"]
    subgraph P1["Process, PID 4242"]
        direction TB
        A1["Identity: PID, PPID, UIDs"]
        A2["Memory: its own address space"]
        A3["Open files: fd 0, 1, 2, ..."]
        A4["Thread(s): one task each,<br/>each with a state"]
    end
    subgraph P2["Process, PID 4300"]
        direction TB
        B1["Its own identity, memory,<br/>files and threads"]
    end
    FILE -->|"execve(): loaded into"| P1
    FILE -->|"execve(): loaded into"| P2
```

How a process comes to exist, in one sentence: a running process calls `fork()` to create
a copy of itself, which is the **child**, and the child usually calls `execve()` to replace
its program with another one, **keeping its PID**. That is all you need about process
creation here; it is covered in depth in TLPI chapters 24–28.

### Process identity and the process tree

| Identity item | Meaning | Where you will see it |
| --- | --- | --- |
| PID | A number that identifies the process **while it exists** | `getpid()`; `/proc/PID`; `$$` in a shell |
| PPID | The PID of the parent process | `getppid()`; `PPid:` in `status`; field 4 of `stat` |
| Real UID | The user who owns the process | `getuid()`; first value of `Uid:` in `status` |
| Effective UID | The user whose permissions the kernel checks | `geteuid()`; second value of `Uid:` |
| Command name (`comm`) | A short name of up to 15 bytes for most processes, kept per thread. At `execve()` the kernel sets it from the last part of the path used to start the program, so a symbolic link's name is used, not its target's. A thread can change it at any time | `Name:` in `status`; field 2 of `stat`; `/proc/PID/comm` |
| Command line | The arguments (`argv`) as they are in the process's memory: `argv[0]` is whatever the starting program passed, and the process can overwrite the strings later | `/proc/PID/cmdline` |
| Executable | The file the kernel actually loaded, with symbolic links resolved | `/proc/PID/exe` |

A PID is an **identifier, not an identity**. When a process ends, its PID is eventually
reused for a new, unrelated process. A PID that you wrote down a minute ago may now belong
to something else.

**Three names for one process.** The command name, the command line and the executable
come from different places, so they can disagree. Captured in the project container
(Ubuntu 24.04):

| How the process was started | `comm` | `cmdline` | `exe` |
| --- | --- | --- | --- |
| `bash -c 'exec -a my-fake-name sleep 60'` | `sleep` | `my-fake-name 60` | `/usr/bin/sleep` |
| through a symbolic link named `linkname-is-long-xyz` that points to `sleep` | `linkname-is-lon` (cut to 15 bytes) | `/tmp/m3fix/bin/linkname-is-long-xyz 60` | `/usr/bin/sleep` |
| a Python program that called `prctl(PR_SET_NAME, "renamed-by-prctl")` | `renamed-by-prct` | `python3 -c ...` | `/usr/bin/python3.12` |

Each thread has its own command name
([proc_pid_comm(5)](https://man7.org/linux/man-pages/man5/proc_pid_comm.5.html)). A thread
can change its own command name with
[prctl(2)](https://man7.org/linux/man-pages/man2/prctl.2.html) `PR_SET_NAME`; this changes
only the thread that calls it. A process can also change the command name of another
thread in its own thread group by writing to `/proc/self/task/TID/comm`. A process outside
that thread group cannot use this interface to rename the target thread: writing to its
`comm` file fails. So `comm` and `cmdline` are
labels that the process, or whoever started it, chose. Only `exe` tells you which file the
kernel loaded, and reading it needs permission (Stage 2). `pgrep` and `ps -o comm` match
and show `comm`; this is why `pgrep` can miss a process that renamed itself.

**Diagram 2 — Parents and children**

```mermaid
flowchart TB
    INIT["PID 1: the first user-space process<br/>(systemd or another init on a host;<br/>the container's first process in a container)"]
    SSHD["sshd or a terminal service"]
    SHELL["your shell, PID = $$"]
    SLEEP["sleep 300 &<br/>(child of the shell)"]
    APP["./build/system-info<br/>(child of the shell)"]
    ORPHAN["a process whose parent exited"]
    INIT --> SSHD --> SHELL
    SHELL --> SLEEP
    SHELL --> APP
    ORPHAN -.->|"is re-parented to PID 1,<br/>or to a 'subreaper' process"| INIT
    OUTSIDE["A parent in another PID namespace<br/>(for example, outside a container)"]
    OUTSIDE -.->|"seen inside as PPID 0"| INIT
```

Every process except the very first ones has a parent. When a parent exits before its
child, the child is **re-parented**, usually to PID 1. A PPID of **0** means "no parent
visible here": the kernel's own first processes have it, and so does a process whose
parent lives outside its PID namespace, such as a container's first process. You will see
this in Experiments 3.2 and 3.6.

### Process states

A process state tells you **what a task is doing at the instant you look**: running,
waiting, stopped or finished. It does **not** tell you how much CPU time the task uses.

| Letter | Kernel's name | Meaning |
| --- | --- | --- |
| `R` | running | Running on a CPU, **or ready to run and waiting for one** |
| `S` | sleeping | Waiting for an event (input, a timer, a child); a signal can wake it |
| `D` | disk sleep | Waiting in a way that signals cannot interrupt, usually for I/O |
| `T` | stopped | Stopped by a signal such as `SIGSTOP` or Ctrl+Z |
| `t` | tracing stop | Stopped by a debugger or tracer |
| `Z` | zombie | Has exited; its parent has not yet collected its exit status |
| `I` | idle | An idle kernel thread (Linux 4.14 and later) |
| `X` | dead | Being removed; you will almost never see it |

([proc_pid_stat(5)](https://man7.org/linux/man-pages/man5/proc_pid_stat.5.html) also lists
letters that only old kernels used.)

**Diagram 3 — Typical state changes**

```mermaid
stateDiagram-v2
    [*] --> R: created
    R --> S: waits for an event
    S --> R: event arrives
    R --> D: waits for I/O that cannot be interrupted
    D --> R: I/O completes
    R --> T: SIGSTOP or Ctrl+Z
    S --> T: SIGSTOP
    T --> R: SIGCONT
    R --> Z: exits
    Z --> [*]: parent calls wait()
```

Most processes spend most of their life in `S`. A process that is running *right now*
reports `R` when it inspects itself, because it must be running to read the file.

### Where process information comes from

For every task, the kernel keeps a record of its identity, state, credentials, memory and
open files. Inside the kernel this is a data structure (`struct task_struct` in
`include/linux/sched.h`). Its layout is an **implementation detail** that changes between
kernel versions, and user space cannot read it directly.

What user space can rely on is the **interface**: system calls such as `getpid()`, and the
**proc filesystem** (procfs), mounted at `/proc`. procfs is not stored anywhere. When a
program reads `/proc/4242/status`, kernel code formats the current values for task 4242
into text at that moment. The file's documented format, not the kernel's internal
structure, is the stable interface.

**Diagram 4 — From kernel records to what you see**

```mermaid
flowchart LR
    subgraph KERNEL["Linux kernel"]
        direction TB
        TASKS[("Task records:<br/>identity, state, credentials,<br/>memory, open files, times")]
        CLOCKS[("Boot time, idle time,<br/>load averages")]
        PROCFS["procfs code:<br/>formats text when a file is read"]
        SYSCALLS["System calls:<br/>getpid(), getppid(), getuid(), ..."]
        TASKS --> PROCFS
        CLOCKS --> PROCFS
        TASKS --> SYSCALLS
    end
    subgraph USER["User space"]
        direction TB
        FILES["/proc/PID/status, stat, cmdline,<br/>exe, fd/; /proc/uptime,<br/>/proc/loadavg, /proc/stat"]
        TOOLS["ps, pgrep, pstree, top, uptime"]
        MINE["your C program"]
    end
    PROCFS -->|"openat() and read()"| FILES
    FILES --> TOOLS
    FILES --> MINE
    SYSCALLS -->|"about the calling process only"| MINE
```

Two consequences matter for everything that follows:

1. **System calls such as `getpid()` describe only the caller.** To learn about *another*
   process, you read its `/proc/PID` directory.
2. **Every read is a new snapshot.** Two reads of the same file, or of two files of the
   same process, can disagree because the process changed in between, or exited.

### Runtime information

**Runtime information** describes the running system as a whole rather than one process:

- **Uptime:** how long since the system booted, including time spent in suspend.
- **Idle time:** how long the CPUs have spent idle, added up over all CPUs, so it can be
  larger than the uptime.
- **Load average:** the average number of tasks that are runnable (`R`) or in
  uninterruptible sleep (`D`), over the last 1, 5 and 15 minutes. It is a count of
  waiting work, **not** a percentage, and it is not divided by the number of CPUs.

### Common misconceptions

| Misconception | Reality |
| --- | --- |
| "A program and a process are the same thing." | One program file can run as many processes, each with its own PID and state. |
| "A PID identifies a process permanently." | A PID is reused after the process exits and is reaped. |
| "`/proc` is a directory of files on disk." | procfs generates its contents when you read them; nothing is stored. |
| "State `R` means the process is using a lot of CPU." | `R` means running or ready to run at that instant. State is not utilisation. |
| "Load average 2.0 means the CPU is 200 % busy." | Load counts runnable and uninterruptible tasks. On 16 CPUs, 2.0 can mean the machine is mostly idle. |
| "What I just read is still true." | A process can change state or exit between two reads, and even between two files. |

### Stage 1 activity — model and predict

Copy Diagrams 1–4 into your evidence file and annotate them with values from your own
system (your shell's PID, its parent, one real process). Then answer each question with a
reason before you run anything else:

1. If you start `sleep 300 &` twice, how many processes do you get? What will be the same
   and what will differ between them?
2. In a shell, `echo $$` and `cat /proc/self/status` both show a PID. Will they be equal?
3. What will the parent of a command that you type in your shell be?
4. What should a tool print about a process that exits while being inspected?
5. In the Dev Container, what do you expect PID 1 to be, and what will its PPID be?
6. Your shell is waiting for you to type. Which state letter do you expect for it?
7. A system with 4 CPUs has a load average of 4.0. Is it overloaded? What about 1 CPU?

**Evidence:** opening-challenge notes, annotated diagrams and seven reasoned predictions.

---

## Stage 2 — Explore: the tools and the interfaces under them

### Reading manual pages efficiently

Do not read `proc(5)` from start to finish: it is very long. Target the part you need:

| Goal | Command |
| --- | --- |
| Which section is a page in? | `man -k '^proc_pid'` (or `apropos`) lists the procfs pages |
| Read a file format | `man 5 proc_pid_stat`; inside, type `/starttime` and press Enter to search, `n` for the next match |
| Read a system call | `man 2 getppid`; read **NAME**, **RETURN VALUE**, **ERRORS** and **NOTES** first |
| Read a library function | `man 3 sysconf` |
| Read a command | `man 1 ps`; search for the column you need, for example `/%CPU` |

Section 1 is commands, 2 system calls, 3 library functions, 5 file formats and 7
overviews. Minimal images often omit manual pages: use the online copies linked in this
guide, which are from the Linux man-pages project.

### Investigation A — Discover running processes

Start `sleep 300 &` first so that `pgrep` has something to find. Then run each command and,
for each one, answer the questions in the table.

```sh
ps
ps -ef
ps aux
ps -o pid,ppid,user,stat,nlwp,etimes,comm -p $$
pstree -p $$
pstree -p -s $$
pgrep -l sleep
pgrep -a -f 'sleep 300'
top -b -n 1 | head -15
```

| Tool | Question it answers | Fields to understand | Where the data comes from | Limits | Investigate next with |
| --- | --- | --- | --- | --- | --- |
| `ps` | Which processes are attached to this terminal? | PID, TTY, TIME (CPU time used), CMD | `/proc/PID/*` files | A snapshot at one instant | `ps -o` with explicit columns |
| `ps -ef` | What is running system-wide, and who started what? | UID, PID, **PPID**, C, STIME, CMD | `/proc/PID/stat`, `status`, `cmdline` | CMD is what the process chose to show; long lines are cut | `cat /proc/PID/cmdline` |
| `ps aux` | Which processes use the most memory and CPU over their lifetime? | USER, **%CPU**, %MEM, VSZ, RSS, **STAT**, START, TIME | Same files | **%CPU is CPU time divided by the process's lifetime, not current usage** ([ps(1)](https://man7.org/linux/man-pages/man1/ps.1.html)) | `top` for current usage |
| `pstree` | How do processes relate as a tree? | Names, PIDs with `-p`, threads in `{braces}` | PPIDs from procfs | Names are shortened; changes between reads | `ps -o pid,ppid` |
| `pgrep` | Which PIDs match a name or pattern? | PIDs; names with `-l` | procfs; by default matches the 15-character process name | Matches only the name unless you use `-f` ([pgrep(1)](https://man7.org/linux/man-pages/man1/pgrep.1.html)) | Check the match with `cat /proc/PID/cmdline` |
| `top` | What is busy **now**? | Load average, task counts by state, `%CPU` over the refresh interval | `/proc/stat`, `/proc/loadavg`, `/proc/PID/stat` and more | A sample over a short interval; the first sample may differ | Two samples of `/proc/PID/stat` (Experiment 3.7) |

The **STAT** column of `ps` starts with the state letter from Stage 1. Extra characters
are modifiers, for example `s` (session leader), `+` (in the foreground process group) and
`l` (multi-threaded). See "PROCESS STATE CODES" in ps(1).

**Prove where `ps` gets its data.** Do not trust the table above; check it:

```sh
strace -f -e trace=openat -o evidence/local/ps-trace.txt ps -ef > /dev/null
grep -o '/proc/[0-9]*/[a-z]*' evidence/local/ps-trace.txt | sed 's|/proc/[0-9]*/||' | sort | uniq -c
strace -e trace=openat,getdents64 ps -ef 2>&1 >/dev/null | grep -m 3 getdents64
```

`getdents64` is the system call that lists directory entries: that is how `ps` discovers
which PIDs exist, by listing `/proc`. Record which per-process files your `ps` opened and
how many times. Then do the same for `pgrep -x sleep`. The set of files differs between
procps versions; on the validation system, `ps -ef` from procps-ng 3.3.17 and from 4.0.4
opened different sets. Your trace, not this guide, is the evidence for your system.

**Diagram 5 — How `ps -ef` builds its output** (as traced with procps-ng 3.3.17; other
versions open additional files)

```mermaid
sequenceDiagram
    participant PS as ps -ef
    participant K as Linux kernel (procfs)
    PS->>K: openat("/proc"), getdents64()
    K-->>PS: entries: "1", "7", "31", ..., "self", "uptime", ...
    loop for each numeric entry (a PID)
        PS->>K: openat("/proc/PID/stat"), read()
        K-->>PS: text generated now: pid, (comm), state, ppid, ...
        PS->>K: openat("/proc/PID/status"), read()
        K-->>PS: Name, State, Uid, ...
        PS->>K: openat("/proc/PID/cmdline"), read()
        K-->>PS: arguments separated by '\0'
    end
    Note over PS: A process may exit between<br/>getdents64() and openat(): ps skips it
    PS->>PS: format columns and print
```

### Investigation B — Process identity from the shell and from C

```sh
echo "shell PID: $$, its parent: $PPID"
ps -o pid,ppid,comm -p $$
ps -o pid,ppid,comm -p "$PPID"
grep -E '^(Name|Pid|PPid|Uid)' /proc/self/status
readlink /proc/self
( echo "inside ( ): \$\$ is still $$" )
sh -c 'echo "a child shell: $$"'
id -u; id -ru
```

Answer before reading on: in `grep ... /proc/self/status`, whose status did you read? Why
does `$$` not change inside `( )`, even though a subshell is a separate process? (Hint:
read "Special Parameters" in your shell's manual.)

The C interfaces for the **calling** process:

| Interface | Returns | Kind | Can it fail? | Notes |
| --- | --- | --- | --- | --- |
| `getpid()` | The caller's PID (its thread group ID) | System call, thin C library wrapper | No: "always successful" | Since glibc 2.25 every call enters the kernel; earlier versions cached the value ([getpid(2)](https://man7.org/linux/man-pages/man2/getpid.2.html)) |
| `getppid()` | The parent's PID | System call | No | Returns 0 if the parent is in a different PID namespace |
| `getuid()`, `geteuid()` | Real and effective UID | System calls | No: "always successful" ([getuid(2)](https://man7.org/linux/man-pages/man2/getuid.2.html)) | They differ for set-user-ID programs such as `passwd` |
| `sysconf(_SC_CLK_TCK)` | Clock ticks per second, used by `/proc/PID/stat` times | C library function | Returns −1, so check `errno` as in Module 02 | Usually 100 |

All of these describe only the caller. Nothing in this table can tell you anything about
PID 4242. That is why procfs exists.

### Investigation C — The proc filesystem

```sh
mount | grep ' /proc '
stat /proc/self/status
ls -l /proc/self/status
wc -c /proc/self/status
ls /proc | head
ls /proc/self/
```

`stat` reports a size of 0, yet `wc -c` counts hundreds of bytes. The file has no stored
contents; the kernel writes the text when you read it. That is also why you must read
procfs files to the end rather than trusting their size.

Start a target process for the rest of this investigation:

```sh
sleep 300 &
p=$!
echo "target PID: $p"
```

| Interface | What it exposes | Format | Access | Cross-check |
| --- | --- | --- | --- | --- |
| `/proc` | One directory per visible process (named by PID) plus system-wide files | Directory | Normally everyone can list it; the `hidepid` mount option can hide other users' processes | `ps -e` |
| `/proc/self` | A symbolic link to the `/proc/PID` directory of **whichever process reads it** | Symlink | Everyone | `readlink /proc/self` |
| `/proc/PID/status` | Identity, state, credentials, thread count, memory summary | One `Name:<TAB>value` per line; designed for people ([proc_pid_status(5)](https://man7.org/linux/man-pages/man5/proc_pid_status.5.html)) | Normally readable by everyone | `ps -o pid,ppid,stat,nlwp,ruid,euid` |
| `/proc/PID/stat` | The same kind of data as one line of numbered fields; this is what `ps` parses ([proc_pid_stat(5)](https://man7.org/linux/man-pages/man5/proc_pid_stat.5.html)) | Space-separated; field 2 in parentheses | Some fields read as 0 without ptrace access | `ps -o pid,comm,stat,ppid` |
| `/proc/PID/cmdline` | The arguments, separated by `'\0'` bytes, with a `'\0'` after the last ([proc_pid_cmdline(5)](https://man7.org/linux/man-pages/man5/proc_pid_cmdline.5.html)) | Binary-safe bytes, not a line | Normally readable by everyone; empty for zombies and kernel threads | `ps -o args= -p $p` |
| `/proc/PID/exe` | Symbolic link to the executable file; `" (deleted)"` is appended if the file was removed ([proc_pid_exe(5)](https://man7.org/linux/man-pages/man5/proc_pid_exe.5.html)) | Symlink | Needs ptrace read access: usually only your own processes, unless you are root | `readlink -f "$(command -v sleep)"` |
| `/proc/PID/fd/` | One symbolic link per open file descriptor ([proc_pid_fd(5)](https://man7.org/linux/man-pages/man5/proc_pid_fd.5.html)) | Directory of symlinks such as `0 -> /dev/pts/0`, `pipe:[123]` | Same access check as `exe` | `ls -l /proc/$$/fd` |
| `/proc/PID/task/` | One subdirectory per thread ([proc_pid_task(5)](https://man7.org/linux/man-pages/man5/proc_pid_task.5.html)) | Directory | As `/proc/PID` | `ps -L -p PID` |
| `/proc/uptime` | Seconds since boot, and idle seconds summed over CPUs ([proc_uptime(5)](https://man7.org/linux/man-pages/man5/proc_uptime.5.html)) | Two numbers with two decimals | Everyone | `uptime`, `uptime -s` |
| `/proc/loadavg` | Three load averages, runnable/total scheduling entities, the most recently created PID ([proc_loadavg(5)](https://man7.org/linux/man-pages/man5/proc_loadavg.5.html)) | One line | Everyone | `uptime`, `top` |
| `/proc/stat` | System-wide counters: `processes` created since boot, `procs_running`, `procs_blocked`, boot time `btime`, CPU times (Module 02) ([proc_stat(5)](https://man7.org/linux/man-pages/man5/proc_stat.5.html)) | Named lines | Everyone | `vmstat`, `top` |

Optional for curious learners, not needed in this module: `/proc/PID/environ`, `maps`,
`limits`, `wchan`, `comm` and `io`, and `/proc/thread-self`.

Now read the essential files of your target:

```sh
cat /proc/$p/status
cat /proc/$p/stat; echo
tr '\0' '\n' < /proc/$p/cmdline
od -c /proc/$p/cmdline | head -3
readlink /proc/$p/exe
ls -l /proc/$p/fd
readlink /proc/1/exe
ls /proc/1/fd
```

For each file, record: what it exposed, whether it was readable, and an independent check.
If `readlink /proc/1/exe` fails, write down the exact error. Do not try to "fix" it; it
is the subject of Scenario B.

#### `status` compared with `stat`

Both files describe the same process. Compare the start of each:

```text
$ grep -E '^(Name|State|PPid|Threads)' /proc/6368/status     (captured)
Name:    x) S (y
State:    S (sleeping)
PPid:    6349
Threads:    1
$ cut -c1-60 /proc/6368/stat
6368 (x) S (y) S 6349 6348 6348 0 -1 1077936128 108 0 0 0 0 0
```

That process was started through a symbolic link named `x) S (y`. The name in parentheses
in field 2 of `stat` is the process's `comm`: it comes from the path used to start the
program, or from the process itself (Stage 1), and can contain spaces and
parentheses. If you split this line on spaces, field 3 appears to be `S` and field 4
appears to be `(y)`, which is wrong. The numeric fields never contain `)`, so the name
ends at the **last** `)` on the line. `status` labels every value but changes the name for
display: it escapes control characters, such as a newline (`\n`) in the name. `stat`
prints the name exactly as stored. You will write a parser for `stat` in Stage 4.

**Questions:** Which file is easier for a person to read? Which is easier for a program to
parse *correctly*? Why does `ps` read `stat` anyway?

### Investigation D — Process states

You will create and observe states in Experiment 3.3. Here, look at what already exists:

```sh
ps -eo stat= | cut -c1 | sort | uniq -c
grep -E '^(procs_running|procs_blocked)' /proc/stat
top -b -n 1 | sed -n 2p
```

`procs_blocked` counts tasks in uninterruptible sleep, `D`. A brief `D` state is normal
during I/O. Many tasks stuck in `D` for a long time point to a storage or driver problem.
Do not expect to see `D` on demand: it is usually too brief to catch, and creating it on
purpose generally needs root access or special hardware. A single snapshot can show only
one instant: a process seen as `S` may have been running a millisecond earlier.

### Investigation E — System runtime

```sh
cat /proc/uptime
uptime
uptime -s
cat /proc/loadavg
nproc
grep -E '^(btime|processes|procs_running|procs_blocked)' /proc/stat
```

| Measurement | Meaning | Common mistake |
| --- | --- | --- |
| Uptime (first value of `/proc/uptime`) | Seconds since boot, **including time in suspend** | Confusing it with a process's running time |
| Idle time (second value) | Idle seconds **summed over all CPUs** | Expecting it to be smaller than the uptime |
| Load average (`/proc/loadavg`, `uptime`) | Average number of runnable or uninterruptible tasks over 1, 5 and 15 minutes; not divided by the number of CPUs ([uptime(1)](https://man7.org/linux/man-pages/man1/uptime.1.html)) | Reading it as a CPU percentage |
| `R/T` field of `/proc/loadavg` | Scheduling entities (processes *and threads*) runnable now, and existing now | Counting it as a number of processes |
| CPU utilisation | Fraction of CPU time that was busy over an interval; needs two samples of `/proc/stat` (Module 02) | Calculating it from one sample, or from the load average |

**Load average compared with CPU utilisation.** On a 16-CPU system, four busy programs
pinned to one CPU produce a load average that climbs towards 4, while the system-wide
utilisation stays near one CPU out of 16, about 6 %. Only one CPU is saturated, and each of
the four programs gets a quarter of it. You will reproduce this in Scenario D.

**Diagram 6 — Data paths from tools and APIs to kernel information**

```mermaid
flowchart LR
    subgraph USER["User space"]
        direction TB
        PS["ps, pgrep, pstree"]
        TOP["top"]
        UP["uptime"]
        APP["./build/system-info"]
        subgraph LIBC["C library"]
            WRAP["getpid(), getppid(),<br/>getuid(), geteuid()"]
            IO["openat(), read(),<br/>readlinkat(), getdents64()"]
            SC["sysconf(_SC_CLK_TCK)"]
        end
    end
    subgraph KERNEL["Linux kernel"]
        direction TB
        SYS["process-identity<br/>system calls"]
        PIDDIR["procfs per process:<br/>/proc/PID/stat, status,<br/>cmdline, exe, fd/"]
        GLOBAL["procfs system-wide:<br/>/proc/uptime, /proc/loadavg,<br/>/proc/stat"]
        TASKS[("task records")]
        TIME[("clocks and<br/>load averages")]
    end
    PS --> IO
    TOP --> IO
    UP --> IO
    APP --> WRAP
    APP --> IO
    APP --> SC
    WRAP --> SYS --> TASKS
    IO --> PIDDIR --> TASKS
    IO --> GLOBAL --> TIME
```

How to read it: `ps`, `top`, `uptime` and your program all read **the same procfs
files**. When your program agrees with `ps`, that shows that your parsing is consistent
with `ps`, not that the kernel's data is correct. Identity system calls are a separate
path, but only for the caller.

**Evidence:** traces, interface notes with a cross-check for every interface, and your
answers to the questions above.

---

## Stage 3 — Experiment

### Experiments 3.1–3.5 — The process investigation workbook (essential)

Complete the [Module 03 experiment worksheet](../../experiment-03-processes-runtime.md) in
one Linux environment. Each experiment asks for your prediction and its reason first.

| Experiment | Engineering question |
| --- | --- |
| 3.1 Identify your own process | Which process is "me", and why do `$$`, `ps`, `/proc/self` and `getpid()` disagree? |
| 3.2 Observe a process hierarchy | Who started whom, and what happens to a child when its parent exits? |
| 3.3 Observe process states | Can you make a process sleep, stop and become a zombie, and is any of that CPU usage? |
| 3.4 Inspect a process through procfs | Do `status`, `stat`, `cmdline`, `exe` and `fd` tell one consistent story, and when not? |
| 3.5 Investigate system runtime | What do uptime, idle time and load average actually measure? |

These five experiments in one environment satisfy the essential path.

### Experiment 3.6 — Processes inside a container (advanced)

**Engineering question:** The container shares the host's kernel (Module 01). Which
process information is the container's own, and which belongs to the whole machine?

**Platform:** needs Docker on the host; run from a **host terminal**, not inside the Dev
Container. Uses only your own containers. Build the project image first, from the
repository root: `docker build -t efa-linux-explorer .`

1. **Predict:** inside a fresh container, what will be PID 1, its PPID, and the number of
   processes `ps -e` shows? Will `/proc/loadavg` count only the container's tasks?
2. Run:

   ```sh
   docker run --rm efa-linux-explorer sh -c 'echo "PID $$, PPID $PPID"; ps -ef; \
       cat /proc/loadavg; grep ^processes /proc/stat; ps -e --no-headers | wc -l'
   cat /proc/loadavg
   ```

3. Start a long-running container and add a second process with `docker exec`:

   ```sh
   cid=$(docker run -d --rm efa-linux-explorer sleep 600)
   docker exec "$cid" ps -o pid,ppid,user,comm -e
   docker exec -d -u root "$cid" sleep 300
   docker exec "$cid" ps -o pid,ppid,user,comm -e
   docker stop "$cid"
   ```

4. **Analyse:** which values were namespaced (local to the container), and which were
   system-wide? What does PPID 0 mean for a process that `docker exec` started? Compare the
   fourth and fifth fields of `/proc/loadavg` inside and outside the container. Which
   process in step 3 would you not be allowed to fully inspect, and why?

**Captured on the validation system** (WSL 2, Docker Engine, Ubuntu 24.04 image), step 2:
PID 1 had PPID 0, and `ps -e` counted 3 processes (the shell, `ps` and `wc`). Inside the
container `/proc/loadavg` read `0.15 0.45 0.29 2/563 8`, while on the host a moment later
it read `0.15 0.45 0.29 1/545 32141`; `/proc/stat` reported over 32,000 processes created
since boot. In step 3, both `docker exec` processes had PPID 0.

### Experiment 3.7 — Per-process CPU usage (advanced)

Module 02 measured system-wide CPU utilisation from two samples of `/proc/stat`. Fields
14 (`utime`) and 15 (`stime`) of `/proc/PID/stat` count the CPU time of one process in
clock ticks. Measure one process the same way:

```sh
sh -c 'while :; do :; done' &
busy=$!
hz=$(getconf CLK_TCK)
t1=$(awk '{ print $14 + $15 }' /proc/$busy/stat)
sleep 2
t2=$(awk '{ print $14 + $15 }' /proc/$busy/stat)
echo "CPU use: $(( (t2 - t1) * 100 / (2 * hz) )) % of one CPU"
ps -o pid,%cpu,time,comm -p $busy
kill $busy
```

Questions: Why is `awk '{ print $14 }'` safe for **this** process, but not in general?
Why does `ps` show a different `%CPU`? What would `top` show, and why? Can the result
exceed 100 % for a multi-threaded process?

### Experiment 3.8 — BeagleBone Black (optional hardware)

> **No board results are provided in this module, and none were validated while writing
> it.** Record only what you observe on your own board.

1. Record the board revision, the image (`cat /etc/os-release`), `uname -a` and how you
   connected (serial console or SSH).
2. Check which tools exist: `command -v ps pgrep pstree top uptime strace gcc`. If `ps` is a
   BusyBox applet (`ls -l "$(command -v ps)"`), note which options it accepts.
3. Repeat Experiments 3.1, 3.2 and 3.5 on the board. Record PID 1 and its name, whether
   kernel threads are visible (`ps -ef | grep '\['`), and `nproc`.
4. If `gcc` is installed on the board, build the project with `make` and run
   `./build/system-info --pid 1`. Cross-compiling is outside this module.
5. **Analyse:** how does a load average of 1.0 on this board compare with 1.0 on your
   development machine? Which differences come from the hardware, the kernel, the
   distribution, or the PID namespace?

Never copy values from another learner or from documentation into your record. If a step
is impossible, record why.

---

## Stage 4 — Build: a process explorer in C

The project already contains a working reference implementation, so the program and its
tests work for everyone. Your build work is to **write your own process explorer** in six
milestones, then re-implement the most error-prone part, the `stat` parser, against the
project's tests and run the whole program with it. Do not read the reference source files
until a step tells you to.

### 4.1 The target

```text
src/main.c          identity, CPU, memory, runtime, then this process; or --pid PID
src/runtime_info.c  /proc/uptime and /proc/loadavg
src/process_info.c  /proc/PID: stat, status, cmdline, exe
src/proc_stat.c     parse the text of /proc/PID/stat           (you re-implement this)
src/proc_file.c     read a small procfs file with bounded memory
tests/              unit tests, parser tests, and an integration test against ps
```

Run `make && ./build/system-info`, then `./build/system-info --pid $$`. The new lines have
this form, with values from your own system:

```text
Uptime: <seconds>.<hundredths> seconds
Idle time: <seconds>.<hundredths> seconds (summed over all CPUs)
Load average (1, 5, 15 min): <load> <load> <load>
Scheduling entities (runnable/total): <runnable>/<total>

Process ID: <pid>
Name: <command name>
State: <letter> (<description>)
Parent process ID: <ppid>
Threads: <count>
Start time: <seconds> seconds after boot
Elapsed time: <seconds> seconds
Real user ID: <uid>
Effective user ID: <uid>
Resident memory: <bytes> bytes (<MiB> MiB)
Command line: <arguments>
Executable: <path>
```

Fields that cannot be obtained print `unavailable (<reason>)`. The exit status is 0 when
the inspection succeeded, 1 when the process does not exist, exited during inspection, or
a source could not be read, and 2 for invalid usage.

Your own program, `evidence/local/pex.c`, prints the **same labels**, so you can compare it
line by line with `system-info`, which acts as a second implementation, and with `ps`,
which is independent code reading the same files. Build it with the project's flags:

```sh
cc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0 \
   evidence/local/pex.c -o build/pex
```

A helper to compare one label between the two programs:

```sh
compare() {  # usage: compare PID LABEL...
    pid=$1; shift
    for label in "$@"; do
        mine=$(./build/pex "$pid" | grep "^$label:")
        ref=$(./build/system-info --pid "$pid" | grep "^$label:")
        if [ "$mine" = "$ref" ]; then echo "same:      $mine"; else
            printf 'DIFFERENT: <%s>\n           <%s>\n' "$mine" "$ref"; fi
    done
}
```

### 4.2 Milestones

Each milestone has a goal, the interfaces to use, a check you must pass, and hints. Keep
the code of every milestone working when you add the next.

After each check, end the processes you started (`jobs -l` lists them). Ending a parent
does not end its children: for the `sh -c` process in Milestone 3, run `pkill -P "$q"`
before `kill "$q"`, or its `sleep` child keeps running (Experiment 3.2 shows why).

#### Milestone 1 — Who am I?

**Goal:** with no arguments, `pex` prints its own `Process ID:` and `Parent process ID:`
using `getpid()` and `getppid()`.

**Check:**

```sh
sh -c './build/pex; echo "the shell that ran it: $$"'
```

The parent must be the shell's PID. Then answer: why does neither function need error
checking? What would `getppid()` return in a container's first process, and why? (Read
the NOTES section of [getppid(2)](https://man7.org/linux/man-pages/man2/getppid.2.html).)

Also call `getpid()` twice and run `strace -e trace=getpid ./build/pex`. How many
`getpid` system calls do you see, and what does that tell you about your C library
version?

#### Milestone 2 — Inspect any process through `status`

**Goal:** `pex PID` validates its argument, then reads `/proc/PID/status` and prints
`Name:`, `State:`, `Parent process ID:`, `Real user ID:` and `Effective user ID:`. Without
an argument it inspects itself, now through procfs.

- Validate the PID yourself: decimal digits only, 1 to `INT_MAX`. Reject `abc`, `0`, `-1`,
  `+5`, `" 7"` (with a leading space) and `99999999999` with exit status 2 and a message
  on standard error.
- Find a line by its **label at the start of the line**, followed by `:`, never by line
  number. Then take the text after the tab.
- `Uid:` holds four numbers: real, effective, saved and filesystem UID
  ([proc_pid_status(5)](https://man7.org/linux/man-pages/man5/proc_pid_status.5.html)).
- If `/proc/PID` does not exist, print a clear message and exit with status 1.

**Check:**

```sh
sleep 300 & p=$!
compare "$p" Name State 'Parent process ID' 'Real user ID' 'Effective user ID'
ps -o pid,ppid,stat,ruid,euid,comm -p "$p"
./build/pex 99999999; echo "exit status: $?"
./build/pex abc; echo "exit status: $?"
```

<details><summary>Hint 1 — reading lines</summary>

`fgets()` stops at a newline. `strncmp(line, "PPid:", 5) == 0` tests the label. Do not use
`strstr()`: some other line could contain the same text.

</details>
<details><summary>Hint 2 — the State line</summary>

The State line is already in the form `S (sleeping)`. Remove the newline before printing.

</details>

#### Milestone 3 — The command line

**Goal:** read `/proc/PID/cmdline` and print `Command line:`.

- The file is a sequence of arguments, each followed by a `'\0'` byte. You cannot read it
  with `fgets()` and treat it as a string: the first `'\0'` would end it. Use `open()` and
  `read()` in a loop, keep the **byte count**, and stop when `read()` returns 0.
- Print the arguments separated by single spaces. To keep `a b` (one argument) different
  from `a` `b` (two arguments), print a space, a backslash or a control character
  **inside** an argument as a three-digit octal escape, such as `\040` for a space. This is
  the same convention that `/proc/mounts` uses for spaces.
- Use a fixed-size buffer (for example 4096 bytes) and print `" ... (truncated)"` if the
  command line is longer.
- If the file is empty, print `unavailable` with a reason. Which processes have an empty
  command line? You will meet them in Experiment 3.3.

**Check:**

```sh
sleep 300 & p=$!
compare "$p" 'Command line'
sh -c 'sleep 300; :' 'one argument' & q=$!
compare "$q" 'Command line'
tr '\0' '|' < /proc/$q/cmdline; echo
```

Answer: why can arguments not be separated by spaces in the file? Why does
[proc_pid_cmdline(5)](https://man7.org/linux/man-pages/man5/proc_pid_cmdline.5.html)
call this "the command line that the process wants you to see"?

#### Milestone 4 — The executable

**Goal:** read the `/proc/PID/exe` link with `readlink()` and print `Executable:`.

- `readlink()` does **not** add a terminating `'\0'`. Use its return value as the length.
  If it equals the buffer size, the path may have been truncated.
- Handle the failures you will meet: `EACCES` (permission denied: another user's process),
  `ENOENT` (zombies and kernel threads have no executable), and `ESRCH` (the process has
  exited). Print each as `unavailable (<reason>)`.

**Check:**

```sh
sleep 300 & p=$!
compare "$p" Executable
readlink -f "$(command -v sleep)"
cp "$(command -v sleep)" /tmp/mysleep
/tmp/mysleep 300 & d=$!
sleep 0.5; rm /tmp/mysleep
./build/pex "$d" | grep '^Executable'
./build/pex 1 | grep '^Executable'
```

Record what `pex 1` printed in the Dev Container and, if you can, on a host. Explain the
difference.

#### Milestone 5 — System runtime

**Goal:** with no arguments, also print `Uptime:`, `Idle time:`,
`Load average (1, 5, 15 min):` and `Scheduling entities (runnable/total):` from
`/proc/uptime` and `/proc/loadavg`, in the formats shown in 4.1.

**Check:** compare with `cat /proc/uptime /proc/loadavg` read immediately before and after
your program; `uptime` must show the same load averages. Answer: why is the uptime from
the program always between the two readings, while the load averages may not exactly match
a reading taken a few seconds later?

#### Milestone 6 — Parse `/proc/PID/stat` and integrate

`ps` reads `stat`, and so does `system-info`: State, PPID, Threads and Start time in its
report come from `stat` through one function, `proc_stat_parse()`. You will re-implement it
from its contract and its tests, without looking at `src/proc_stat.c`, and then run the
whole program with your version.

1. Read the contract in [`src/proc_stat.h`](../../../src/proc_stat.h) and the case table at
   the top of [`tests/test_proc_stat.c`](../../../tests/test_proc_stat.c). The tests are the
   specification.
2. Create `evidence/local/proc_stat.c` with `#include "proc_stat.h"`, implement
   `proc_stat_parse()` and `proc_stat_status_text()`, and start by returning
   `PROC_STAT_MALFORMED` from every call.
3. Make the tests pass, one group at a time:

   ```sh
   make test-proc-stat PROCSTAT_IMPL=evidence/local/proc_stat.c
   ```

   1. Parse field 1, then find the command name between `" ("` and the **last** `)`.
   2. Read field 3 as one letter, then the remaining fields one at a time, each after
      exactly one space. Keep a field counter and store fields 4, 20 and 22.
   3. Detect overflow before it happens, as in Module 02.
   4. Reject anything that is not exactly the documented format, and leave `*out`
      unchanged on every failure.
4. Build and test the whole program with your parser, then use it:

   ```sh
   make clean test PROCSTAT_IMPL=evidence/local/proc_stat.c
   ./build/system-info --pid $$
   ```

5. Add `State:`, `Threads:` and `Start time:` to `pex` using your parser: compile
   `evidence/local/pex.c` together with `evidence/local/proc_stat.c` and add `-Isrc`.
6. Only now read [`src/proc_stat.c`](../../../src/proc_stat.c). Record two design differences
   from yours, and argue which is better and why.

The parser tests run each case in a separate process, so a crash is reported as a failure
of that case. Treat a crash as the most serious failure: a diagnostic tool must never crash
on what the kernel, or a hostile process name, gives it.

<details><summary>Hint 1 — the name</summary>

`strrchr(text, ')')` finds the last `)`. Everything between the first `(` and that point is
the name, even if it contains `)`.

</details>
<details><summary>Hint 2 — fields after the name</summary>

Do not use `strtok()`: it treats two spaces as one, and you must reject that. Walk a
pointer: expect one space, then a field, then check that the field ended at a space, the
final newline or the end of the text.

</details>
<details><summary>Hint 3 — numbers</summary>

Fields you do not store may be negative (for example the nice value) or larger than a
`long` (field 25 is often 18446744073709551615). Check their syntax, not their range.

</details>

### 4.3 Trace the reference design

Now read [`src/process_info.c`](../../../src/process_info.c),
[`src/runtime_info.c`](../../../src/runtime_info.c) and
[`src/proc_file.c`](../../../src/proc_file.c). Answer by tracing the code:

- **W1.** `report_process()` opens `/proc/PID` once as a directory and reads every file
  with `openat()` relative to it. What would go wrong, with a busy system that reuses PIDs,
  if each file were opened by its full path instead? Which error do reads return after the
  process exits? (Experiment 3.3 lets you check.)
- **W2.** Why does the program take State, PPID and Threads from `stat`, but the UIDs from
  `status`?
- **W3.** `proc_read_file()` reads until `read()` returns 0 instead of asking for the file
  size. Why? How does it detect a file larger than its buffer?
- **W4.** Which "unavailable" results keep exit status 0, and which change it to 1? Argue
  why a permission-denied `Executable` is not a failure of the tool, but an `ESRCH` is.
- **W5.** `Resident memory` is read with `meminfo_find_bytes()` from Module 02. Why does
  that parser work on `/proc/PID/status`? What does
  [proc_pid_status(5)](https://man7.org/linux/man-pages/man5/proc_pid_status.5.html) say
  about the accuracy of `VmRSS`?
- **W6.** Uptime and load averages are parsed as whole numbers of hundredths, not with
  `strtod()`. Name two problems this avoids.
- **W7.** How is `Start time` calculated? Why is `sysconf(_SC_CLK_TCK)` checked for
  failure, and how would a wrong tick rate show up in the output?
- **W8.** For the program's own process, `getppid()` would give the parent directly. Why
  does `report_process()` not use it?

### 4.4 Break it on purpose

Make each failure happen without changing the code:

```sh
sleep 300 & p=$!
strace -o /dev/null -e trace=readlinkat -e inject=readlinkat:error=ESRCH ./build/system-info --pid "$p"
echo "exit status: $?"
strace -o /dev/null -P /proc/uptime -e trace=openat -e inject=openat:error=EACCES ./build/system-info
echo "exit status: $?"
LC_ALL=C strace -e trace=openat,read,readlinkat,getdents64 ./build/system-info --pid "$p" > /dev/null
```

- **T1.** For each injected failure, which lines changed, which stayed correct, and what
  was the exit status? Is that what a diagnostic tool should do?
- **T2.** List every file and system call that `system-info --pid` used. Compare the list
  with your `ps` trace from Stage 2. Which does `ps` need that `system-info` does not?
- **T3.** You cannot reliably make a process exit *exactly* between two reads. Explain how
  fault injection replaces that race, and what it cannot prove.
- **T4.** `tests/test-process-runtime.sh` compares the program with `ps`. Both read the same
  procfs files. What does that comparison prove, and what would it fail to detect? Which
  checks in the script use a source that does not depend on procfs?

### 4.5 Independent coding challenge — `proc-ancestry` (essential)

This challenge is part of the essential path. It is your evidence for the rubric's
**Independent challenge** category (10 points), so it comes with requirements and pass
criteria but no step-by-step guidance.

Write `evidence/local/proc-ancestry.c`, a program that prints a process and all its
ancestors, using **your** parser from Milestone 6.

1. `proc-ancestry [PID]` starts at `PID`, or at its own process if no PID is given.
2. Accept a PID only as decimal digits from 1 to `INT_MAX`. Otherwise print a usage message
   on standard error and exit with status 2. Two or more arguments are also a usage error.
3. For each process, print one line: `PID PPID STATE NAME`, with the name last because it
   may contain spaces. Print control characters and backslashes in the name as three-digit
   octal escapes.
4. Continue with the parent until you reach a process whose PPID is 0. Then exit with
   status 0.
5. If a process in the chain cannot be read or parsed, print what you have, report the PID
   and the reason on standard error, and exit with status 1.
6. Never loop forever: stop with status 1 if a PID appears twice or the chain exceeds 1024
   processes.
7. Compile cleanly with the project flags:

   ```sh
   cc -D_POSIX_C_SOURCE=200809L -std=c11 -Wall -Wextra -Wpedantic -Werror -g -O0 \
      -Isrc evidence/local/proc-ancestry.c evidence/local/proc_stat.c -o build/proc-ancestry
   ```

**Pass criteria:**

| Input | Expected result |
| --- | --- |
| no argument | the program itself, then your shell, ..., ending with PPID 0; exit 0 |
| `$$` | starts with your shell; same chain as `pstree -s -p $$`; exit 0 |
| `1` | one line, PPID 0; exit 0 |
| a process started as `"$dir/x) S (y" 300 &` | name printed as `x) S (y`; its parent is your shell; exit 0 |
| a zombie (Experiment 3.3) | first line has state `Z`; exit 0 |
| the PID of a process that has exited | error on standard error; exit 1 |
| `0`, `-1`, `abc`, an empty argument, `2147483648` | usage error; exit 2 |
| `1 2` (two arguments) | usage error; exit 2 |

Then explain: Where does the chain end in the Dev Container, and where on a host? Why can a
process appear to have a parent that you cannot see?

### Stretch — wall-clock start time

`/proc/PID/stat` field 22 is the start time in clock ticks **after boot**. `btime` in
`/proc/stat` is the boot time in seconds since 1970. Calculate a process's start time as a
date, and compare it with `ps -o lstart= -p PID`. Why can the result be off by up to a
second? What could make it wrong after the system clock is changed?

---

## Stage 5 — Debug

Use the [debugging log template](../../../evidence/templates/debugging-log.md) for each
scenario. Write each hypothesis before you test it, and open hints one at a time. Complete
explanations are in the instructor guide; ask for them only after your log shows your own
reasoning.

Evidence marked **captured** was recorded while this module was validated on a Windows
workstation (WSL 2, x86-64, Ubuntu 22.04 host distribution and the Ubuntu 24.04 project
container). Your values will differ.

For each scenario, your log must contain: the symptom; the evidence you were given; at
least two possible root causes; your investigation steps and what you observed; the root
cause you concluded; a corrective action; and how you verified it.

### Scenario A — "The process disappeared"

**Symptom.** "Our health-check script found the PID of `sleep` with `pgrep`, then failed to
read `/proc/PID`. Is procfs broken, or was the PID wrong?"

**Initial evidence (captured, host):**

```text
$ pgrep -n -x sleep
22186
$ ps -o pid,ppid,stat,etimes,comm -p 22186
    PID    PPID STAT ELAPSED COMMAND
  22186   22184 S          0 sleep
$ ls /proc/22186
ls: cannot access '/proc/22186': No such file or directory
$ ./build/system-info --pid 22186
Process ID: 22186
Process: unavailable (no such process: /proc/22186 does not exist)
$ echo $?
1
```

**Investigate:**

1. Was 22186 a valid PID when `pgrep` printed it? What evidence shows that?
2. What could have happened between the two commands?
3. Reproduce the symptom deliberately with a short-lived process of your own.
4. What must a C program do if a process exits between reading `stat` and `status`? Find
   where `system-info` handles it.
5. Why should the script not simply retry with the same PID later?

**Answer before the hints:** Is the PID "invalid"? What should the health check report?

<details><summary>Hint 1 — direction</summary>

Look at the ELAPSED column, and at what the program was asked to do.

</details>
<details><summary>Hint 2 — interface</summary>

Run `sh -c 'sleep 2' &`, then use `pgrep` and `ls /proc/PID` on the `sleep` before and
after 2 seconds.

</details>
<details><summary>Hint 3 — technical clue</summary>

Think about PID reuse, and about what the directory descriptor in `report_process()`
protects against.

</details>

### Scenario B — "Permission denied for some processes"

**Symptom.** "My tool reads my own processes completely, but for some other processes the
executable and the open files are missing. The status file of the same process reads fine.
Is procfs inconsistent?"

**Initial evidence (captured, inside the project container; process 7 was started as root
with `docker exec -u root`):**

```text
$ id -u
1001
$ ls -l /proc/7/exe
ls: cannot read symbolic link '/proc/7/exe': Permission denied
lrwxrwxrwx 1 root root 0 Dec 30 04:01 /proc/7/exe
$ grep -E '^(Name|Uid)' /proc/7/status
Name:    sleep
Uid:    0    0    0    0
$ ls /proc/7/fd
ls: cannot open directory '/proc/7/fd': Permission denied
$ tr '\0' ' ' < /proc/7/cmdline; echo
sleep 100
```

**Investigate:**

1. Compare the UIDs of your shell and of the process.
2. Find the permission rule for `exe` and `fd/` in their manual pages. What is a "ptrace
   access mode" check? ([ptrace(2)](https://man7.org/linux/man-pages/man2/ptrace.2.html),
   section "Ptrace access mode checking")
3. Reproduce safely: on a Linux host, PID 1 normally belongs to root, so try
   `readlink /proc/1/exe`. In the Dev Container every process is yours. Either use a host
   terminal, or start a root process inside a container of your own with `docker exec -u root`
   (Experiment 3.6). Never use `sudo` to "fix" an inspection tool.
4. Find the `hidepid` mount option in [proc(5)](https://man7.org/linux/man-pages/man5/proc.5.html).
   How would the evidence look on a system mounted with it?
5. Decide what your tool should print and which exit status it should return.

**Answer before the hints:** Is this a bug, a misconfiguration or a deliberate protection?

<details><summary>Hint 1 — direction</summary>

Not every file in `/proc/PID` has the same access rule.

</details>
<details><summary>Hint 2 — interface</summary>

Read the second paragraph of [proc_pid_exe(5)](https://man7.org/linux/man-pages/man5/proc_pid_exe.5.html).

</details>
<details><summary>Hint 3 — technical clue</summary>

Being able to see which file a process executes, or which files it has open, could reveal
secrets. Would you want any user to inspect a root daemon that way?

</details>

### Scenario C — "Our tool reports nonsense for one process"

**Symptom.** "A colleague wrote our `proc_stat_parse()`. For most processes the report is
correct, but for one vendor process it shows state `a`, parent 0 and 0 threads, and claims
the process has run since boot. The process was started a second ago."

The colleague's parser:

```c
/* A colleague's parser: split the line on spaces and pick fields by position. */
#include "proc_stat.h"

#include <stdlib.h>
#include <string.h>

enum proc_stat_status proc_stat_parse(const char *text, struct proc_stat *out)
{
    char copy[2048];
    char *field[64];
    char *token;
    int count = 0;

    if (text == NULL || out == NULL) {
        return PROC_STAT_INVALID_ARGUMENT;
    }

    strncpy(copy, text, sizeof copy - 1);
    copy[sizeof copy - 1] = '\0';
    for (token = strtok(copy, " \n"); token != NULL && count < 64; token = strtok(NULL, " \n")) {
        field[count++] = token;
    }
    if (count < 22) {
        return PROC_STAT_TOO_FEW_FIELDS;
    }

    out->pid = strtol(field[0], NULL, 10);
    strncpy(out->comm, field[1] + 1, sizeof out->comm - 1);   /* skip '(' */
    out->comm[sizeof out->comm - 1] = '\0';
    out->comm[strcspn(out->comm, ")")] = '\0';                /* drop ')' */
    out->state = field[2][0];
    out->ppid = strtol(field[3], NULL, 10);
    out->num_threads = strtol(field[19], NULL, 10);
    out->start_time = strtoull(field[21], NULL, 10);
    return PROC_STAT_OK;
}

const char *proc_stat_status_text(enum proc_stat_status status)
{
    return status == PROC_STAT_OK ? "ok" : "parse error";
}
```

**Initial evidence (captured, host, program built with the colleague's parser):**

```text
$ ./build/system-info --pid 14268
Process ID: 14268
Name: my
State: a (not known to this program)
Parent process ID: 0
Threads: 0
Start time: 0.00 seconds after boot
Elapsed time: 1891.06 seconds
...
Command line: /tmp/m3exp/bin/my\040app 60
$ echo $?
0
$ ps -o pid,ppid,stat,nlwp,etimes,comm -p 14268
    PID    PPID STAT NLWP ELAPSED COMMAND
  14268   14234 S       1       1 my app
```

**Investigate:**

1. Save the parser as `evidence/local/proc_stat_colleague.c`, build with
   `make clean all PROCSTAT_IMPL=evidence/local/proc_stat_colleague.c`, and reproduce the
   symptom with a process whose name contains a space: create a symbolic link named
   `my app` to `sleep` in a scratch directory and start the process through that link.
2. Read the process's `stat` line and number its fields by hand. Which field did the
   colleague's code take as the state, the PPID, the thread count and the start time?
3. Run `make test-proc-stat PROCSTAT_IMPL=evidence/local/proc_stat_colleague.c`. Which test
   cases describe this bug? Which failures are other bugs in the same code?
4. Why did the program exit with status 0? What does that tell you about silent errors?
5. Fix it, then verify with the tests and with a process named `x) S (y`. Rebuild with
   `make clean all` afterwards, so that the colleague's parser does not stay in `build/`.

**Answer before the hints:** Why are the wrong values wrong *by exactly one field*?

<details><summary>Hint 1 — direction</summary>

Count the spaces in the process name.

</details>
<details><summary>Hint 2 — interface</summary>

`cat /proc/PID/stat` and the field numbers in proc_pid_stat(5).

</details>
<details><summary>Hint 3 — technical clue</summary>

`strtol()` returns 0 when there is no number, and the code never checks. `"S"` is field 4
for this process.

</details>

### Scenario D — "Load average 3 means the CPU is overloaded"

**Symptom.** "The load average on our 16-CPU build server rose to 3. I think the CPUs are
saturated, so I want to buy a bigger server."

**Initial evidence (captured, host, 16 logical CPUs):**

```text
$ cat /proc/loadavg              (before)
0.56 0.21 0.07 3/503 8913
$ cat /proc/loadavg              (65 seconds later)
3.08 1.00 0.35 5/493 9222
system-wide CPU over 5 seconds: busy=523 idle=7482 ticks (6 % busy)
$ ps -o pid,stat,psr,%cpu,comm -p 8914,8915,8916,8917
    PID STAT PSR %CPU COMMAND
   8914 R      0 24.9 sh
   8915 R      0 24.9 sh
   8916 R      0 24.9 sh
   8917 R      0 24.9 sh
```

**Investigate:**

1. Using the definitions from Stage 2, explain what a load of 3.08 counts.
2. Calculate CPU utilisation from the evidence. How can both numbers be true at once?
3. What does the PSR column (the CPU the task last ran on) suggest?
4. Reproduce it with **your own** processes, then stop them. The commands pin all four
   loops to the first CPU your shell is allowed to use, which is CPU 0 on most systems but
   not inside a container or cgroup that excludes it. They read the shell's own status
   file: `$$` expands to the shell's PID, whereas `/proc/self` would refer to `sed`, the
   process that reads the file. The commands record the PID of each loop in `pids`, and
   inspect and stop only those four processes, so other background jobs are not affected:

   ```sh
   cpu=$(sed -n 's/^Cpus_allowed_list:[[:space:]]*\([0-9][0-9]*\).*/\1/p' "/proc/$$/status")
   echo "pinning to CPU $cpu"
   pids=""
   for i in 1 2 3 4; do
       taskset -c "$cpu" sh -c 'while :; do :; done' &
       pids="$pids $!"
   done
   sleep 60; cat /proc/loadavg; nproc
   pid_list=$(printf '%s\n' $pids | paste -sd, -)
   ps -o pid,stat,psr,%cpu,comm -p "$pid_list"
   kill $pids
   ```

   Measure the utilisation with the two-sample method from Module 02 while they run. If
   `nproc` prints 1, there are no idle CPUs to compare against: record that, and explain
   what the evidence above would look like on your system.
5. Name another situation where the load average is high but the CPUs are idle. (Think
   about which other state Linux counts.)

**Answer before the hints:** Is the server overloaded? What would you measure before buying
hardware?

<details><summary>Hint 1 — direction</summary>

Read what the load average counts, then divide by something.

</details>
<details><summary>Hint 2 — interface</summary>

`nproc`, `grep '^cpu' /proc/stat` and the Module 02 utilisation calculation, per CPU.

</details>
<details><summary>Hint 3 — technical clue</summary>

In the evidence, four runnable tasks share CPU 0; the other 15 CPUs have nothing to run.

</details>

---

## Stage 6 — Explain

Without reading this guide, explain to another engineer, in your own words and with your
own evidence:

1. What is a Linux process, and how does it differ from a program and a thread?
2. How are the PID and the PPID used, and why is a PID not a permanent identity?
3. How does Linux expose process information to user space?
4. What is procfs, and why does a file of size 0 contain text?
5. How does `ps` obtain its information? Show your trace.
6. How does your C program retrieve the same information? Which parts are system calls,
   which are C library functions, and which are procfs files?
7. What are the limits of process inspection: snapshots, permissions, namespaces, and
   names that processes choose themselves?
8. How would you investigate a misbehaving process on an unfamiliar embedded device?

**Required diagram.** Draw, by hand or in Mermaid, the path

> a running process → kernel-maintained process state → procfs → a user-space utility →
> displayed information

and annotate it with one real value from your system at every step, such as the state
letter of a `sleep` process, and the file and system call that carried it.

**Demonstration (3–5 minutes).** Present it live to a peer or instructor, or record it if
you work alone:

1. *(30 s)* State the question: "What is this process, and how do I know?"
2. *(60 s)* Start a controlled process: `sleep 600 &`. Find it with `pgrep`, then show it
   with `ps -o pid,ppid,stat,comm` and `pstree -p -s`. Explain PID and PPID.
3. *(60 s)* Open its `/proc/PID` directory. Show `status`, the `stat` line, `cmdline` with
   `tr`, and the `exe` link. Point out field 2 and explain why it needs careful parsing.
4. *(60 s)* Run `./build/system-info --pid PID` built with **your** parser. Map three
   output lines to the procfs file and field they came from.
5. *(30–60 s)* Stop the process with `kill -STOP`, show the state change in both tools,
   resume it, then end it. Conclude with one limitation of what you just showed.

The listener then asks two follow-up questions; your instructor can supply them. Address at
least two of these misconceptions explicitly: a program is not a process; a PID is not a
permanent identity; `/proc` is not a disk directory; state is not CPU utilisation; load is
not a CPU percentage; a snapshot may already be out of date.

**Evidence:** your diagram, your notes or recording, and the follow-up questions with your
answers.

---

## Stage 7 — Reflect

Copy the [reflection template](../../../evidence/templates/reflection.md) to
`evidence/local/reflection-03.md` and answer it. Also answer, with references to your
evidence:

- What did you initially misunderstand? Compare your opening-challenge notes with what you
  know now.
- What did you discover through experimentation that reading alone would not have shown?
- Which Linux interfaces can you now use without help?
- What did you implement, and which test failure taught you most?
- Which debugging problem was the most challenging, and why?
- Can you explain how `ps` gets a process's state without reading documentation? Try it
  aloud now.
- What remains uncertain? What did you **not** test (another procps version, a native host,
  the board)?
- How would you investigate an unfamiliar embedded Linux device? Write the first ten
  commands you would run, in order, and what each would tell you.

**Competency self-assessment.** For each area, choose a level and cite the evidence that
justifies it. Your instructor will check the evidence, not the level you chose.

| Area | 1 Needs guidance | 2 Can follow instructions | 3 Can investigate and implement independently | 4 Can explain, debug and teach |
| --- | --- | --- | --- | --- |
| Conceptual understanding (program, process, thread, state) | | | | |
| Command-line investigation (`ps`, `pgrep`, `pstree`, `top`) | | | | |
| procfs exploration | | | | |
| Experiment design (prediction, control, verification) | | | | |
| C implementation | | | | |
| Debugging | | | | |
| Technical explanation | | | | |

Level 3 requires evidence that you did the work without step-by-step help, such as your
`proc-ancestry` program. Level 4 requires evidence that you explained or debugged something
for someone else, such as your demonstration and follow-up answers.

---

## Knowledge check

Answer on your own, and justify each answer with evidence or a documentation source.

1. You run `sleep 300 &` twice. Which statement is true?
   - a) There is one process with two threads.
   - b) There are two processes running the same program, with different PIDs.
   - c) The second command fails because `sleep` is already running.
   - d) Both processes share one PID because they run the same executable.
2. A process has `Threads: 4` in `status`. How many directories does `/proc/PID/task/`
   contain, and what does `getpid()` return in each thread?
3. In a shell, `echo $$` prints 500 and `grep ^Pid: /proc/self/status` prints 512. Explain.
4. Which PPID would you expect for PID 1 in a container, and why is it not an error?
5. `ps` shows a process in state `Z`. Can `kill -9` remove it? What would?
6. A process is in state `R` in one snapshot and `S` in the next, one second later. What
   can you conclude about its CPU usage?
7. Why is `/proc/PID/stat` difficult to parse correctly? Give an example name that breaks a
   parser that splits on spaces, and the field that it corrupts.
8. Why must `/proc/PID/cmdline` be read with `read()` and a byte count rather than as a C
   string?
9. Your program can read `/proc/1/status` but `readlink("/proc/1/exe")` fails with
   `EACCES`. Explain the rule, and what the program should report.
10. `ps aux` shows `%CPU 50.0` for a process that is now asleep. How is that possible?
11. A board with 1 CPU has load average 1.0; a server with 32 CPUs has load average 8.0.
    Which is busier? Which other information do you need?
12. `/proc/uptime` shows `1000.00 15000.00`. Is that impossible? Explain.
13. **Evidence interpretation.** A colleague sends this from an embedded device and says,
    "Something is wrong with process 812":

    ```text
    $ cat /proc/loadavg
    4.12 4.05 3.98 1/143 2290
    $ nproc
    2
    $ grep -E '^(procs_running|procs_blocked)' /proc/stat
    procs_running 1
    procs_blocked 4
    $ ps -o pid,ppid,stat,%cpu,comm -p 812
      PID  PPID STAT %CPU COMMAND
      812     1 D     0.3 logger
    ```

    (Constructed example.) What does the evidence show about CPU usage, the load average
    and process 812? State two hypotheses and the next three commands you would run to
    test them. What can you **not** conclude from this snapshot?

---

## Assessment and completion

### Mapping to the project rubric

Module 03 uses the existing [100-point Project 01 rubric](../../assessments/rubric.md)
without changing its categories, weights or pass thresholds.

| Rubric category | Weight | Module 03 evidence |
| --- | ---: | --- |
| Conceptual understanding | 15 | Opening challenge, Stage 1 diagrams and predictions; knowledge check |
| System exploration | 15 | Stage 2 investigations, interface notes with cross-checks, `strace` evidence |
| Experiments and evidence | 15 | Experiments 3.1–3.5: predictions, observations, analysis, independent verification |
| C implementation | 20 | Milestones 1–6; your parser passing `make test-proc-stat` and `make clean test`; W1–W8 and T1–T4; design comparison |
| Debugging | 15 | Debugging logs for two scenarios, including Scenario C, each reproduced in your environment |
| Technical explanation | 10 | Stage 6 explanations, diagram and demonstration |
| Independent challenge | 10 | `proc-ancestry`: pass criteria, comparison with `pstree`, explanation |

### Practical assessment

1. **Investigation record:** Experiments 3.1–3.5 completed in one environment.
2. **Build demonstration:** `pex` passing the milestone checks; your parser passing the
   tests; `system-info` built with your parser inspecting a process with an unusual name;
   one injected failure explained; your design comparison.
3. **Debugging:** Scenario C and one other scenario, each reproduced and verified.
4. **Independent challenge:** `proc-ancestry` with its pass-criteria results.
5. **Explanation:** the Stage 6 diagram and demonstration.

A program that compiles and prints values earns little on its own. Each submission must
explain where every value came from, what it means, and when it could be wrong.

### Completion gate

You have completed Module 03 only when you have demonstrated each of the following with
evidence in `evidence/local/`:

- [ ] explained program compared with process (and thread);
- [ ] explained PID and PPID, including PID reuse and PPID 0;
- [ ] investigated a process hierarchy (Experiment 3.2);
- [ ] identified sleeping, stopped and zombie states (Experiment 3.3);
- [ ] explored `status`, `stat`, `cmdline`, `exe` and `fd` (Experiment 3.4);
- [ ] explained system uptime and load average, and why load is not utilisation (Experiment 3.5);
- [ ] recorded predictions before experiments;
- [ ] implemented the process explorer (Milestones 1–6);
- [ ] solved the `proc-ancestry` independent challenge, meeting every pass criterion;
- [ ] handled at least one realistic failure case: exited process, permission denied or
      malformed data;
- [ ] validated program output against independent Linux interfaces;
- [ ] explained the mechanism with your diagram;
- [ ] completed the knowledge check;
- [ ] completed the reflection and competency self-assessment.

**Reading the module, watching demonstrations, or copying code does not constitute
completion.** Competence must be demonstrated through working experiments, implementation,
debugging and explanation.

| Level | Required? | What it requires | What you may claim |
| --- | --- | --- | --- |
| **Essential** | Yes | The checklist above, including `proc-ancestry`, in **one** Linux environment | "Module 03 complete", with the environment named |
| **Containers** | No | Experiment 3.6 | "Investigated PID namespaces in containers" |
| **Per-process CPU** | No | Experiment 3.7 | "Measured per-process CPU usage from /proc/PID/stat" |
| **Hardware** | No | Experiment 3.8 with your own board evidence | "Observed on BeagleBone Black Rev *X* running *image*", for the commands you ran |

To pass, you need at least 70/100 overall, 14/20 for C implementation and 10/15 for
debugging, as defined in the rubric. In addition, every value must come from a system you
used, every mechanism claim must be backed by a trace, a test or a documentation quote, and
no hardware claim may be made without evidence from that hardware.

---

## References

| Topic | Sources |
| --- | --- |
| procfs overview | [proc(5)](https://man7.org/linux/man-pages/man5/proc.5.html), [proc_pid(5)](https://man7.org/linux/man-pages/man5/proc_pid.5.html), kernel [The /proc Filesystem](https://docs.kernel.org/filesystems/proc.html) |
| Per-process files | [proc_pid_stat(5)](https://man7.org/linux/man-pages/man5/proc_pid_stat.5.html), [proc_pid_status(5)](https://man7.org/linux/man-pages/man5/proc_pid_status.5.html), [proc_pid_cmdline(5)](https://man7.org/linux/man-pages/man5/proc_pid_cmdline.5.html), [proc_pid_exe(5)](https://man7.org/linux/man-pages/man5/proc_pid_exe.5.html), [proc_pid_fd(5)](https://man7.org/linux/man-pages/man5/proc_pid_fd.5.html), [proc_pid_task(5)](https://man7.org/linux/man-pages/man5/proc_pid_task.5.html), [proc_pid_comm(5)](https://man7.org/linux/man-pages/man5/proc_pid_comm.5.html) |
| System-wide files | [proc_uptime(5)](https://man7.org/linux/man-pages/man5/proc_uptime.5.html), [proc_loadavg(5)](https://man7.org/linux/man-pages/man5/proc_loadavg.5.html), [proc_stat(5)](https://man7.org/linux/man-pages/man5/proc_stat.5.html) |
| System calls and library functions | [getpid(2)](https://man7.org/linux/man-pages/man2/getpid.2.html), [getuid(2)](https://man7.org/linux/man-pages/man2/getuid.2.html), [open(2)](https://man7.org/linux/man-pages/man2/open.2.html) (including `openat()`), [readlink(2)](https://man7.org/linux/man-pages/man2/readlink.2.html), [sysconf(3)](https://man7.org/linux/man-pages/man3/sysconf.3.html), [wait(2)](https://man7.org/linux/man-pages/man2/wait.2.html), [fork(2)](https://man7.org/linux/man-pages/man2/fork.2.html), [execve(2)](https://man7.org/linux/man-pages/man2/execve.2.html), POSIX [getpid()](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/functions/getpid.html) |
| Permissions and namespaces | [ptrace(2)](https://man7.org/linux/man-pages/man2/ptrace.2.html) (ptrace access mode checking), [credentials(7)](https://man7.org/linux/man-pages/man7/credentials.7.html), [pid_namespaces(7)](https://man7.org/linux/man-pages/man7/pid_namespaces.7.html) |
| Tools | [ps(1)](https://man7.org/linux/man-pages/man1/ps.1.html), POSIX [ps](https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/utilities/ps.html), [top(1)](https://man7.org/linux/man-pages/man1/top.1.html), [uptime(1)](https://man7.org/linux/man-pages/man1/uptime.1.html), [pgrep(1)](https://man7.org/linux/man-pages/man1/pgrep.1.html), [pstree(1)](https://man7.org/linux/man-pages/man1/pstree.1.html), [strace(1)](https://man7.org/linux/man-pages/man1/strace.1.html), [man(1)](https://man7.org/linux/man-pages/man1/man.1.html) |
| Textbook | Michael Kerrisk, [*The Linux Programming Interface*](https://man7.org/tlpi/) (No Starch Press, 2010): chapters 6 (Processes), 9 (Process Credentials), 12 (Retrieving System and Process Information), 26 (Monitoring Child Processes) and 29 (Threads: Introduction). The book predates some details used here, such as the `I` state (Linux 4.14) and glibc 2.25's removal of PID caching. |
| Hardware | [BeagleBone Black documentation](https://docs.beagleboard.org/boards/beaglebone/black/) |
