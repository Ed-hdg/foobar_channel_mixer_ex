# Channel Mixer Extended — first public Windows x86 release

DRAFT — v1.0 (private Windows x86 validation build). No public v1.0 tag or release has been created. RC1 passed CI and archive inspection; the v1.0 build with updated credits passed fresh CI and archive inspection (run 48481171963). The project initiator confirmed the requested v1.0 runtime smoke checks; remaining detailed validation and distribution clearance are pending.

A configurable spatial audio DSP for foobar2000, initiated, directed and tested by Ed Delgado, with AI-assisted development. Expand stereo and quadraphonic recordings into immersive multichannel PCM.

## Features

- Matrix, Spectral FFT and Hybrid (default) engines.
- Surround 5.1 and 5.1.4 factory presets.
- Interactive Spatial Mixer, channel levels, trims, mute/solo, live preview and playback-synchronized meters.
- Quad input configuration, selectable height extraction, bass management and JSON presets.
- Native / Stereo bypass.
- Optional experimental Neural engine based on Demucs, with Instrument Spatial Mixer, Instrument FX, Direct/Extracted FX, Channel FX, Neural Quad Enhancement and integrated CUDA diagnostics. The Neural engine and its controls remain available experimentally for existing compatible Workers. The optional installer update is deferred and no public installer is included in the initial distribution.

## Installation

1. Use the **32-bit (x86)** edition of foobar2000 for Windows.
2. Download the tested .fb2k-component from the final GitHub release assets.
3. Preferences > Components > Install; restart foobar2000.
4. Preferences > Playback > DSP Manager; add Channel Mixer Extended.
5. Select Hybrid and the appropriate surround preset. Start at low listening volume.

No CUDA-capable GPU, Python or Demucs needed for Matrix, FFT or Hybrid.

## Known limitations

- 64-bit foobar2000 is not supported in this first release.
- 5.1.4 PCM playback requires a compatible output path, channel mapping and hardware. This is not a Dolby Atmos encoder.
- Neural is experimental and requires the separate CMX Neural Extension, a compatible NVIDIA CUDA GPU and driver. CPU-only inference and AMD/Intel GPU backends are not supported by the current implementation. The external Worker uses 64-bit Python even with 32-bit foobar2000. Real-time performance and VRAM requirements depend on the hardware and model; no universal minimum has been validated. The legacy development installer contains a known vulnerable dependency (PyTorch 2.5.1, CVE-2025-32434). Its public distribution is deferred; the experimental label does not resolve this vulnerability.
- The exact tested host version and final known issues will be filled after candidate testing.

## Credits

Project initiated, directed and tested by Ed Delgado. Special thanks to Skipyrich, original author of Channel Mixer and Matrix Mixer, and their contributors. The functionality and concepts of these components inspired this project. OpenAI ChatGPT assisted the development, debugging and refinement.

## Planned release assets

- foo_channel_mixer_ex.fb2k-component (Windows x86)
- SHA256SUMS.txt (package checksum)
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

