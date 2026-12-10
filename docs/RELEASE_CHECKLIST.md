# First public release — Windows x86

Scope: foobar2000 32-bit on Windows. x64 is explicitly deferred until after the first public release. Freeze audio processing algorithms; fix only release blockers. Hybrid remains the default engine, Neural remains experimental and optional.

## Verified development milestones

- [x] MSVC v145 Release x86 build and .fb2k-component packaging on GitHub Actions (v0.9.3b, run 48462937120).
- [x] Eight portable C++20 regression suites on GitHub Actions (v0.9.3b).
- [x] Developer reports successful installation/use of the GitHub-built v0.9.3b component.
- [x] Developer reports successful v0.9.4 Neural installer installation on Windows; not a general compatibility guarantee.
- [x] v0.9.4a Engine controls compile on GitHub (run 48466186865); real screenshots show the Engine UI and both controls; successful manual CUDA test still pending.
- [x] v0.9.4b manager regression CI passes on Windows and Linux (run 48467531676); developer reports that the manager works. PR #4 merged into main (58728889ee3f153b8d75681f6cc03f5ed2368573). This is not a claim that every destructive operation was tested on the developer's machine.

- [x] Run 48470667073: eight portable regression suites, ASan/UBSan and MSVC x86 build/package passed for the pre-integration revision.
- [x] Upload 19 real v0.9.4a screenshots, commit 2ea00c66995759421cd3ce19a97db0bbc0cad7cf.

- [x] v0.9.4c integrated build: run 48473885224 passed all portable suites, sanitizers and x86 packaging.
- [x] Developer confirmed all seven summarized playback/diagnostic checks; see [validation record](VALIDATION_X86.md).

- [x] Focused mixer provenance screening documented in MIXER_PROVENANCE_AUDIT.md; no direct copied proprietary DSP fragment identified within its limited scope.
- [x] README contains code-origin clarification, attribution and rights-holder concern policy. Developer reports no reply to the licensing inquiry; no permission inferred.

## Required before public x86 release

- [x] Select The Unlicense and prepare scoped licensing proposal in LICENSE_PROPOSAL.md (non-operative private draft).
- [ ] Confirm provenance of the original Channel Mixer / Matrix Mixer inspiration or reused code, if any; resolve applicable permissions and adopt the final project license. Do not infer a license from attribution.
- [ ] Review third-party SDK and WTL notices, and all files actually included in source and binary distributions. RC1 artifact 16368485632 was inspected: pinned WTL MS-PL and SDK/pfc/libPPUI notices are present. Final distribution terms and complete notice obligations remain to be reviewed.
- [x] Developer-reported v0.9.4c summary validation, including Test connection with both models. Detailed validation evidence remains in VALIDATION_X86.md. PR #4 is integrated into main; it does not change the DSP.
- [x] Build private v1.0-rc1 on CI; run 48475938883 passed eight normal suites, sanitizers, MSVC x86 and verified packaging.
- [ ] Revalidate installation and remaining runtime smoke tests on the exact artifact. Get extension navigation/download-link correction confirmed by developer. No audio functionality removed.
- [ ] Verify clean installation on foobar2000 32-bit with no registered Worker and no Python required by the DSP. Test Hybrid default, Matrix, FFT, both surround presets, bypass, and missing-Worker behavior.
- [ ] Test stereo and quad input, native multichannel bypass, 44.1/48/96 kHz, manual/automatic track changes, seek, pause/stop, live preview, peak meters, JSON import/export, and repeatable output routing.
- [ ] Verify 5.1.4 playback using Spatial Audio Output (foo_out_spatial, by Case), a compatible Windows spatial sound endpoint and HDMI AVR; test all four height channels individually. Verify ordinary 5.1 without this extra output component. Document any unsupported-channel behavior.
- [x] Inspect actual RC1 private artifact: ZIP integrity, x86 PE machine, internal 1.0-rc1 string and package checksum verified.
- [ ] Confirm displayed runtime version and final public tag/asset checksum after release candidate approval.
- [x] Add real interface screenshots (Engine, Spatial Mixer, and Instrument Spatial Mixer), avoiding private paths and personal music-library data.
- [ ] Review README and release notes; state Windows x86 only, tested foobar2000 version, compatible output requirements, limitations, and optional Neural status.
- [ ] Audit repository contents and history before changing visibility: no personal paths, logs, audio, virtual environments, credentials or model weights.
- [x] Recheck releases after owner cleanup: release collection is empty. Old tags, offline backups and retained artifacts require separate review.
- [x] Verify private v1.0 build CI and archive integrity (run 48481171963, artifact 16370758400). No audio algorithm changes from RC1.
- [x] Project initiator confirmed the three requested v1.0 runtime smoke checks (version/credits, personal presets, Hybrid 5.1.4 and Neural playback). See VALIDATION_X86.md; detailed clean-profile, format and routing checks remain separate.
- [x] Owner created private beta v1.0 release; GitHub reports the component asset digest matches the validated package and tag points to the private merge commit. The prerelease flag and separate checksum asset remain to be set if desired; public distribution is not authorized by this check.
- [ ] Publish only after the rights review and release validation are complete.

## Neural extension: deferred independent release gate

The developer has chosen to prioritize the first public x86 DSP release rather than continue the experimental Worker security migration now. Keep the Neural engine, controls and preset in the DSP; retain the existing privately tested Worker and preserve draft PR #7 for future development. The optional installer security review is not a prerequisite for releasing the conventional DSP, provided the public distribution does not ship or recommend the vulnerable installer. Do not treat experimental status as a security clearance. The RC redirects Get extension to the Neural information section and guards automatic legacy installer packaging to private repositories. Before making the repository public, still review historical Actions artifacts, source instructions and repository history; a future visibility change does not revoke existing artifacts.

- [ ] Clearly document that Neural requires a compatible NVIDIA CUDA GPU and driver plus the optional external 64-bit Python Worker. No CPU-only, AMD or Intel GPU backend is supported. Verify the no-CUDA diagnostic and the conventional engines without a CUDA GPU. Do not advertise an unvalidated minimum GPU model or VRAM requirement.

PyTorch 2.5.1, the current development pin, is affected by CVE-2025-32434 (see official advisory GHSA-53q9-r3pm-6pq6). Review current advisories, choose a maintained compatible dependency stack, verify model integrity/provenance and repeat both real CUDA and mock protocol tests before recommending the public installer. Audit the repository's installer source and documentation as well as release assets. Do not attach the current installer to a public release or advertise it as ready. A private development artifact is not a public security endorsement.

## After the x86 release

Revisit Neural security migration, x64 support and future enhancements after the first conventional x86 release. Do not hold that release for the optional installer or x64.
