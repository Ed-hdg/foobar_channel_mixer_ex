# Original mixer provenance — release decision record

Status: unresolved. This is an engineering record, not a legal opinion.

## Evidence

- Channel Mixer (foo_channel_mixer) and Matrix Mixer (foo_dsp_mm) are credited to Skipy Rich.
- Earlier development included examination of the Channel Mixer 0.9.6.7 x86 binary, followed by a new C++ implementation. The existence of new source code does not by itself establish independent authorship of every routine.
- The public historical listings and forum thread identify the plugins but do not establish an applicable source license or permission for the proposed distribution.
- Do not include original binaries, decompiled listings or copied assets in public artifacts unless redistribution rights are established.

## Inspection of original supplied files (2026-12-10, Peru local date)

- Original supplied `foo_channel_mixer.dll`: 239104 bytes, SHA-256 `e8454ca5ee865a9ee3ea52fd5a10254c04afa566f6d9c219fc0c94014cbdd8d3`. Embedded strings identify version 0.9.6.7, copyright Skipyrich, author contact `skipyrich@mail.ru` and historical website `http://www.skipyrich.com/`. The inspected copyright-related strings do not establish redistribution permission. The historical email is an explicit author-published contact in the supplied binary; present deliverability and ownership have not been confirmed.
- The supplied SDK.zip includes sdk-license.txt, pfc-license.txt and libPPUI-license.txt, consistent with the notices in the RC1 package. The SDK license is distinct from the original mixer terms. No original mixer distribution license was supplied in these files.
- The current Hydrogenaudio Channel Mixer listing confirms version and developer but leaves its license field blank. The historical Matrix Mixer thread identifies Skipyrich; it does not establish a license in the inspected evidence.
- Do not upload the original DLL to the repository as a result of this review.

## Follow-up (2026-12-10)

The developer reports that the author has not responded to the licensing inquiry. No permission is inferred. A limited technical comparison is documented in [MIXER_PROVENANCE_AUDIT.md](MIXER_PROVENANCE_AUDIT.md); the release-branch README records its findings and limits, attribution and a rights-holder concern policy. The draft inquiry below is retained as a record of the proposed wording, not a verified sent-email transcript. Final licensing and redistribution decision remain unresolved.

## Resolution

1. Recover original distribution archives and any accompanying copyright notices or terms. Compare the actual material used with the current implementation and document any reused expression, not merely similar functionality.
2. Seek written clarification from the original rights holder if necessary. Verify the recipient rather than guessing contact information.
3. If permission cannot be established, obtain qualified legal review of the documented provenance or independently replace affected material using public specifications and review the replacement.
4. Only after clearance, choose a license for the CMX-owned source. The project initiator selected The Unlicense on 2026-12-10 for cleared project-owned material, subject to all third-party conditions and non-waivable rights. Do not apply it to third-party code or model weights.
5. Confirm pinned WTL notices, SDK altered-version notices and repository history before public visibility.

## Draft inquiry — not sent

Subject: License clarification for Channel Mixer and Matrix Mixer

Hello,

I am developing Channel Mixer Extended, a new foobar2000 spatial audio DSP. The project was inspired by your Channel Mixer and Matrix Mixer plugins. Early development included examination of the original Channel Mixer binary to understand its behavior, followed by a C++ implementation. The project also credits your work.

Could you clarify the original licensing and redistribution terms for those plugins? In particular, are there conditions or permissions relevant to publishing the new implementation and distributing its compiled component, if any protected material from the original work is present? I would appreciate any license text or written clarification you can provide.

Thank you for your work and your time.

Ed Delgado

## References

- https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Components/Channel_Mixer_(foo_channel_mixer)
- https://foobar2000.club/wiki/foobar2000/plugins_nonofficial6
- https://foobar2000.club/forum/viewtopic.php?t=1171
- [Third-party review](THIRD_PARTY.md)

The private x86 build may continue to be validated, but public distribution is not cleared by this record. Neural installer security is a separate gate.
