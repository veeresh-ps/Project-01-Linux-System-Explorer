# Module 03 Worksheet — Process Investigation Workbook

| | |
| --- | --- |
| **Status** | Essential. Experiments 3.1–3.5, done in one Linux environment, complete the experiment requirement of [Module 03](modules/03-processes-runtime/README.md). |
| **Platforms** | Container-compatible, Ubuntu-host compatible and BeagleBone-compatible. Platform differences are noted in each experiment. Board-specific additions are in Module 03, Experiment 3.8. |
| **Time** | About 30 minutes for each experiment |
| **Answers** | Not in this worksheet. Record your own reasoning first. |

Before you start, read Module 03 Stages 1 and 2, record your Stage 1 predictions, build the
project (`make`), and create your evidence file:

```sh
mkdir -p evidence/local
cp evidence/templates/experiment.md evidence/local/experiment-03-container.md
```

Use `-host`, `-wsl`, `-vm` or `-beaglebone` instead of `-container` if you work elsewhere.
Record in the **Environment** section where the shell runs, the date, your shell
(`ps -o comm= -p $$`), and the versions of the tools: `ps --version` and `uname -r`.

**Safety rules for every experiment:**

- Start every process you inspect yourself, and note its PID.
- Signal (`kill`) only PIDs that you recorded yourself. Never stop or kill other processes.
- Clean up at the end of each experiment. `jobs -l` lists the background jobs of your
  shell.

Each experiment follows the same structure: engineering question, prediction and reason,
test environment, commands, what to look for, your actual observations, your technical
explanation, independent verification, and a reflection question.

---

## Experiment 3.1 — Identify your own process

**Engineering question:** Which process is "me" when I type a command, and why do `$$`,
`ps`, `/proc/self` and `getpid()` give different answers?

**Test environment:** any Linux shell. No privileges needed.

### Prediction and reason

- **P1.** Will `echo $$` and `grep ^Pid: /proc/self/status` print the same number? Why?
- **P2.** Will `readlink /proc/self` print the same number twice in a row?
- **P3.** Inside `sh -c '...'`, will `$$` be your shell's PID?
- **P4.** For a C program that you run from the shell, what will `getppid()` return?

### Commands

```sh
echo "\$\$=$$ PPID=$PPID"
ps -o pid,ppid,stat,comm -p $$
ps -o pid,ppid,stat,comm
grep -E '^(Name|Pid|PPid)' /proc/self/status
readlink /proc/self
readlink /proc/self
sh -c 'echo "child shell: \$\$=$$, parent=$PPID"; grep -E "^(Name|Pid|PPid)" /proc/self/status'
```

Create `evidence/local/whoami-pid.c`:

```c
#include <stdio.h>
#include <unistd.h>

int main(void)
{
    printf("getpid()=%ld getppid()=%ld\n", (long)getpid(), (long)getppid());
    return 0;
}
```

```sh
cc -std=c11 -Wall -Wextra -Werror evidence/local/whoami-pid.c -o build/whoami-pid
./build/whoami-pid
./build/whoami-pid
echo "this shell: $$"
./build/system-info --pid $$
```

### What to look for

Which PID belongs to which process in each line; which values stay the same between runs
and which change; which process is the parent of each command.

### Actual observations

| Source | PID it reported | Which process is that? | Parent |
| --- | --- | --- | --- |
| `echo $$` | | | |
| `ps -o ... -p $$` | | | |
| `grep ... /proc/self/status` | | | |
| `readlink /proc/self` (twice) | | | |
| `sh -c` line | | | |
| `whoami-pid` (twice) | | | |
| `system-info --pid $$` | | | |

### Technical explanation

Explain, in your own words: what `/proc/self` resolves to and why; why `$$` is a property
of the shell rather than of the command; and which of these sources are system calls,
which are shell variables, and which are procfs files.

### Independent verification

Prove one claim with a different mechanism. For example, run
`strace -e trace=getpid,getppid ./build/whoami-pid` and compare the return values in the
trace with the program's output, or compare `ps -o ppid= -p <pid>` with `PPid:`.

### Reflection question

Which of your predictions was wrong, and what did you misunderstand?

---

## Experiment 3.2 — Observe a process hierarchy

**Engineering question:** Who started whom, and what happens to a child when its parent
exits first?

**Test environment:** any Linux shell. The process that adopts orphans differs between a
host, a desktop session and a container: record what *you* observe.

### Prediction and reason

- **P1.** Draw the tree that `sh -c 'sleep 600 & sleep 600 & wait' &` will create.
- **P2.** What will the PPID of each `sleep` be?
- **P3.** If the `sh` parent exits, will the two `sleep` processes exit too? If not, who
  will be their parent?
- **P4.** Where does the chain of parents of your shell end?

### Commands

