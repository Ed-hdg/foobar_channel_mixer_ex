# Proposed project licensing — private review draft

Status: **historical licensing proposal and outstanding scope review.** The public distribution copy now contains the standard [Unlicense text](../LICENSE). Its intended scope is limited to project-owned material for which rights holders can lawfully grant permission; it does not cover third-party or unresolved material. This document itself grants no license and does not establish rights clearance. The remaining steps below are retained as review requirements.

## Proposed license

- SPDX identifier: Unlicense.
- Selected by the project initiator on 2026-12-10; the intent is unrestricted reuse without mandatory personal attribution.
- No project-specific personal copyright notice or attribution requirement is proposed. Keep existing third-party copyright and license notices. The dedication applies only to rights the relevant rights holders can lawfully relinquish.
- Canonical unmodified license text: https://unlicense.org/ ; https://spdx.org/licenses/Unlicense.html.
- On approval, place the complete standard Unlicense text in LICENSE for the cleared project-owned portions, with a separate scope and third-party notices file. Preserve all required existing notices. Do not replace SDK or dependency licenses.

The Unlicense dedicates covered material to the public domain to the extent legally possible and provides broad permission to use, copy, modify, publish and distribute it, including commercially, without a mandatory personal attribution condition. Its standard text disclaims warranties and liability. It cannot relinquish third-party rights or legally non-waivable rights, and does not establish that all current material is eligible for dedication.

## Proposed file scope (not clearance)

| Path / material | Intended treatment |
|---|---|
| SDK/foobar2000/foo_channel_mixer_ex/ project-authored DSP and UI source, tests and resources | The Unlicense only for independently owned or otherwise cleared code; review SDK-derived scaffolding and the Matrix/bass routines identified in the provenance audit separately |
| Project-authored build/packaging scripts, documentation and screenshots | The Unlicense where rights are established; exclude third-party material and preserve applicable notices |
| neural/ project-authored worker and management scripts | The Unlicense only for cleared code; third-party Python libraries and models remain under their own terms; legacy installer distribution is deferred |
| SDK/ outside the CMX component directory | Original foobar2000 SDK, pfc, libPPUI and other applicable terms; no blanket dedication or relicensing |
| WTL obtained by CI, pinned revision 011be908a1122e7bc9fd1106ecc48f22f5f86f00 | MS-PL, preserve complete applicable license and notices, including source-distribution requirements; compiled distribution must comply with MS-PL |
| Demucs, PyTorch, TorchAudio, NumPy, soundfile and dependencies/model weights | Separate upstream licenses and model terms; do not relicense or imply permission |
| Original Channel Mixer / Matrix Mixer code and binaries | Excluded; no permission established; do not distribute original material |

This is a path-level proposal, not a per-file license audit. The existence of a file under a proposed path does not establish ownership. AI-assisted development is disclosed; it is not a substitute for reviewing authorship and third-party rights.

## Before adoption and publication

1. Confirm rights to the proposed source scope, focusing on Matrix routing and bass management in MIXER_PROVENANCE_AUDIT.md. The limited technical screening and unanswered author inquiry do not resolve legal questions.
2. Review the complete public source tree and relevant Git history, including the SDK and any old installers, binary inputs, logs, personal paths, and third-party files. Keep nonpublic material private; do not assume removing it from the current tree removes it from history.
3. Verify license obligations for the final binary, including MS-PL and SDK terms. Keep the original notices and identify altered SDK project files. Add the adopted project license to the package only after approval; verify archive contents and checksum on the final build.
4. Adopt the unmodified Unlicense text for the confirmed project-owned scope, with an explicit third-party exclusion and separate notices. No license grant for unresolved portions. If necessary obtain qualified legal review or permission and/or independently replace affected routines before distribution.
5. Record the exact validated source commit and public artifact, confirm runtime checks, and prepare a private draft release. Do not attach or recommend the legacy Neural installer publicly. Retain existing Neural engine functionality; x64 remains deferred.

References: [The Unlicense](https://unlicense.org/), [MS-PL](https://opensource.org/license/ms-pl), [third-party notices](THIRD_PARTY.md), [provenance review](PROVENANCE_REVIEW.md), [focused engineering screening](MIXER_PROVENANCE_AUDIT.md), [release checklist](RELEASE_CHECKLIST.md).

This is a proposed licensing plan, not legal advice, permission, or a final LICENSE file.
