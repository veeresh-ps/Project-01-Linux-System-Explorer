# Project Learning Guide

Project 01 builds a Linux diagnostic application by investigating the running system,
implementing focused C features and explaining evidence across the following six modules:

1. [System Identity and Kernel Information](../modules/01-system-identity/README.md)
2. [CPU and Memory Information](../modules/02-cpu-memory/README.md)
3. [Processes and Runtime Information](../modules/03-processes-runtime/README.md)
4. Filesystems and Storage
5. Networking Information
6. Hardware and Device Information

## Student workflow

Start with each module in numerical order. Do not copy a complete implementation before
attempting the exploration and implementation tasks. Record observations in
`evidence/local/`, which Git ignores, using the templates in `evidence/templates/`.

Use the [Reusable Module Template](../modules/MODULE_TEMPLATE.md) to understand the
required learning sequence.

Modules 01, 02 and 03 are complete learner modules. Their instructor-only answer keys are
maintained in the separate private [Project 01 instructor repository](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor). They are not part of the learner workflow.

## Instructor workflow

Keep learner instructions separate from reference solutions. Each implemented module has an
`instructor-guide.md` at the matching module path in the private instructor repository. The
guides contain answers, validation observations, hint ladders, reference solutions and
assessment guidance. Learners do not need access to the private repository to complete the
modules.

## Platform labels

- **Container-compatible**: can be completed in Docker.
- **Ubuntu-host compatible**: can be completed on a native Ubuntu host.
- **BeagleBone-specific**: requires the target board or documented board access.
- **Optional advanced**: not required for the baseline pass.
