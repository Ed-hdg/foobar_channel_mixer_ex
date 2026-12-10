# Channel Mixer Extended — first public Windows x86 release

v1.0 Beta — Windows x86. The current distribution repository uses the [Beta-1 release](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/tag/Beta-1). RC1 passed CI and archive inspection; the v1.0 build with updated credits passed fresh CI and archive inspection (run 48481171963). The project initiator confirmed the requested v1.0 runtime smoke checks; remaining detailed validation and distribution clearance are pending.

A configurable spatial audio DSP for foobar2000, initiated, directed and tested by Ed Delgado, with AI-assisted development. Expand stereo and quadraphonic recordings into immersive multichannel PCM.

## Features

- Matrix, Spectral FFT and Hybrid (default) engines.
- Surround 5.1 and 5.1.4 factory presets.
- Interactive Spatial Mixer, channel levels, trims, mute/solo, live preview and playback-synchronized meters.
- Quad input configuration, selectable height extraction, bass management and JSON presets.
- Native / Stereo bypass.
- Optional experimental Neural engine based on Demucs, with Instrument Spatial Mixer, Instrument FX, Direct/Extracted FX, Channel FX, Neural Quad Enhancement and integrated CUDA diagnostics. The Neural engine and its controls remain available experimentally for existing compatible Workers. The legacy optional installer 0.9.4b is attached as an experimental beta; its security update is not yet validated.

## Installation

1. Use the **32-bit (x86)** edition of foobar2000 for Windows.
2. Download the x86 .fb2k-component from [Beta-1 Releases](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/tag/Beta-1).
3. Preferences > Components > Install; restart foobar2000.
4. Preferences > Playback > DSP Manager; add Channel Mixer Extended.
5. Select Hybrid and the appropriate surround preset. Start at low listening volume.

No CUDA-capable GPU, Python or Demucs needed for Matrix, FFT or Hybrid.

## Known limitations

- 64-bit foobar2000 is not supported in this first release.
- 5.1.4 PCM playback requires a compatible output path, channel mapping and hardware. This is not a Dolby Atmos encoder.
- Neural is experimental and requires the separate CMX Neural Extension, a compatible NVIDIA CUDA GPU and driver. CPU-only inference and AMD/Intel GPU backends are not supported by the current implementation. The external Worker uses 64-bit Python even with 32-bit foobar2000. Real-time performance and VRAM requirements depend on the hardware and model; no universal minimum has been validated. The legacy development installer contains a known vulnerable dependency (PyTorch 2.5.1, CVE-2025-32434). It is currently attached to Beta-1 for experimental evaluation; it is not recommended for ordinary use. The experimental label does not resolve this vulnerability. See the [security notice](https://github.com/Ed-hdg/foobar_channel_mixer_ex#optional-neural-worker).
- The exact tested host version and final known issues will be filled after candidate testing.

## Credits

Project initiated, directed and tested by Ed Delgado. Special thanks to Skipyrich, original author of Channel Mixer and Matrix Mixer, and their contributors. The functionality and concepts of these components inspired this project. OpenAI ChatGPT assisted the development, debugging and refinement.

## Current release assets

- `foo_channel_mixer_ex.1.fb2k-component` (Windows x86), SHA-256 `31ac1d64794e5eb2a5cad90d3313d3a28c4890e7e64cf62eddc5c968fbb8435f`.
- `CMX_Neural_Extension_0.9.4b.zip` (optional legacy beta), SHA-256 `9a6bd818e4de7a503ecc1da2e4f6d6ddf8a579c5876a6b531894504faddb5d10`.
- The current component asset predates the repository move; the updated Get extension link is in current source, not this binary.
- Third-party notices included in the component archive, including notices collected from the pinned WTL checkout (verified in RC1; recheck the v1.0 archive).
- Corresponding source revision, subject to license/provenance review.

No bundled Python runtime, neural checkpoints, audio captures or private logs.

## 5.1.4 height-channel playback (Windows)

For the supported home-theater spatial output setup, install the separate [Spatial Audio Output (foo_out_spatial)](https://www.foobar2000.org/components/view/foo_out_spatial) component by Case. It uses the Microsoft Spatial Sound API, supports 32-bit foobar2000, and requires Windows 10 version 1703 or later. It is not bundled with CMX.

1. Install Spatial Audio Output via Preferences > Components and restart foobar2000.
2. Connect a compatible AVR or sound system via HDMI. In Windows, enable a supported spatial sound format on that output device (for example, Dolby Atmos for home theater, using Dolby Access when required).
3. In foobar2000 Preferences > Playback > Output, select the Spatial Audio Output device corresponding to that HDMI endpoint.
4. In CMX, select Hybrid and the Surround 5.1.4 factory preset. Verify all four physical height speakers individually using the Spatial Mixer at a low listening level.

CMX generates ten-channel PCM (5.1.4); it is not a Dolby Atmos encoder and does not create native Atmos objects. Windows and the selected spatial renderer handle the downstream rendering. Standard output paths may not carry the height channels; unsupported channels may be dropped. If the system does not support height playback, use the Surround 5.1 preset instead. Spatial Audio Output is not required for ordinary 5.1 playback.

