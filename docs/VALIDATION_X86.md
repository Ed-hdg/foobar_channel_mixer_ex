# Windows x86 — Manual validation record

Candidate under test: 0.9.4c, commit d19e971813b63e229f2e38a309329d0f803ec302.
CI: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48473885224
Private artifact: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48473885224/artifacts/16367746427

All eight portable suites, ASan/UBSan and MSVC v145 x86 build/package passed. The developer marked all seven summarized runtime checks complete and confirmed completion. This is developer-reported validation, not independently reproduced testing. Exact host versions, logs and detailed subtest results have not been provided. Use low volume for channel audition. Back up personal presets before changes.

## Developer-reported summary

- [x] Matrix, FFT and Hybrid work.
- [x] 5.1 and 5.1.4 output.
- [x] Quad and native multichannel playback.
- [x] Track changes and seeking.
- [x] Live Preview, Solo/Mute and JSON presets.
- [x] Test connection with both Demucs models.
- [x] Conventional processing without Neural Extension.

The detailed test matrix below retains unconfirmed subtests separately; the summary does not establish exact sample rates, clean-profile method, invalid preset rejection or every Neural routing scenario.

## Test environment

- foobar2000 version (32-bit):
- Windows version:
- Output component and device:
- Speaker configuration:
- CUDA GPU/driver (optional):

## Conventional DSP (required)

Use a separate clean Windows user profile or test VM with 32-bit foobar2000 and no registered Worker. A portable foobar2000 installation alone does not isolate the per-user LOCALAPPDATA Worker registry. Do not delete a working Worker installation to perform this test.

| ID | Procedure | Expected | Result |
|---|---|---|---|
| C01 | Install .fb2k-component and restart; add DSP | Loads as v0.9.4c; Hybrid default in new instance | Pending |
| C02 | Play stereo; select Matrix, Spectral FFT, Hybrid in turn | Audible upmix; no crash or persistent silence | Summary confirmed; detailed conditions not recorded |
| C03 | Load Surround 5.1; check six channels | Correct channel layout with conventional multichannel output | Summary confirmed; detailed conditions not recorded |
| C04 | Load Surround 5.1.4 with Spatial Audio Output and compatible Windows spatial endpoint | Ten PCM channels; individually verify all four physical heights at low volume | Summary confirmed; detailed conditions not recorded |
| C05 | Enable Native / Stereo bypass, clear audition controls | Original input layout retained | Pending |
| C06 | Play known 4.0 quad and enable center extraction | Native rear pair retained; intended generated channels | Summary confirmed; detailed conditions not recorded |
| C07 | Play native 5.1 with Force Quad/native height expansion disabled | Original layout retained | Summary confirmed; detailed conditions not recorded |
| C08 | Test 44.1, 48 and 96 kHz stereo, transition between rates | Correct output; no unexpected audio loss or crash | Pending |
| C09 | Seek, pause, resume, stop, switch tracks and let tracks end naturally | No stale audio, freeze or uncontrolled level jump | Summary confirmed; detailed conditions not recorded |
| C10 | Change sliders with Live preview; Cancel; reopen settings | Original preset restored on cancellation | Summary confirmed; detailed conditions not recorded |
| C11 | Exercise Solo/Mute, trims, limiter, meter offset; clear audition controls | Channel controls operate correctly; meter offset is visual only | Summary confirmed; detailed conditions not recorded |
| C12 | Export a preset, change settings, import saved preset | Settings restored; invalid JSON rejected without replacing preset | Summary confirmed; detailed conditions not recorded |
| C13 | Inspect Engine without registered Worker; select Hybrid | Worker unavailable clearly indicated; conventional audio works without Python or CUDA | Summary confirmed; detailed conditions not recorded |

## Optional Neural integration

Use an existing trusted development Worker; the current installer is not cleared for public distribution. No new dependency installation is required for conventional testing.

