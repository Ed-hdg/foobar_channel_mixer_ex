# Focused mixer provenance review — 2026-12-10

Engineering screening only; not a legal opinion or a clean-room certification.

## Scope and evidence

- Original supplied Channel Mixer 0.9.6.7 x86 DLL: 239104 bytes, SHA256 e8454ca5ee865a9ee3ea52fd5a10254c04afa566f6d9c219fc0c94014cbdd8d3.
- CMX RC1 private artifact 16368485632: inner component SHA256 27ee7968dcf8b0ec05723cb77b2c3f3c4b05847807ce09bb0f8bebc04ce59cc4; DLL 501248 bytes; candidate commit 7ee06aba7a8db2e6cbc8046b4d09823e758b3d39.
- RC1 mixer.hpp blob 28a004e67109be2832700254db3d38850fa5679b matches the current release branch. Inspected early saved CMX mixer.hpp, current mixer.hpp, component.cpp, mixer.rc, live_mixer.hpp, input_route.hpp, height.hpp, hybrid.hpp, spectral.hpp and selected Neural/HUD declarations. Earlier development records document static examination of the original DLL before the new C++ implementation.
- No original C++ source or Matrix Mixer DLL/source was available for direct comparison. Initial GitHub commit contains README only; do not assume this is the complete pre-Git history.

## Findings

| Area | Evidence | Review priority |
|---|---|---|
| mixer.hpp 173–176 | Original binary contains sum/difference and channel-mixing operations; historical analysis reconstructed mid/side, front/rear send formulas. Early CMX source already uses those concepts plus correlation steering, configurable widths and additional center subtraction. Current routine retains that base. Shared mathematics do not prove copied expression. | Highest |
| mixer.hpp 119–124, 188 | Original filter setup at 0x10007580 uses float constants 17.4 and 2.18 (data at 0x10030544/548); original low-pass routine at 0x1000fec0 performs six sequential one-pole stages. CMX uses cascaded bilinear-transform biquad/first-order sections with tan(pi*f/fs), selectable LR2/LR4 slopes and a distinct filter state. Neither original float constant occurs in the RC1 DLL. Bass redirection is functionally related; the inspected filter design differs. | Medium for routing, lower for filter implementation |
| mixer.rc / component.cpp | Original configuration keys (delay_time, stereobase, upmix_rear, upmix_center, upmix_invrear, upmix_rear_low_use, upmix_rear_low_freq, upmix_rear_low, downmix_rear, downmix_center, delay_use_dist, downmix_front) absent as ASCII/UTF16 in RC1. Original distinctive UI strings Stereoimage width and Advanced Limiter tip absent. CMX DSP GUID 507e1239-e3b1-4c91-9e19-0da86cf23971 is present in RC1 and absent in original DLL. | Lower, not cleared |
| spectral.hpp 7–65, hybrid.hpp, height.hpp | Inspected iterative radix-2 FFT, Hann-window STFT, frequency masks and overlap-add, latency-aligned matrix/FFT blending, and separate height extraction. No matching original implementation established; generic algorithms require normal source provenance review. Hybrid calls Matrix; improvements to Matrix must be tested in Hybrid as well. | Lower apart from shared Matrix/routing concepts |
| neural_mix.hpp, neural_quad.hpp, hud.hpp | Selected declarations identify independent stem routing, quad vocal extraction, and custom HUD. No original counterpart established. Separate dependency and model licensing review applies. | Lower, partial inspection |

## Binary comparison

Compared original and RC1 PE .text sections (183726 and 305546 bytes) using exact 64-byte seeds at original offsets every 16 bytes, excluding low-diversity seeds, then expanding exact runs in both directions. One distinct run of 230 bytes (including alignment padding) was found: original VA 0x10029dca and RC1 VA 0x100483ca. Disassembly of the shared block shows signed multiword integer division/remainder with sign correction; consistent with a compiler runtime helper, not a surround DSP routine. Runtime attribution is an inference from the instructions, not a verified license statement. No other exact run was detected by this sampled method. This is not semantic clone detection; changed compilation or rewritten derived code can evade exact matching.

Exact printable string intersections (minimum eight characters) in .rsrc were limited to common manifest markup, msctls_trackbar32 and Subwoofer. .rdata/.data shared strings chiefly identify Windows APIs, foobar2000 SDK/PFC exceptions and common runtime strings. These are not evidence of copying an original custom UI. This comparison does not establish that all graphic resources or short strings differ.

## Recommended next action

Document the Matrix behavior as a functional specification grounded in standard audio DSP references, then have an independent reviewer/implementer compare or replace the narrowly identified base routing as needed. Preserve parameter names, preset schema and expected channel output; do not cosmetically rename or reformat code and claim that this resolves rights questions. Cover all parameter combinations, stereo/quad, bass and Hybrid's shared path with regression tests and differential outputs. A rewrite using the same prior reverse-engineering material is not a clean-room process. Review pre-Git history and original terms, obtain qualified rights review if necessary, and check the Matrix Mixer original separately when available. Do not infer permission from a nonresponse. No DSP edits were made in this review.

Legal context: WIPO Copyright Treaty articles 2 and 4 distinguish ideas/methods/math from protected expression and protect computer programs. https://www.wipo.int/edocs/mdocs/diplconf/en/crnr_dc/crnr_dc_94.html . This engineering screening does not resolve applicable reverse-engineering terms or all distribution rights.

Conclusion: no direct copied proprietary DSP fragment was identified by this limited screening; the conventional Matrix base and bass routing remain the focused provenance review targets. No claim of independent legal clearance, no public release, and no functionality removed.