```sh
sh -c 'sleep 600 & sleep 600 & wait' &
parent=$!
sleep 0.5
echo "parent: $parent"
pstree -p "$parent"
ps -o pid,ppid,stat,comm --ppid "$parent"
children=$(pgrep -P "$parent" | tr '\n' ' ')
echo "children: $children"
pstree -p -s "$parent"
ps -o pid,ppid,comm -p 1
```

Now make the children orphans, and observe who adopts them:

```sh
kill "$parent"
sleep 0.5
ps -o pid,ppid,stat,comm -p "$(echo $children | tr ' ' ',')"
for c in $children; do ps -o pid,ppid,comm -p "$(ps -o ppid= -p "$c" | tr -d ' ')"; done
kill $children
```

### What to look for

The PPID of each process before and after the parent exits; which process adopted the
orphans; where the chain of `pstree -s` ends; whether PID 1 has a PPID.

### Actual observations

| Process | PID | PPID before | PPID after the parent exited | Adopting process (name) |
| --- | --- | --- | --- | --- |
| `sh` parent | | | (exited) | |
| first `sleep` | | | | |
| second `sleep` | | | | |
| your shell | | | | |
| PID 1 | 1 | | | |

### Technical explanation

Explain how the hierarchy was created (which process forked which), why the children
survived their parent, and why their new parent is the process you observed. If PID 1 had
PPID 0, explain why.

### Independent verification

Read `PPid:` directly from `/proc/<pid>/status` for one orphan, and compare it with
`ps`. Optionally, check with your `proc-ancestry` program after Stage 4.

### Reflection question

In a Dev Container started by VS Code, or in a `docker exec` shell, the chain of parents may
end at a process with PPID 0 that is not PID 1. What would that tell you about where its
parent lives? (Experiment 3.6 investigates this.)

---

## Experiment 3.3 — Observe process states

**Engineering question:** Can you make a process sleep, stop, run and become a zombie, and
is any of those states the same as using CPU time?

**Test environment:** any Linux shell. You only signal processes you started.

### Prediction and reason

- **P1.** Which state will `sleep 600` be in? How much CPU time will it use?
- **P2.** After `kill -STOP`, which state? After `kill -CONT`?
- **P3.** For a busy loop, will you *always* see `R` if you sample it five times? Why
  might you not?
- **P4.** What will `/proc/PID/cmdline` and `/proc/PID/exe` of a zombie contain? Will
  `kill -9` remove a zombie?

### Commands

**Part A — sleeping, stopped, resumed:**

```sh
sleep 600 & s=$!
grep State /proc/$s/status; ps -o pid,stat,%cpu,time,comm -p $s
kill -STOP $s
grep State /proc/$s/status; ps -o pid,stat,comm -p $s
kill -CONT $s
grep State /proc/$s/status
```

**Part B — running:**

```sh
sh -c 'while :; do :; done' & b=$!
for i in 1 2 3 4 5; do cut -d' ' -f3 /proc/$b/stat; sleep 0.2; done
ps -o pid,stat,%cpu,time,comm -p $b
grep State /proc/self/status
kill $b
```

**Part C — zombie.** The subshell starts a short `sleep`, then *replaces itself* with
`sleep 600`, a program that never calls `wait()`. The short `sleep` finishes but nobody
collects its exit status:

```sh
(sleep 1 & exec sleep 600) & holder=$!
sleep 2
ps -o pid,ppid,stat,comm --ppid $holder
z=$(pgrep -P $holder)
echo "zombie: $z"
grep -E '^(State|Threads|VmRSS)' /proc/$z/status
wc -c < /proc/$z/cmdline
readlink /proc/$z/exe; echo "readlink exit status: $?"
./build/system-info --pid $z
kill -9 $z; sleep 0.2; ps -o pid,stat,comm -p $z
kill $holder; sleep 0.5; ps -o pid,stat,comm -p $z
kill $s
```

### What to look for

The state letter and description in each step; `%CPU` and `TIME` for each state; what the
zombie still has (PID, PPID, state) and what it no longer has (command line, executable,
memory); what removed the zombie.

### Actual observations

| Step | `State:` in `status` | `STAT` in `ps` | `%CPU` / `TIME` | Notes |
| --- | --- | --- | --- | --- |
| `sleep` running normally | | | | |
| after `kill -STOP` | | | | |
| after `kill -CONT` | | | | |
| busy loop (five samples) | | | | |
| `grep ... /proc/self/status` | | | | |
| zombie | | | | |
| zombie after `kill -9` | | | | |
| zombie after its parent exited | | | | |

### Technical explanation

Explain each state in terms of what the task was doing, and why state is not CPU usage. Why
does `grep` always see itself as `R`? What is a zombie for, why did `kill -9` have no
effect, and what finally removed it?

