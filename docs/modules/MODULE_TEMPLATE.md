# Module Template — [Module Name]

Create one copy of this template per module. Replace the placeholders and preserve the
seven-stage learning sequence. Adapt activities to the module's actual engineering problem;
do not copy implementation details mechanically from another module.

## 1. Module Introduction

- Module ID:
- Module title:
- Engineering question:
- Real-world scenario:
- Why this capability matters:
- Platform compatibility:
- Level:

## 2. Learning Outcomes

By the end of this module, the learner can:

1. [Observe a system condition using an appropriate Linux interface.]
2. [Explain the userspace, kernel and hardware relationships.]
3. [Implement and test the relevant C feature.]
4. [Diagnose a realistic failure from available evidence.]

## 3. Prerequisites

- Required knowledge:
- Required commands:
- Required source-code concepts:
- Recommended preceding modules:

## 4. Assessment Scope

- Conceptual understanding:
- System exploration:
- Evidence quality:
- C implementation:
- Debugging:
- Technical explanation:
- Independent challenge:

## 5. Learning Modalities

- **Visual (required):** Include a relevant system diagram, annotated model or data-flow
  representation, with learner annotation where it supports the objective.
- **Auditory (when useful):** Use a verbal explanation, narrated walkthrough or
  demonstration when speaking through the mechanism helps assess understanding. Do not
  require recordings when a live explanation is sufficient.
- **Kinesthetic (required):** Learners must interact with the real system through
  commands and experiments, implement and run C code, and investigate a debugging
  scenario.

---

# Stage 1 — Understand

Establish why the engineering problem exists.

**Learner activity:** Inspect the scenario and annotate a diagram or data-flow model to
show the system layers and information path relevant to this module. State a prediction
about what the investigation should reveal.

**Expected evidence:** A labeled model and a short written prediction tied to the
engineering question.

Include:

- a realistic system or board-bring-up scenario;
- the learner's independent objective;
- prerequisite mental models;
- relevant Linux architecture;
- a visual data-source or system-layer diagram;
- assumptions and interface limitations.

# Stage 2 — Explore

Investigate a real Linux system without first revealing implementation details.

**Learner activity:** Run and compare the selected commands or interfaces. Record where
each value comes from and how a second source can verify it.

**Expected evidence:** Captured command output and a source/comparison table with
limitations noted.

For each command or interface, record:

- command or source;
- information obtained;
- underlying virtual filesystem, library or kernel mechanism;
- relevant API or system call;
- kernel involvement;
- limitations;
- independent verification method.

# Stage 3 — Experiment

**Learner activity:** Before each procedure, record a prediction; run the controlled
experiment; compare the actual observation with the prediction.

**Expected evidence:** A completed experiment record containing initial conditions,
prediction, commands, actual output, analysis and conclusion.

For each meaningful experiment, include:

- Experiment ID.
- Objective.
- Environment and platform label.
- Required tools.
- Initial conditions.
- Learner prediction.
- Progressive hints.
- Procedure.
- Observation table.
- Expected evidence.
- Analysis questions.
- Conclusion.
- Troubleshooting.

Do not reveal the result before the learner records a prediction.

# Stage 4 — Build

Convert understanding into implementation.

**Learner activity:** Implement the feature in C, build and run it, then compare its
reported values with an independent system source. Include at least one unavailable or
error condition where practical.

**Expected evidence:** Source changes, build/test output, comparison evidence and a
record of handled failure conditions.

Include:

- starter task;
- guided implementation;
- relevant APIs and data structures;
- control flow;
- error and missing-data handling;
- memory/resource ownership;
- build and run commands;
- independent implementation challenge.

Do not provide the complete reference implementation in learner-facing instructions.

# Stage 5 — Debug

**Learner activity:** Use the available evidence and diagnostic commands to form and
test a root-cause hypothesis before reading any solution.

**Expected evidence:** An investigation log showing hypothesis, supporting or
contradicting evidence, corrective action and verification result. Use the
[debugging log template](../../evidence/templates/debugging-log.md).

For the learner-facing scenario, include:

- initial symptom;
- system context;
- expected behaviour;
- actual behaviour;
- available evidence;
- investigation objectives;
- suggested diagnostic commands;
- learner tasks;
- progressive hints that do not disclose the root cause.

In a separate instructor reference, provide the hint key, root-cause explanation,
corrective action and verification procedure. Do not include those answers in the
learner-facing module.

# Stage 6 — Explain

**Learner activity:** Explain the mechanism verbally to a peer, instructor or recorded
technical demonstration. Where it clarifies the module, narrate the system model or
trace the data flow on an annotated diagram.

**Expected evidence:** A concise explanation or demonstration and, when useful, an
annotated diagram. Do not require audio/video when a spoken live explanation meets the
objective.

Choose at least two communication activities that directly assess the module outcomes:

- explain the mechanism in their own words;
- draw or annotate a system diagram;
- distinguish a command, utility, library call, system call and kernel subsystem;
- demonstrate the implementation;
- explain a common mistake;
- optionally teach or narrate a short demonstration.

# Stage 7 — Reflect

**Learner activity:** Review the recorded evidence against the outcomes and identify
what can now be performed independently, remaining uncertainty and the next
investigation.

**Expected evidence:** A completed reflection linked to specific experiment,
implementation or debugging evidence.

Ask the learner to record:

- what was understood before the module;
- what can now be done independently;
- which experiment changed understanding;
- what debugging problem was solved;
- what evidence demonstrates competence;
- what remains unclear;
- what to investigate next.

## Knowledge Check

**Learner activity:** Complete the questions independently and justify answers using
the module's observations or implementation evidence.

**Expected evidence:** Submitted responses with reasoning, including the evidence
interpretation task.

Include:

- multiple-choice questions that test mechanisms;
- short-answer questions that require explanation;
- one evidence interpretation task;

Put correct answers and explanations only in the separate instructor reference.

## Practical Assessment

Include observable tasks, an expected output or investigation result, pass criteria and
platform limitations. Add an independent challenge that requires transfer to a new
system condition or data source.

**Pass criteria:** State the required evidence and minimum acceptable performance for
each scored competency. At minimum, the learner must independently interpret system
evidence, complete the implementation task and justify a debugging conclusion; output
alone is insufficient.

Do not award full marks solely for compiling or obtaining output.

## Completion Criteria

The learner has completed the module only when:

- hands-on experiments are complete;
- evidence is recorded;
- implementation passes relevant automated checks;
- debugging scenarios are reasoned through;
- explanation and reflection activities are complete;
- unresolved platform differences are documented.

Separate **essential** completion, which must be achievable in one available Linux
environment, from **optional** extensions that need a second environment or specific
hardware. A learner must not be blocked by missing hardware, and must never claim
hardware validation without evidence from that hardware.

## Additional Resources

Link only to resources used as technical references. Prefer Linux man-pages, Linux kernel
documentation, POSIX documentation and official board or vendor documentation.

## Instructor Reference (Separate Material)

This template is learner-facing. Store complete solutions, answer explanations and
debugging root causes in the private [Project 01 instructor repository](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor), not inline above.
Preserve the module path there: `docs/modules/NN-topic/instructor-guide.md`. See the
[Module 01 instructor guide](https://github.com/veeresh-ps/Project-01-Linux-System-Explorer-Instructor/blob/main/docs/modules/01-system-identity/instructor-guide.md) for the reference structure. Do not add instructor-only files to this public learner repository.
