# GitHub release staging — Windows x86

Private preparation only. The proposed release is not created, tagged or published by this document.

## Legacy release disposition

Repository release metadata reviewed on 2026-12-10:
- Draft ID 476109780, title foo_channel_mixer_ex, single DLL asset ID 858390554, 491520 bytes, SHA-256 fd1108c61888c42bbce47da77fb11e5917b7a0bc5ca92d9ffbed8baf0c1413c5, recorded download count 0.
- Existing release ID 476112354, tag pre-release, title foo_channel_mixer_ex 0.9.3b, ZIP asset ID 858455588, 1274275 bytes, SHA-256 961847cfb47e4ea429bd3638a2de20b1f9f3935f6c6fb1f2683c48949cd08484, recorded download count 0. The tag is named pre-release, but GitHub prerelease flag is false.

Metadata is not contents verification. The current GitHub connection supports release metadata reads but not downloading these private release assets or creating/deleting releases, uploading release assets, or deleting Actions artifacts. The owner should archive the two legacy assets offline, verify their checksums and inspect their contents before deleting the obsolete releases. Preserve the original repository and history; do not delete development branches or tags without separate review. The working local Neural Worker is unaffected. No deletion was performed by the assistant. On follow-up, the owner reported completion and the releases API returned an empty list. Offline backup contents and the status of old tags have not been independently verified.

## Verified private RC1 archive

- Version: 1.0-rc1, Windows x86.
- Source commit: 7ee06aba7a8db2e6cbc8046b4d09823e758b3d39.
- CI: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48475938883
- Artifact: https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48475938883/artifacts/16368485632
- SHA-256 of inner .fb2k-component: 27ee7968dcf8b0ec05723cb77b2c3f3c4b05847807ce09bb0f8bebc04ce59cc4.
- Actual ZIP integrity and x86 PE machine 0x014c rechecked. Archive contains component DLL, SDK/pfc/libPPUI licenses, THIRD_PARTY.md and three WTL notices. The RC1 archive is unchanged. Archive renamed for identification only when exported separately.
- Retain this candidate privately. It must not be mislabeled as final v1.0.

## Proposed GitHub release draft

Tag: v1.0 (proposed, not created). Title: Channel Mixer Extended v1.0 — Windows x86.

Target: exact final approved source commit, not main by default. A private build with version metadata 1.0 is being prepared on the release branch; final target remains pending. The final version metadata, packaging, adopted applicable license and final source snapshot must be verified together. Do not tag RC1 as v1.0; changing version metadata or bundled notices requires a fresh candidate build, checksum and smoke test.

Assets for the eventual final release: foo_channel_mixer_ex-1.0-x86.fb2k-component and SHA256SUMS.txt. Attach only after validation and rights clearance; SDK/WTL notices and adopted project licensing terms must be included as applicable. Use RELEASE_NOTES_X86.md as the basis for the final release description. No legacy Neural installer, logs, audio, weights, private diagnostic reports or unsupported architecture binaries.

## Owner actions

Open https://github.com/Ed-hdg/foo_channel_mixer_ex/releases to archive obsolete assets and review releases. In Actions, archive required private artifacts and remove or allow expiration of legacy artifacts before making any distribution public. Before changing visibility, also review old branches/PRs and source links to the legacy installer. A separate public distribution repository can preserve private development history without exposing old assets, but does not resolve code rights. Do not publish merely because a draft exists.

Remaining gates: project rights and licensing, original Matrix provenance, remaining RC1 host verification, public-content and metadata review. Preserve all four engines and all DSP functionality. x64 and public Neural installer remain deferred.

## v1.0 validation archive (private, not final release)

CI run 48481171963 succeeded for source commit 4e15563b83c907a0c972cc39917165a62b5b8d9c. Artifact 16370758400 was downloaded and inspected. Inner package SHA-256: `31ac1d64794e5eb2a5cad90d3313d3a28c4890e7e64cf62eddc5c968fbb8435f`. The DLL is x86 and includes updated credits; third-party notices are present. The project initiator confirmed the requested v1.0 runtime smoke checks (version/credits, preset retention, Hybrid 5.1.4 and Neural). Remaining detailed validation and final adoption of The Unlicense for cleared code remain pending. Preserve this exact archive privately; if licensing notices change, rebuild/repackage and validate the new hash.

## Existing private v1.0 release

Release 476229473 is titled Channel Mixer Extended beta v1.0, with tag v1.0 pointing to merge commit b107025c5b00ad0bea06bad281b5de68b764dd79. GitHub reports draft=false and prerelease=false, but the repository remains private. The sole asset is foo_channel_mixer_ex.fb2k-component (221080 bytes), with reported SHA-256 31ac1d64794e5eb2a5cad90d3313d3a28c4890e7e64cf62eddc5c968fbb8435f, matching the validated package. No separate checksum asset is attached. The owner should mark this beta as a prerelease if desired. Main README legacy download links were removed in b4ad438027645431c24030048d6724aa55b12160; the existing tag retains its older snapshot, so review it before any public distribution. This does not change the validated binary or resolve the rights gate.
