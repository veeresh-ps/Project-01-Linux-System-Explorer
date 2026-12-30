# Experiment 01 — Identify one Linux system

| | |
| --- | --- |
| **Status** | Essential. This experiment, done in one Linux environment, completes the experiment requirement of [Module 01](modules/01-system-identity/README.md). |
| **Platforms** | Container-compatible, Ubuntu-host compatible and BeagleBone-compatible. Board-specific additions are in Module 01, Experiment 03. |
| **Time** | 60–90 minutes |
| **Answers** | Not in this worksheet. Record your own reasoning first. |

## Engineering question

In one Linux environment, which values describe the running kernel, which describe the
installed distribution and which describe the runtime hostname? How does each tool
actually obtain its value?

## Objective

- Collect identity values and classify each by interface kind and identity layer.
- Prove with `strace` how each tool obtains its value.
- Cross-check each kernel value against an independent path.

## Prerequisites

- Module 01 Stages 1 and 2 read, and your Stage 1 predictions recorded.
- `make` builds `./build/system-info`.
- `strace` is available (`command -v strace`). It is installed in the Dev Container; on
  an Ubuntu host, install it with `sudo apt install strace`.
- You do not need root.

## Set up your evidence file

```sh
mkdir -p evidence/local
cp evidence/templates/experiment.md evidence/local/experiment-01-container.md
```

Use the suffix `-host`, `-wsl`, `-vm` or `-beaglebone` if you work elsewhere. Git
ignores `evidence/local/` because the output contains hostnames and other identifiers.

## Initial conditions

Record in the **Environment** section of your evidence file:

- where the shell runs (Dev Container, Ubuntu host, WSL 2, VM or board) and how you know;
- the date and time.

Do not change the hostname, kernel settings or process personality during this
experiment.

---

## Part A — Collect and classify

### Predict first

Before you run anything, answer in your evidence file:

- **A1.** Which sources below will mention a distribution name? Which will show a kernel
  release?
- **A2.** Will the `VERSION_ID` in `/etc/os-release` and the output of `uname -r` share a
  version number? Why, or why not?
- **A3.** Which sources do you expect to be unavailable here, and why?

### Procedure

Run each command on its own and copy the exact output, including any error message, into
your evidence file. An error message is evidence too.

```sh
uname -a
uname -s
uname -n
uname -r
uname -v
uname -m
hostname
hostnamectl
cat /etc/os-release
cat /proc/version
cat /proc/sys/kernel/ostype
cat /proc/sys/kernel/osrelease
cat /proc/sys/kernel/version
cat /proc/sys/kernel/hostname
make
./build/system-info
```

`hostnamectl` is optional: it needs systemd and is absent from the project container.
Record what happens.

### Observation table A

For **Kind**, use: utility, procfs file, regular file or your program. For **Layer**, use:
kernel build, runtime hostname, machine architecture, distribution, physical hardware, or
*mixed* (several layers in one output).

| Source | Kind | Value, or exact error | Layer |
| --- | --- | --- | --- |
| `uname -a` | | | |
| `uname -s` | | | |
| `uname -n` | | | |
| `uname -r` | | | |
| `uname -v` | | | |
| `uname -m` | | | |
| `hostname` | | | |
| `hostnamectl` | | | |
| `/etc/os-release` (`ID`, `VERSION_ID`) | | | |
| `/proc/version` | | | |
| `/proc/sys/kernel/ostype` | | | |
| `/proc/sys/kernel/osrelease` | | | |
| `/proc/sys/kernel/version` | | | |
| `/proc/sys/kernel/hostname` | | | |
| `./build/system-info` | | | |

---

## Part B — Trace how each tool gets its value

### Background

`strace` runs a program and prints each system call it makes to standard error.
`-e trace=uname,openat` limits the output to the `uname` call and to file opens. Setting
`LC_ALL=C` stops programs from loading locale files, which removes unrelated lines.
Ignore the `openat` lines for `/etc/ld.so.cache` and `libc.so.6`; they are the dynamic
loader starting the program. The final `+++ exited with 0 +++` line reports the exit
status. `./build/system-info` also reports CPU and memory information (added in
Module 02), so its trace includes `openat` lines for `/sys/devices/system/cpu` and
`/proc/meminfo`. They do not belong to the identity part; focus on the `uname` line.

### Predict first

For each command, predict whether it will (1) make a `uname` system call, (2) open a file,
and which one, or (3) do neither.

| Command | Prediction | Relevant trace lines | Matched the prediction? |
| --- | --- | --- | --- |
| `uname -r` | | | |
| `uname -o` | | | |
| `hostname` | | | |
| `./build/system-info` | | | |
| `cat /proc/sys/kernel/osrelease` | | | |
| `cat /etc/os-release` | | | |

### Procedure

```sh
LC_ALL=C strace -e trace=uname,openat uname -r
LC_ALL=C strace -e trace=uname,openat uname -o
LC_ALL=C strace -e trace=uname,openat hostname
LC_ALL=C strace -e trace=uname,openat ./build/system-info
LC_ALL=C strace -e trace=uname,openat cat /proc/sys/kernel/osrelease
LC_ALL=C strace -e trace=uname,openat cat /etc/os-release > /dev/null
```

### Analysis questions

- **B1.** Which tools reached the kernel's identity data through the `uname` system call?
  Did any tool use a different mechanism from the one you predicted?
- **B2.** `uname -o` printed some text. Given its trace, where did that text come from?
  What does this tell you about treating every field of `uname -a` as kernel data?
- **B3.** `hostname` did not open `/etc/hostname`. What does it read instead? What would
  you expect to see if `/etc/hostname` and the running hostname differ?
