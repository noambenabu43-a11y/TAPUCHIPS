#pragma once

#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace tapuchips
{

inline constexpr double kPi    = 3.14159265358979323846;
inline constexpr double kTwoPi = 6.28318530717958647692;

struct StereoFrame
{
    float left  = 0.0f;
    float right = 0.0f;
};

inline float sanitizeSample(float x) noexcept
{
    if (!std::isfinite(x) || std::abs(x) < 1.0e-20f)
        return 0.0f;
    return x;
}

inline float softClip(float x) noexcept
{
    return std::tanh(x);
}

// Transparent safety soft-limiter: linear below ~0.82 (-1.7 dBFS), smooth knee approaching 0.98
inline float safetyLimit(float x) noexcept
{
    x = sanitizeSample(x);
    constexpr float threshold = 0.82f;
    constexpr float ceiling   = 0.98f;
    const float ax = std::abs(x);
    if (ax <= threshold)
        return x;

    const float excess = ax - threshold;
    const float span   = ceiling - threshold;
    const float shaped = threshold + span * std::tanh(excess / span);
    return (x >= 0.0f) ? shaped : -shaped;
}

// ============================================================================
// First-order DC Blocker (real-time safe)
// ============================================================================
class DcBlocker
{
public:
    void prepare(double sampleRate, float cutoffHz = 12.0f) noexcept
    {
        const double sr = std::max(sampleRate, 8000.0);
        coeff = static_cast<float>(std::clamp(1.0 - (kTwoPi * cutoffHz / sr), 0.990, 0.9998));
        reset();
    }

    void reset() noexcept
    {
        x1 = 0.0f;
        y1 = 0.0f;
    }

    float process(float x) noexcept
    {
        const float y = x - x1 + coeff * y1;
        x1 = x;
        y1 = sanitizeSample(y);
        return y1;
    }

private:
    float coeff = 0.998f;
    float x1    = 0.0f;
    float y1    = 0.0f;
};

// ============================================================================
// Direct Form II Transposed Biquad Filter (real-time safe)
// ============================================================================
class BiquadFilter
{
public:
    void reset() noexcept
    {
        z1 = 0.0f;
        z2 = 0.0f;
    }

    void setLowPass(double sampleRate, double freqHz, double q = 0.70710678) noexcept
    {
        const double sr = std::max(sampleRate, 8000.0);
        const double fc = std::clamp(freqHz, 20.0, sr * 0.45);
        const double w0 = kTwoPi * fc / sr;
        const double cs = std::cos(w0);
        const double sn = std::sin(w0);
        const double alpha = sn / (2.0 * std::max(q, 0.1));

        const double a0 = 1.0 + alpha;
        b0 = static_cast<float>(((1.0 - cs) * 0.5) / a0);
        b1 = static_cast<float>((1.0 - cs) / a0);
        b2 = static_cast<float>(((1.0 - cs) * 0.5) / a0);
        a1 = static_cast<float>((-2.0 * cs) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setHighPass(double sampleRate, double freqHz, double q = 0.70710678) noexcept
    {
        const double sr = std::max(sampleRate, 8000.0);
        const double fc = std::clamp(freqHz, 20.0, sr * 0.45);
        const double w0 = kTwoPi * fc / sr;
        const double cs = std::cos(w0);
        const double sn = std::sin(w0);
        const double alpha = sn / (2.0 * std::max(q, 0.1));

        const double a0 = 1.0 + alpha;
        b0 = static_cast<float>(((1.0 + cs) * 0.5) / a0);
        b1 = static_cast<float>((-(1.0 + cs)) / a0);
        b2 = static_cast<float>(((1.0 + cs) * 0.5) / a0);
        a1 = static_cast<float>((-2.0 * cs) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setBandPass(double sampleRate, double freqHz, double q = 1.8) noexcept
    {
        const double sr = std::max(sampleRate, 8000.0);
        const double fc = std::clamp(freqHz, 30.0, sr * 0.45);
        const double w0 = kTwoPi * fc / sr;
        const double cs = std::cos(w0);
        const double sn = std::sin(w0);
        const double alpha = sn / (2.0 * std::max(q, 0.1));

        const double a0 = 1.0 + alpha;
        b0 = static_cast<float>(alpha / a0);
        b1 = 0.0f;
        b2 = static_cast<float>(-alpha / a0);
        a1 = static_cast<float>((-2.0 * cs) / a0);
        a2 = static_cast<float>((1.0 - alpha) / a0);
    }

    void setHighShelf(double sampleRate, double freqHz, double gainDb, double slope = 0.70710678) noexcept
    {
        const double sr = std::max(sampleRate, 8000.0);
        const double fc = std::clamp(freqHz, 40.0, sr * 0.45);
        const double A  = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * fc / sr;
        const double cs = std::cos(w0);
        const double sn = std::sin(w0);
        const double alpha = (sn / 2.0) * std::sqrt((A + 1.0 / A) * (1.0 / std::max(slope, 0.1) - 1.0) + 2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double a0 = (A + 1.0) - (A - 1.0) * cs + twoSqrtAAlpha;
        b0 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cs + twoSqrtAAlpha)) / a0);
        b1 = static_cast<float>((-2.0 * A * ((A - 1.0) + (A + 1.0) * cs)) / a0);
        b2 = static_cast<float>((A * ((A + 1.0) + (A - 1.0) * cs - twoSqrtAAlpha)) / a0);
        a1 = static_cast<float>((2.0 * ((A - 1.0) - (A + 1.0) * cs)) / a0);
        a2 = static_cast<float>(((A + 1.0) - (A - 1.0) * cs - twoSqrtAAlpha) / a0);
    }

    float process(float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = sanitizeSample(b1 * x - a1 * y + z2);
        z2 = sanitizeSample(b2 * x - a2 * y);
        return sanitizeSample(y);
    }

private:
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
    float a1 = 0.0f, a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

// ============================================================================
// Power-of-Two Fractional Delay Line with Cubic Hermite Interpolation
// ============================================================================
class FracDelayLine
{
public:
    void prepare(int maxDelaySamples)
    {
        int size = 1;
        const int required = std::max(maxDelaySamples + 16, 64);
        while (size < required)
            size <<= 1;

        buffer.assign(static_cast<size_t>(size), 0.0f);
        mask = size - 1;
        writeIdx = 0;
    }

    void reset() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        writeIdx = 0;
    }

    void push(float sample) noexcept
    {
        buffer[static_cast<size_t>(writeIdx)] = sanitizeSample(sample);
        writeIdx = (writeIdx + 1) & mask;
    }

    // Reads sample delayed by delaySamples relative to the most recently pushed sample
    float read(float delaySamples) const noexcept
    {
        const float maxD = static_cast<float>(mask - 4);
        const float d = std::clamp(delaySamples, 1.0f, maxD);

        // writeIdx points to the NEXT slot to write, so most recent sample is at writeIdx - 1
        const float readPos = static_cast<float>(writeIdx - 1) - d;
        const int i1 = static_cast<int>(std::floor(readPos));
        const float frac = readPos - static_cast<float>(i1);

        const float y0 = buffer[static_cast<size_t>((i1 - 1) & mask)];
        const float y1 = buffer[static_cast<size_t>(i1 & mask)];
        const float y2 = buffer[static_cast<size_t>((i1 + 1) & mask)];
        const float y3 = buffer[static_cast<size_t>((i1 + 2) & mask)];

        // 4-point Catmull-Rom / cubic Hermite interpolation
        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    int getMaxDelay() const noexcept { return std::max(0, mask - 8); }

private:
    std::vector<float> buffer;
    int mask     = 0;
    int writeIdx = 0;
};

// ============================================================================
// Fixed-Length Schroeder All-Pass Diffuser
// ============================================================================
class AllPassDiffuser
{
public:
    void prepare(int delaySamples, float feedbackGain)
    {
        delayLen = std::max(delaySamples, 1);
        gain = std::clamp(feedbackGain, -0.85f, 0.85f);
        buffer.assign(static_cast<size_t>(delayLen), 0.0f);
        idx = 0;
    }

    void reset() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        idx = 0;
    }

    float process(float x) noexcept
    {
        const float delayed = buffer[static_cast<size_t>(idx)];
        const float y = -gain * x + delayed;
        buffer[static_cast<size_t>(idx)] = sanitizeSample(x + gain * delayed);
        if (++idx >= delayLen)
            idx = 0;
        return sanitizeSample(y);
    }

private:
    std::vector<float> buffer;
    int delayLen = 1;
    int idx      = 0;
    float gain   = 0.5f;
};

// ============================================================================
// Dual-Head Phase-Correlated Hann-Windowed Granular Pitch Shifter
// Zero jitter, exact unity window sum (hann(p) + hann(p + 0.5) == 1.0)
// ============================================================================
class GranularPitchShifter
{
public:
    void prepare(double sampleRate, float grainMs = 50.0f)
    {
        sr = std::max(sampleRate, 8000.0);
        grainSamples = static_cast<float>(std::clamp(grainMs * 0.001 * sr, 128.0, 0.12 * sr));
        delayLine.prepare(static_cast<int>(std::ceil(grainSamples)) + 64);
        reset();
    }

    void reset() noexcept
    {
        delayLine.reset();
        phase = 0.0;
    }

    float process(float x, float semitones) noexcept
    {
        delayLine.push(x);

        const double ratio = std::pow(2.0, static_cast<double>(semitones) / 12.0);
        // Moving delay backwards by (ratio - 1) samples/sample shifts pitch by `ratio`
        const double phaseDelta = (ratio - 1.0) / static_cast<double>(grainSamples);

        phase -= phaseDelta;
        phase -= std::floor(phase); // Wrap cleanly into [0, 1)

        const double p1 = phase;
        double p2 = phase + 0.5;
        if (p2 >= 1.0)
            p2 -= 1.0;

        constexpr float guardSamples = 4.0f;
        const float d1 = guardSamples + static_cast<float>(p1) * grainSamples;
        const float d2 = guardSamples + static_cast<float>(p2) * grainSamples;

        const float w1 = 0.5f * (1.0f - static_cast<float>(std::cos(kTwoPi * p1)));
        const float w2 = 0.5f * (1.0f - static_cast<float>(std::cos(kTwoPi * p2)));

        return delayLine.read(d1) * w1 + delayLine.read(d2) * w2;
    }

private:
    double sr          = 44100.0;
    float grainSamples = 2205.0f;
    double phase       = 0.0;
    FracDelayLine delayLine;
};

// ============================================================================
// STAGE 1: Octave-Up Quarter-Note Delay (Fixed — toggled by DELAY CHAIN)
// BPM-synced 1/4 note, +12 semitones, ~38% feedback, light all-pass diffusion,
// serial bandpass (300 Hz HP + 6 kHz LP), input-triggered ducking, ~30% mix
// ============================================================================
class Stage1OctaveQuarterDelay
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        const int maxDelay = static_cast<int>(std::ceil(sr * 2.5));

        for (int ch = 0; ch < 2; ++ch)
        {
            delayLines[ch].prepare(maxDelay);
            pitchShifters[ch].prepare(sr, ch == 0 ? 48.0f : 52.0f);
            diffusersA[ch].prepare(static_cast<int>(sr * (ch == 0 ? 0.0073 : 0.0089)), 0.18f);
            diffusersB[ch].prepare(static_cast<int>(sr * (ch == 0 ? 0.0137 : 0.0151)), 0.16f);
            hpFilters[ch].setHighPass(sr, 300.0, 0.707);
            lpFilters[ch].setLowPass(sr, 6000.0, 0.707);
            dcBlockers[ch].prepare(sr, 15.0f);
        }

        // Ducking envelope coefficients (~5 ms attack, ~180 ms release)
        envAttack  = static_cast<float>(1.0 - std::exp(-1.0 / (0.005 * sr)));
        envRelease = static_cast<float>(1.0 - std::exp(-1.0 / (0.180 * sr)));

        delayTimeSmoother.reset(sr, 0.04);
        delayTimeSmoother.setCurrentAndTargetValue(static_cast<float>(0.5 * sr));

        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            delayLines[ch].reset();
            pitchShifters[ch].reset();
            diffusersA[ch].reset();
            diffusersB[ch].reset();
            hpFilters[ch].reset();
            lpFilters[ch].reset();
            dcBlockers[ch].reset();
        }
        inputEnv = 0.0f;
    }

    void updateTempo(double bpm) noexcept
    {
        const double safeBpm = std::clamp(bpm, 30.0, 300.0);
        const double quarterSec = std::clamp(60.0 / safeBpm, 0.05, 2.2);
        delayTimeSmoother.setTargetValue(static_cast<float>(quarterSec * sr));
    }

    StereoFrame process(StereoFrame input, float feedGain) noexcept
    {
        const float delaySamples = delayTimeSmoother.getNextValue();

        // Envelope follower on dry input for subtle ducking
        const float peakIn = std::max(std::abs(input.left), std::abs(input.right));
        const float coeff  = (peakIn > inputEnv) ? envAttack : envRelease;
        inputEnv += coeff * (peakIn - inputEnv);
        // Gentle musical ducking (up to ~50% reduction on strong dry transients)
        const float duckGain = 1.0f / (1.0f + inputEnv * 2.2f);

        const float inArr[2] = { input.left * feedGain, input.right * feedGain };
        float wetOut[2] = { 0.0f, 0.0f };

        constexpr float feedback = 0.38f;
        constexpr float wetMix   = 0.30f;

        for (int ch = 0; ch < 2; ++ch)
        {
            const float delayed = delayLines[ch].read(delaySamples);
            // Apply +12 semitone octave shift in the delayed signal path
            const float pitched = pitchShifters[ch].process(delayed, 12.0f);
            // Light all-pass diffusion to soften transients
            const float diffused = diffusersB[ch].process(diffusersA[ch].process(pitched));
            // Serial bandpass EQ (300 Hz HP -> 6 kHz LP)
            const float filtered = lpFilters[ch].process(hpFilters[ch].process(diffused));
            const float cleanFb  = dcBlockers[ch].process(softClip(filtered * 0.92f) / 0.92f);

            // Feed input + conditioned octave-up feedback into quarter-note delay line
            delayLines[ch].push(inArr[ch] + cleanFb * feedback);
            wetOut[ch] = filtered * duckGain;
        }

        return {
            input.left  + wetOut[0] * wetMix,
            input.right + wetOut[1] * wetMix
        };
    }

private:
    double sr = 44100.0;
    std::array<FracDelayLine, 2>        delayLines;
    std::array<GranularPitchShifter, 2> pitchShifters;
    std::array<AllPassDiffuser, 2>      diffusersA;
    std::array<AllPassDiffuser, 2>      diffusersB;
    std::array<BiquadFilter, 2>         hpFilters;
    std::array<BiquadFilter, 2>         lpFilters;
    std::array<DcBlocker, 2>            dcBlockers;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delayTimeSmoother;
    float envAttack  = 0.01f;
    float envRelease = 0.0005f;
    float inputEnv   = 0.0f;
};

