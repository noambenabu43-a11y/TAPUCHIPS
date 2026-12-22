// Live Web Audio API implementation of the exact 5-stage TAPUCHIPS DELAY EFFECT DSP chain
// Ported 1:1 from Source/TapuchipsDsp.h using an AudioWorkletProcessor

export type TestSourceId = 'arp' | 'chord' | 'drums' | 'custom';

export interface DspParams {
  effect: number;      // 0.0 .. 10.0
  dryWet: number;      // 0.0 .. 100.0
  bypass: boolean;     // false = active, true = bypassed
  delayChain: boolean; // true = 5-stage serial, false = Stage 2 only
  autoGain: boolean;   // true = volume leveling active on dry/wet
  panRate: number;     // 0.10 .. 10.0 Hz (default 2.314 Hz)
  reverbIn: number;    // 0.0 .. 100.0 % (default 100%)
  bpm: number;         // 60 .. 180
}

const WORKLET_CODE = `
const TWO_PI = 6.28318530717958647692;

function sanitize(x) {
  if (!Number.isFinite(x) || Math.abs(x) < 1e-20) return 0;
  return x;
}

function safetyLimit(x) {
  x = sanitize(x);
  const thr = 0.82;
  const ceil = 0.98;
  const ax = Math.abs(x);
  if (ax <= thr) return x;
  const span = ceil - thr;
  const shaped = thr + span * Math.tanh((ax - thr) / span);
  return x >= 0 ? shaped : -shaped;
}

class DcBlocker {
  constructor(sr, cutoff = 12) {
    this.coeff = Math.max(0.99, Math.min(0.9998, 1 - (TWO_PI * cutoff) / sr));
    this.x1 = 0;
    this.y1 = 0;
  }
  process(x) {
    const y = x - this.x1 + this.coeff * this.y1;
    this.x1 = x;
    this.y1 = sanitize(y);
    return this.y1;
  }
}

class Biquad {
  constructor() {
    this.b0 = 1; this.b1 = 0; this.b2 = 0;
    this.a1 = 0; this.a2 = 0;
    this.z1 = 0; this.z2 = 0;
  }
  setLowPass(sr, freq, q = 0.7071) {
    const fc = Math.max(20, Math.min(freq, sr * 0.45));
    const w0 = (TWO_PI * fc) / sr;
    const cs = Math.cos(w0), sn = Math.sin(w0);
    const alpha = sn / (2 * Math.max(q, 0.1));
    const a0 = 1 + alpha;
    this.b0 = ((1 - cs) * 0.5) / a0;
    this.b1 = (1 - cs) / a0;
    this.b2 = ((1 - cs) * 0.5) / a0;
    this.a1 = (-2 * cs) / a0;
    this.a2 = (1 - alpha) / a0;
  }
  setHighPass(sr, freq, q = 0.7071) {
    const fc = Math.max(20, Math.min(freq, sr * 0.45));
    const w0 = (TWO_PI * fc) / sr;
    const cs = Math.cos(w0), sn = Math.sin(w0);
    const alpha = sn / (2 * Math.max(q, 0.1));
    const a0 = 1 + alpha;
    this.b0 = ((1 + cs) * 0.5) / a0;
    this.b1 = -(1 + cs) / a0;
    this.b2 = ((1 + cs) * 0.5) / a0;
    this.a1 = (-2 * cs) / a0;
    this.a2 = (1 - alpha) / a0;
  }
  setBandPass(sr, freq, q = 2.0) {
    const fc = Math.max(30, Math.min(freq, sr * 0.45));
    const w0 = (TWO_PI * fc) / sr;
    const cs = Math.cos(w0), sn = Math.sin(w0);
    const alpha = sn / (2 * Math.max(q, 0.1));
    const a0 = 1 + alpha;
    this.b0 = alpha / a0;
    this.b1 = 0;
    this.b2 = -alpha / a0;
    this.a1 = (-2 * cs) / a0;
    this.a2 = (1 - alpha) / a0;
  }
  setHighShelf(sr, freq, gainDb, slope = 0.7071) {
    const fc = Math.max(40, Math.min(freq, sr * 0.45));
    const A = Math.pow(10, gainDb / 40);
    const w0 = (TWO_PI * fc) / sr;
    const cs = Math.cos(w0), sn = Math.sin(w0);
    const alpha = (sn / 2) * Math.sqrt((A + 1 / A) * (1 / slope - 1) + 2);
    const twoSqrtA = 2 * Math.sqrt(A) * alpha;
    const a0 = (A + 1) - (A - 1) * cs + twoSqrtA;
    this.b0 = (A * ((A + 1) + (A - 1) * cs + twoSqrtA)) / a0;
    this.b1 = (-2 * A * ((A - 1) + (A + 1) * cs)) / a0;
    this.b2 = (A * ((A + 1) + (A - 1) * cs - twoSqrtA)) / a0;
    this.a1 = (2 * ((A - 1) - (A + 1) * cs)) / a0;
    this.a2 = ((A + 1) - (A - 1) * cs - twoSqrtA) / a0;
  }
  process(x) {
    const y = this.b0 * x + this.z1;
    this.z1 = sanitize(this.b1 * x - this.a1 * y + this.z2);
    this.z2 = sanitize(this.b2 * x - this.a2 * y);
    return sanitize(y);
  }
}

class FracDelay {
  constructor(maxSamples) {
    let size = 64;
    while (size < maxSamples + 16) size <<= 1;
    this.buf = new Float32Array(size);
    this.mask = size - 1;
    this.w = 0;
  }
  push(s) {
    this.buf[this.w] = sanitize(s);
    this.w = (this.w + 1) & this.mask;
  }
  read(d) {
    const clamped = Math.max(1, Math.min(d, this.mask - 4));
    const rp = (this.w - 1) - clamped;
    const i1 = Math.floor(rp);
    const f = rp - i1;
    const m = this.mask;
    const y0 = this.buf[(i1 - 1) & m];
    const y1 = this.buf[i1 & m];
    const y2 = this.buf[(i1 + 1) & m];
    const y3 = this.buf[(i1 + 2) & m];
    const c0 = y1;
    const c1 = 0.5 * (y2 - y0);
    const c2 = y0 - 2.5 * y1 + 2 * y2 - 0.5 * y3;
    const c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + c0;
  }
}

class AllPass {
  constructor(len, gain) {
    this.len = Math.max(1, len | 0);
    this.buf = new Float32Array(this.len);
    this.gain = gain;
    this.idx = 0;
  }
  process(x) {
    const d = this.buf[this.idx];
    const y = -this.gain * x + d;
    this.buf[this.idx] = sanitize(x + this.gain * d);
    this.idx++;
    if (this.idx >= this.len) this.idx = 0;
    return sanitize(y);
  }
}

class GranularPitchShifter {
  constructor(sr, grainMs = 50) {
    this.grain = Math.max(128, Math.min(grainMs * 0.001 * sr, 0.12 * sr));
    this.dl = new FracDelay(Math.ceil(this.grain) + 64);
    this.phase = 0;
  }
  process(x, semitones) {
    this.dl.push(x);
    const ratio = Math.pow(2, semitones / 12);
    const delta = (ratio - 1) / this.grain;
    this.phase -= delta;
    this.phase -= Math.floor(this.phase);
    const p1 = this.phase;
    let p2 = p1 + 0.5;
    if (p2 >= 1) p2 -= 1;
    const d1 = 4 + p1 * this.grain;
    const d2 = 4 + p2 * this.grain;
    const w1 = 0.5 * (1 - Math.cos(TWO_PI * p1));
    const w2 = 0.5 * (1 - Math.cos(TWO_PI * p2));
    return this.dl.read(d1) * w1 + this.dl.read(d2) * w2;
  }
}

class TapuchipsProcessor extends AudioWorkletProcessor {
  constructor() {
    super();
    const sr = sampleRate;
    this.sr = sr;

    // Parameters (smoothed)
    this.targetEffect = 0;
    this.targetDryWet = 0.5;
    this.targetBypass = 0;
    this.targetChain = 1;
    this.targetAutoGain = 1;
    this.targetPanRate = 2.314;
    this.targetReverbIn = 1;
    this.bpm = 120;

    this.curEffect = 0;
    this.curDryWet = 0.5;
    this.curBypass = 0;
    this.curChain = 1;
    this.curAutoGain = 1;
    this.curPanRate = 2.314;
    this.curReverbIn = 1;
    this.smoothCoeff = 1 - Math.exp(-1 / (0.02 * sr));

    // Input-referenced RMS Auto-Gain envelope state
    this.rmsAtk = 1 - Math.exp(-1 / (0.06 * sr));
    this.rmsRel = 1 - Math.exp(-1 / (0.18 * sr));
    this.gainSlew = 1 - Math.exp(-1 / (0.16 * sr));
    this.dryPowEnv = 0;
    this.mixPowEnv = 0;
    this.heldRmsGain = 1;

    // Stage 1: Octave-Up Quarter-Note Delay
    this.s1Delay = [new FracDelay(sr * 2.5), new FracDelay(sr * 2.5)];
    this.s1Pitch = [new GranularPitchShifter(sr, 48), new GranularPitchShifter(sr, 52)];
    this.s1DiffA = [new AllPass(sr * 0.0073, 0.18), new AllPass(sr * 0.0089, 0.18)];
    this.s1DiffB = [new AllPass(sr * 0.0137, 0.16), new AllPass(sr * 0.0151, 0.16)];
    this.s1Hp = [new Biquad(), new Biquad()];
    this.s1Lp = [new Biquad(), new Biquad()];
    this.s1Dc = [new DcBlocker(sr, 15), new DcBlocker(sr, 15)];
    for (let c = 0; c < 2; c++) {
      this.s1Hp[c].setHighPass(sr, 300, 0.707);
      this.s1Lp[c].setLowPass(sr, 6000, 0.707);
    }
    this.s1Env = 0;
    this.s1EnvAtk = 1 - Math.exp(-1 / (0.005 * sr));
    this.s1EnvRel = 1 - Math.exp(-1 / (0.18 * sr));
    this.s1DelaySamples = 0.5 * sr;

    // Stage 2: Core Pitch + Inverted Bitcrush + Air EQ + Auto-Pan
    this.s2Pitch = [new GranularPitchShifter(sr, 50), new GranularPitchShifter(sr, 50)];
    this.s2Dc = [new DcBlocker(sr, 18), new DcBlocker(sr, 18)];
    this.s2Air = [new Biquad(), new Biquad()];
    for (let c = 0; c < 2; c++) this.s2Air[c].setHighShelf(sr, 4500, 4.5, 0.707);
    this.s2PanPhase = 0;
    this.s2PanInc = 2.314 / sr;
    this.s2GateEnv = 0;
    this.s2GateAtk = 1 - Math.exp(-1 / (0.002 * sr));
    this.s2GateRel = 1 - Math.exp(-1 / (0.06 * sr));

    // Stage 3: Dynamic Bouncing Echoes
    this.s3Delay = [new FracDelay(sr * 3), new FracDelay(sr * 3)];
    this.s3Bp = [new Biquad(), new Biquad()];
    this.s3Dc = [new DcBlocker(sr, 16), new DcBlocker(sr, 16)];
    this.s3Lfo = 0;
    this.s3LfoInc = 0.43 / sr;
    this.s3Counter = 0;
    this.s3Eighth = 0.25 * sr;

    // Stage 4: Mid-Focused Space Reverb
    this.s4Lc = [new Biquad(), new Biquad()];
    this.s4Hc = [new Biquad(), new Biquad()];
    this.s4Pd = [new FracDelay(sr * 0.06), new FracDelay(sr * 0.06)];
    this.s4Er = [new FracDelay(sr * 0.08), new FracDelay(sr * 0.08)];
    this.s4Dc = [new DcBlocker(sr, 15), new DcBlocker(sr, 15)];
    for (let c = 0; c < 2; c++) {
      this.s4Lc[c].setHighPass(sr, 180, 0.707);
      this.s4Hc[c].setLowPass(sr, 4500, 0.707);
    }
    this.s4PdSamples = 0.015 * sr;
    this.s4Diff = [
      new AllPass(sr * 0.0047, 0.68),
      new AllPass(sr * 0.0071, 0.66),
      new AllPass(sr * 0.0113, 0.64),
      new AllPass(sr * 0.0167, 0.62)
    ];
    const fdnMs = [29.3, 34.7, 41.9, 47.3, 53.1, 59.7, 64.9, 71.3];
    const fdnRates = [0.31, 0.41, 0.49, 0.57, 0.37, 0.46, 0.53, 0.63];
    this.s4Fdn = [];
    this.s4Base = new Float32Array(8);
    this.s4Fb = new Float32Array(8);
    this.s4DampState = new Float32Array(8);
    this.s4Phase = new Float64Array(8);
    this.s4Inc = new Float64Array(8);
    for (let i = 0; i < 8; i++) {
      const sec = fdnMs[i] * 0.001;
      this.s4Base[i] = sec * sr;
      this.s4Fdn.push(new FracDelay(Math.ceil(sec * sr) + 128));
      this.s4Fb[i] = Math.pow(10, (-3 * sec) / 2.0);
      this.s4Phase[i] = i / 8;
      this.s4Inc[i] = fdnRates[i] / sr;
    }
    this.s4ModDepth = 0.00055 * sr;
    this.s4Damp = Math.exp((-TWO_PI * 3400) / sr);
    this.s4ErL = [5.3, 11.7, 18.1, 24.7, 33.1, 42.3].map((m) => m * 0.001 * sr);
    this.s4ErR = [6.1, 13.1, 19.3, 27.1, 35.9, 44.7].map((m) => m * 0.001 * sr);
    this.s4ErG = [0.34, -0.28, 0.23, -0.19, 0.15, -0.11];
    this.s4Read = new Float32Array(8);
    this.s4Mix = new Float32Array(8);

    // Stage 5: Tempo-Synced Filtered Delay Tail
    this.s5Delay = [new FracDelay(sr * 2.5), new FracDelay(sr * 2.5)];
    this.s5Lp = [new Biquad(), new Biquad()];
    this.s5Dc = [new DcBlocker(sr, 15), new DcBlocker(sr, 15)];
    for (let c = 0; c < 2; c++) this.s5Lp[c].setLowPass(sr, 3800, 0.65);
    this.s5DelayL = 0.375 * sr;
    this.s5DelayR = 0.382 * sr;

    this.outDc = [new DcBlocker(sr, 10), new DcBlocker(sr, 10)];

    this.port.onmessage = (e) => {
      const d = e.data;
      if (d.effect !== undefined) this.targetEffect = Math.max(0, Math.min(10, d.effect));
      if (d.dryWet !== undefined) this.targetDryWet = Math.max(0, Math.min(1, d.dryWet / 100));
      if (d.bypass !== undefined) this.targetBypass = d.bypass ? 1 : 0;
      if (d.delayChain !== undefined) this.targetChain = d.delayChain ? 1 : 0;
      if (d.autoGain !== undefined) this.targetAutoGain = d.autoGain ? 1 : 0;
      if (d.panRate !== undefined) this.targetPanRate = Math.max(0.1, Math.min(10, d.panRate));
      if (d.reverbIn !== undefined) this.targetReverbIn = Math.max(0, Math.min(1, d.reverbIn / 100));
      if (d.bpm !== undefined) this.bpm = Math.max(30, Math.min(300, d.bpm));
    };
  }

  process(inputs, outputs) {
    const input = inputs[0];
    const output = outputs[0];
    if (!output || output.length === 0) return true;

    const outL = output[0];
    const outR = output[1] || output[0];
    const inLBuf = input && input[0] ? input[0] : null;
    const inRBuf = input && input[1] ? input[1] : inLBuf;

    const targetQuarter = Math.max(0.05, Math.min(2.2, 60 / this.bpm)) * this.sr;
    const targetEighth = Math.max(0.03, Math.min(1.0, 30 / this.bpm)) * this.sr;
    const targetDot8 = Math.max(0.04, Math.min(2.0, 0.75 * (60 / this.bpm))) * this.sr;
    const s5Off = 0.0038 * this.sr;
    const sc = this.smoothCoeff;

    for (let i = 0; i < outL.length; i++) {
      const dryL = inLBuf ? sanitize(inLBuf[i]) : 0;
      const dryR = inRBuf ? sanitize(inRBuf[i]) : 0;

      this.curEffect   += sc * (this.targetEffect   - this.curEffect);
      this.curDryWet   += sc * (this.targetDryWet   - this.curDryWet);
      this.curBypass   += sc * (this.targetBypass   - this.curBypass);
      this.curChain    += sc * (this.targetChain    - this.curChain);
      this.curAutoGain += sc * (this.targetAutoGain - this.curAutoGain);
      this.curPanRate  += sc * (this.targetPanRate  - this.curPanRate);
      this.curReverbIn += sc * (this.targetReverbIn - this.curReverbIn);

      this.s1DelaySamples += sc * 0.4 * (targetQuarter - this.s1DelaySamples);
      this.s3Eighth       += sc * 0.4 * (targetEighth - this.s3Eighth);
      this.s5DelayL       += sc * 0.25 * (Math.max(100, targetDot8 - s5Off) - this.s5DelayL);
      this.s5DelayR       += sc * 0.25 * (targetDot8 + s5Off - this.s5DelayR);

      const chain = this.curChain;

      // ---- STAGE 1: Octave-Up Quarter-Note Delay ----
      const pk1 = Math.max(Math.abs(dryL), Math.abs(dryR));
      this.s1Env += (pk1 > this.s1Env ? this.s1EnvAtk : this.s1EnvRel) * (pk1 - this.s1Env);
      const duck = 1 / (1 + this.s1Env * 2.2);

      let s1WetL = 0, s1WetR = 0;
      for (let c = 0; c < 2; c++) {
        const dVal = this.s1Delay[c].read(this.s1DelaySamples);
        const pitched = this.s1Pitch[c].process(dVal, 12);
        const diffused = this.s1DiffB[c].process(this.s1DiffA[c].process(pitched));
        const filt = this.s1Lp[c].process(this.s1Hp[c].process(diffused));
        const cleanFb = this.s1Dc[c].process(Math.tanh(filt * 0.92) / 0.92);
        const inSig = (c === 0 ? dryL : dryR) * chain;
        this.s1Delay[c].push(inSig + cleanFb * 0.38);
        if (c === 0) s1WetL = filt * duck;
        else s1WetR = filt * duck;
      }

      const afterS1L = dryL + s1WetL * 0.30 * chain;
      const afterS1R = dryR + s1WetR * 0.30 * chain;

      // ---- STAGE 2: Pitch + Inverted Bitcrush + Air EQ + Auto-Pan ----
      const norm = Math.max(0, Math.min(1, this.curEffect * 0.1));
      const semis = Math.pow(norm, 1.94335823) * 24;
      const pL = this.s2Pitch[0].process(afterS1L, semis);
      const pR = this.s2Pitch[1].process(afterS1R, semis);
      const pitchWet = Math.min(1, norm / 0.02);
      let s2L = afterS1L + (pL - afterS1L) * pitchWet;
      let s2R = afterS1R + (pR - afterS1R) * pitchWet;

      const pk2 = Math.max(Math.abs(s2L), Math.abs(s2R));
      this.s2GateEnv += (pk2 > this.s2GateEnv ? this.s2GateAtk : this.s2GateRel) * (pk2 - this.s2GateEnv);
      const gate = Math.max(0, Math.min(1, (this.s2GateEnv - 0.00025) / 0.0012));

      if (norm > 0.0001) {
        const bits = 16 - norm * 15;
        const halfSteps = Math.pow(2, bits - 1);
        const qL = ((Math.floor(Math.max(-1, Math.min(1, s2L)) * halfSteps) + 0.5) / halfSteps) * gate;
        const qR = ((Math.floor(Math.max(-1, Math.min(1, s2R)) * halfSteps) + 0.5) / halfSteps) * gate;
        const cBlend = Math.min(1, norm / 0.01);
        s2L = this.s2Dc[0].process(s2L + (qL - s2L) * cBlend);
        s2R = this.s2Dc[1].process(s2R + (qR - s2R) * cBlend);
        const ext = Math.max(0, Math.min(1, (4 - bits) / 3));
        const comp = 1 - 0.34 * ext;
        s2L = Math.tanh(s2L * comp * 1.15) / 1.15;
        s2R = Math.tanh(s2R * comp * 1.15) / 1.15;
      } else {
        this.s2Dc[0].process(s2L);
        this.s2Dc[1].process(s2R);
      }

      s2L = this.s2Air[0].process(s2L);
      s2R = this.s2Air[1].process(s2R);

      const panLfo = Math.sin(TWO_PI * this.s2PanPhase);
      this.s2PanPhase += this.curPanRate / this.sr;
      if (this.s2PanPhase >= 1) this.s2PanPhase -= Math.floor(this.s2PanPhase);
      const panPos = 0.5 * (panLfo + 1);
      const plus6 = 1.99526231;
      const afterS2L = safetyLimit(s2L * (1 - panPos) * plus6);
      const afterS2R = safetyLimit(s2R * panPos * plus6);

      // ---- STAGE 3: Dynamic Bouncing Echoes ----
      if ((this.s3Counter++ & 15) === 0) {
        const mL = 0.5 + 0.5 * Math.sin(TWO_PI * this.s3Lfo);
        const mR = 0.5 + 0.5 * Math.sin(TWO_PI * this.s3Lfo + 1.5707963);
        this.s3Bp[0].setBandPass(this.sr, 420 * Math.pow(3600 / 420, mL), 2.1);
        this.s3Bp[1].setBandPass(this.sr, 420 * Math.pow(3600 / 420, mR), 2.1);
      }
      this.s3Lfo += this.s3LfoInc;
      if (this.s3Lfo >= 1) this.s3Lfo -= 1;

      const bL = this.s3Eighth;
      const bR = this.s3Eighth * 2;
      const tapL = 0.52 * this.s3Delay[0].read(bL)
                 + 0.28 * this.s3Delay[0].read(bL * 1.52)
                 + 0.16 * this.s3Delay[0].read(bL * 1.84)
                 + 0.09 * this.s3Delay[0].read(bL * 2.04);
      const tapR = 0.52 * this.s3Delay[1].read(bR)
                 + 0.28 * this.s3Delay[1].read(bR * 1.28)
                 + 0.16 * this.s3Delay[1].read(bR * 1.46)
                 + 0.09 * this.s3Delay[1].read(bR * 1.58);
      const f3L = this.s3Bp[0].process(tapL) * 1.25 + tapL * 0.22;
      const f3R = this.s3Bp[1].process(tapR) * 1.25 + tapR * 0.22;
      const fb3L = this.s3Dc[0].process(Math.tanh(f3L));
      const fb3R = this.s3Dc[1].process(Math.tanh(f3R));
      this.s3Delay[0].push(afterS2L * chain + fb3L * 0.45 + fb3R * 0.30);
      this.s3Delay[1].push(afterS2R * chain + fb3R * 0.45 + fb3L * 0.30);
      const afterS3L = afterS2L + f3L * 0.35;
      const afterS3R = afterS2R + f3R * 0.35;

      // ---- STAGE 4: Mid-Focused Space Reverb (governed by Reverb Input Send) ----
      const revFeed = chain * this.curReverbIn;
      const mid4 = 0.5 * (afterS3L + afterS3R) * revFeed;
      const side4 = 0.5 * (afterS3L - afterS3R) * revFeed * 0.18;
      const rInL = this.s4Hc[0].process(this.s4Lc[0].process(mid4 + side4));
      const rInR = this.s4Hc[1].process(this.s4Lc[1].process(mid4 - side4));
      this.s4Pd[0].push(rInL);
      this.s4Pd[1].push(rInR);
      const pdL = this.s4Pd[0].read(this.s4PdSamples);
      const pdR = this.s4Pd[1].read(this.s4PdSamples);
      this.s4Er[0].push(pdL);
      this.s4Er[1].push(pdR);
      let erL = 0, erR = 0;
      for (let k = 0; k < 6; k++) {
        erL += this.s4Er[0].read(this.s4ErL[k]) * this.s4ErG[k];
        erR += this.s4Er[1].read(this.s4ErR[k]) * this.s4ErG[k];
      }
      let diff4 = 0.5 * (pdL + pdR);
      for (let k = 0; k < 4; k++) diff4 = this.s4Diff[k].process(diff4);

      for (let k = 0; k < 8; k++) {
        const mod = Math.sin(TWO_PI * this.s4Phase[k]) * this.s4ModDepth;
        this.s4Phase[k] += this.s4Inc[k];
        if (this.s4Phase[k] >= 1) this.s4Phase[k] -= 1;
        const raw = this.s4Fdn[k].read(this.s4Base[k] + mod);
        this.s4DampState[k] = sanitize((1 - this.s4Damp) * raw + this.s4Damp * this.s4DampState[k]);
        this.s4Read[k] = this.s4DampState[k] * this.s4Fb[k];
        this.s4Mix[k] = this.s4Read[k];
      }
      for (let step = 1; step < 8; step <<= 1) {
        for (let m = 0; m < 8; m += step << 1) {
          for (let j = 0; j < step; j++) {
            const a = this.s4Mix[m + j];
            const b = this.s4Mix[m + j + step];
            this.s4Mix[m + j] = a + b;
            this.s4Mix[m + j + step] = a - b;
          }
        }
      }
      const injL = diff4 * 0.42 + (pdL - pdR) * 0.12;
      const injR = diff4 * 0.42 - (pdL - pdR) * 0.12;
      for (let k = 0; k < 8; k++) {
        this.s4Fdn[k].push(this.s4Mix[k] * 0.35355339 + ((k & 1) === 0 ? injL : injR));
      }
      const tailL = this.s4Dc[0].process(
        0.36 * (this.s4Read[0] - this.s4Read[2] + this.s4Read[4] - this.s4Read[6]) +
        0.18 * (this.s4Read[1] + this.s4Read[5])
      );
      const tailR = this.s4Dc[1].process(
        0.36 * (this.s4Read[1] - this.s4Read[3] + this.s4Read[5] - this.s4Read[7]) +
        0.18 * (this.s4Read[2] + this.s4Read[6])
      );
      const afterS4L = afterS3L + erL * 0.35 + tailL * 0.30;
      const afterS4R = afterS3R + erR * 0.35 + tailR * 0.30;

      // ---- STAGE 5: Tempo-Synced Filtered Delay Tail ----
      const raw5L = this.s5Delay[0].read(this.s5DelayL);
      const raw5R = this.s5Delay[1].read(this.s5DelayR);
      const cond5L = this.s5Dc[0].process(Math.tanh(this.s5Lp[0].process(raw5L) * 1.25) / 1.25);
      const cond5R = this.s5Dc[1].process(Math.tanh(this.s5Lp[1].process(raw5R) * 1.25) / 1.25);
      this.s5Delay[0].push(afterS4L * chain + (cond5L * 0.9 + cond5R * 0.1) * 0.45);
      this.s5Delay[1].push(afterS4R * chain + (cond5R * 0.9 + cond5L * 0.1) * 0.45);
      const m5 = 0.5 * (cond5L + cond5R);
      const sd5 = 0.5 * (cond5L - cond5R) * 1.30;
      const afterS5L = afterS4L + (m5 + sd5) * 0.38;
      const afterS5R = afterS4R + (m5 - sd5) * 0.38;

      // Combine Stage 2 vs Full 5-Stage Serial Chain
      const wetL = afterS2L + (afterS5L - afterS2L) * chain;
      const wetR = afterS2R + (afterS5R - afterS2R) * chain;

      // Global DRY / WET blend + Input-Referenced Auto-Gain + Safety Limiter + Click-Free BYPASS
      const rawMixL = dryL + (wetL - dryL) * this.curDryWet;
      const rawMixR = dryR + (wetR - dryR) * this.curDryWet;

      const wetGainEst = 1 + 0.24 + chain * (0.42 + 0.24 * this.curReverbIn);
      const staticComp = 1 / (1 + this.curDryWet * (wetGainEst - 1));
      const preCompL = rawMixL * staticComp;
      const preCompR = rawMixR * staticComp;

      const dryPow = 0.5 * (dryL * dryL + dryR * dryR);
      const mixPow = 0.5 * (preCompL * preCompL + preCompR * preCompR);
      this.dryPowEnv += (dryPow > this.dryPowEnv ? this.rmsAtk : this.rmsRel) * (dryPow - this.dryPowEnv);
      this.mixPowEnv += (mixPow > this.mixPowEnv ? this.rmsAtk : this.rmsRel) * (mixPow - this.mixPowEnv);

      if (this.dryPowEnv > 1e-5) {
        const ratio = Math.max(0.42, Math.min(1.85, Math.sqrt((this.dryPowEnv + 1e-7) / (this.mixPowEnv + 1e-7))));
        this.heldRmsGain += this.gainSlew * (ratio - this.heldRmsGain);
      }

      const mixWeight = Math.min(1, this.curDryWet * 4);
      const rmsCorr = 1 + (this.heldRmsGain - 1) * mixWeight;
      const extraTrim = 1 + (0.79432823 - 1) * mixWeight; // -2.0 dB additional trim
      const autoMult = staticComp * rmsCorr * extraTrim;
      const finalGain = 1 + (autoMult - 1) * this.curAutoGain;

      const procL = safetyLimit(this.outDc[0].process(rawMixL * finalGain));
      const procR = safetyLimit(this.outDc[1].process(rawMixR * finalGain));

      outL[i] = procL + (dryL - procL) * this.curBypass;
      outR[i] = procR + (dryR - procR) * this.curBypass;
    }

    return true;
  }
}

registerProcessor('tapuchips-processor', TapuchipsProcessor);
`;

