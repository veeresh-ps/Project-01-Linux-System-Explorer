# Project 01 — Linux System Explorer

Understand what is happening inside a Linux system by building a diagnostic application in C.

The project starts with system identity and gradually grows into a diagnostic utility that reports kernel and processor information, memory, uptime, boot arguments, mounted filesystems, network interfaces and storage.

## Start here

### Prerequisites

- Git
- Docker Desktop (Windows/macOS) or Docker Engine (Linux)
- Visual Studio Code
- VS Code **Dev Containers** extension

On Windows, use Docker Desktop with the WSL 2 backend. Open the repository from your WSL filesystem for the best file-system performance.

### Open the development environment

1. Clone this repository:
   ```bash
   git clone https://github.com/veeresh-ps/Project-01-Linux-System-Explorer.git
   cd Project-01-Linux-System-Explorer
   ```
2. Open the folder in VS Code.
3. Select **Dev Containers: Reopen in Container** from the Command Palette.
4. Wait for the first container image build. The environment runs `efa doctor` and `efa check` automatically after creation.
5. Open a terminal in the container.

If you do not use VS Code, you can build and enter the same environment manually:

```bash
docker build -t efa-linux-explorer .
docker run --rm -it --user "$(id -u):$(id -g)" \
  -v "$PWD:/workspaces/linux-system-explorer" \
  -w /workspaces/linux-system-explorer \
  efa-linux-explorer
```

On a native Linux host, the `--user` option runs the process with the current host
UID/GID, avoiding mismatched ownership for files in the bind mount. This numeric user
may not have the `vscode` name inside the container, but remains non-root. Without the
option, the image's non-root `vscode` account uses an available UID/GID, which is not
guaranteed to match your host account.

## Development environment behavior

The Dev Container requests remote-user UID/GID adjustment with
`updateRemoteUserUID`. This setting is intended to align ownership for Linux hosts;
this project does not guarantee UID/GID matching on Windows with WSL 2 or macOS.
Filesystem ownership and translation on those platforms depend on Docker Desktop and
the mounted filesystem. On those platforms, prefer opening the project in the Dev
Container rather than assuming a numeric ownership mapping for the manual command.
The manual Docker command does not perform Dev Container UID adjustment. In all cases
the container uses the host kernel visible inside Docker; it does not emulate
BeagleBone Black hardware.

## EFA commands

```bash
efa doctor   # diagnose the development toolchain
efa check    # build the program and run all project tests
```

You can also use the underlying Make targets:

```bash
make                # build ./build/system-info
make test           # parser fixtures, unit tests and integration tests
make test-meminfo   # only the /proc/meminfo parser tests
make test-proc-stat # only the /proc/PID/stat parser tests
make clean
```

On GitHub, the [CI workflow](.github/workflows/ci.yml) runs `make test` with GCC and Clang
on an Ubuntu 24.04 runner, and again inside the project's container image. The tests read
only standard Linux kernel interfaces; board-specific experiments are not part of CI.

## First experiment — System identity

Start with [Module 01 — System Identity and Kernel Information](docs/modules/01-system-identity/README.md)
and complete [Experiment 01 — Identify the Linux system](docs/experiment-01-system-identity.md).

You will inspect `uname`, `/etc/os-release` and `/proc/version`, then build and run a C program that calls `uname()`.

```bash
make
./build/system-info
efa check
```

Record your observations in a platform-labeled file such as
`evidence/local/experiment-01-container.md` or `evidence/local/experiment-01-host.md`.
Git ignores `evidence/local/` because the output contains hostnames and other
identifiers. Explain the difference between Linux distribution identity and running
kernel identity.

## Second module — CPU and memory

Continue with [Module 02 — CPU and Memory Information](docs/modules/02-cpu-memory/README.md)
and its [CPU and memory inventory worksheet](docs/experiment-02-cpu-memory.md). You will
investigate logical CPUs, topology and CPU availability, interpret Linux memory
statistics, extend `system-info` with CPU and memory reporting, and write your own
`/proc/meminfo` parser against the project's tests.