| ID | Procedure | Expected | Result |
|---|---|---|---|
| N01 | Stop playback, select Hybrid, commit settings, reopen Engine, run Test connection | Diagnostic console checks CUDA and both models; after exit Engine shows actual result | Summary confirmed; detailed conditions not recorded |
| N02 | Play known stereo with Neural and select 5.1.4 Neural preset | Worker processing status, correct PCM layout; observe timing and artifacts | Pending |
| N03 | Inspect Direct and Extracted FX sends, solo/mute, Channel FX | Correct independent controls and expected output; clear audition controls | Pending |
| N04 | Enable Neural Quad Enhancement on known quad | Vocal center from FL/FR, native rear pair retained | Pending |
| N05 | Test absent Worker in isolated profile | No crash; documented fallback; Hybrid selectable | Pending |

Record failed tests with exact reproduction steps, sanitized logs and a preset where relevant. Record the actual host version. Passing CI does not substitute for these tests. Public release remains blocked by licensing/provenance review and other release checklist gates; public Neural installer is separately blocked by dependency security review. x64 is out of scope.

## v1.0-rc1 — candidate CI record

- Source commit: `7ee06aba7a8db2e6cbc8046b4d09823e758b3d39`.
- CI run: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48475938883 — all eight portable regression suites, ASan/UBSan, and MSVC v145 x86 passed; 0 compiler warnings, 0 errors.
- Private artifact: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48475938883/artifacts/16368485632.
- SHA-256 of the `.fb2k-component` as reported by the CI packaging log: `27ee7968dcf8b0ec05723cb77b2c3f3c4b05847807ce09bb0f8bebc04ce59cc4`.
- WTL preparation logged `Notes_MS-PL.txt`, `header-notices.txt`, and `revision.txt` from the pinned checkout. Packaging succeeded. The actual artifact was downloaded and independently inspected: all eight inner entries present, ZIP CRC valid, DLL machine 0x014c, ASCII version string 1.0-rc1 present, component SHA-256 matches SHA256SUMS.txt and CI log. Exact WTL revision text and full MS-PL file present, as well as SDK/pfc/libPPUI licenses. This verifies package contents, not complete legal clearance.
- RC1 manual check: developer reported Get extension navigation and confirmed the README download-link correction. Remaining RC1 smoke-test results are not individually recorded. Do not transfer the prior v0.9.4c runtime results automatically.
- Public release remains subject to original mixer provenance and redistribution clearance. Neural installer migration and x64 remain deferred.

## v1.0 — private validation build with updated credits

- Source commit: `4e15563b83c907a0c972cc39917165a62b5b8d9c`.
- CI run: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48481171963 — portable C++20 regression tests, ASan/UBSan, and MSVC v145 x86 all passed; 0 warnings, 0 errors.
- Artifact: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48481171963/artifacts/16370758400.
- Inner component SHA-256: `31ac1d64794e5eb2a5cad90d3313d3a28c4890e7e64cf62eddc5c968fbb8435f`. Outer artifact SHA-256: `2b91d80976360312be5a1b3547f45af2e38af8aa6c4fcc8080f87f82d758ddee`.
- Downloaded archive: both ZIP CRC tests passed; inner checksum matches SHA256SUMS.txt; DLL PE machine 0x014c; DLL contains the 1.0 milestone and updated Ed Delgado/OpenAI credits. SDK, pfc, libPPUI and WTL notices present, including pinned WTL revision 011be908a1122e7bc9fd1106ecc48f22f5f86f00.
- No DSP algorithm changes relative to RC1. The project initiator confirmed all three requested v1.0 smoke checks: installation with displayed version 1.0 and updated credits, preservation of personal presets, and normal Hybrid 5.1.4 and Neural playback with the existing Worker. This is user-reported validation, not independently reproduced; exact host version, logs and untested scenarios remain unrecorded. The Unlicense was selected for cleared project material but final adoption and rights review remain outstanding. This is not a public release asset.
