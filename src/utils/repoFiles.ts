import cmakeLists from '../../CMakeLists.txt?raw';
import githubWorkflow from '../../.github/workflows/build.yml?raw';
import readmeMd from '../../README.md?raw';
import tapuchipsDspH from '../../Source/TapuchipsDsp.h?raw';
import pluginProcessorH from '../../Source/PluginProcessor.h?raw';
import pluginProcessorCpp from '../../Source/PluginProcessor.cpp?raw';
import pluginEditorH from '../../Source/PluginEditor.h?raw';
import pluginEditorCpp from '../../Source/PluginEditor.cpp?raw';
import lookAndFeelH from '../../Source/TapuchipsLookAndFeel.h?raw';
import lookAndFeelCpp from '../../Source/TapuchipsLookAndFeel.cpp?raw';

export interface RepoFile {
  path: string;
  label: string;
  category: 'Build & CI' | 'DSP Engine' | 'Processor' | 'GUI & LookAndFeel';
  language: 'cmake' | 'yaml' | 'cpp' | 'markdown';
  summary: string;
  content: string;
}

export const REPO_FILES: RepoFile[] = [
  {
    path: 'CMakeLists.txt',
    label: 'CMakeLists.txt',
    category: 'Build & CI',
    language: 'cmake',
    summary: 'C++20, JUCE 8.0.13 FetchContent, Windows x64 VST3-only build configuration.',
    content: cmakeLists,
  },
  {
    path: '.github/workflows/build.yml',
    label: '.github/workflows/build.yml',
    category: 'Build & CI',
    language: 'yaml',
    summary: 'GitHub Actions workflow for windows-latest using default Visual Studio generator and VST3 bundle packaging.',
    content: githubWorkflow,
  },
  {
    path: 'Source/TapuchipsDsp.h',
    label: 'Source/TapuchipsDsp.h',
    category: 'DSP Engine',
    language: 'cpp',
    summary: 'Real-time-safe 5-stage stereo DSP pipeline: Octave-Up Delay, Pitch/Bitcrush/Air EQ/Auto-Pan, Bouncing Echoes, Mid Space Reverb, Filtered Delay Tail.',
    content: tapuchipsDspH,
  },
  {
    path: 'Source/PluginProcessor.h',
    label: 'Source/PluginProcessor.h',
    category: 'Processor',
    language: 'cpp',
    summary: 'JUCE AudioProcessor declaration, APVTS parameter IDs, and DSP engine member ownership.',
    content: pluginProcessorH,
  },
  {
    path: 'Source/PluginProcessor.cpp',
    label: 'Source/PluginProcessor.cpp',
    category: 'Processor',
    language: 'cpp',
    summary: 'APVTS layout (Effect, Dry/Wet, Bypass, Delay Chain), AudioPlayHead BPM sync with 120 BPM fallback, and click-free processing.',
    content: pluginProcessorCpp,
  },
  {
    path: 'Source/PluginEditor.h',
    label: 'Source/PluginEditor.h',
    category: 'GUI & LookAndFeel',
    language: 'cpp',
    summary: 'TapuchipsRotarySlider (Shift+drag fine control) and 16:9 fixed-aspect AudioProcessorEditor header.',
    content: pluginEditorH,
  },
  {
    path: 'Source/PluginEditor.cpp',
    label: 'Source/PluginEditor.cpp',
    category: 'GUI & LookAndFeel',
    language: 'cpp',
    summary: 'FL Studio-safe resizing (640x360 to 1600x900), brushed aluminum chassis renderer, ruby pilot lamp, and APVTS attachments.',
    content: pluginEditorCpp,
  },
  {
    path: 'Source/TapuchipsLookAndFeel.h',
    label: 'Source/TapuchipsLookAndFeel.h',
    category: 'GUI & LookAndFeel',
    language: 'cpp',
    summary: 'Custom JUCE LookAndFeel_V4 header for machined knobs, ruby pilot lamp, hardware toggles, and crimson pinstriping.',
    content: lookAndFeelH,
  },
  {
    path: 'Source/TapuchipsLookAndFeel.cpp',
    label: 'Source/TapuchipsLookAndFeel.cpp',
    category: 'GUI & LookAndFeel',
    language: 'cpp',
    summary: 'Resolution-independent vector drawing for calibrated 0–10 EFFECT dial, DRY/WET scale, faceted ruby lens, and 3D chrome toggles.',
    content: lookAndFeelCpp,
  },
  {
    path: 'README.md',
    label: 'README.md',
    category: 'Build & CI',
    language: 'markdown',
    summary: 'Architecture overview, parameter map, and Windows x64 CMake build instructions.',
    content: readmeMd,
  },
];
