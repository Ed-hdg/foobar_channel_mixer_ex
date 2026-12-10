# Publication exposure review — 2026-12-10

Private review. Do not change repository visibility yet.

## Branch and file inventory

GitHub recursive tree API returned complete trees for all eight branch tips at review time: ci/windows-x86 (712 blobs), feature/neural-engine-controls (717), feature/neural-installer (717), feature/neural-management (720), feature/neural-security (722), feature/x64 (718), main (720), and release/x86-preparation (746 at commit 17f96594a72c8c05a9621cee37d77f4041c575ab). Across these tips there were 787 distinct blob IDs before this audit workflow was added. Name/size screening found only three binary-library candidates: SDK/foobar2000/shared/shared-ARM64EC.lib, shared-Win32.lib, shared-x64.lib. No original mixer DLL, build DLL, audio, model weight, virtual environment, private-key filename or obvious archived installer was identified by that screening. This is not a content-level clearance.

The release tree contains 19 intended UI screenshots and test_results.txt. The latter contains seven plain PASS summary lines, not a private build log. Selected current documentation, installer scripts, build entry point and project settings were screened for common secret formats and hard-coded personal paths; no matching lines in the selected files. Project include paths are relative; MSBuild UserRootDir references are standard property expressions, not a hard-coded user path. Screenshot contents and other resources still need privacy review.

The commit listing from each of the eight branch heads returned 120 unique reachable commits before this audit workflow was added; no list exceeded 100 entries. Initial commit is README-only; branch-tip inventories and commit messages do not prove all historical blobs are safe. A separate private workflow now walks all locally reachable commits and blobs, looks for suspicious file names, binary signatures, oversized files, several common secret formats and absolute user paths, and reports only path/category/object identifiers, not matched values. Run https://github.com/Ed-hdg/foo_channel_mixer_ex/actions/runs/48479911716 . Run completed successfully: 121 reachable commits, 838 unique blobs, 750 unique paths, 0 large blobs excluded by the size threshold, 0 file candidates and 0 text candidates under the implemented rules. This is a negative pattern-screening result, not comprehensive secret detection or rights clearance. It does not cover all GitHub-retained objects, external LFS content, image content, secret formats or server-side metadata.

## Existing releases and Actions artifacts

Repository is private. Releases API returned:
- Draft release id 476109780, asset foo_channel_mixer_ex.dll (491520 bytes).
- Existing published prerelease tag pre-release, release id 476112354, asset channel_mixer_ex_v0.9.3b_github_draft.zip (1274275 bytes). Neither asset has recorded downloads in the fetched metadata. Contents not yet reviewed; neither is the approved v1.0 artifact.

Actions API returned 126 nonexpired artifacts across two pages at review time: 31 x86 packages, 1 dual x86/x64 package, 46 x86 build logs, 1 other build log, 44 Neural 0.9.4b installer packages and 3 Neural 0.9.4 installer packages. Counts are a point-in-time snapshot, and new runs can generate more. These include legacy dependencies with a known vulnerability and private build outputs. Do not assume a visibility change automatically revokes these objects. Current release branch installer workflow guards packaging on private repository status; old branch workflows and current README private download links also require review.

## Disposition before public release

1. Inspect automated history screening results and manually review each candidate. If a genuine credential is found, revoke/rotate it before any cleanup. Do not expose matched values.
2. Review existing release asset contents and decide whether to archive offline/remove obsolete release assets and private Actions artifacts before changing visibility. Preserve the exact validated RC1 package and checksum privately; do not delete the working Neural installation or development branches. Repository owner must perform release/artifact deletion if connector write operations are unavailable.
3. Remove or replace public-facing links to legacy private Neural downloads before a public release, and avoid public installer builds from old refs. Keep experimental Neural DSP functionality and diagnostics.
4. Review repository author metadata, screenshots, old PRs/branches, tags, LFS and retained history, and all public source/binary distribution terms. Consider a separately reviewed distribution snapshot if the development repository cannot be safely made public. Do not rewrite history or delete releases without owner approval.
5. Final license and rights review remain open; this inventory is not legal clearance.

No release assets, branches, artifacts, history, DSP source, or repo visibility were changed during this review.
