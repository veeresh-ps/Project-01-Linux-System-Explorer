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
docker run --rm -it -v "$PWD:/workspaces/linux-system-explorer" -w /workspaces/linux-system-explorer efa-linux-explorer
```

The manual Docker command runs as the image's non-root `vscode` user. On Linux, files created in the mounted directory may be owned by UID 1000.

## Development environment behavior

The VS Code Dev Container uses `updateRemoteUserUID` so the `vscode` account matches the
host user on Linux and macOS. The Docker image also works manually as a non-root
`vscode` user. Container experiments use the host kernel visible inside Docker; they
do not emulate BeagleBone Black hardware.

## EFA commands

```bash
efa doctor   # diagnose the development toolchain
efa check    # build and run the basic project smoke test
```

You can also use the underlying Make targets:

```bash
make
make test
make clean
```

## First experiment — System identity

Read [Experiment 01 — Identify the Linux system](docs/experiment-01-system-identity.md).

You will inspect `uname`, `/etc/os-release` and `/proc/version`, then build and run a C program that calls `uname()`.

```bash
make
./build/system-info
efa check
```

Record your observations in `evidence/experiment-01.md`. Explain the difference between Linux distribution identity and running kernel identity.

## Target platform and scope

- Development environment: Ubuntu 24.04 container
- Initial execution target: Linux userspace inside the container
- Hardware learning target: BeagleBone Black (AM335x Cortex-A8, Debian)
- Language: C
- Compiler: GCC
- Optional future extension: QEMU

**Important:** The container is a convenient Linux userspace for the first experiments. It is not a BeagleBone Black emulator. Board-specific behaviour and hardware interfaces must be validated on the real board or an appropriate, explicitly documented emulator.

## Repository structure

```text
.
├── .devcontainer/
│   └── devcontainer.json
├── docs/
│   └── experiment-01-system-identity.md
├── src/
│   └── main.c
├── tools/
│   └── efa
├── Dockerfile
├── Makefile
└── .efa-project
```

## Troubleshooting

- If VS Code cannot start the container, verify that Docker is running and that the Dev Containers extension is installed.
- If `efa doctor` reports missing tools, reopen the project in the Dev Container rather than installing packages one by one on the host.
- If compilation fails, read the first compiler error, correct it, then run `make test` again.
- If you are using a host architecture different from the container image architecture, Docker may use emulation. Performance and tool availability can differ.

## Learning approach

Use the EFA Engineering Learning Loop:

**Understand → Explore → Experiment → Build → Debug → Explain → Reflect**

Do not mark an experiment complete only because the program runs. Keep evidence and explain what the system is doing.