// ============================================================================
// STAGE 2: Core Pitch + Inverted Bitcrush + High-Shelf Air EQ + Auto-Pan
// Always active unless global BYPASS is ON
// Strict internal serial order:
//   1) Granular Pitch Shifter (0.0 -> +24.0 st driven by EFFECT)
//   2) Inverted Bitcrusher (16.0 -> 1.00 bit driven inversely by EFFECT)
//   3) Fixed High-Shelf Air EQ (+4.5 dB @ 4.5 kHz)
//   4) Free-Running Stereo Auto-Panner (2.314 Hz Sine, 100% Depth, +6.00 dB Pan Law)
// ============================================================================
class Stage2CoreChain
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);

        for (int ch = 0; ch < 2; ++ch)
        {
            pitchShifters[ch].prepare(sr, 50.0f);
            crushDcBlockers[ch].prepare(sr, 18.0f);
            airEqFilters[ch].setHighShelf(sr, 4500.0, 4.5, 0.707);
        }

        // Free-running sine LFO rate smoother (0.10 .. 10.0 Hz, default 2.314 Hz)
        panRateSmoother.reset(sr, 0.025);
        panRateSmoother.setCurrentAndTargetValue(2.314f);

        // Fast silence gate envelope for clean 1-bit quantization when DAW is idle
        gateAttack  = static_cast<float>(1.0 - std::exp(-1.0 / (0.002 * sr)));
        gateRelease = static_cast<float>(1.0 - std::exp(-1.0 / (0.060 * sr)));

        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            pitchShifters[ch].reset();
            crushDcBlockers[ch].reset();
            airEqFilters[ch].reset();
        }
        panPhase  = 0.0;
        signalEnv = 0.0f;
    }

    void setPanRateHz(float rateHz) noexcept
    {
        panRateSmoother.setTargetValue(std::clamp(rateHz, 0.1f, 10.0f));
    }

    StereoFrame process(StereoFrame input, float effectValue0to10) noexcept
    {
        const float norm = std::clamp(effectValue0to10 * 0.1f, 0.0f, 1.0f);

        // --------------------------------------------------------------------
        // 1. Granular Pitch Shifter (0.00 to +24.00 semitones)
        //    Curved response: k = ln(0.5)/ln(0.7) ~= 1.943358 -> +12.00 st at EFFECT=7.0, +24.00 st at 10.0
        // --------------------------------------------------------------------
        constexpr float kPitchCurveExp = 1.94335823f;
        const float semitones = std::pow(norm, kPitchCurveExp) * 24.0f;
        const float pitchL = pitchShifters[0].process(input.left, semitones);
        const float pitchR = pitchShifters[1].process(input.right, semitones);

        // Transparent unity bypass when EFFECT == 0.0, smooth crossfade across [0.0, 0.02]
        const float pitchWet = std::clamp(norm / 0.02f, 0.0f, 1.0f);
        float sL = input.left  + (pitchL - input.left)  * pitchWet;
        float sR = input.right + (pitchR - input.right) * pitchWet;

        // --------------------------------------------------------------------
        // 2. Bitcrusher (INVERTED: 16.00 bits at 0.0 down to 1.00 bit at 10.0)
        //    Pure bit-depth quantization (Quantize=100%, Native SR, Dither=0%)
        // --------------------------------------------------------------------
        const float peak = std::max(std::abs(sL), std::abs(sR));
        signalEnv += ((peak > signalEnv) ? gateAttack : gateRelease) * (peak - signalEnv);
        // Smooth silence gate prevents 1-bit quantization buzzing on dead silence
        const float activityGate = std::clamp((signalEnv - 0.00025f) / 0.0012f, 0.0f, 1.0f);

        if (norm > 0.0001f)
        {
            const float bits = 16.0f - norm * 15.0f; // 16.0 -> 1.00 bit
            const float halfSteps = std::pow(2.0f, bits - 1.0f);

            auto quantizeSample = [halfSteps, activityGate](float x) noexcept -> float
            {
                const float clamped = std::clamp(x, -1.0f, 1.0f);
                // Mid-riser pure bit-depth quantization: at 1.00 bit -> +/-0.5 square levels
                const float q = (std::floor(clamped * halfSteps) + 0.5f) / halfSteps;
                return q * activityGate;
            };

            const float qL = quantizeSample(sL);
            const float qR = quantizeSample(sR);

            // Smooth entry from 0.0 so EFFECT==0.0 is pristine 32-bit float bypass
            const float crushBlend = std::clamp(norm / 0.01f, 0.0f, 1.0f);
            sL = sL + (qL - sL) * crushBlend;
            sR = sR + (qR - sR) * crushBlend;

            // DC blocking + gentle adaptive output gain compensation at extreme low bits
            sL = crushDcBlockers[0].process(sL);
            sR = crushDcBlockers[1].process(sR);

            // As bits approach 1.0, square-wave RMS rises; compensate smoothly & soft-limit
            const float extremeFactor = std::clamp((4.0f - bits) / 3.0f, 0.0f, 1.0f);
            const float compGain = 1.0f - 0.34f * extremeFactor;
            sL = softClip(sL * compGain * 1.15f) / 1.15f;
            sR = softClip(sR * compGain * 1.15f) / 1.15f;
        }
        else
        {
            // Keep DC blocker state warm without coloring transparent bypass
            (void)crushDcBlockers[0].process(sL);
            (void)crushDcBlockers[1].process(sR);
        }

        // --------------------------------------------------------------------
        // 3. Fixed High-Shelf Air EQ (+4.5 dB @ 4.5 kHz)
        // --------------------------------------------------------------------
        sL = airEqFilters[0].process(sL);
        sR = airEqFilters[1].process(sR);

        // --------------------------------------------------------------------
        // 4. Free-Running Stereo Auto-Panner
        //    Sine wave, variable Rate (default 2.314 Hz), 100% Depth, +6.00 dB Pan Law
        // --------------------------------------------------------------------
        const float panRateHz = panRateSmoother.getNextValue();
        const float lfo = static_cast<float>(std::sin(kTwoPi * panPhase));
        panPhase += static_cast<double>(panRateHz) / sr;
        if (panPhase >= 1.0)
            panPhase -= std::floor(panPhase);

        // panPos in [0.0 (Hard L) .. 0.5 (Center) .. 1.0 (Hard R)]
        const float panPos = 0.5f * (lfo + 1.0f);
        // +6.00 dB linear pan law: unity (0 dB) at center (0.5), +6.00 dB at full L/R extremes
        constexpr float plus6dB = 1.99526231f;
        const float panGainL = (1.0f - panPos) * plus6dB;
        const float panGainR = panPos * plus6dB;

        return {
            safetyLimit(sL * panGainL),
            safetyLimit(sR * panGainR)
        };
    }

