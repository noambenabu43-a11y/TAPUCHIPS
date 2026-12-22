import React, { useEffect, useRef, useState, useCallback, useMemo } from 'react';
import { Play, Square, Upload, RotateCcw, Copy, Check, Download, FileCode2 } from 'lucide-react';
import { HardwareFaceplate } from './components/HardwareFaceplate';
import { StereoScope } from './components/StereoScope';
import { TapuchipsWebAudioEngine, TestSourceId } from './audio/tapuchipsAudioEngine';
import { REPO_FILES } from './utils/repoFiles';
import { buildZipBlob } from './utils/zipBuilder';

export default function App() {
  // APVTS Parameters matching Source/PluginProcessor.cpp defaults
  const [effect, setEffect] = useState<number>(0.0);
  const [dryWet, setDryWet] = useState<number>(50.0);
  const [bypass, setBypass] = useState<boolean>(false);
  const [delayChain, setDelayChain] = useState<boolean>(true);
  const [autoGain, setAutoGain] = useState<boolean>(true);
  const [panRate, setPanRate] = useState<number>(2.314);
  const [reverbIn, setReverbIn] = useState<number>(100.0);
  const [bpm, setBpm] = useState<number>(120);

  // Web Audio audition state
  const [isPlaying, setIsPlaying] = useState<boolean>(false);
  const [sourceId, setSourceId] = useState<TestSourceId>('arp');
  const [customFileName, setCustomFileName] = useState<string | null>(null);
  const [audioError, setAudioError] = useState<string | null>(null);

  // Repository explorer state
  const [selectedFilePath, setSelectedFilePath] = useState<string>(REPO_FILES[0].path);
  const [copiedPath, setCopiedPath] = useState<string | null>(null);

  const engineRef = useRef<TapuchipsWebAudioEngine | null>(null);
  const fileInputRef = useRef<HTMLInputElement | null>(null);

  const getEngine = useCallback(() => {
    if (!engineRef.current) {
      engineRef.current = new TapuchipsWebAudioEngine();
    }
    return engineRef.current;
  }, []);

  useEffect(() => {
    return () => {
      engineRef.current?.dispose();
      engineRef.current = null;
    };
  }, []);

  // Push parameter changes smoothly into the AudioWorklet DSP engine
  useEffect(() => {
    engineRef.current?.updateParams({ effect, dryWet, bypass, delayChain, autoGain, panRate, reverbIn, bpm });
  }, [effect, dryWet, bypass, delayChain, autoGain, panRate, reverbIn, bpm]);

  const handlePlayToggle = async () => {
    setAudioError(null);
    const engine = getEngine();
    try {
      if (isPlaying) {
        engine.stop();
        setIsPlaying(false);
      } else {
        engine.updateParams({ effect, dryWet, bypass, delayChain, autoGain, panRate, reverbIn, bpm });
        await engine.start();
        setIsPlaying(true);
      }
    } catch (err) {
      setAudioError(err instanceof Error ? err.message : 'Unable to start Web Audio engine.');
      setIsPlaying(false);
    }
  };

  const handleSourceSelect = async (next: TestSourceId) => {
    setAudioError(null);
    setSourceId(next);
    const engine = getEngine();
    await engine.setSource(next);
  };

  const handleFileUpload = async (e: React.ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    if (!file) return;
    setAudioError(null);
    try {
      const engine = getEngine();
      const name = await engine.loadCustomAudioFile(file);
      setCustomFileName(name);
      setSourceId('custom');
      if (!isPlaying) {
        engine.updateParams({ effect, dryWet, bypass, delayChain, autoGain, panRate, reverbIn, bpm });
        await engine.start();
        setIsPlaying(true);
      }
    } catch {
      setAudioError('Could not decode audio file. Please upload a standard WAV, MP3, or OGG file.');
    } finally {
      e.target.value = '';
    }
  };

  const handleResetDefaults = () => {
    setEffect(0.0);
    setDryWet(50.0);
    setBypass(false);
    setDelayChain(true);
    setAutoGain(true);
    setPanRate(2.314);
    setReverbIn(100.0);
    setBpm(120);
  };

  const handleDownloadZip = () => {
    const blob = buildZipBlob(
      REPO_FILES.map((f) => ({
        path: `TAPUCHIPS-DELAY-EFFECT/${f.path}`,
        content: f.content,
      }))
    );
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = 'TAPUCHIPS-DELAY-EFFECT-JUCE8-VST3.zip';
    document.body.appendChild(link);
    link.click();
    link.remove();
    URL.revokeObjectURL(url);
  };

  const handleCopyFile = async (path: string, content: string) => {
    try {
      await navigator.clipboard.writeText(content);
      setCopiedPath(path);
      window.setTimeout(() => setCopiedPath((prev) => (prev === path ? null : prev)), 1800);
    } catch {
      // Clipboard blocked in restricted context
    }
  };

  const getAnalysers = useCallback(() => {
    return engineRef.current?.getAnalysers() ?? { left: null, right: null };
  }, []);

  // Live computed DSP telemetry derived directly from APVTS math
  const pitchSemitones = Math.pow(effect / 10, 1.94335823) * 24;
  const bitDepth = 16 - (effect / 10) * 15;
  const quarterMs = Math.round((60 / bpm) * 1000);
  const eighthMs = Math.round((30 / bpm) * 1000);
  const dottedEighthMs = Math.round(0.75 * (60 / bpm) * 1000);

  const selectedFile = useMemo(
    () => REPO_FILES.find((f) => f.path === selectedFilePath) ?? REPO_FILES[0],
    [selectedFilePath]
  );

  const stages = [
    {
      index: '01',
      name: 'Octave-Up 1/4 Delay',
      active: !bypass && delayChain,
      timing: `${quarterMs} ms (1/4 sync)`,
      detail: '+12 st pitch shift · 38% feedback · 300 Hz–6 kHz bandpass · input ducking · 30% wet',
    },
    {
      index: '02',
      name: 'Pitch + Bitcrush + Air + Auto-Pan',
      active: !bypass,
      timing: `${panRate.toFixed(2)} Hz free sine`,
      detail: `+${pitchSemitones.toFixed(2)} st granular · ${bitDepth.toFixed(2)} bit quantize · +4.5 dB @ 4.5 kHz · +6 dB pan law`,
    },
    {
      index: '03',
      name: 'Dynamic Bouncing Echoes',
      active: !bypass && delayChain,
      timing: `${eighthMs} ms L / ${eighthMs * 2} ms R`,
      detail: 'Multi-tap stutter bounce · 45% fb + 30% cross-fb · LFO resonant bandpass · 35% wet',
    },
    {
      index: '04',
      name: 'Mid-Focused Space Reverb',
      active: !bypass && delayChain && reverbIn > 0.1,
      timing: `Send ${Math.round(reverbIn)}% · 2.0 s decay`,
      detail: 'Mid-dominant feed · 180 Hz–4.5 kHz · 8-line FDN · 85% diffusion · 35% ER + 30% tail',
    },
    {
      index: '05',
      name: 'Tempo-Synced Filtered Delay Tail',
      active: !bypass && delayChain,
      timing: `${dottedEighthMs} ms (3/16 sync)`,
      detail: '80% stereo width · 45% feedback · 3.8 kHz LP + analog tanh saturation · 38% wet',
    },
  ];

  return (
    <div className="min-h-screen bg-[#090a0d] text-[#e6e9ef]">
      {/* Top Navigation Bar — 3-Zone Contract */}
      <header className="sticky top-0 z-30 border-b border-white/[0.08] bg-[#090a0d]/95 backdrop-blur-sm">
        <div className="mx-auto flex max-w-[1280px] items-center justify-between gap-8 px-6 py-4">
          <a
            href="#audition"
            className="font-serif-hardware text-lg font-bold tracking-wide text-[#f5f3f1] whitespace-nowrap shrink-0"
          >
            TAPUCHIPS DELAY EFFECT
          </a>

          <nav className="hidden md:flex items-center gap-7 text-sm font-medium text-[#9ea4b0]">
            <a href="#audition" className="hover:text-white transition-colors whitespace-nowrap shrink-0">
              Audition
            </a>
            <a href="#signal-chain" className="hover:text-white transition-colors whitespace-nowrap shrink-0">
              Signal Chain
            </a>
            <a href="#source-code" className="hover:text-white transition-colors whitespace-nowrap shrink-0">
              Source Code
            </a>
            <a href="#build-ci" className="hover:text-white transition-colors whitespace-nowrap shrink-0">
              Build CI
            </a>
          </nav>

          <button
            type="button"
            onClick={handleDownloadZip}
            className="inline-flex items-center gap-2 rounded-md bg-[#d92626] px-4 py-2 text-xs font-semibold text-white hover:bg-[#ef3333] active:scale-[0.99] transition-all whitespace-nowrap shrink-0 cursor-pointer"
          >
            <Download className="h-3.5 w-3.5" />
            Download VST3 Repo
          </button>
        </div>
      </header>

      <main className="mx-auto max-w-[1280px] px-6 py-10 space-y-16">
        {/* SECTION 1: Interactive Hardware Unit & Live Web Audio Audition */}
        <section id="audition" className="space-y-6">
          <div className="flex flex-col gap-4 lg:flex-row lg:items-end lg:justify-between">
            <div className="space-y-1.5">
              <h1 className="text-2xl sm:text-3xl font-semibold tracking-tight text-white [text-wrap:balance]">
                Model TC-70 Stereo VST3 Workbench
              </h1>
              <p className="text-sm text-[#989fa9] max-w-2xl">
                Interactive 5-stage stereo DSP preview matching the C++20 / JUCE 8 plugin. Drag knobs vertically, hold Shift for fine tuning, scroll to adjust, or double-click to reset.
              </p>
            </div>

            <div className="flex flex-wrap items-center gap-2 text-xs text-[#8d94a0] font-mono tabular-nums">
              <span>C++20</span>
              <span aria-hidden="true">·</span>
              <span>JUCE 8.0.13</span>
              <span aria-hidden="true">·</span>
              <span>Windows x64 VST3</span>
              <span aria-hidden="true">·</span>
              <span>800×450 (16:9)</span>
            </div>
          </div>

          {/* Audition Transport Toolbar */}
          <div className="flex flex-wrap items-center justify-between gap-4 rounded-lg border border-white/[0.08] bg-[#111318] px-4 py-3">
            <div className="flex flex-wrap items-center gap-3">
              <button
                type="button"
                onClick={handlePlayToggle}
                className={`inline-flex items-center gap-2 rounded-md px-4 py-2 text-xs font-semibold transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                  isPlaying
                    ? 'bg-[#d92626] text-white hover:bg-[#ef3333]'
                    : 'bg-white text-[#0c0d10] hover:bg-[#e5e7eb]'
                }`}
              >
                {isPlaying ? <Square className="h-3.5 w-3.5 fill-current" /> : <Play className="h-3.5 w-3.5 fill-current" />}
                {isPlaying ? 'Stop Audio' : 'Audition DSP'}
              </button>

              <div className="flex items-center gap-1 rounded-md bg-[#090a0d] p-1 border border-white/[0.06]">
                {(
                  [
                    { id: 'arp', label: 'Synth Arp' },
                    { id: 'chord', label: 'Electric Chords' },
                    { id: 'drums', label: 'Drum Groove' },
                  ] as const
                ).map((item) => (
                  <button
                    key={item.id}
                    type="button"
                    onClick={() => void handleSourceSelect(item.id)}
                    className={`rounded px-3 py-1.5 text-xs font-medium transition-colors whitespace-nowrap shrink-0 cursor-pointer ${
                      sourceId === item.id
                        ? 'bg-[#20232b] text-white'
                        : 'text-[#8e95a2] hover:text-white'
                    }`}
                  >
                    {item.label}
                  </button>
                ))}
                {customFileName && (
                  <button
                    type="button"
                    onClick={() => void handleSourceSelect('custom')}
                    className={`rounded px-3 py-1.5 text-xs font-medium transition-colors max-w-[140px] truncate cursor-pointer ${
                      sourceId === 'custom'
                        ? 'bg-[#20232b] text-white'
                        : 'text-[#8e95a2] hover:text-white'
                    }`}
                    title={customFileName}
                  >
                    {customFileName}
                  </button>
                )}
              </div>

              <input
                ref={fileInputRef}
                type="file"
                accept="audio/*"
                onChange={handleFileUpload}
                className="hidden"
              />
              <button
                type="button"
                onClick={() => fileInputRef.current?.click()}
                className="inline-flex items-center gap-1.5 rounded-md border border-white/[0.1] px-3 py-2 text-xs font-medium text-[#cfd4dc] hover:border-white/25 hover:text-white transition-colors whitespace-nowrap shrink-0 cursor-pointer"
              >
                <Upload className="h-3.5 w-3.5" />
                Load Audio
              </button>
            </div>

            <div className="flex flex-wrap items-center gap-4">
              <label className="flex items-center gap-2.5 text-xs text-[#9ea4b0]">
                <span className="whitespace-nowrap">Host BPM</span>
                <input
                  type="range"
                  min={60}
                  max={180}
                  step={1}
                  value={bpm}
                  onChange={(e) => setBpm(Number(e.target.value))}
                  className="w-24 accent-[#e5383b] cursor-pointer"
                />
                <span className="font-mono tabular-nums text-white w-12 text-right">{bpm} BPM</span>
              </label>

              <button
                type="button"
                onClick={handleResetDefaults}
                className="inline-flex items-center gap-1.5 rounded-md border border-white/[0.1] px-3 py-2 text-xs font-medium text-[#cfd4dc] hover:border-white/25 hover:text-white transition-colors whitespace-nowrap shrink-0 cursor-pointer"
              >
                <RotateCcw className="h-3.5 w-3.5" />
                Reset
              </button>
            </div>
          </div>

          {audioError && (
            <p className="text-xs text-[#ff6b63] font-medium" role="alert">
              {audioError}
            </p>
          )}

          {/* Dominant Focal Anchor: 800x450 Vector Hardware Unit */}
          <div className="rounded-xl border border-white/[0.08] bg-[#0e1014] p-4 sm:p-7">
            <HardwareFaceplate
              effect={effect}
              dryWet={dryWet}
              bypass={bypass}
              delayChain={delayChain}
              autoGain={autoGain}
              panRate={panRate}
              reverbIn={reverbIn}
              onEffectChange={setEffect}
              onDryWetChange={setDryWet}
              onBypassToggle={() => setBypass((prev) => !prev)}
              onDelayChainToggle={() => setDelayChain((prev) => !prev)}
              onAutoGainToggle={() => setAutoGain((prev) => !prev)}
              onPanRateChange={setPanRate}
              onReverbInChange={setReverbIn}
            />

            {/* Live APVTS Readouts & Stereo Output Scope */}
            <div className="mx-auto mt-6 max-w-[960px] grid grid-cols-1 lg:grid-cols-12 gap-5 items-center border-t border-white/[0.07] pt-5">
              <div className="lg:col-span-8 grid grid-cols-2 sm:grid-cols-3 lg:grid-cols-6 gap-4">
                <div>
                  <div className="text-[11px] text-[#838a96]">Pitch Shift</div>
                  <div className="mt-0.5 font-mono tabular-nums text-base font-semibold text-[#ff6b63]">
                    +{pitchSemitones.toFixed(2)}
                    <span className="ml-1 text-[11px] font-normal text-[#7a828f]">st</span>
                  </div>
                </div>
                <div>
                  <div className="text-[11px] text-[#838a96]">Bitcrusher</div>
                  <div className="mt-0.5 font-mono tabular-nums text-base font-semibold text-[#ff6b63]">
                    {bitDepth.toFixed(2)}
                    <span className="ml-1 text-[11px] font-normal text-[#7a828f]">bit</span>
                  </div>
                </div>
                <div>
                  <div className="text-[11px] text-[#838a96]">Dry / Wet</div>
                  <div className="mt-0.5 font-mono tabular-nums text-base font-semibold text-white">
                    {dryWet.toFixed(0)}
                    <span className="ml-0.5 text-[11px] font-normal text-[#7a828f]">%</span>
                  </div>
                </div>
                <div>
                  <div className="text-[11px] text-[#838a96]">Auto Gain</div>
                  <div className={`mt-0.5 font-mono text-base font-semibold ${autoGain ? 'text-[#ff6b63]' : 'text-[#7a828f]'}`}>
                    {autoGain ? 'ON' : 'OFF'}
                  </div>
                </div>
                <div>
                  <div className="text-[11px] text-[#838a96]">Pan Rate</div>
                  <div className="mt-0.5 font-mono tabular-nums text-base font-semibold text-white">
                    {panRate.toFixed(2)}
                    <span className="ml-1 text-[11px] font-normal text-[#7a828f]">Hz</span>
                  </div>
                </div>
                <div>
                  <div className="text-[11px] text-[#838a96]">Reverb In</div>
                  <div className="mt-0.5 font-mono tabular-nums text-base font-semibold text-white">
                    {Math.round(reverbIn)}
                    <span className="ml-0.5 text-[11px] font-normal text-[#7a828f]">%</span>
                  </div>
                </div>
              </div>

              <div className="lg:col-span-4">
                <StereoScope getAnalysers={getAnalysers} isPlaying={isPlaying} isBypassed={bypass} />
              </div>
            </div>
          </div>
        </section>

        {/* SECTION 2: Exact 5-Stage Serial DSP Architecture */}
        <section id="signal-chain" className="space-y-5">
          <div className="flex flex-col gap-2 sm:flex-row sm:items-end sm:justify-between">
            <div>
              <h2 className="text-xl font-semibold text-white">5-Stage Serial Stereo DSP Chain</h2>
              <p className="mt-1 text-sm text-[#959ca8]">
                Zero-allocation real-time pipeline synchronized to host AudioPlayHead BPM (120 BPM fallback), with DC blocking and safety limiting.
              </p>
            </div>
            <div className="text-xs font-mono tabular-nums text-[#a6adb9]">
              Routing: {bypass ? 'Master Bypass (Dry Thru)' : delayChain ? 'Stages 1 → 2 → 3 → 4 → 5' : 'Stage 2 Only (Delay Chain Off)'}
            </div>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-5 gap-3">
            {stages.map((st) => (
              <div
                key={st.index}
                className={`rounded-lg border p-4 transition-colors ${
                  st.active
                    ? 'border-white/[0.11] bg-[#12141a]'
                    : 'border-white/[0.05] bg-[#0c0d11] opacity-55'
                }`}
              >
                <div className="flex items-center justify-between text-xs font-mono tabular-nums">
                  <span className={st.active ? 'text-[#ff5e55] font-semibold' : 'text-[#6c7380]'}>
                    Stage {st.index}
                  </span>
                  <span className={st.active ? 'text-[#cfd4dc]' : 'text-[#686f7c]'}>
                    {st.active ? 'Active' : 'Bypassed'}
                  </span>
                </div>
                <h3 className="mt-2.5 text-sm font-semibold text-white leading-snug">{st.name}</h3>
                <div className="mt-1.5 font-mono tabular-nums text-xs text-[#ff8880]">{st.timing}</div>
                <p className="mt-2.5 text-xs leading-relaxed text-[#8d94a0]">{st.detail}</p>
              </div>
            ))}
          </div>
        </section>

        {/* SECTION 3: Complete C++20 / JUCE 8 / CMake Repository Explorer */}
        <section id="source-code" className="space-y-5">
          <div className="flex flex-col gap-3 sm:flex-row sm:items-end sm:justify-between">
            <div>
              <h2 className="text-xl font-semibold text-white">C++20 / JUCE 8 / CMake Source Repository</h2>
              <p className="mt-1 text-sm text-[#959ca8]">
                Every file below is generated directly in this workspace and packaged cleanly into the downloadable ZIP archive.
              </p>
            </div>
            <button
              type="button"
              onClick={handleDownloadZip}
              className="inline-flex items-center gap-2 rounded-md border border-white/[0.14] bg-[#14161c] px-4 py-2 text-xs font-semibold text-white hover:border-white/30 transition-colors whitespace-nowrap shrink-0 cursor-pointer"
            >
              <Download className="h-3.5 w-3.5" />
              Export All {REPO_FILES.length} Files (.zip)
            </button>
          </div>

          <div className="grid grid-cols-1 lg:grid-cols-12 rounded-lg border border-white/[0.09] bg-[#101217] overflow-hidden">
            {/* File Sidebar */}
            <aside className="lg:col-span-4 border-b lg:border-b-0 lg:border-r border-white/[0.08] p-3 space-y-1">
              {REPO_FILES.map((file) => {
                const isSelected = file.path === selectedFile.path;
                return (
                  <button
                    key={file.path}
                    type="button"
                    onClick={() => setSelectedFilePath(file.path)}
                    className={`w-full text-left rounded-md px-3 py-2.5 transition-colors cursor-pointer ${
                      isSelected
                        ? 'bg-[#1d2028] text-white'
                        : 'text-[#9ea5b2] hover:bg-white/[0.03] hover:text-white'
                    }`}
                  >
                    <div className="flex items-center gap-2">
                      <FileCode2 className={`h-3.5 w-3.5 shrink-0 ${isSelected ? 'text-[#ff5952]' : 'text-[#6c7380]'}`} />
                      <span className="font-mono text-xs font-medium truncate">{file.path}</span>
                    </div>
                    <div className="mt-1 pl-5.5 text-[11px] text-[#7c8390] line-clamp-1">
                      {file.category}
                    </div>
                  </button>
                );
              })}
            </aside>

            {/* Code Preview Pane */}
            <div className="lg:col-span-8 flex flex-col min-w-0">
              <div className="flex flex-wrap items-center justify-between gap-3 border-b border-white/[0.08] bg-[#14171e] px-4 py-3">
                <div className="min-w-0">
                  <div className="font-mono text-xs font-semibold text-white truncate">
                    {selectedFile.path}
                  </div>
                  <p className="mt-0.5 text-xs text-[#8d94a0]">{selectedFile.summary}</p>
                </div>

                <button
                  type="button"
                  onClick={() => void handleCopyFile(selectedFile.path, selectedFile.content)}
                  className="inline-flex items-center gap-1.5 rounded-md border border-white/[0.12] bg-[#0e1015] px-3 py-1.5 text-xs font-medium text-[#d8dce2] hover:text-white hover:border-white/25 transition-colors whitespace-nowrap shrink-0 cursor-pointer"
                >
                  {copiedPath === selectedFile.path ? (
                    <>
                      <Check className="h-3.5 w-3.5 text-[#ff665c]" />
                      Copied
                    </>
                  ) : (
                    <>
                      <Copy className="h-3.5 w-3.5" />
                      Copy File
                    </>
                  )}
                </button>
              </div>

              <div className="max-h-[540px] overflow-auto bg-[#0b0c10] p-4">
                <pre className="font-mono text-[12px] leading-[1.6] text-[#d4d8e0] whitespace-pre overflow-x-auto">
                  <code>{selectedFile.content}</code>
                </pre>
              </div>
            </div>
          </div>
        </section>

        {/* SECTION 4: Windows x64 VST3 Build & GitHub Actions CI/CD */}
        <section id="build-ci" className="border-t border-white/[0.08] pt-10 pb-6">
          <div className="grid grid-cols-1 md:grid-cols-3 gap-8">
            <div className="space-y-2">
              <h3 className="text-sm font-semibold text-white">01. Configure Windows x64</h3>
              <p className="text-xs leading-relaxed text-[#939aa6]">
                Uses the default Visual Studio generator on <span className="font-mono text-[#d4d8e0]">windows-latest</span> with JUCE 8.0.13 fetched automatically via CMake FetchContent.
              </p>
              <pre className="mt-2 rounded border border-white/[0.08] bg-[#111318] p-3 font-mono text-[11px] text-[#e1e4ea] overflow-x-auto">
                cmake -B build -A x64 -DJUCE_BUILD_EXTRAS=OFF -DJUCE_BUILD_EXAMPLES=OFF
              </pre>
            </div>

            <div className="space-y-2">
              <h3 className="text-sm font-semibold text-white">02. Compile VST3 Target</h3>
              <p className="text-xs leading-relaxed text-[#939aa6]">
                Builds strictly the 64-bit Windows VST3 binary (no AU, Standalone, or AAX targets) using static MSVC runtime linking.
              </p>
              <pre className="mt-2 rounded border border-white/[0.08] bg-[#111318] p-3 font-mono text-[11px] text-[#e1e4ea] overflow-x-auto">
                cmake --build build --config Release --target TAPUCHIPS_DELAY_EFFECT_VST3 --parallel
              </pre>
            </div>

            <div className="space-y-2">
              <h3 className="text-sm font-semibold text-white">03. GitHub Actions Artifact</h3>
              <p className="text-xs leading-relaxed text-[#939aa6]">
                The workflow verifies <span className="font-mono text-[#d4d8e0]">Contents/x86_64-win/TAPUCHIPS DELAY EFFECT.vst3</span> and uploads <span className="font-mono text-[#d4d8e0]">TAPUCHIPS-DELAY-EFFECT-Win64-VST3.zip</span> ready for FL Studio, Ableton, or Reaper.
              </p>
            </div>
          </div>
        </section>
      </main>
    </div>
  );
}
