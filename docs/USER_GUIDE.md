# Channel Mixer Extended — User Guide

**Windows x86 • v1.0 Beta**

Project initiated, directed and tested by Ed Delgado. This guide describes the v1.0 beta, which incorporates the Engine controls from v0.9.4a. The real interface screenshots are from version 0.9.4a. They show example settings, not factory defaults, and do not establish a successful CUDA diagnostic. The beta is publicly visible; remaining validation and distribution rights review are documented in the repository.

## 1. Requirements and installation

- Windows and the 32-bit (x86) edition of foobar2000. A 64-bit Windows installation can run the 32-bit player, but 64-bit foobar2000 cannot load this x86 component.
- A compatible multichannel output device and speaker system for surround playback.
- For 5.1.4 playback with the documented Windows spatial audio setup, install [Spatial Audio Output (foo_out_spatial)](https://www.foobar2000.org/components/view/foo_out_spatial) by Case separately. Enable the supported Windows spatial format for the HDMI endpoint (e.g. Dolby Atmos for home theater) and choose the corresponding Spatial Audio Output device in foobar2000.
- Matrix, Spectral FFT and Hybrid require no CUDA GPU, Python or Neural Extension.
- Neural is optional and experimental. It requires a compatible **NVIDIA CUDA GPU**, compatible driver, and separate external 64-bit Python Worker. The current implementation has no CPU-only or AMD/Intel GPU inference backend. No universal minimum GPU or VRAM requirement has been established. The legacy beta installer has a known vulnerable PyTorch dependency; see the [Neural security notice](https://github.com/Ed-hdg/foobar_channel_mixer_ex#optional-neural-worker) before considering experimental evaluation. It is not recommended for ordinary use.

Download the x86 .fb2k-component from [Beta-1 Releases](https://github.com/Ed-hdg/foobar_channel_mixer_ex/releases/tag/Beta-1). Install it using **Preferences > Components > Install**, restart foobar2000, then add **Channel Mixer Extended** in **Preferences > Playback > DSP Manager**. Open its configuration. Avoid stacking upmixers. Begin at low listening volume.

### First listening session

1. Select Hybrid (default) on Engine.
2. Select Surround 5.1 for a six-channel setup or Surround 5.1.4 if the spatial output path and four height speakers are available.
3. Clear Native / Stereo bypass if you intend to upmix.
4. Play a stereo track. Open Spatial Mixer and check the output channels and levels. Use Solo at low volume to verify physical channel mapping, then clear Solo/Mute.
5. Leave headroom and the linked limiter enabled where appropriate. Save a personal preset with Export preset JSON.

CMX produces multichannel PCM, not an encoded Dolby Atmos bitstream or native Atmos objects. Windows and the downstream renderer handle spatial output. The LFE signal is not a replacement for AVR speaker calibration, crossover settings or room correction.

## 2. Engine and factory presets

![Hybrid Engine and factory presets](screenshots/engine-hybrid.webp)

| Engine | Processing | When to use |
|---|---|---|
| Matrix | Channel sums, differences and filters; no instrument separation | Low-delay conventional upmix |
| Spectral FFT | Frequency-dependent coherence and phase-based extraction | More frequency-selective spatial processing; window latency |
| Hybrid (default) | Time-aligned Matrix and FFT, with separate blend weights by speaker group | General listening and initial setup |
| Neural (experimental) | Demucs separation plus instrument routing and spatial FX | Experimental stem-based mixing on supported CUDA hardware |

Hybrid controls blend Matrix (0%) with FFT (100%) independently for Center / Front / LFE, Surround, Top Front and Top Rear. These blends are not master volume controls.

Engine also includes three factory presets:

- **Surround 5.1** — conventional six-channel output, no generated heights.
- **Surround 5.1.4** — conventional ten-channel output with four height channels.
- **5.1.4 Neural (experimental)** — six-stem Stereo Reference Standard configuration.

The first two preserve a selected conventional engine; if Neural was selected they switch to Hybrid. Quad input settings are preserved when loading factory presets. The Neural preset requires the external Worker.

**Native / Stereo bypass** is a separate switch, not a fourth preset. It preserves the input format without upmixing. **Extra pair widths (FFT)** enables additional width processing on applicable spectral paths; the Neural legacy equivalent is hidden while Channel FX is enabled. **Reset all...** replaces the configuration with the factory Hybrid 5.1.4 settings. Export your settings first.

## 3. Input and channel layout

![Input controls in Neural mode, including advanced Quad options](screenshots/input-neural.webp)

| Label | Meaning |
|---|---|
| FL / FR | Front left / right |
| C or FC | Front center |
| LFE | Low-frequency effects |
| SL / SR | Surround left / right |
| BL / BR | Back left / right (native layout dependent) |
| TFL / TFR | Top front left / right |
| TRL / TRR | Top rear left / right |

Stereo can be expanded to 5.1 or 5.1.4. Native quad 4.0 can retain its rear pair and gain a generated center and optional bass/height output. Other native multichannel formats generally retain their layout; trims, monitoring and explicitly enabled native processing may still apply. Do not confuse native routing with the explicit Native / Stereo bypass switch.

Input controls:

- **Extract center from native quad 4.0:** enable quad processing. When off, native four-channel material is not reconstructed by the quad route.
- **Auto detect silent FC/LFE in 5.0 / 5.1:** detects nearly silent filler channels over about three active seconds. Returns to native routing when real center/LFE content is detected.
- **Force Quad (discard original FC/LFE):** only for known quad material packaged in a larger container. It can discard real center/LFE content; leave off for normal native surround recordings. The example screenshot shows Force Quad enabled for a specific configuration, not a recommended default.
- **Generate LFE from native 5.0:** creates an LFE while preserving the original center; requires Enable subwoofer.
- Native bass sources select which available channels feed the generated LFE (FL, FR, C, BL/SL, BR/SR).
- Native 5.1 height expansion is separately opt-in in Input; requires Height to be enabled.

Neural-only quad controls are described in section 10.

## 4. Spatial Mixer

![Hybrid Master view during 5.1.4 playback](screenshots/spatial-mixer-hybrid.webp)

The Spatial Mixer is the primary place to set speaker group levels and per-channel trims. Group gain scales the group after mixing; individual trims adjust a single channel in dB. A neutral trim is 0 dB; a neutral group level is 100%. Use group levels rather than attempting to set legacy internal group gain fields.

In the graphical mixer, click a speaker to select it, Ctrl-click to add a selection, double-click for Solo, right-click for Mute, and use the wheel to adjust gain. Open Spatial Mixer opens a floating adjustment window. Clear all audition controls when finished.

- **Master:** output meters after the applicable processing, master trims and limiter.
- **Direct / Extracted FX:** instrument buses in Neural mode, before Channel FX. These are not final speaker-output meters.
- **Front delta:** conventional-engine diagnostic that auditions the difference between the original front signal and processed fronts. Disable it for normal listening.
- **Enable linked sample-peak limiter:** controls peaks across channels together to preserve balance. Ceiling is entered in tenths of dBFS (-10 means -1 dBFS); Release is in milliseconds. It is not a true-peak limiter.
- **Meter offset (visual only):** aligns the visualization with audible playback. Positive values delay the display; negative values advance it if history permits. Reset offset restores 0 ms. It does not delay the audio.

## 5. Conventional front, center and surrounds

### Front/C

![Front and center controls](screenshots/front-center.webp)

Stereo width controls the L/R difference: 0% mono, 100% neutral, larger values widen the image. Center removal subtracts part of the extracted common signal from FL/FR; start conservatively to avoid hollow fronts. Adaptive center uses channel similarity in Matrix; Center selectivity determines how strongly dissimilar material is rejected from center. Headroom reduces generated mix level before summation (-6 dB is approximately half amplitude).

### Surround

![Surround controls](screenshots/surround.webp)

Front in rear / Rear in front mix content across front and surround groups. Rear width adjusts L/R difference in the surround pair. Rear separation blends differential extraction toward individual L/R feeds; high values may copy more centered vocals behind the listener. Rear bass adds filtered front bass into the surrounds; Rear bass cutoff sets the filter frequency. Invert surrounds reverses polarity, not distance or delay.

### C bands

![Center extraction and removal weights](screenshots/center-bands.webp)

Enable multiband center extraction for independent extraction and removal weights in six bands: below 60 Hz, 60–250 Hz, 250–500 Hz, 500–2000 Hz, 2–5 kHz and above 5 kHz. Extraction weights determine contribution to the center; removal weights determine the fraction of Center removal applied to each band. Zero excludes a band from that operation.

### Spatial

![Spatial effects and frequency weights](screenshots/spatial.webp)

Surround frequency weights control generated surround content in the same six bands, not the EQ of native rear channels. Decorrelation mixes all-pass filtered material to diffuse the image. Ambience bias favors lateral material over common content. Transient protection reduces spatial extraction on fast attacks. High settings may affect imaging or phase; use moderate adjustments.

## 6. Subwoofer

![Subwoofer configuration](screenshots/subwoofer.webp)

Enable subwoofer generates an LFE signal where the selected route supports it. Sub cutoff controls the generated LFE low-pass frequency; the 12 dB/oct option selects a shallower slope instead of 24 dB/oct. The LFE level is adjusted in Spatial Mixer. Bass redirection (stereo only) separates low-frequency content from the lower speaker channels and combines it into the LFE. Avoid redundant bass filtering if the AVR already handles the crossover.

For quad or native 5.0, selected bass sources feed the generated LFE without removing their low-frequency content. Disabling LFE generation does not disable hardware bass management. Native LFE is retained unless an explicit route such as Force Quad discards it.

## 7. Height, Height FX and Height EQ

![Height output switch](screenshots/height.webp)

**Enable 5.1.4 output** requests four generated height channels on the supported route. Use Spatial Audio Output and a compatible physical layout. Top front/rear group levels and individual height trims are adjusted in Spatial Mixer.

Height FX controls:

![Advanced height extraction controls](screenshots/height-fx.webp)

| Parameter | Purpose |
|---|---|
| Advanced height processing | Enables the advanced Matrix height extraction path |
| Extraction | Scales extracted height material |
| Removal | Subtracts extracted material from the lower channels; 0% preserves it |
| Width | Stereo width of each height pair; FFT needs applicable extra pair width processing |
| Separation | Matrix: moves differential extraction toward direct lower-channel content |
| Decorrelation | Matrix all-pass diffusion |
| Ambience / Adaptive ambience | Suppresses common content, optionally based on similarity |
| Transient protect | Reduces height extraction on attacks |
| High pass / LP | Controls low/high-frequency content of heights; LP 20 kHz disables low-pass |
| Front / rear balance | Negative attenuates rear heights, positive attenuates front heights |

![Height EQ frequency steering](screenshots/height-eq.webp)

Height EQ (frequency steering) applies six independent frequency-band weights to generated heights. 0% removes the band from height extraction and 100% retains it. Start by reducing unnecessary low-frequency content for small height speakers. These controls do not change the AVR crossover.

## 8. Spectral and Residual

![Spectral FFT controls](screenshots/spectral.webp)

Available with Spectral FFT or Hybrid.

- **FFT size:** 0=1024, 1=2048, 2=4096, 3=8192 samples. Larger windows improve frequency resolution at the expense of time resolution and latency.
- **Center selectivity:** stronger L/R similarity requirements for center extraction.
- **Rear differential blend:** more weight on L-R rather than lateral residual.
- **Top front / rear extraction:** scale each spectral height contribution.
- **Direct / diffuse contrast:** differentiates coherent lateral material and diffuse content between upper pairs.
- **Coherence smoothing:** stabilizes estimates; higher values react more slowly.
- **Residual:** Top Front recovery and Top Rear recovery restore selected lateral material omitted by spectral masks. Center guard protects centered material during recovery.

![Residual recovery controls](screenshots/residual.webp)

The spectral window adds buffering. Seek, track transitions and changing engines or FFT sizes may interrupt playback briefly.

## 9. Neural engine (experimental)

![Neural Engine, Worker installation detected (not a CUDA test)](screenshots/engine-neural.webp)

Only use a reviewed, compatible Worker. Current development dependency pins are not a public security endorsement. Do not install untrusted checkpoints. See the separate [Neural development documentation](../neural/README.md). The first public conventional DSP release need not include the Neural installer.

The Engine availability indicator checks the registration, Python executable and Worker file. **Installation detected is not a successful CUDA test.** Refresh rechecks files without launching Python. Get extension... opens the project's Neural information section in current source builds. The currently attached Beta-1 binary predates the repository move and may open the former repository; use the [current Neural information section](https://github.com/Ed-hdg/foobar_channel_mixer_ex#optional-neural-worker) instead. Test connection... runs both Demucs model diagnostics in a separate console using the registered Worker, when diagnose.py is installed. Stop playback, select Hybrid, apply the preset, then reopen Engine before running the test. Do not resume playback until the console is closed. A result appears in Engine after the console exits. The manager also provides a diagnostic.

HTDemucs 6 stems adds guitar and piano; uncheck to use four stems (drums, bass, other, vocals). Residual represents the reconstruction remainder rather than another independent instrument model. Fixed Reference streaming uses six seconds of context and two-second hops. This is not a promise of exact end-to-end latency or glitch-free real-time playback. Worker reuse reduces some startup cost, but seek can restart it.

With Neural selected, conventional controls not used by the neural route are hidden. A missing or failed Worker invokes the documented front-only stereo fallback (quad uses its original bed plus Matrix heights). Select Hybrid manually for conventional surround processing; fallback is not an automatic full Hybrid upmix.

![Neural Master view during 5.1.4 playback](screenshots/spatial-mixer-neural.webp)

### Instrument Spatial Mixer

![Direct instrument sends — vocals](screenshots/instrument-direct.webp)

Each stem can have independent speaker sends, Solo and Mute. Direct routes the source estimate; Extracted FX routes additional spatially extracted material. The sum of several stems can increase peaks; monitor Master and leave headroom. Guitar and piano require the six-stem model. Residual helps preserve material not reconstructed by the estimated stems.

![Extracted FX instrument sends — vocals](screenshots/instrument-extracted-fx.webp)

### Instrument FX

![Instrument FX — vocals with Dual bus enabled](screenshots/instrument-fx.webp)

Select an instrument to edit its own settings. Enable spatial extraction computes additional lateral content from that stem, without rerunning Demucs.

| Parameter | Purpose |
|---|---|
| Method | 0 Matrix, 1 FFT, 2 Hybrid |
| FFT | 0=1024, 1=2048, 2=4096, 3=8192 |
| Lateral extraction | Scales extracted FX |
| Center protection | FFT rejection of common L/R content |
| Front lateral removal / Subtract extraction | Legacy: removes lateral material from fronts; Dual bus: subtracts a fraction of filtered FX from the stem before Direct sends |
| Extraction width | Width of extracted signal, not Direct |
| Hybrid FFT blend | Matrix at 0%, FFT at 100% |
| Extraction HP / LP | Filter extracted material only; 0 Hz disables each filter |
| Transient protection | Reduces FX on attacks |
| FX Gain | Post-extraction gain; 0 dB neutral |

Dual bus routing uses independent Direct and Extracted FX sends and audition controls in the mixer. With Dual bus off, legacy Direct level, Surround FX send, Top front/rear FX send, Rear crossfeed and Additional center send are used. Delta (FX difference) is for legacy audition; in Dual bus use Extracted FX Solo. Reset instrument FX restores the selected instrument's FX parameters, not other instruments or speaker sends.

### Channel FX

![Neural Channel FX — front pair](screenshots/channel-fx.webp)

Neural stereo only. Applied after summing stems and before master trims/limiter. Choose Front, Surround, Top Front, Top Rear or Center and enable Channel FX. Each group has width, HP and LP (0 Hz off), low/mid/high EQ (0 dB neutral) and decorrelation. EQ crossover points are 250 Hz and 2500 Hz. Width and decorrelation are not available for mono center. Reset the selected group without resetting all groups. Instrument meters are pre-Channel FX; Master includes the processing.

## 10. Neural Quad Enhancement

In Input, enable quad processing and Neural Quad Enhancement. Demucs four-stem analysis uses only FL/FR to estimate a mono vocal center. The native rear pair is retained; no second inference is used for heights. Front vocal subtraction defaults to 0%, preserving the front vocal signal, independently of the center level. Increasing subtraction may weaken front vocals. FFT heights uses 2048-point spectral extraction from each pair; uncheck for Matrix heights. This is a different route from full stereo instrument mixing.

## 11. Editing and presets

Live preview applies changes during playback; buffering can delay their audible effect. OK commits the current settings, Cancel restores the original preset. Reset tab resets that page only (Engine returns to Hybrid), whereas Reset all replaces every page. Individual Reset controls affect their own parameter.

Export preset JSON saves editable mix settings, including the engine. It does not export model weights, the Worker environment or meter offset. Import validates the entire compatible JSON before replacing settings; malformed, out-of-range or incomplete presets are rejected. Back up working presets before editing/importing. Older compatible schemas migrate; do not manually change schema numbers. The current JSON schema is 10 and host binary preset schema is 22.

## 12. Troubleshooting

| Symptom | Check |
|---|---|
| Component cannot install | Confirm 32-bit foobar2000; install the .fb2k-component from Beta-1 Releases. If using a CI artifact instead, extract its outer ZIP first. |
| Only fronts play | Disable Native / Stereo bypass, choose Hybrid, check input layout and Solo/Mute, confirm the multichannel endpoint. If Neural failed, use Hybrid. |
| No heights | Select 5.1.4, enable heights, install Spatial Audio Output, check Windows spatial format and speaker mapping. |
| Weak or excessively bright heights | Check group gain and trims, height filters and extraction; do not compensate a missing output route by raising gain. |
| Clipping | Reduce headroom/group gains as appropriate; enable linked sample-peak limiter. Check the AVR and downstream processing as well. |
| Meter lag | Adjust visual offset; it does not affect sound. |
| Neural unavailable | Verify NVIDIA CUDA GPU/driver, registration and real diagnostic. File detection alone is insufficient. |
| Neural underruns or startup delays | Reduce GPU contention, check model/inference timing and VRAM; use Hybrid for reliable conventional playback. |
| Native center disappears | Disable Force Quad for ordinary 5.1 material. |
| Preset import rejected | Use a complete exported preset with supported schema and valid numeric ranges. |

For issue reports provide the CMX and foobar2000 versions, engine, input rate/channel layout, selected output and reproduction steps. Include sanitized logs and a preset if relevant, not private music or personal paths.

## 13. Credits and limitations

Project initiated, directed and tested by Ed Delgado. Special thanks to Skipyrich, original author of Channel Mixer and Matrix Mixer, and their contributors. The functionality and concepts of these components inspired this project. OpenAI ChatGPT assisted development. Spatial Audio Output is a separate component by Case. CMX is not endorsed by foobar2000 or Dolby. See [third-party notices](THIRD_PARTY.md) and [release checklist](RELEASE_CHECKLIST.md).

This is a documentation draft, not a public release. Final Windows playback verification and licensing review remain pending. The x64 component is explicitly deferred.