private:
    double sr       = 44100.0;
    double panPhase = 0.0;

    float gateAttack  = 0.01f;
    float gateRelease = 0.001f;
    float signalEnv   = 0.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> panRateSmoother;
    std::array<GranularPitchShifter, 2> pitchShifters;
    std::array<DcBlocker, 2>            crushDcBlockers;
    std::array<BiquadFilter, 2>         airEqFilters;
};

// ============================================================================
// STAGE 3: Dynamic Bouncing Echoes (Fixed — toggled by DELAY CHAIN)
// BPM-synced 1/8 note grid (100% L / 200% R) + decaying bouncing multi-taps,
// ~45% feedback + ~30% stereo cross-feedback, dual LFO-modulated resonant
// bandpass filters, ~35% internal mix
// ============================================================================
class Stage3BouncingEchoes
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        const int maxDelay = static_cast<int>(std::ceil(sr * 3.0));

        for (int ch = 0; ch < 2; ++ch)
        {
            delayLines[ch].prepare(maxDelay);
            bpFilters[ch].setBandPass(sr, 1200.0, 2.2);
            dcBlockers[ch].prepare(sr, 16.0f);
        }

        lfoPhaseInc = 0.43 / sr;
        eighthSmoother.reset(sr, 0.04);
        eighthSmoother.setCurrentAndTargetValue(static_cast<float>(0.25 * sr));

        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            delayLines[ch].reset();
            bpFilters[ch].reset();
            dcBlockers[ch].reset();
        }
        lfoPhase = 0.0;
        filterUpdateCounter = 0;
    }

    void updateTempo(double bpm) noexcept
    {
        const double safeBpm = std::clamp(bpm, 30.0, 300.0);
        const double eighthSec = std::clamp(30.0 / safeBpm, 0.03, 1.0);
        eighthSmoother.setTargetValue(static_cast<float>(eighthSec * sr));
    }

    StereoFrame process(StereoFrame input, float feedGain) noexcept
    {
        const float eighthSamples = eighthSmoother.getNextValue();
        const float baseL = eighthSamples;         // 100% of 1/8 note
        const float baseR = eighthSamples * 2.0f;  // 200% of 1/8 note

        // Update stereo-offset resonant bandpass LFO every 16 samples for efficiency & smoothness
        if ((filterUpdateCounter++ & 15) == 0)
        {
            const double modL = 0.5 + 0.5 * std::sin(kTwoPi * lfoPhase);
            const double modR = 0.5 + 0.5 * std::sin(kTwoPi * lfoPhase + 1.5707963); // 90 deg offset

            // Exponential frequency sweep between 420 Hz and 3600 Hz
            const double freqL = 420.0 * std::pow(3600.0 / 420.0, modL);
            const double freqR = 420.0 * std::pow(3600.0 / 420.0, modR);
            bpFilters[0].setBandPass(sr, freqL, 2.1);
            bpFilters[1].setBandPass(sr, freqR, 2.1);
        }

        lfoPhase += lfoPhaseInc;
        if (lfoPhase >= 1.0)
            lfoPhase -= 1.0;

        // Bouncing-ball multi-tap readout (accelerating intervals with decaying amplitudes)
        const float tapL =
              0.52f * delayLines[0].read(baseL * 1.00f)
            + 0.28f * delayLines[0].read(baseL * 1.52f)
            + 0.16f * delayLines[0].read(baseL * 1.84f)
            + 0.09f * delayLines[0].read(baseL * 2.04f);

        const float tapR =
              0.52f * delayLines[1].read(baseR * 1.00f)
            + 0.28f * delayLines[1].read(baseR * 1.28f)
            + 0.16f * delayLines[1].read(baseR * 1.46f)
            + 0.09f * delayLines[1].read(baseR * 1.58f);

        // Resonant modulated bandpass gives lively tonal motion
        const float filtL = bpFilters[0].process(tapL) * 1.25f + tapL * 0.22f;
        const float filtR = bpFilters[1].process(tapR) * 1.25f + tapR * 0.22f;

        const float fbL = dcBlockers[0].process(softClip(filtL));
        const float fbR = dcBlockers[1].process(softClip(filtR));

        // ~45% direct feedback + ~30% stereo cross-feedback (kept strictly < 1.0 total)
        constexpr float directFb = 0.45f;
        constexpr float crossFb  = 0.30f;
        constexpr float wetMix   = 0.35f;

        delayLines[0].push(input.left  * feedGain + fbL * directFb + fbR * crossFb);
        delayLines[1].push(input.right * feedGain + fbR * directFb + fbL * crossFb);

        return {
            input.left  + filtL * wetMix,
            input.right + filtR * wetMix
        };
    }

