# Experiment 01 — Identify the Linux system

This worksheet is the first hands-on investigation in
[Module 01 — System Identity and Kernel Information](modules/01-system-identity/README.md).
It collects observations; it does not prescribe what your output should look like.

## Objective

Compare Linux kernel identity with distribution and userspace identity using command-line
utilities and virtual filesystem interfaces.

## Environment and initial conditions

- **Container-compatible**; use the Ubuntu 24.04 Dev Container when available.
- Record whether you are in Docker, an Ubuntu host, WSL2, or on a BeagleBone Black.
- Do not use a container result as evidence of BeagleBone hardware.
- Do not change the hostname or kernel settings for this experiment.

## Prediction

Before running the commands, write down:

1. Which sources do you expect to describe the kernel?
2. Which source do you expect to describe the userspace distribution?
3. Which values might differ between an Ubuntu container and its Docker host?

## Procedure

Run the available commands and record their exact output. `hostnamectl` is optional; note
if it is not installed or cannot contact a system service.

```sh
uname -a
uname -r
uname -m
hostname
hostnamectl
cat /etc/os-release
cat /proc/version
cat /proc/sys/kernel/ostype
cat /proc/sys/kernel/osrelease
```

In the observation table, also record the result of `./build/system-info` after following
the Build stage in Module 01.

## Actual observation

Copy your actual output into a separate evidence file. Do not copy sample output from
another machine.

| Source | Prediction | Actual value or unavailable reason | Evidence file/line |
| --- | --- | --- | --- |
| `uname -a` | | | |
| `uname -r` / `/proc/sys/kernel/osrelease` | | | |
| `uname -m` | | | |
| `hostname` / `uname -n` | | | |
| `/etc/os-release` | | | |
| `/proc/version` | | | |
| `/proc/sys/kernel/ostype` | | | |
| `hostnamectl` | | | |

## Analysis

- Which results describe the kernel and which describe userspace?
- Does the machine architecture string prove a specific board model?
- Which observations agree across two independent interfaces?
- What changes when you compare container and host?
- If a value was unavailable, is that a missing tool, service, permission, or interface?

## Conclusion

State one supported conclusion about the system you actually observed. Explain one limit
of that conclusion and cite the evidence you retained.

## Evidence to retain

Copy [the experiment evidence template](../evidence/templates/experiment.md) to
`evidence/experiment-01-container.md`, `evidence/experiment-01-host.md`, or
`evidence/experiment-01-beaglebone.md`, as appropriate. For additional runs, use distinct
filenames and identify the platform in each file.

Retain the command output, the C program output, your prediction, comparison, and
conclusion. Follow the troubleshooting activities in the Module 01 learner guide if a
command or interface is unavailable.
