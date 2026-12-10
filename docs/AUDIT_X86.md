# Windows x86 release audit — first pass

Scope: static inspection of the existing x86 DSP host integration, Worker registration and lifetime, preset serialization/import and selected portable test coverage. This is not a complete security, legal or host-runtime audit. No audio extraction coefficients or preset schema changed.

## Findings and changes

| Finding | Action | Verification still needed |
|---|---|---|
| Worker registration was read with unbounded getline, and additional lines were ignored. | Limit registration to 128 KiB; require a single UTF-8 path with optional CRLF or LF. Reject embedded NUL/line breaks. | Run new regression cases on CI; test actual Unicode Windows profile. |
| Transition from supported FFT/Hybrid input to a sample rate outside 8–384 kHz discarded the pending spectral tail. | Drain spectral output, as already done for ordinary format transitions, before resetting and bypassing. | Windows host playback transition test; ordinary in-range playback unchanged. |

## Reviewed paths

- component.cpp: host DSP calls, abort guard, format transitions, pending settings and binary preset validation (schemas 1–22).
- factory_presets.hpp: bounded JSON input, key and numeric validation, migration and all-or-nothing import (schemas 1–10).
- neural_session.hpp, stream_reuse.hpp and neural_availability.hpp: external process launch, cancellation and cached worker ownership, registration discovery.
- input_route.hpp, analysis_stage.hpp and discontinuity_guard.hpp: channel mask routing, meter snapshots and reset after interrupted calls.

## Regression coverage

The release branch now runs the existing eight portable suites, plus a separate GCC AddressSanitizer/UndefinedBehaviorSanitizer job over the same suites. The tests detect many invalid accesses, leaks and undefined behaviors on Linux; they do not exercise the foobar2000 DLL, Windows handle lifetimes, real CUDA, or establish race freedom. Review the results of both jobs before choosing a candidate. The x86 MSVC build and packaging remain independent verification steps.

## Unresolved gates

- Reproduce seek/stop and live preset transitions on actual foobar2000, including clean install without a Worker and ordinary 5.1 plus Spatial Audio Output 5.1.4.
- Inspect additional native channel layouts, large PCM buffers and meter behavior across rate changes.
- Review original mixer provenance, SDK/WTL distribution notices, repository history and Neural dependency security separately. No license clearance inferred.
- Validate Engine diagnostic controls (PR #3) separately before including them in the first release.
- x64 is deferred; do not introduce new audio features while preparing x86.

Audit status: first pass; release remains private and no stable version is declared.

## Second pass — CI results and compiler diagnostics

- Run 48469997619: all eight regular portable suites passed; all eight ASan/UBSan suites passed with no detected sanitizer errors. This covers tested portable paths only, not Windows integration or all possible inputs.
- MSVC failed with C2859 in foobar2000_sdk_helpers (PCH/PDB mismatch). The error is in the build configuration; no audio algorithm failure was reported. Microsoft reference: https://learn.microsoft.com/en-us/cpp/error-messages/compiler-errors-2/compiler-error-c2859 .
- Changed only Release|Win32 debug information settings of the five SDK static-library projects (helpers, SDK, pfc, libPPUI, component client) to OldStyle (/Z7). Debug records are embedded in object files instead of a separate compiler PDB. This is a proposed mitigation, not a proven root-cause fix. Retained compiler optimizations, PCH and component linker settings. SDK project files are locally modified; the original source/license notices remain intact. Reference: https://learn.microsoft.com/en-us/cpp/build/reference/z7-zi-zi-debug-information-format .
- A new clean x86 CI build must pass before accepting the change. Verify warning count, component archive and actual host install. No public release or version bump in this pass.

- Run 48470667073: regular regression suites, ASan/UBSan, and clean MSVC v145 x86 build/package all passed after the /Z7 mitigation. Private artifact 16364773113. Runtime verification in foobar2000 remains pending.

## Integrated build and host validation

Run 48473885224 passed the regular portable suites, ASan/UBSan and x86 build/package at commit d19e971813b63e229f2e38a309329d0f803ec302. The developer completed the seven summarized manual checks, including both-model Test connection and conventional processing without the Neural extension. Detailed runtime conditions and logs have not been supplied. See VALIDATION_X86.md. This does not clear legal or dependency security gates.