### Independent verification

Read field 3 of `/proc/PID/stat` and compare it with `State:` in `status` for at least
two states. For the zombie, compare `system-info --pid` with `ps` line by line.

### Reflection question

A colleague reports "hundreds of zombies" on a device. Using what you observed, which
process would you investigate, and why is killing the zombies pointless?

---

## Experiment 3.4 — Inspect a process through procfs

**Engineering question:** Do `status`, `stat`, `cmdline`, `exe`, `fd` and `task` tell one
consistent story about a process, and when do they not?

**Test environment:** any Linux shell with `python3` (in the Dev Container). On a board
without Python, use `sleep` and skip the thread rows.

### Prediction and reason

- **P1.** The target is started as `python3`. Will `Name:`, the first word of `cmdline`, and
  the `exe` link all say `python3`?
- **P2.** The program starts three extra threads. What will `Threads:` say, and how many
  entries will `/proc/PID/task/` have? Will each thread appear as a directory in `ls /proc`?
- **P3.** The program opens `/etc/os-release`. Which path will its file descriptor point
  to? (Remember Module 01.)
- **P4.** If you read `/proc/PID/stat` of a busy process twice, one second apart, which
  fields will change?

### Commands

```sh
python3 -c 'import threading, time
f = open("/etc/os-release")
for _ in range(3):
    threading.Thread(target=time.sleep, args=(600,), daemon=True).start()
time.sleep(600)' &
t=$!
sleep 0.5
grep -E '^(Name|State|Tgid|Pid|PPid|Uid|Threads|VmRSS)' /proc/$t/status
cat /proc/$t/stat; echo
tr '\0' '\n' < /proc/$t/cmdline
readlink /proc/$t/exe; readlink -f "$(command -v python3)"
ls -l /proc/$t/fd
ls /proc/$t/task
tid=$(ls /proc/$t/task | sed -n 2p)
grep -E '^(Name|Tgid|Pid)' /proc/$t/task/$tid/status
ls /proc | grep -x "$tid" || echo "$tid is not listed in /proc"
ls -d /proc/$tid
ps -L -o pid,lwp,nlwp,stat,comm -p $t
./build/system-info --pid $t
```

Consecutive reads of a changing process:

```sh
sh -c 'while :; do :; done' & b=$!
cut -d' ' -f3,14,15 /proc/$b/stat; sleep 1; cut -d' ' -f3,14,15 /proc/$b/stat
kill $b
kill $t
```

### What to look for

Agreements and disagreements between the files; the difference between the name, the
first argument and the executable path; how threads appear; what the file descriptors
point to; which fields changed between consecutive reads.

### Actual observations

| Item | `status` | `stat` | Other source | Agree? |
| --- | --- | --- | --- | --- |
| Name / command | `Name:` | field 2 | `cmdline` first word, `exe` | |
| State | `State:` | field 3 | `ps -o stat` | |
| Parent | `PPid:` | field 4 | `ps -o ppid` | |
| Threads | `Threads:` | field 20 | count in `task/`, `ps -o nlwp` | |
| Open file | — | — | `ls -l /proc/$t/fd` | |
| Thread `$tid` | its `Tgid:` and `Pid:` | — | listed in `ls /proc`? | |
| Fields 14 and 15 of the busy loop | — | read 1 and read 2 | — | |

### Technical explanation

Explain each disagreement you found: why the executable path differs from the name, why
the file descriptor points where it does, how a thread is related to its process in
`/proc`, and why two consecutive reads gave different values. What does `system-info` show
that you could not get from one file alone?

### Independent verification

Compare at least three `system-info --pid` lines with `ps` output, and explain why that
comparison checks the parsing but not the kernel's data.

### Reflection question

If you wanted a consistent snapshot of several fields, which file would you read, and why
can you still not get a perfectly consistent snapshot of a whole process from procfs?

---

## Experiment 3.5 — Investigate system runtime

**Engineering question:** What do uptime, idle time, load average and the `/proc/stat`
process counters actually measure?

**Test environment:** any Linux shell. In a container, record that these values describe
the whole kernel, not only the container.

### Prediction and reason

- **P1.** Can the idle time in `/proc/uptime` be larger than the uptime? On your system,
  roughly how many times larger?
- **P2.** If you run `/bin/true` 100 times, by how much will `processes` in `/proc/stat`
  increase?
- **P3.** If you start two busy loops for one minute, what will the 1-minute load average
  approach? What CPU utilisation do you expect on your system?
- **P4.** Will `uptime` and `system-info` show the same load averages?

### Commands