## Third module — processes and runtime

Continue with [Module 03 — Processes and Runtime Information](docs/modules/03-processes-runtime/README.md)
and its [process investigation workbook](docs/experiment-03-processes-runtime.md). You will
investigate process identity, hierarchy and state through `/proc`, prove where `ps` gets its
data, interpret uptime and load average, extend `system-info` with a runtime report and
`--pid PID` process inspection, and write your own `/proc/PID/stat` parser against the
project's tests.

## Target platform and scope

- Development environment: Ubuntu 24.04 container
- Initial execution target: Linux userspace inside the container
- Hardware learning target: BeagleBone Black (AM335x Cortex-A8, Debian)
- Language: C
- Compiler: GCC
- Optional future extension: QEMU

**Important:** The container is a convenient Linux userspace for the first experiments. It is not a BeagleBone Black emulator. Board-specific behaviour and hardware interfaces must be validated on the real board or an appropriate, explicitly documented emulator.

## Repository structure

The following is the current learner-facing repository structure. Instructor-only material
is maintained in a separate private companion repository:

```text
.
├── .devcontainer/
│   └── devcontainer.json
├── .github/
│   └── workflows/
│       └── ci.yml
├── .dockerignore
├── .efa-project
├── .gitignore
├── Dockerfile
├── LICENSE
├── Makefile
├── README.md
├── docs/
│   ├── assessments/
│   │   └── rubric.md
│   ├── experiment-01-system-identity.md
│   ├── experiment-02-cpu-memory.md
│   ├── experiment-03-processes-runtime.md
│   ├── learning-guide/
│   │   └── README.md
│   └── modules/
│       ├── 01-system-identity/
│       │   ├── README.md
│       ├── 02-cpu-memory/
│       │   ├── README.md
│       ├── 03-processes-runtime/
│       │   ├── README.md
│       ├── MODULE_TEMPLATE.md
│       └── README.md
├── evidence/
│   └── templates/
│       ├── debugging-log.md
│       ├── experiment.md
│       └── reflection.md
├── src/
│   ├── cpu_info.c / cpu_info.h        # logical CPU counts and page size
│   ├── main.c                         # identity, CPU, memory, runtime and process reports
│   ├── meminfo.c / meminfo.h          # /proc/meminfo field parser
│   ├── memory_info.c / memory_info.h  # memory and swap report
│   ├── proc_file.c / proc_file.h      # bounded reader for small procfs files
│   ├── proc_stat.c / proc_stat.h      # /proc/PID/stat parser
│   ├── process_info.c / process_info.h  # process inspection through /proc/PID
│   └── runtime_info.c / runtime_info.h  # uptime and load average
├── tests/
│   ├── fixtures/meminfo/              # parser test inputs
│   ├── test-cpu-memory.sh
│   ├── test-process-runtime.sh
│   ├── test-system-info.sh
│   ├── test_memory_units.c
│   ├── test_meminfo.c
│   ├── test_proc_stat.c
│   └── test_process_units.c
├── tools/
│   └── efa
```

Modules 01, 02 and 03 are implemented. Their instructor guides are maintained in the private
[Project 01 instructor repository](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor) and mirror the learner module paths. Modules 04–06 remain planned. The reusable module
template and assessment rubric support future module work.

## Troubleshooting

- If VS Code cannot start the container, verify that Docker is running and that the Dev Containers extension is installed.
- If `efa doctor` reports missing tools, reopen the project in the Dev Container rather than installing packages one by one on the host.
- If compilation fails, read the first compiler error, correct it, then run `make test` again.
- If you are using a host architecture different from the container image architecture, Docker may use emulation. Performance and tool availability can differ.

## Learning approach

Use the EFA Engineering Learning Loop:

**Understand → Explore → Experiment → Build → Debug → Explain → Reflect**

Do not mark an experiment complete only because the program runs. Keep evidence and explain what the system is doing.