private:
    double sr          = 44100.0;
    double lfoPhase    = 0.0;
    double lfoPhaseInc = 0.43 / 44100.0;
    uint32_t filterUpdateCounter = 0;

    std::array<FracDelayLine, 2> delayLines;
    std::array<BiquadFilter, 2>  bpFilters;
    std::array<DcBlocker, 2>     dcBlockers;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> eighthSmoother;
};

// ============================================================================
// STAGE 4: Mid-Focused Space Reverb (Fixed — toggled by DELAY CHAIN)
// Mid-focused stereo feed, 180 Hz Low-Cut, 4.5 kHz High-Cut, 15 ms pre-delay,
// 60% Room Size, 85% Diffusion, 25% Tail Modulation, 2.0 s Decay, 45% HF Damp,
// Dry unity (100%) + Early Reflections (35%) + Lush Wet Tail (30%)
// ============================================================================
class Stage4MidSpaceReverb
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);

        for (int ch = 0; ch < 2; ++ch)
        {
            lowCut[ch].setHighPass(sr, 180.0, 0.707);
            highCut[ch].setLowPass(sr, 4500.0, 0.707);
            preDelay[ch].prepare(static_cast<int>(std::ceil(sr * 0.06)));
            erDelay[ch].prepare(static_cast<int>(std::ceil(sr * 0.08)));
            outDc[ch].prepare(sr, 15.0f);
        }

        preDelaySamples = static_cast<float>(0.015 * sr); // 15 ms pre-delay

        // High diffusion (~85%) input all-pass cascade
        constexpr std::array<double, 4> diffTimesMs = { 4.7, 7.1, 11.3, 16.7 };
        constexpr std::array<float, 4>  diffGains   = { 0.68f, 0.66f, 0.64f, 0.62f };
        for (int i = 0; i < 4; ++i)
            inputDiffusers[i].prepare(static_cast<int>(std::max(1.0, diffTimesMs[i] * 0.001 * sr)), diffGains[i]);

        // 8-line Hadamard FDN with mutually prime delay lengths (~60% room size)
        constexpr std::array<double, kNumLines> fdnMs = {
            29.3, 34.7, 41.9, 47.3, 53.1, 59.7, 64.9, 71.3
        };
        constexpr std::array<double, kNumLines> lfoRates = {
            0.31, 0.41, 0.49, 0.57, 0.37, 0.46, 0.53, 0.63
        };

        constexpr double decaySeconds = 2.0;
        for (int i = 0; i < kNumLines; ++i)
        {
            const double sec = fdnMs[i] * 0.001;
            fdnBaseSamples[i] = static_cast<float>(sec * sr);
            fdnLines[i].prepare(static_cast<int>(std::ceil(fdnBaseSamples[i])) + 128);
            // RT60 gain formula: g = 10^(-3 * T / RT60)
            fdnFeedback[i] = static_cast<float>(std::pow(10.0, (-3.0 * sec) / decaySeconds));
            fdnModDepth[i] = static_cast<float>(0.00055 * sr); // ~25% subtle lush tail modulation
            fdnLfoPhase[i] = static_cast<double>(i) / static_cast<double>(kNumLines);
            fdnLfoInc[i]   = lfoRates[i] / sr;
        }

        // Gentle ~45% high-frequency damping inside the FDN feedback paths
        const double dampCutoff = 3400.0;
        dampCoeff = static_cast<float>(std::exp(-kTwoPi * dampCutoff / sr));

        // Early reflection tap times (ms)
        constexpr std::array<double, 6> erMsL = { 5.3, 11.7, 18.1, 24.7, 33.1, 42.3 };
        constexpr std::array<double, 6> erMsR = { 6.1, 13.1, 19.3, 27.1, 35.9, 44.7 };
        for (int i = 0; i < 6; ++i)
        {
            erTapSamplesL[i] = static_cast<float>(erMsL[i] * 0.001 * sr);
            erTapSamplesR[i] = static_cast<float>(erMsR[i] * 0.001 * sr);
        }

        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            lowCut[ch].reset();
            highCut[ch].reset();
            preDelay[ch].reset();
            erDelay[ch].reset();
            outDc[ch].reset();
        }
        for (auto& d : inputDiffusers)
            d.reset();
        for (int i = 0; i < kNumLines; ++i)
        {
            fdnLines[i].reset();
            fdnDampState[i] = 0.0f;
            fdnLfoPhase[i]  = static_cast<double>(i) / static_cast<double>(kNumLines);
        }
    }

    StereoFrame process(StereoFrame input, float feedGain) noexcept
    {
        // Mid-focused stereo input routing (Mid dominant, subtle Side presence)
        const float mid  = 0.5f * (input.left + input.right) * feedGain;
        const float side = 0.5f * (input.left - input.right) * feedGain * 0.18f;

        float inL = highCut[0].process(lowCut[0].process(mid + side));
        float inR = highCut[1].process(lowCut[1].process(mid - side));

        preDelay[0].push(inL);
        preDelay[1].push(inR);
        const float pdL = preDelay[0].read(preDelaySamples);
        const float pdR = preDelay[1].read(preDelaySamples);

        // Early Reflections (35% mix)
        erDelay[0].push(pdL);
        erDelay[1].push(pdR);
        constexpr std::array<float, 6> erGains = { 0.34f, -0.28f, 0.23f, -0.19f, 0.15f, -0.11f };
        float erL = 0.0f;
        float erR = 0.0f;
        for (int i = 0; i < 6; ++i)
        {
            erL += erDelay[0].read(erTapSamplesL[i]) * erGains[i];
            erR += erDelay[1].read(erTapSamplesR[i]) * erGains[i];
        }

        // High-diffusion mono-mid core feed into 8-channel FDN
        float diffused = 0.5f * (pdL + pdR);
        for (auto& ap : inputDiffusers)
            diffused = ap.process(diffused);

        // Read modulated FDN delay lines & apply HF damping
        std::array<float, kNumLines> readVals {};
        for (int i = 0; i < kNumLines; ++i)
        {
            const float mod = static_cast<float>(std::sin(kTwoPi * fdnLfoPhase[i])) * fdnModDepth[i];
            fdnLfoPhase[i] += fdnLfoInc[i];
            if (fdnLfoPhase[i] >= 1.0)
                fdnLfoPhase[i] -= 1.0;

            const float raw = fdnLines[i].read(fdnBaseSamples[i] + mod);
            // One-pole low-pass HF damping
            fdnDampState[i] = sanitizeSample((1.0f - dampCoeff) * raw + dampCoeff * fdnDampState[i]);
            readVals[i] = fdnDampState[i] * fdnFeedback[i];
        }

        // Orthogonal 8x8 Walsh-Hadamard mixing matrix (energy preserving, 1/sqrt(8) normalized)
        std::array<float, kNumLines> mixed = readVals;
        for (int step = 1; step < kNumLines; step <<= 1)
        {
            for (int i = 0; i < kNumLines; i += (step << 1))
            {
                for (int j = 0; j < step; ++j)
                {
                    const float a = mixed[i + j];
                    const float b = mixed[i + j + step];
                    mixed[i + j]        = a + b;
                    mixed[i + j + step] = a - b;
                }
            }
        }
        constexpr float norm8 = 0.35355339f; // 1 / sqrt(8)
        for (int i = 0; i < kNumLines; ++i)
            mixed[i] *= norm8;

        // Inject diffused stereo-decorrelated input back into FDN lines
        const float injectL = diffused * 0.42f + (pdL - pdR) * 0.12f;
        const float injectR = diffused * 0.42f - (pdL - pdR) * 0.12f;
        for (int i = 0; i < kNumLines; ++i)
        {
            const float inj = ((i & 1) == 0) ? injectL : injectR;
            fdnLines[i].push(mixed[i] + inj);
        }

        // Tap stereo wet tail with balanced polarity
        const float tailL = outDc[0].process(
            0.36f * (readVals[0] - readVals[2] + readVals[4] - readVals[6])
          + 0.18f * (readVals[1] + readVals[5]));
        const float tailR = outDc[1].process(
            0.36f * (readVals[1] - readVals[3] + readVals[5] - readVals[7])
          + 0.18f * (readVals[2] + readVals[6]));

        // Dry unity (100%) + Early Reflections (35%) + Wet Tail (30%)
        return {
            input.left  + erL * 0.35f + tailL * 0.30f,
            input.right + erR * 0.35f + tailR * 0.30f
        };
    }

