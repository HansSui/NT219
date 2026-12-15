# Repo memory — NT219 labs

Last updated: 2026-12-13

Entry point for the project brain. Read this first, then only the files the task
needs. The code wins over memory.

## What this repo is

Six self-contained NT219 cryptography labs. `lab01/`, `lab02/`, `lab03/`
(RSA-OAEP + hybrid AES-GCM), `lab04/` (`hashtool`: hashing, X.509, attack
demos) and `lab05/` (`sigtool`: ECDSA-P256/P-384/RSA-PSS-3072) have
implementations. Labs 1–3 are verified on Ubuntu and Windows (Lab 2 Windows
CTest/crossval logs still predate the OpenSSL switch). Lab 4 is verified on
Ubuntu GCC/Clang; its TLS deployment, Windows evidence and full chosen-prefix
bonus remain open. Lab 5 and Lab 6 are implemented and Ubuntu-verified (KAT and
CTest); their Windows evidence remains open, and the committed 8 MiB benchmark
rows predate the 8 MiB × 1000-op rule and need a rerun.

## Map

| File | Contents |
|---|---|
| [architecture.md](architecture.md) | Lab layout, module boundaries, data flow |
| [conventions.md](conventions.md) | Code, build, test and doc patterns to copy |
| [decisions.md](decisions.md) | ADR-style choices and rejected alternatives |
| [gotchas.md](gotchas.md) | Traps and environment quirks |
| [history.md](history.md) | One line per completed task |
| [backlog.md](backlog.md) | Open work and ideas |

## Sources of truth

- Normative lab briefs: `docs/lab1.txt`, `docs/Lab2.txt` … `docs/Lab6.txt`.
- Course core: `docs/course-objectives.txt`, `docs/GradingSystem.txt`,
  `docs/lab requirement.md`.
- Plan: `docs/blueprint/BLUEPRINT.md`, `docs/blueprint/labs/lab1.md` through
  `lab6.md`.
- Build evidence: each lab's `README.md`, `BENCHMARKS.md`, `output/`.
