# MacWin Windows-native roadmap

## Product target

- Host OS: Windows 10/11 x64
- Input: Apple Silicon macOS IPSW restore archives
- Frontend: native Windows desktop application
- Current deliverable: read-only IPSW archive and XML manifest inspector
- Current status: prototype; no macOS boot capability

## Why this is a separate architecture

The inherited iDroid runtime is built around an Android application, Linux processes, Linux system calls, and an ARM64 host. Those assumptions do not map directly onto a Windows x64 desktop.

Apple Silicon macOS expects a particular platform environment. An IPSW is a restore package containing device-specific firmware and operating-system payloads, not a bootable ISO. Parsing its ZIP container is only the first step.

## Proposed components

| Component | Responsibility | Status |
| --- | --- | --- |
| windows-native | Native Windows tools and eventual desktop frontend | Initial CLI |
| IPSW reader | Validate ZIP container and enumerate restore metadata | Implemented prototype |
| Manifest parser | Read XML BuildManifest and report selected identifiers | Implemented prototype |
| Inspector tests | Synthetic IPSW fixtures for success and failure paths | Added; not yet run |
| Binary plist support | Parse binary property lists where encountered | Not implemented |
| APFS/AEA research | Understand filesystem and encrypted payload formats | Research |
| CPU execution layer | Evaluate x86-64-hosted ARM64 emulation | Research |
| Platform model | Research required Apple Silicon device interfaces | Research |
| Display/input/audio | Windows-native presentation and input | Planned |
| VM orchestration | Manage a supported guest execution environment | Not implemented |

## Milestones

### M0 — Repository separation
- [x] Keep inherited iDroid sources and notices intact.
- [x] Create a Windows-native build directory independent of the Android build.
- [x] Document the new target and capability boundaries.

### M1 — IPSW inspection
- [x] Open IPSW ZIP archives without modifying them.
- [x] Enumerate entries and summarize restore metadata.
- [x] Parse XML BuildManifest and report selected product/build fields.
- [x] Add automated tests for valid, missing, malformed, and oversized manifests.
- [x] Detect binary plist manifests and report the unsupported encoding clearly.\n- [ ] Decode binary property lists.
- [ ] Validate metadata against a legally obtained sample IPSW.

### M2 — Firmware format research
- Document APFS, AEA, IMG4/IM4P, cryptex, and restore-manifest relationships.
- Keep inspection separate from execution.
- Do not bundle Apple firmware, private keys, or proprietary components.

### M3 — Execution feasibility
- Compare CPU emulation and virtualization designs for a Windows x64 host.
- Identify the gap between Apple Silicon hardware virtualization and x86-hosted emulation.
- Review the applicable Apple software licence and local legal constraints before implementing a boot path.

### M4 — Native desktop shell
- Add a Windows GUI for selecting IPSWs, viewing metadata, managing logs, and configuring research.
- Keep long-running operations cancellable and show clear progress.

## Explicit non-goals for the first prototype

- It does not boot macOS.
- It does not turn an iPhone/iPad IPSW into a Mac installer.
- It does not bypass firmware security, activation, or code-signing protections.
- It does not download firmware automatically.
- It does not ship Apple firmware or keys.

## Legal and upstream notes

MacWin is an independent fork. Preserve upstream GPL notices, per-file SPDX identifiers, third-party notices, and required attribution. Apple software and firmware remain subject to Apple's terms and applicable law. Check the licence applicable to the exact macOS version and intended hardware before attempting to install or run it.
