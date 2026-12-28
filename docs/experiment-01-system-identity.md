# Experiment 01 — Identify the Linux system

## Outcome

By the end of this experiment, you can:

- inspect basic Linux system identity from the command line;
- build and run a small C program;
- identify that the C program obtains kernel identity through the `uname()` library interface.

## 1. Explore before coding

Run these commands inside the EFA development container:

```bash
uname -a
uname -r
uname -m
cat /etc/os-release
cat /proc/version
```

For each command, record:

1. What information does it show?
2. Does it describe the Linux distribution, the running kernel, or both?
3. Which output would help you identify a target device during board bring-up?

Do not assume that two Linux systems expose identical distribution names or kernel versions.

## 2. Build and run the C experiment

```bash
make
./build/system-info
```

The program calls `uname()` and prints fields from `struct utsname`.

Compare its output with `uname -a`. Identify which fields correspond. Explain why the output from `/etc/os-release` is different.

## 3. Verify your environment and experiment

```bash
efa doctor
efa check
```

- `efa doctor` checks whether the required development tools are available.
- `efa check` builds the program and verifies that the expected report fields are present.

## 4. Evidence to keep

Create a file named `evidence/experiment-01.md` and record:

- your host OS and architecture;
- the output of `uname -a`;
- the output of `cat /etc/os-release`;
- the output of `./build/system-info`;
- a short explanation of one difference between kernel identity and distribution identity.

## 5. Think and explain

Answer without copying the command output:

1. Does `uname -m` tell you the Linux distribution?
2. Does `/etc/os-release` identify the running kernel version?
3. What is the relationship between the C library's `uname()` function and the kernel?
4. What might differ when you run the same experiment on a BeagleBone Black?

## Completion gate

You have completed this experiment when you can build and run the program, pass `efa check`, and explain the difference between kernel identity and distribution identity.