export class TapuchipsWebAudioEngine {
  private ctx: AudioContext | null = null;
  private workletNode: AudioWorkletNode | null = null;
  private analyserL: AnalyserNode | null = null;
  private analyserR: AnalyserNode | null = null;
  private masterGain: GainNode | null = null;

  private isPlaying = false;
  private sourceId: TestSourceId = 'arp';
  private customBuffer: AudioBuffer | null = null;
  private customSourceNode: AudioBufferSourceNode | null = null;
  private stepTimer: number | null = null;
  private stepIndex = 0;

  private params: DspParams = {
    effect: 0,
    dryWet: 50,
    bypass: false,
    delayChain: true,
    autoGain: true,
    panRate: 2.314,
    reverbIn: 100,
    bpm: 120,
  };

  async init(): Promise<void> {
    if (this.ctx) {
      if (this.ctx.state === 'suspended') {
        await this.ctx.resume();
      }
      return;
    }

    const AudioCtx = window.AudioContext || (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
    this.ctx = new AudioCtx();

    const blob = new Blob([WORKLET_CODE], { type: 'application/javascript' });
    const url = URL.createObjectURL(blob);
    try {
      await this.ctx.audioWorklet.addModule(url);
    } finally {
      URL.revokeObjectURL(url);
    }

    this.workletNode = new AudioWorkletNode(this.ctx, 'tapuchips-processor', {
      numberOfInputs: 1,
      numberOfOutputs: 1,
      outputChannelCount: [2],
    });

    this.masterGain = this.ctx.createGain();
    this.masterGain.gain.value = 0.85;

    const splitter = this.ctx.createChannelSplitter(2);
    this.analyserL = this.ctx.createAnalyser();
    this.analyserR = this.ctx.createAnalyser();
    this.analyserL.fftSize = 512;
    this.analyserR.fftSize = 512;
    this.analyserL.smoothingTimeConstant = 0.78;
    this.analyserR.smoothingTimeConstant = 0.78;

    this.workletNode.connect(this.masterGain);
    this.masterGain.connect(this.ctx.destination);
    this.masterGain.connect(splitter);
    splitter.connect(this.analyserL, 0);
    splitter.connect(this.analyserR, 1);

    this.workletNode.port.postMessage(this.params);
  }

  updateParams(next: Partial<DspParams>): void {
    const bpmChanged = next.bpm !== undefined && next.bpm !== this.params.bpm;
    this.params = { ...this.params, ...next };
    if (this.workletNode) {
      this.workletNode.port.postMessage(this.params);
    }
    if (bpmChanged && this.isPlaying && this.sourceId !== 'custom') {
      this.restartSequencer();
    }
  }

  async setSource(sourceId: TestSourceId): Promise<void> {
    this.sourceId = sourceId;
    if (this.isPlaying) {
      this.stopSourceNodes();
      await this.startSourceNodes();
    }
  }

  async loadCustomAudioFile(file: File): Promise<string> {
    await this.init();
    if (!this.ctx) throw new Error('AudioContext unavailable');
    const arrayBuf = await file.arrayBuffer();
    this.customBuffer = await this.ctx.decodeAudioData(arrayBuf);
    this.sourceId = 'custom';
    if (this.isPlaying) {
      this.stopSourceNodes();
      await this.startSourceNodes();
    }
    return file.name;
  }

  async start(): Promise<void> {
    await this.init();
    if (this.isPlaying) return;
    this.isPlaying = true;
    await this.startSourceNodes();
  }

  stop(): void {
    this.isPlaying = false;
    this.stopSourceNodes();
  }

  getAnalysers(): { left: AnalyserNode | null; right: AnalyserNode | null } {
    return { left: this.analyserL, right: this.analyserR };
  }

  private stopSourceNodes(): void {
    if (this.stepTimer !== null) {
      window.clearInterval(this.stepTimer);
      this.stepTimer = null;
    }
    if (this.customSourceNode) {
      try {
        this.customSourceNode.stop();
        this.customSourceNode.disconnect();
      } catch {
        // Ignore already stopped source
      }
      this.customSourceNode = null;
    }
  }

  private restartSequencer(): void {
    this.stopSourceNodes();
    if (this.isPlaying) {
      void this.startSourceNodes();
    }
  }

  private async startSourceNodes(): Promise<void> {
    if (!this.ctx || !this.workletNode) return;
    if (this.ctx.state === 'suspended') {
      await this.ctx.resume();
    }

    if (this.sourceId === 'custom' && this.customBuffer) {
      const src = this.ctx.createBufferSource();
      src.buffer = this.customBuffer;
      src.loop = true;
      src.connect(this.workletNode);
      src.start();
      this.customSourceNode = src;
      return;
    }

    this.stepIndex = 0;
    const stepMs = (60 / this.params.bpm) * 500; // 1/8th note step
    this.triggerStep();
    this.stepTimer = window.setInterval(() => this.triggerStep(), stepMs);
  }

  private triggerStep(): void {
    if (!this.ctx || !this.workletNode || !this.isPlaying) return;
    const now = this.ctx.currentTime + 0.01;
    const step = this.stepIndex++ % 16;

    if (this.sourceId === 'arp') {
      // Dark minor studio synth pluck arpeggio (D minor 9)
      const notes = [293.66, 349.23, 440.0, 523.25, 659.25, 523.25, 440.0, 349.23,
                     261.63, 329.63, 392.0, 493.88, 587.33, 493.88, 392.0, 329.63];
      if (step % 2 === 0 || step === 7 || step === 15) {
        this.playSynthPluck(notes[step], now, 0.24, 0.34);
      }
    } else if (this.sourceId === 'chord') {
      // Sparse electric studio chords (lets delays & tails bloom clearly)
      if (step === 0) {
        [146.83, 220.0, 261.63, 329.63].forEach((f) => this.playWarmKey(f, now, 0.55, 0.14));
      } else if (step === 8) {
        [130.81, 196.0, 246.94, 329.63].forEach((f) => this.playWarmKey(f, now, 0.55, 0.14));
      }
    } else if (this.sourceId === 'drums') {
      // Tight rhythmic groove to audition quarter-note octave delay & bouncing echoes
      if (step === 0 || step === 6 || step === 10) this.playKick(now);
      if (step === 4 || step === 12) this.playSnare(now);
      if (step % 2 === 0) this.playHat(now, step % 4 === 2 ? 0.16 : 0.09);
    }
  }

  private playSynthPluck(freq: number, time: number, dur: number, amp: number): void {
    if (!this.ctx || !this.workletNode) return;
    const osc1 = this.ctx.createOscillator();
    const osc2 = this.ctx.createOscillator();
    const filter = this.ctx.createBiquadFilter();
    const gain = this.ctx.createGain();

    osc1.type = 'sawtooth';
    osc2.type = 'triangle';
    osc1.frequency.setValueAtTime(freq, time);
    osc2.frequency.setValueAtTime(freq * 1.003, time);

    filter.type = 'lowpass';
    filter.frequency.setValueAtTime(freq * 6.5, time);
    filter.frequency.exponentialRampToValueAtTime(Math.max(180, freq * 1.15), time + dur);
    filter.Q.value = 2.4;

    gain.gain.setValueAtTime(0.0001, time);
    gain.gain.linearRampToValueAtTime(amp, time + 0.006);
    gain.gain.exponentialRampToValueAtTime(0.0001, time + dur);

    osc1.connect(filter);
    osc2.connect(filter);
    filter.connect(gain);
    gain.connect(this.workletNode);

    osc1.start(time);
    osc2.start(time);
    osc1.stop(time + dur + 0.02);
    osc2.stop(time + dur + 0.02);
  }

  private playWarmKey(freq: number, time: number, dur: number, amp: number): void {
    if (!this.ctx || !this.workletNode) return;
    const osc = this.ctx.createOscillator();
    const filter = this.ctx.createBiquadFilter();
    const gain = this.ctx.createGain();

    osc.type = 'triangle';
    osc.frequency.setValueAtTime(freq, time);
    filter.type = 'lowpass';
    filter.frequency.setValueAtTime(2400, time);
    filter.frequency.exponentialRampToValueAtTime(600, time + dur);

    gain.gain.setValueAtTime(0.0001, time);
    gain.gain.linearRampToValueAtTime(amp, time + 0.015);
    gain.gain.exponentialRampToValueAtTime(0.0001, time + dur);

    osc.connect(filter);
    filter.connect(gain);
    gain.connect(this.workletNode);

    osc.start(time);
    osc.stop(time + dur + 0.03);
  }

  private playKick(time: number): void {
    if (!this.ctx || !this.workletNode) return;
    const osc = this.ctx.createOscillator();
    const gain = this.ctx.createGain();
    osc.type = 'sine';
    osc.frequency.setValueAtTime(145, time);
    osc.frequency.exponentialRampToValueAtTime(42, time + 0.11);
    gain.gain.setValueAtTime(0.45, time);
    gain.gain.exponentialRampToValueAtTime(0.0001, time + 0.19);
    osc.connect(gain);
    gain.connect(this.workletNode);
    osc.start(time);
    osc.stop(time + 0.21);
  }

  private playSnare(time: number): void {
    if (!this.ctx || !this.workletNode) return;
    const len = Math.floor(this.ctx.sampleRate * 0.14);
    const buf = this.ctx.createBuffer(1, len, this.ctx.sampleRate);
    const data = buf.getChannelData(0);
    for (let i = 0; i < len; i++) data[i] = (Math.random() * 2 - 1) * Math.exp(-i / (len * 0.25));

    const noise = this.ctx.createBufferSource();
    noise.buffer = buf;
    const bp = this.ctx.createBiquadFilter();
    bp.type = 'bandpass';
    bp.frequency.value = 1850;
    bp.Q.value = 0.9;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(0.32, time);
    g.gain.exponentialRampToValueAtTime(0.001, time + 0.13);

    noise.connect(bp);
    bp.connect(g);
    g.connect(this.workletNode);
    noise.start(time);
  }

  private playHat(time: number, amp: number): void {
    if (!this.ctx || !this.workletNode) return;
    const len = Math.floor(this.ctx.sampleRate * 0.045);
    const buf = this.ctx.createBuffer(1, len, this.ctx.sampleRate);
    const data = buf.getChannelData(0);
    for (let i = 0; i < len; i++) data[i] = (Math.random() * 2 - 1) * Math.exp(-i / (len * 0.18));

    const noise = this.ctx.createBufferSource();
    noise.buffer = buf;
    const hp = this.ctx.createBiquadFilter();
    hp.type = 'highpass';
    hp.frequency.value = 7200;
    const g = this.ctx.createGain();
    g.gain.setValueAtTime(amp, time);
    noise.connect(hp);
    hp.connect(g);
    g.connect(this.workletNode);
    noise.start(time);
  }

  dispose(): void {
    this.stop();
    if (this.ctx) {
      void this.ctx.close();
      this.ctx = null;
    }
  }
}
