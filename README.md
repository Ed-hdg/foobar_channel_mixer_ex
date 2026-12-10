# Channel Mixer Extended

**Advanced spatial audio DSP for foobar2000**

[![Release](https://img.shields.io/badge/release-v1.0%20Beta-blue)](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/tag/Beta-1)
![Platform](https://img.shields.io/badge/Windows-x86-0078D4)
![Languages](https://img.shields.io/badge/C%2B%2B%20%2F%20Python-gray)

Transform stereo and quadraphonic recordings into immersive 5.1 and 5.1.4 surround sound with advanced spatial processing, interactive channel mixing and optional AI-powered instrument separation.

**[Download v1.0 Beta](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/tag/Beta-1)** · **[User Guide](docs/USER_GUIDE.md)** · [Changelog](CHANGELOG.md)

Supports 32-bit (x86) foobar2000 on Windows. Matrix, Spectral FFT and Hybrid work without Python or a CUDA GPU. Neural is available for experimental testing through the optional [CMX Neural Extension Beta](#optional-neural-worker).

The component is currently a beta. See [license status](#license-status) for the outstanding distribution and licensing review.


## Interface preview

The screenshots below are from development version **0.9.4a** and show example settings, not necessarily factory defaults. The final release may differ.

**Hybrid — 5.1.4 Spatial Mixer**

![Hybrid 5.1.4 Spatial Mixer](docs/screenshots/spatial-mixer-hybrid.webp)

**Engine — conventional processing and optional Neural Extension**

![Hybrid Engine](docs/screenshots/engine-hybrid.webp)

**Neural — independent instrument routing (experimental)**

![Neural Direct instrument sends](docs/screenshots/instrument-direct.webp)

See the [user guide](docs/USER_GUIDE.md) for the remaining interface views.

## Features

- Matrix, Spectral FFT and Hybrid (default) processing engines.
- Optional experimental Neural engine (requires a compatible NVIDIA CUDA GPU and the separate CMX Neural Extension) using Demucs, with 4/6-stem separation for stereo and vocal center extraction for quad.
- Interactive Spatial Mixer with channel trims, solo/mute, live preview and playback-synchronized meters.
- Configurable quad input handling, height extraction, bass management, per-group processing and JSON presets.
- Neural availability indicator that detects the registered Worker without starting Python or CUDA.

This is an upmixer, not a Dolby Atmos encoder. The 5.1.4 PCM output requires an audio output path and hardware that support the corresponding channels. The component is not endorsed by foobar2000 or Dolby.

## Install

The [v1.0 beta release package (.fb2k-component)](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/download/Beta-1/foo_channel_mixer_ex.1.fb2k-component) is installed from **Preferences > Components > Install** in foobar2000. Restart, then add Channel Mixer Extended from **Preferences > Playback > DSP Manager**. Start with Hybrid and an appropriate factory preset. Avoid stacking other upmixers. Start at low listening volume.

The conventional engines (Matrix, Spectral FFT and Hybrid) do not require a CUDA GPU, Python, PyTorch or Demucs. The first public release targets **32-bit (x86) foobar2000 on Windows only**. A 64-bit Windows operating system can run the 32-bit player; the DLL cannot be loaded by a 64-bit foobar2000 process. x64 component development is deferred until after the first public x86 release.

## 5.1.4 height-channel playback (Windows)

For the supported home-theater spatial output setup, install the separate [Spatial Audio Output (foo_out_spatial)](https://www.foobar2000.org/components/view/foo_out_spatial) component by Case. It uses the Microsoft Spatial Sound API, supports 32-bit foobar2000, and requires Windows 10 version 1703 or later. It is not bundled with CMX.

1. Install Spatial Audio Output via Preferences > Components and restart foobar2000.
2. Connect a compatible AVR or sound system via HDMI. In Windows, enable a supported spatial sound format on that output device (for example, Dolby Atmos for home theater, using Dolby Access when required).
3. In foobar2000 Preferences > Playback > Output, select the Spatial Audio Output device corresponding to that HDMI endpoint.
4. In CMX, select Hybrid and the Surround 5.1.4 factory preset. Verify all four physical height speakers individually using the Spatial Mixer at a low listening level.

CMX generates ten-channel PCM (5.1.4); it is not a Dolby Atmos encoder and does not create native Atmos objects. Windows and the selected spatial renderer handle the downstream rendering. Standard output paths may not carry the height channels; unsupported channels may be dropped. If the system does not support height playback, use the Surround 5.1 preset instead. Spatial Audio Output is not required for ordinary 5.1 playback.

## User guide

See the [English user guide](docs/USER_GUIDE.md) for setup, engine selection, speaker mapping, parameters, presets and troubleshooting. The guide covers the v1.0 beta; screenshots illustrate earlier development builds and further validation is pending.

## Build from source

1. Install Visual Studio 2026 with Desktop development with C++, MSVC v145 x86/x64, C++ ATL and Windows SDK. Install WTL headers compatible with the foobar2000 SDK in its include search path (this project's existing setup places them under `SDK/`). WTL is not bundled here.
2. Run `BUILD_X86_v145.cmd` from the repository root. Expected output: `SDK/foobar2000/foo_channel_mixer_ex/Release/foo_channel_mixer_ex.dll`.
3. Test the component on Windows. Run `PACKAGE_X86.cmd` to create `dist/foo_channel_mixer_ex.fb2k-component` from that DLL. Packaging is not a substitute for a successful clean build.

The included SDK and import libraries come from the supplied development archive and retain their original notices. See [third-party notices](docs/THIRD_PARTY.md).

## Optional Neural Worker

**CMX Neural Extension 0.9.4b — Beta**

The optional extension enables AI-powered 4/6-stem instrument separation, Instrument Spatial Mixer, Direct/Extracted FX, Channel FX and Neural Quad Enhancement. It is not required for Matrix, Spectral FFT or Hybrid.

### Requirements

- Compatible NVIDIA GPU with CUDA support and a compatible NVIDIA driver.
- 64-bit Python 3.11 for the external Worker, even when foobar2000 is 32-bit.
- No separate CUDA Toolkit installation is required by the beta installer. CPU-only inference and AMD/Intel GPU backends are not supported.
- Real-time performance depends on the GPU, driver, model and available VRAM. No universal minimum GPU or VRAM requirement has been validated.

### Experimental beta download

**Security notice:** This legacy development beta uses PyTorch 2.5.1, affected by [CVE-2025-32434](https://github.com/pytorch/pytorch/security/advisories/GHSA-53q9-r3pm-6pq6). It is not security-cleared or recommended for ordinary use. The beta package is provided for informed experimental evaluation only. Prefer an isolated test environment, avoid untrusted model files, and do not assume these precautions eliminate the vulnerability. A dependency and model-loading security update has been investigated but is not yet validated or available.

**[CMX Neural Extension 0.9.4b — experimental beta download](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/download/Beta-1/CMX_Neural_Extension_0.9.4b.zip)**

The ZIP is now attached to the v1.0 GitHub Release and is not subject to the temporary Actions artifact expiration. See the [extension development guide](neural/README.md) for its installation and management documentation. Existing compatible Workers do not need to be reinstalled.

The currently attached component was built before the repository move. Its **Get extension...** button may still open the former repository; use the download link above instead. The current source points to this repository. A rebuilt component is needed for the button change to reach the release binary.

Feedback about compatibility, processing performance and reproducible issues is welcome through [GitHub Issues](https://github.com/Ed-hdg/foobar_channel_mixer_ex/issues). Do not upload personal paths, private audio or unsanitized logs.

## Development status

Portable C++ regression tests and MSVC x86 builds run in GitHub Actions. The integrated v0.9.4c build passed CI and the developer reported successful functional validation. The private v1.0-rc1 candidate retains those audio functions; only version metadata, documentation, Neural information navigation and release packaging have changed. Candidate CI passed (eight regression suites, sanitizers and MSVC x86); the original development repository records package validation. The developer confirmed the corrected Neural download link. The v1.0 version-number build uses the same DSP as RC1; its fresh CI and package integrity checks passed (run 48481171963); the project initiator confirmed the requested runtime smoke checks for version/credits, personal presets, Hybrid 5.1.4 and Neural. Remaining detailed checks and release clearance are pending. See [draft release notes](docs/RELEASE_NOTES_X86.md). See [release checklist](docs/RELEASE_CHECKLIST.md) and [development history](CHANGELOG.md).

## Credits

Project initiated, directed and tested by Ed. Special thanks to Skipyrich, original author of Channel Mixer (`foo_channel_mixer`) and Matrix Mixer (`foo_dsp_mm`), and their contributors. The functionality and concepts of these components inspired this project.

Developed with the assistance of OpenAI ChatGPT (design, implementation, debugging and refinement).

## Code origin and acknowledgments

Channel Mixer Extended is a C++ implementation inspired by the functionality and concepts of Channel Mixer (`foo_channel_mixer`) and Matrix Mixer (`foo_dsp_mm`), originally developed by Skipyrich. It introduces additional DSP architecture, spectral processing, height-channel generation, neural audio separation and an interactive user interface.

Early development included examination of the original Channel Mixer binary. A limited comparative technical review found no evidence of directly copied proprietary DSP code. The review did not have access to the original C++ source or Matrix Mixer binary; it does not establish independent authorship of every routine or legal clearance. See the [technical provenance review](docs/MIXER_PROVENANCE_AUDIT.md).

## License status

The repository contains [The Unlicense](LICENSE), intended solely for project-owned material for which the relevant rights holders can lawfully grant these permissions. It does not relicense the foobar2000 SDK, third-party code, dependencies, model weights, or material with unresolved ownership or redistribution rights. Existing third-party licenses and notices remain applicable. See [third-party notices](docs/THIRD_PARTY.md) and the [licensing review](docs/LICENSE_PROPOSAL.md). Public availability does not establish redistribution permission or resolve the outstanding provenance review.