private:
    static constexpr int kNumLines = 8;

    double sr = 44100.0;
    float preDelaySamples = 661.5f;
    float dampCoeff       = 0.55f;

    std::array<BiquadFilter, 2>    lowCut;
    std::array<BiquadFilter, 2>    highCut;
    std::array<FracDelayLine, 2>   preDelay;
    std::array<FracDelayLine, 2>   erDelay;
    std::array<DcBlocker, 2>       outDc;
    std::array<AllPassDiffuser, 4> inputDiffusers;

    std::array<FracDelayLine, kNumLines> fdnLines;
    std::array<float, kNumLines>         fdnBaseSamples {};
    std::array<float, kNumLines>         fdnFeedback {};
    std::array<float, kNumLines>         fdnModDepth {};
    std::array<float, kNumLines>         fdnDampState {};
    std::array<double, kNumLines>        fdnLfoPhase {};
    std::array<double, kNumLines>        fdnLfoInc {};

    std::array<float, 6> erTapSamplesL {};
    std::array<float, 6> erTapSamplesR {};
};

// ============================================================================
// STAGE 5: Tempo-Synced Filtered Delay Tail (Fixed — toggled by DELAY CHAIN)
// BPM-synced 3/16 note with subtle stereo offset, ~80% stereo width, ~45%
// feedback, 3.8 kHz Low-Pass + gentle analog tanh saturation in feedback loop,
// ~38% internal mix
// ============================================================================
class Stage5FilteredDelayTail
{
public:
    void prepare(double sampleRate)
    {
        sr = std::max(sampleRate, 8000.0);
        const int maxDelay = static_cast<int>(std::ceil(sr * 2.5));

        for (int ch = 0; ch < 2; ++ch)
        {
            delayLines[ch].prepare(maxDelay);
            lpFilters[ch].setLowPass(sr, 3800.0, 0.65);
            dcBlockers[ch].prepare(sr, 15.0f);
        }

        // Smooth pitch-free delay time slewing
        delaySmootherL.reset(sr, 0.08);
        delaySmootherR.reset(sr, 0.08);
        delaySmootherL.setCurrentAndTargetValue(static_cast<float>(0.375 * sr));
        delaySmootherR.setCurrentAndTargetValue(static_cast<float>(0.382 * sr));

        reset();
    }

