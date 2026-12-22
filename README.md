# TAPUCHIPS DELAY EFFECT — Model TC-70

Multi-Stage Stereo Audio Effect Plugin built with **C++20**, **JUCE 8**, and **CMake** targeting **Windows 64-bit (x64) VST3**.

## Signal Chain Architecture

Audio is processed through a real-time-safe, 5-stage serial stereo pipeline with host BPM synchronization (`AudioPlayHead`, 120 BPM fallback), DC blocking, and output soft-clipping protection:

1. **Stage 1 — Octave-Up Quarter-Note Delay** *(toggled by `DELAY CHAIN`)*
   - BPM-synced 1/4 note stereo delay with +12 semitone (+1 octave) pitch shift in the delay path, ~38% stereo feedback, all-pass diffusion (~18%), serial bandpass (300 Hz HP / 6 kHz LP), input-triggered ducking, and ~30% wet mix.
2. **Stage 2 — Core Pitch + Bitcrush + Air EQ + Auto-Pan** *(always active unless `BYPASS` is ON)*
   - **Granular Pitch Shifter:** Driven by `EFFECT` with a steepening power curve (`0.0` → `+12.0` semitones at `7.0`, accelerating smoothly to `+24.0` semitones at `10.0`), 50 ms Hann-windowed dual-head phase-correlated granular delay shifter with transparent bypass at `0.0`.
   - **Inverted Bitcrusher:** Driven inversely by `EFFECT` (`16.0` bits at `0.0` down to `1.00` bit at `10.0`), 100% pure bit-depth quantization, native sample rate, 0% dither, DC blocking, and adaptive gain compensation.
   - **High-Shelf Air EQ:** 2nd-order High-Shelf (+4.5 dB @ 4.5 kHz).
   - **Free-Running Stereo Auto-Panner:** Unsynced sine LFO with adjustable **PAN RATE** (`0.10 Hz` – `10.00 Hz`, default `2.314 Hz`), 100% depth, +6.00 dB pan law.
3. **Stage 3 — Dynamic Bouncing Echoes** *(toggled by `DELAY CHAIN`)*
   - BPM-synced rhythmic stereo multi-tap bouncing delay (1/8 note grid, 100% L / 200% R + decaying stutter taps), ~45% feedback, ~30% stereo cross-feedback, dual LFO-modulated resonant bandpass filters, ~35% wet mix.
4. **Stage 4 — Mid-Focused Space Reverb** *(toggled by `DELAY CHAIN`, send controlled by `REVERB IN`)*
   - Adjustable **REVERB IN** send (`0%` – `100%`, default `100%`), mid-focused stereo feed, 180 Hz Low-Cut, 4.5 kHz High-Cut, 15 ms pre-delay, 60% room size, 85% diffusion, 25% tail modulation, 2.0 s decay, 45% HF damping, dry unity + 35% early reflections + 30% lush tail.
5. **Stage 5 — Tempo-Synced Filtered Delay Tail** *(toggled by `DELAY CHAIN`)*
   - BPM-synced 3/16 note stereo delay with subtle L/R offset, ~80% width, ~45% feedback, 3.8 kHz low-pass + analog `tanh` saturation in the feedback loop, ~38% wet mix.

### Master Output & Leveling
- **AUTO GAIN:** Input-referenced RMS volume leveling toggle (`ON` by default) that automatically compensates multi-stage buildup so perceived loudness stays steady as you sweep **DRY / WET** from `0%` to `100%` without pumping delay or reverb tails.

## Building on Windows (x64)

```powershell
cmake -B build -A x64 -DJUCE_BUILD_EXTRAS=OFF -DJUCE_BUILD_EXAMPLES=OFF
cmake --build build --config Release --target TAPUCHIPS_DELAY_EFFECT_VST3 --parallel
```

The compiled VST3 bundle is output to:
`build/TAPUCHIPS_DELAY_EFFECT_artefacts/Release/VST3/TAPUCHIPS DELAY EFFECT.vst3`

## GitHub Actions CI/CD

Push to `main` or trigger the **Build Windows x64 VST3** workflow manually to download `TAPUCHIPS-DELAY-EFFECT-Win64-VST3.zip` directly from the Actions Artifacts tab.