- **B4.** Both `cat` commands used `openat`. What is the difference between the two files
  they opened? Use your Stage 2 `stat -f` result.

---

## Part C — Cross-check with independent sources

### Why cross-check?

Two tools that use the same system call are not independent witnesses: if that call
returns something unusual, both show it. A procfs file is a separate path to the kernel's
data. Cross-checking trains you to ask how independent your confirmation really is.

### Predict first

| Comparison | Predicted: same or different? | Actual | Same mechanism or independent path? | Explanation |
| --- | --- | --- | --- | --- |
| `./build/system-info` vs `uname -s -n -r -v -m` | | | | |
| `uname -r` vs `/proc/sys/kernel/osrelease` | | | | |
| `uname -s` vs `/proc/sys/kernel/ostype` | | | | |
| `uname -v` vs `/proc/sys/kernel/version` | | | | |
| `uname -n` vs `/proc/sys/kernel/hostname` | | | | |
| `hostname` vs `uname -n` | | | | |
| `/proc/version` vs `ostype` + `osrelease` + `version` | | | | |
| `VERSION_ID` vs `uname -r` | | | | |

### Procedure

Comparing long strings by eye is unreliable, so compare them in the shell:

```sh
compare() { if [ "$1" = "$2" ]; then echo "same:      $1"; else echo "DIFFERENT: '$1' vs '$2'"; fi; }
compare "$(uname -r)" "$(cat /proc/sys/kernel/osrelease)"
compare "$(uname -s)" "$(cat /proc/sys/kernel/ostype)"
compare "$(uname -v)" "$(cat /proc/sys/kernel/version)"
compare "$(uname -n)" "$(cat /proc/sys/kernel/hostname)"
compare "$(hostname)" "$(uname -n)"
make test
```

For `/proc/version`, check by reading whether it contains each of the three sysctl values,
and note what else it contains.

### Analysis questions

- **C1.** Which comparisons used two independent paths, and which used one shared
  mechanism? Which kind gives stronger evidence, and why?
- **C2.** What does `/proc/version` contain that `uname -a` does not? When would that be
  useful?
- **C3.** Explain the `VERSION_ID` vs `uname -r` row. Is a mismatch there a defect?
- **C4.** Which identity layer could you not establish at all in this environment? What
  would you need to establish it?
- **C5.** Did any value surprise you? State a hypothesis and how you would test it.

---

## Conclusion

Write one conclusion that your evidence supports about the environment you observed, and
one limit of that conclusion. Cite the table rows or trace lines you rely on.

## Expected reasoning

This section describes what a complete analysis contains, not what the answers are:

- every value is assigned to a layer, and *mixed* outputs (`uname -a`, `hostnamectl`,
  `/proc/version`) are broken down field by field;
- every claim about a mechanism (system call, file read or neither) is backed by a trace
  line rather than an assumption;
- agreement is weighed by independence: "two tools that share one system call agree" is
  distinguished from "two independent paths agree";
- every mismatch or unavailable interface is either explained or listed as an open
  question with a proposed test;
- conclusions are limited to the observed environment, and nothing is claimed about
  physical hardware without hardware evidence.

## Troubleshooting

| Symptom | Likely cause | What to do |
| --- | --- | --- |
| `hostnamectl: command not found` | systemd is not installed. This is normal in the Dev Container and in many embedded images | Record it as unavailable and continue |
| `hostnamectl` reports that systemd is not running, or that it failed to connect to the bus | `hostnamectl` is installed, but systemd or D-Bus is not running | Record the message and name the missing component |
| `strace: command not found` | strace is not installed on this host | Use the Dev Container or `sudo apt install strace`; otherwise mark Part B **not tested** |
| `strace` reports `Operation not permitted` | Tracing is restricted by a container security profile or kernel hardening | Record the exact message, try the Dev Container, or mark Part B **not tested** |
| `./build/system-info: No such file or directory` | The program has not been built | Run `make` |
| A `/proc/sys/kernel/...` file is missing | procfs is not mounted or is restricted by a sandbox | Record the error and your environment |
| Many `openat` lines for locale files | `LC_ALL=C` was not set for `strace` | Put `LC_ALL=C` in front of the command, as shown |

## Evidence to keep

- Your predictions for Parts A, B and C, written before you ran the commands.
- Raw output for Part A, trace lines for Part B and comparison results for Part C.
- The completed tables, your answers, the conclusion and the environment details.

Redact hostnames, domain names, machine IDs and boot IDs before you share evidence outside
your course.

## Completion criteria

- [ ] Predictions were recorded before each part.
- [ ] All essential sources were run; the result of the optional `hostnamectl` was
      recorded, whether it worked or not.
- [ ] Every value is classified by kind and layer.
- [ ] Each Part B mechanism is supported by a trace line, or Part B is marked **not
      tested** with a reason.
- [ ] Every Part C comparison is completed and explained, including whether it used an
      independent path.
- [ ] One supported conclusion and one limitation are written down.

## Progressive hints

Open these one at a time, and only after you have recorded what you tried.

<details><summary>Hint 1 — classifying</summary>

For each value, ask: would it change if I swapped the root filesystem image? If I booted a
different kernel? If I changed the hostname?

</details>
<details><summary>Hint 2 — reading traces</summary>

The relevant line is the `uname(...)` line, or the last `openat` before the output appears.
Compare what the kernel returned in that line with what the tool printed.

</details>
<details><summary>Hint 3 — uname -o</summary>

If no system call in the trace returned the text that was printed, where else could that
text come from?

</details>
<details><summary>Hint 4 — independence</summary>

Trace both sides of a comparison on Module 01 Diagram 2. If the two paths join before they
reach the data, the comparison is not independent.

</details>