    void reset() noexcept
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            delayLines[ch].reset();
            lpFilters[ch].reset();
            dcBlockers[ch].reset();
        }
    }

    void updateTempo(double bpm) noexcept
    {
        const double safeBpm = std::clamp(bpm, 30.0, 300.0);
        // 3/16 note = 0.75 * quarter note
        const double dottedEighthSec = std::clamp(0.75 * (60.0 / safeBpm), 0.04, 2.0);
        const double offsetSec = 0.0038; // Subtle ~3.8 ms stereo time spread

        delaySmootherL.setTargetValue(static_cast<float>(std::max(0.01, dottedEighthSec - offsetSec) * sr));
        delaySmootherR.setTargetValue(static_cast<float>((dottedEighthSec + offsetSec) * sr));
    }

    StereoFrame process(StereoFrame input, float feedGain) noexcept
    {
        const float dL = delaySmootherL.getNextValue();
        const float dR = delaySmootherR.getNextValue();

        const float rawL = delayLines[0].read(dL);
        const float rawR = delayLines[1].read(dR);

        // Feedback conditioning: 3.8 kHz low-pass + gentle analog tanh saturation + DC block
        const float condL = dcBlockers[0].process(softClip(lpFilters[0].process(rawL) * 1.25f) / 1.25f);
        const float condR = dcBlockers[1].process(softClip(lpFilters[1].process(rawR) * 1.25f) / 1.25f);

        // Wide stereo delay (~80% stereo separation / cross-bleed) + 45% feedback
        constexpr float feedback = 0.45f;
        constexpr float wetMix   = 0.38f;
        const float fbL = (condL * 0.90f + condR * 0.10f) * feedback;
        const float fbR = (condR * 0.90f + condL * 0.10f) * feedback;

        delayLines[0].push(input.left  * feedGain + fbL);
        delayLines[1].push(input.right * feedGain + fbR);

        // Stereo width shaping (~80% wide stereo image on the wet repeats)
        const float mid  = 0.5f * (condL + condR);
        const float side = 0.5f * (condL - condR) * 1.30f;
        const float wideL = mid + side;
        const float wideR = mid - side;

        return {
            input.left  + wideL * wetMix,
            input.right + wideR * wetMix
        };
    }

