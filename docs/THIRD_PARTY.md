# Third-party notices and release rights review

## SDK and build dependencies

- foobar2000 2.x SDK: the repository's `SDK/sdk-license.txt` permits source and binary redistribution under its stated conditions. Preserve copyright, conditions and disclaimer in source distributions and do not imply endorsement.
- pfc and libPPUI: `SDK/pfc/pfc-license.txt` and `SDK/libPPUI/libPPUI-license.txt` allow redistribution with their notices and restrictions; identify altered source versions.
- The current x86 packaging script copies all three notices into the component archive. Retain them.
- WTL: external build dependency; CI obtains upstream revision `011be908a1122e7bc9fd1106ecc48f22f5f86f00`. The exact pinned revision's Notes/MS-PL.txt and header notices were inspected in the actual RC1 package. MS-PL requires retention of copyright, patent, trademark and attribution notices; source distributions of WTL portions must include its license and compiled distributions must use a compliant license. Review final licensing terms and any additional applicable notices before release. https://wtl.sourceforge.io/ ; https://github.com/Win32-WTL/WTL .

## Original mixers: open provenance question (release blocker)

Channel Mixer (foo_channel_mixer) and Matrix Mixer (foo_dsp_mm) by Skipy Rich are credited. Historical development records describe static disassembly of Channel Mixer 0.9.6.7 x86 before a new C++ implementation was written. The initial project README describes a new independent DSP core, not a copy of the original DLL. These records are not proof that every part of the new implementation is free of protected expression or that the original analysis was authorized. No original source license or express permission has been established; Matrix Mixer source reuse has not been established either.

References:
- https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Components/Channel_Mixer_(foo_channel_mixer)
- https://foobar2000.club/forum/viewtopic.php?t=1171
- https://www.linuxfoundation.org/licensebestpractices

Before public release, verify the original files/terms and document which material was used. If needed obtain permission from the rights holder or arrange an independent replacement of affected routines and review the applicable law. Do not claim clean-room development or rights clearance from the present evidence. Credits alone do not grant redistribution rights. Preserve the author's attribution.

## Focused provenance screening (2026-12-10)

The [technical audit](MIXER_PROVENANCE_AUDIT.md) found no evidence of directly copied proprietary DSP code in the examined portions of Channel Mixer and CMX RC1. It was limited by the lack of original source and Matrix Mixer binary, and does not establish legal clearance. The developer reports that an inquiry to the original author received no reply. The README records these limitations and a rights-holder concern policy. Neither attribution nor an offer to remove material grants permission. The project license remains unselected pending review.

## Optional Neural extension

The current development installer downloads PyTorch, torchaudio, Demucs, NumPy, soundfile and transitive dependencies. No environment or weights are bundled. Review package licenses and model terms separately. PyTorch 2.5.1 is affected by CVE-2025-32434; the public installer is blocked until a compatible maintained stack and model provenance have been reviewed and tested. https://github.com/advisories/GHSA-53q9-r3pm-6pq6

## Review update (2026-12-09, Peru local date)

- The WTL mirror describes MS-PL; SourceForge lists both CPL 1.0 and MS-PL across the project history. The RC1 artifact 16368485632 was downloaded and inspected. WTL-Notes_MS-PL.txt, WTL-header-notices.txt and WTL-revision.txt (011be908a1122e7bc9fd1106ecc48f22f5f86f00) are present. The complete MS-PL text confirms the exact revision's license. SDK, pfc and libPPUI notices are also present. Final source and binary licensing/provenance clearance remains outstanding. Do not substitute a license from an older mirror. https://sourceforge.net/projects/wtl/ ; https://github.com/Win32-WTL/WTL .
- Demucs upstream source is MIT licensed (https://github.com/facebookresearch/demucs/blob/main/LICENSE). Confirm model weight terms and dependency licenses independently; no model weights are bundled.
- A search of historical Channel Mixer / Matrix Mixer listings and the original Matrix Mixer forum thread did not establish a source license or explicit redistribution permission. The Hydrogenaudio listing has no usable license information. Availability of old downloadable binaries is not proof of source-code rights. See https://foobar2000.club/wiki/foobar2000/plugins_nonofficial6 and https://foobar2000.club/forum/viewtopic.php?t=1171 .
- Record separately: original binary examination, independently implemented mathematical methods, any copied/adapted expressive code, resources and documentation. Review the original inputs and development history before asserting that no protected expression was reused. If unresolved, request permission or obtain a qualified rights review. Do not state that this is a clean-room implementation.
- Private PR #7 proposes Neural 0.9.4d with PyTorch 2.15.0, TorchAudio 2.11.1, CUDA 13.2, explicit restricted loading and fixed upstream model URLs. CI and real CUDA validation remain pending. Model digests and transitive dependency advisories are not yet cleared. The conventional DSP algorithms remain unchanged. PR #7 is deferred; the existing private Worker remains supported. Do not publish the old Neural installer or this candidate as a public-ready package.

## Project license

The public distribution copy includes [The Unlicense](../LICENSE), intended only for project-owned material for which the relevant rights holders can lawfully grant the permissions. The license does not cover third-party or unresolved material. The historical [licensing proposal](LICENSE_PROPOSAL.md) records the outstanding rights and scope review; adding LICENSE does not establish ownership or redistribution clearance. Preserve all applicable third-party notices. A release of the conventional x86 DSP alone does not remove the provenance blocker. This document records an engineering review, not a legal opinion.