```sh
cat /proc/uptime; sleep 5; cat /proc/uptime
uptime; uptime -s; date
nproc
awk '{ printf "idle / uptime = %.1f\n", $2 / $1 }' /proc/uptime
grep -E '^(btime|processes|procs_running|procs_blocked)' /proc/stat
date -d "@$(awk '/^btime/ { print $2 }' /proc/stat)"
./build/system-info | sed -n '/^Uptime/,/^Scheduling/p'
uptime
```

Count process creations:

```sh
before=$(awk '/^processes/ { print $2 }' /proc/stat)
for i in $(seq 100); do /bin/true; done
after=$(awk '/^processes/ { print $2 }' /proc/stat)
echo "processes created: $((after - before))"
```

Make a controlled load. These two loops are yours; stop them at the end:

```sh
cat /proc/loadavg
sh -c 'while :; do :; done' & l1=$!
sh -c 'while :; do :; done' & l2=$!
for i in 1 2 3 4; do sleep 15; cat /proc/loadavg; done
read -r _ u1 n1 s1 i1 w1 q1 sq1 st1 _ < /proc/stat
sleep 2
read -r _ u2 n2 s2 i2 w2 q2 sq2 st2 _ < /proc/stat
busy=$(( (u2-u1) + (n2-n1) + (s2-s1) + (q2-q1) + (sq2-sq1) + (st2-st1) ))
idle=$(( (i2-i1) + (w2-w1) ))
echo "system-wide busy: $(( 100 * busy / (busy + idle) )) %"
kill $l1 $l2
```

### What to look for

The relationship between uptime, idle time and the number of CPUs; how `processes` changes;
how the load average rises over time, and how it compares with the CPU utilisation you
calculated.

### Actual observations

| Measurement | Value | Source |
| --- | --- | --- |
| Uptime, two readings 5 s apart | | `/proc/uptime` |
| Idle / uptime ratio, and `nproc` | | |
| Boot time as a date; `uptime -s` | | `btime`, `uptime -s` |
| Processes created by 100 runs of `/bin/true` | | `processes` |
| Load average at 0, 15, 30, 45 and 60 s | | `/proc/loadavg` |
| System-wide CPU utilisation with two loops | | `/proc/stat`, two samples |
| Load averages from `system-info` and from `uptime` | | |

### Technical explanation

Explain why idle time can exceed uptime, why `processes` rose by at least the number of
programs you started (and why it may have risen by more), why the load average rose slowly
rather than jumping to 2, and why the load average and the CPU utilisation are different
numbers. In a container, explain which of these values describe the container and which
describe the whole machine.

### Independent verification

Compare the boot time calculated from `btime` with `uptime -s`, and compare the
`system-info` runtime lines with `cat /proc/uptime /proc/loadavg` taken immediately before
and after.

### Reflection question

What would you need to know, besides the load average, before telling someone that a
device is "overloaded"?

---

## Troubleshooting

| Problem | Likely cause and action |
| --- | --- |
| `pstree: command not found` | The container image predates Module 03. Rebuild the Dev Container. On other systems, install `psmisc`, or use `ps -e --forest`. |
| `ps: unrecognized option` | A BusyBox `ps` on a minimal image. Read the fields from `/proc/PID/status` directly, and record the limitation. |
| `pgrep -P` finds nothing | The parent had not started its children yet. Wait a moment and repeat. |
| `No such file or directory` for `/proc/PID` | The process has exited, or the PID was mistyped. Check with `jobs -l`. |
| `Permission denied` for `exe` or `fd` | The process belongs to another user. That is expected; it is Scenario B. |
| The busy loops keep running | `jobs -l`, then `kill` the PIDs listed there. |
| The load average does not reach 2 | It is a slowly moving average, and other activity adds to it. Record what you observe. |

## Evidence to keep

Your completed observation tables, the commands you ran with their output (in
`evidence/local/`), your predictions with their reasons, your explanations, and any
surprises or failures.

## Completion criteria

You have completed this worksheet when every experiment has: predictions written before the
commands; an observation table filled from your own system; an explanation in your own
words; an independent verification; and a reflection answer. Values from another system or
another learner do not count.

## Progressive hints

Open a hint only after you have tried for a while.

<details><summary>3.1 — /proc/self</summary>

A symbolic link that resolves differently for each reader cannot be a stored file. Who is
the reader in `grep ... /proc/self/status`?

</details>
<details><summary>3.2 — orphans</summary>

Look up "child subreaper" in [prctl(2)](https://man7.org/linux/man-pages/man2/prctl.2.html)
if the adopting process is not PID 1.

</details>
<details><summary>3.3 — zombies</summary>

A zombie has already exited. What could a signal do to a process that has already exited?

</details>
<details><summary>3.4 — the executable path</summary>

Run `ls -l "$(command -v python3)"`.

</details>
<details><summary>3.5 — the load average</summary>

The kernel recalculates it every few seconds as a moving average; it does not jump.

</details>