private:
    double sr = 44100.0;
    std::array<FracDelayLine, 2> delayLines;
    std::array<BiquadFilter, 2>  lpFilters;
    std::array<DcBlocker, 2>     dcBlockers;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delaySmootherL;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delaySmootherR;
};

// ============================================================================
// Master 5-Stage Serial DSP Engine
// ============================================================================
class TapuchipsDspEngine
{
public:
    void prepare(double sampleRate, int /*maxBlockSize*/)
    {
        sr = std::max(sampleRate, 8000.0);

        stage1.prepare(sr);
        stage2.prepare(sr);
        stage3.prepare(sr);
        stage4.prepare(sr);
        stage5.prepare(sr);

        outputDc[0].prepare(sr, 10.0f);
        outputDc[1].prepare(sr, 10.0f);

        // Click-free parameter smoothers
        effectSmoother.reset(sr, 0.020);
        dryWetSmoother.reset(sr, 0.020);
        bypassSmoother.reset(sr, 0.025);
        delayChainSmoother.reset(sr, 0.030);
        autoGainSmoother.reset(sr, 0.030);
        reverbInSmoother.reset(sr, 0.025);

        effectSmoother.setCurrentAndTargetValue(0.0f);
        dryWetSmoother.setCurrentAndTargetValue(0.5f);
        bypassSmoother.setCurrentAndTargetValue(0.0f);
        delayChainSmoother.setCurrentAndTargetValue(1.0f);
        autoGainSmoother.setCurrentAndTargetValue(1.0f);
        reverbInSmoother.setCurrentAndTargetValue(1.0f);

        // Input-referenced RMS Auto-Gain envelope coefficients
        rmsAttack   = static_cast<float>(1.0 - std::exp(-1.0 / (0.060 * sr)));
        rmsRelease  = static_cast<float>(1.0 - std::exp(-1.0 / (0.180 * sr)));
        gainSlew    = static_cast<float>(1.0 - std::exp(-1.0 / (0.160 * sr)));
        dryPowerEnv = 0.0f;
        mixPowerEnv = 0.0f;
        heldRmsGain = 1.0f;
    }

    void reset() noexcept
    {
        stage1.reset();
        stage2.reset();
        stage3.reset();
        stage4.reset();
        stage5.reset();
        outputDc[0].reset();
        outputDc[1].reset();
        dryPowerEnv = 0.0f;
        mixPowerEnv = 0.0f;
        heldRmsGain = 1.0f;
    }

    void setParameters(float effect0to10,
                       float dryWet0to1,
                       bool bypassed,
                       bool delayChainOn,
                       bool autoGainOn,
                       float panRateHz,
                       float reverbIn0to1,
                       double bpm) noexcept
    {
        effectSmoother.setTargetValue(std::clamp(effect0to10, 0.0f, 10.0f));
        dryWetSmoother.setTargetValue(std::clamp(dryWet0to1, 0.0f, 1.0f));
        bypassSmoother.setTargetValue(bypassed ? 1.0f : 0.0f);
        delayChainSmoother.setTargetValue(delayChainOn ? 1.0f : 0.0f);
        autoGainSmoother.setTargetValue(autoGainOn ? 1.0f : 0.0f);
        reverbInSmoother.setTargetValue(std::clamp(reverbIn0to1, 0.0f, 1.0f));

        stage2.setPanRateHz(panRateHz);

        const double validBpm = (std::isfinite(bpm) && bpm > 10.0) ? bpm : 120.0;
        stage1.updateTempo(validBpm);
        stage3.updateTempo(validBpm);
        stage5.updateTempo(validBpm);
    }

    void processBlock(juce::AudioBuffer<float>& buffer) noexcept
    {
        const int numSamples  = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        if (numSamples <= 0 || numChannels <= 0)
            return;

        float* leftPtr  = buffer.getWritePointer(0);
        float* rightPtr = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

        for (int i = 0; i < numSamples; ++i)
        {
            const float inL = sanitizeSample(leftPtr[i]);
            const float inR = rightPtr != nullptr ? sanitizeSample(rightPtr[i]) : inL;

            const float effectVal    = effectSmoother.getNextValue();
            const float wetMix       = dryWetSmoother.getNextValue();
            const float bypassFade   = bypassSmoother.getNextValue();
            const float chainFade    = delayChainSmoother.getNextValue();
            const float autoGainFade = autoGainSmoother.getNextValue();
            const float reverbSend   = reverbInSmoother.getNextValue();

            const StereoFrame dryIn { inL, inR };

            // Stage 1: Octave-Up Quarter-Note Delay (toggled smoothly by DELAY CHAIN)
            const StereoFrame s1Processed = stage1.process(dryIn, chainFade);
            const StereoFrame afterStage1 {
                dryIn.left  + (s1Processed.left  - dryIn.left)  * chainFade,
                dryIn.right + (s1Processed.right - dryIn.right) * chainFade
            };

            // Stage 2: Core Pitch + Inverted Bitcrush + Air EQ + Auto-Pan (always active unless bypassed)
            const StereoFrame afterStage2 = stage2.process(afterStage1, effectVal);

            // Stages 3 -> 4 -> 5: Bouncing Echoes -> Mid Space Reverb (with Reverb Input Send) -> Filtered Delay Tail
            const StereoFrame afterStage3 = stage3.process(afterStage2, chainFade);
            const StereoFrame afterStage4 = stage4.process(afterStage3, chainFade * reverbSend);
            const StereoFrame afterStage5 = stage5.process(afterStage4, chainFade);

            // Smooth crossfade between Stage 2 only (chainFade=0) and full 5-stage serial chain (chainFade=1)
            const StereoFrame wetOut {
                afterStage2.left  + (afterStage5.left  - afterStage2.left)  * chainFade,
                afterStage2.right + (afterStage5.right - afterStage2.right) * chainFade
            };

            // Global DRY / WET blend
            const float rawMixL = dryIn.left  + (wetOut.left  - dryIn.left)  * wetMix;
            const float rawMixR = dryIn.right + (wetOut.right - dryIn.right) * wetMix;

            // Input-Referenced Auto-Gain (keeps loudness steady across 0%..100% DRY / WET sweep)
            const float wetGainEst = 1.0f + 0.24f + chainFade * (0.42f + 0.24f * reverbSend);
            const float staticComp = 1.0f / (1.0f + wetMix * (wetGainEst - 1.0f));

            const float preCompL = rawMixL * staticComp;
            const float preCompR = rawMixR * staticComp;

            const float dryPow = 0.5f * (dryIn.left * dryIn.left + dryIn.right * dryIn.right);
            const float mixPow = 0.5f * (preCompL * preCompL + preCompR * preCompR);

            dryPowerEnv += ((dryPow > dryPowerEnv) ? rmsAttack : rmsRelease) * (dryPow - dryPowerEnv);
            mixPowerEnv += ((mixPow > mixPowerEnv) ? rmsAttack : rmsRelease) * (mixPow - mixPowerEnv);

            // Update RMS gain-matcher only while dry input is present so delay/reverb tails decay naturally
            if (dryPowerEnv > 1.0e-5f)
            {
                const float targetRatio = std::clamp(
                    std::sqrt((dryPowerEnv + 1.0e-7f) / (mixPowerEnv + 1.0e-7f)),
                    0.42f, 1.85f);
                heldRmsGain += gainSlew * (targetRatio - heldRmsGain);
            }

            constexpr float kMinus2dB   = 0.79432823f; // 10^(-2.0 / 20.0)
            const float mixActiveWeight = std::clamp(wetMix * 4.0f, 0.0f, 1.0f);
            const float rmsCorrection   = 1.0f + (heldRmsGain - 1.0f) * mixActiveWeight;
            const float extraTrim       = 1.0f + (kMinus2dB - 1.0f) * mixActiveWeight;
            const float autoGainMult    = staticComp * rmsCorrection * extraTrim;
            const float finalGain       = 1.0f + (autoGainMult - 1.0f) * autoGainFade;

            float procL = rawMixL * finalGain;
            float procR = rawMixR * finalGain;

            // Output DC blocking & safety soft-limiting
            procL = safetyLimit(outputDc[0].process(procL));
            procR = safetyLimit(outputDc[1].process(procR));

            // Click-free global BYPASS crossfade
            const float finalL = procL + (dryIn.left  - procL) * bypassFade;
            const float finalR = procR + (dryIn.right - procR) * bypassFade;

            leftPtr[i] = finalL;
            if (rightPtr != nullptr)
                rightPtr[i] = finalR;
        }
    }

private:
    double sr = 44100.0;

    Stage1OctaveQuarterDelay stage1;
    Stage2CoreChain          stage2;
    Stage3BouncingEchoes     stage3;
    Stage4MidSpaceReverb     stage4;
    Stage5FilteredDelayTail  stage5;

    std::array<DcBlocker, 2> outputDc;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> effectSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> dryWetSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delayChainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> autoGainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> reverbInSmoother;

    float rmsAttack   = 0.001f;
    float rmsRelease  = 0.0002f;
    float gainSlew    = 0.0002f;
    float dryPowerEnv = 0.0f;
    float mixPowerEnv = 0.0f;
    float heldRmsGain = 1.0f;
};

} // namespace tapuchips
