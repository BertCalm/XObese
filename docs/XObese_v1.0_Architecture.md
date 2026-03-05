# XObese v1.0: C++ Architecture & Implementation Plan

**Vendor:** XO_OX | **Framework:** JUCE 7.x | **Standard:** C++17

---

## 1. Project & Build Structure

```
XObese/
├── CMakeLists.txt                    # Top-level CMake (JUCE via add_subdirectory or FetchContent)
├── JUCE/                             # JUCE framework (git submodule)
├── Source/
│   ├── PluginProcessor.h/.cpp        # juce::AudioProcessor — entry point
│   ├── PluginEditor.h/.cpp           # juce::AudioProcessorEditor — UI root
│   │
│   ├── DSP/
│   │   ├── Voice.h/.cpp              # Single voice: 13 oscillators + envelopes + filters
│   │   ├── Oscillator.h/.cpp         # Wavetable/analog oscillator with Mojo crossfade
│   │   ├── WavetableBank.h/.cpp      # Mip-mapped wavetable generation & storage
│   │   ├── SubOscillator.h/.cpp      # Bandlimited triangle sub (wraps Oscillator)
│   │   ├── LadderFilter.h/.cpp       # ZDF 4-pole lowpass with drive & self-oscillation
│   │   ├── Envelope.h/.cpp           # Generic ADSR envelope (used for amp + filter)
│   │   ├── Saturation.h/.cpp         # Asymmetric polynomial waveshaper
│   │   ├── MojoEngine.h/.cpp         # Perlin noise drift + analog soft-clip logic
│   │   ├── VoiceAllocator.h/.cpp     # Polyphony manager: 5-voice, oldest-stealing
│   │   └── SynthEngine.h/.cpp        # Top-level DSP: owns voices, FX bus, master out
│   │
│   ├── FX/
│   │   ├── FXBus.h/.cpp              # Serial FX chain manager
│   │   ├── Bitcrusher.h/.cpp         # Sample-rate + bit-depth reducer
│   │   ├── Chorus.h/.cpp             # Stereo dual-voice chorus
│   │   ├── PingPongDelay.h/.cpp      # Mono-in stereo-out delay with BPM sync
│   │   ├── Reverb.h/.cpp             # Dattorro algorithmic reverb
│   │   └── BrickwallLimiter.h/.cpp   # True-peak limiter (always-on)
│   │
│   ├── UI/
│   │   ├── MainLayout.h/.cpp         # Percentage-based grid container
│   │   ├── NotePad.h/.cpp            # Surface 1: pitch + X-axis mod
│   │   ├── FXPad.h/.cpp              # Surface 2: dual-axis mod
│   │   ├── TopBar.h/.cpp             # Preset browser, scale, snap, lock toggles
│   │   ├── VoiceDrawer.h/.cpp        # Bottom drawer: per-group filter/volume
│   │   ├── ReactionIcon.h/.cpp       # Animated icon between pads
│   │   ├── ScaleEngine.h/.cpp        # Scale arrays + magnetic snap algorithm
│   │   └── LookAndFeel_XObese.h/.cpp # Pop-Art design system (colors, borders, fonts)
│   │
│   ├── State/
│   │   ├── ParameterLayout.h/.cpp    # APVTS parameter tree definition
│   │   ├── PresetManager.h/.cpp      # Load/save .xobmeta JSON presets
│   │   └── ModDestinationMap.h/.cpp  # Pad axis → parameter routing
│   │
│   └── Util/
│       ├── PerlinNoise.h/.cpp        # 1D Perlin noise for analog drift
│       ├── SlewLimiter.h/.cpp        # Parameter smoothing (aftertouch, snap)
│       └── MathUtils.h              # Inline: dB conversion, freq-to-midi, clamp
│
├── Resources/
│   ├── Presets/                      # Factory .xobmeta files
│   └── Images/                       # Reaction icon states (SVG)
│
└── Tests/
    ├── DSP/                          # Unit tests for oscillator, filter, envelope
    ├── FX/                           # Unit tests for FX processors
    └── State/                        # Preset load/save round-trip tests
```

### 1.1 Build Targets (CMake)

```cmake
juce_add_plugin(XObese
    PLUGIN_MANUFACTURER_CODE  XoOx
    PLUGIN_CODE               Xobs
    FORMATS                   AU VST3 Standalone AUv3
    PRODUCT_NAME              "XObese"
    BUNDLE_ID                 com.xo-ox.xobese
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
)
```

- **macOS:** AU + VST3 + Standalone. Universal binary (arm64 + x86_64).
- **iOS:** AUv3 + Standalone App. arm64 only. Deployment target iOS 16.

---

## 2. Threading Model

### 2.1 Thread Responsibilities

| Thread | Owner | Responsibilities |
|---|---|---|
| **Audio Thread** | Host DAW / CoreAudio | `processBlock()` — all DSP, voice allocation, FX. **Zero allocation, zero locking.** |
| **Message Thread** | JUCE MessageManager | UI rendering, preset loading, parameter changes from GUI. |
| **Background Thread** | Optional (JUCE ThreadPool) | Wavetable pre-computation at startup. Not used during real-time playback. |

### 2.2 Thread-Safety Strategy

- **Parameters:** All parameter communication flows through `juce::AudioProcessorValueTreeState` (APVTS). GUI writes are atomic; audio thread reads are lock-free via `std::atomic<float>` underneath.
- **Preset Loading:** PresetManager writes parameter values on the message thread via `APVTS::getParameter()->setValueNotifyingHost()`. The audio thread picks up changes on the next buffer cycle. No direct state mutation from the message thread into DSP objects.
- **Pad Modulation:** Pad coordinates are written to `std::atomic<float>` by the UI. The audio thread reads them each buffer and routes to the assigned destination parameter via `ModDestinationMap`.
- **Voice Stealing:** Entirely handled within the audio thread in `VoiceAllocator`. No cross-thread communication needed.

### 2.3 Real-Time Safety Rules

All code running on the audio thread must obey:

1. **No heap allocation** (`new`, `malloc`, `std::vector::push_back`).
2. **No locks** (`std::mutex`, `juce::CriticalSection`).
3. **No system calls** (file I/O, logging, network).
4. **No unbounded loops** (all iteration counts are compile-time or voice-count bounded).

---

## 3. Class Hierarchy & Ownership

### 3.1 Core Ownership Graph

```
PluginProcessor (juce::AudioProcessor)
├── owns SynthEngine
│   ├── owns VoiceAllocator
│   │   └── owns Voice[5]
│   │       ├── owns Oscillator[13]  (1 sub + 12 triplet)
│   │       ├── owns LadderFilter[4]
│   │       ├── owns Envelope (amp)
│   │       └── owns Envelope (filter)
│   ├── owns Saturation
│   ├── owns FXBus
│   │   ├── owns Bitcrusher
│   │   ├── owns Chorus
│   │   ├── owns PingPongDelay
│   │   ├── owns Reverb
│   │   └── owns BrickwallLimiter
│   └── refs APVTS* (non-owning)
├── owns APVTS (AudioProcessorValueTreeState)
├── owns PresetManager
└── owns ModDestinationMap

PluginEditor (juce::AudioProcessorEditor)
├── owns MainLayout
│   ├── owns TopBar
│   ├── owns NotePad
│   ├── owns FXPad
│   ├── owns ReactionIcon
│   └── owns VoiceDrawer
├── owns LookAndFeel_XObese
└── refs PluginProcessor* (non-owning)
```

### 3.2 Key Interfaces

```cpp
// All DSP processors implement this for uniform lifetime management
struct DSPModule {
    virtual ~DSPModule() = default;
    virtual void prepare(double sampleRate, int maxBlockSize) = 0;
    virtual void reset() = 0;
};

// Voice interface
class Voice : public DSPModule {
public:
    void noteOn(int midiNote, float velocity);
    void noteOff();
    bool isActive() const;
    int getAge() const;  // for oldest-voice stealing
    void renderBlock(juce::AudioBuffer<float>& output, int numSamples);
};

// Envelope — reusable for amp and filter
class Envelope : public DSPModule {
public:
    void setADSR(float attackMs, float decayMs, float sustain, float releaseMs);
    void noteOn(float velocity);  // velocity scales peak
    void noteOff();
    float getNextSample();        // called per-sample on audio thread
    bool isIdle() const;
};

// FX modules
class FXModule : public DSPModule {
public:
    virtual void processBlock(juce::AudioBuffer<float>& buffer) = 0;
    virtual bool isBypassed() const = 0;  // skip processing when inactive
};
```

---

## 4. Signal Flow Implementation

### 4.1 processBlock() Sequence

```cpp
void SynthEngine::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi) {
    // 1. Read all parameter values from APVTS (once per block)
    updateParametersFromAPVTS();

    // 2. Route pad modulation to destination parameters
    modDestinationMap.applyPadValues();

    // 3. Process MIDI events and allocate/steal voices
    voiceAllocator.handleMidiEvents(midi);

    // 4. Render each active voice and sum into buffer
    buffer.clear();
    for (auto& voice : voices) {
        if (voice.isActive()) {
            voice.renderBlock(voiceBuffer, buffer.getNumSamples());
            addBuffers(buffer, voiceBuffer);
        }
    }

    // 5. Saturation stage (in-place)
    saturation.processBlock(buffer);

    // 6. FX chain (serial, in-place)
    fxBus.processBlock(buffer);

    // 7. Master volume + limiter is inside fxBus (final stage)
}
```

### 4.2 Voice::renderBlock() Sequence

```cpp
void Voice::renderBlock(AudioBuffer<float>& output, int numSamples) {
    for (int sample = 0; sample < numSamples; ++sample) {
        // Envelopes
        float ampEnv = ampEnvelope.getNextSample();
        float filtEnv = filterEnvelope.getNextSample();

        // Sub oscillator (bypasses filters)
        float sub = subOsc.getNextSample() * subLevel;

        // Triplet groups through their filters
        float left = 0.0f, right = 0.0f;
        for (int g = 0; g < 4; ++g) {
            float groupSample = 0.0f;
            for (int o = 0; o < 3; ++o) {
                groupSample += tripletOsc[g * 3 + o].getNextSample();
            }
            // Apply filter with envelope modulation
            float cutoffMod = baseCutoff + filtEnv * filtEnvDepth + keyTrackOffset;
            filters[g].setCutoff(cutoffMod);
            groupSample = filters[g].processSample(groupSample);

            // Pan and sum
            left  += groupSample * panL[g] * groupMix[g];
            right += groupSample * panR[g] * groupMix[g];
        }

        // Sum with sub and apply amp envelope
        output.setSample(0, sample, (left + sub) * ampEnv);
        output.setSample(1, sample, (right + sub) * ampEnv);
    }

    // Check if voice is finished (amp envelope idle)
    if (ampEnvelope.isIdle()) active = false;
}
```

---

## 5. Parameter Management

### 5.1 APVTS Layout

All parameters are registered in a single `juce::AudioProcessorValueTreeState::ParameterLayout` created at construction time. Parameter IDs match the spec's `p_*` naming convention exactly.

```cpp
static AudioProcessorValueTreeState::ParameterLayout createParameterLayout() {
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    // Oscillator & Mix
    params.push_back(std::make_unique<AudioParameterFloat>(
        "p_mojo", "Mojo Blend", NormalisableRange<float>(0.f, 1.f), 0.5f));
    params.push_back(std::make_unique<AudioParameterFloat>(
        "p_sub_lvl", "Sub Level", NormalisableRange<float>(-100.f, 6.f), 0.f));
    params.push_back(std::make_unique<AudioParameterChoice>(
        "p_sub_oct", "Sub Octave", StringArray{"-2", "-1", "0"}, 1));
    // ... all ~30 parameters following same pattern
    return { params.begin(), params.end() };
}
```

### 5.2 ModDestinationMap

```cpp
class ModDestinationMap {
    // Each pad axis stores its target parameter ID
    std::atomic<ParameterID> pad1_x_dest, pad1_y_dest, pad2_x_dest, pad2_y_dest;

    // Pad coordinate values (written by UI, read by audio)
    std::atomic<float> pad1_x_val, pad1_y_val, pad2_x_val, pad2_y_val;

    // Called once per audio block
    void applyPadValues() {
        // Read pad coordinates and write to the target parameter
        // Uses APVTS parameter pointers cached at prepare()
    }
};
```

---

## 6. Memory Budget (iOS Constraint)

| Component | Calculation | Size |
|---|---|---|
| Wavetable mip levels | 2048 × 4B × 10 levels × 3 waveforms | ~240 KB |
| Per-voice oscillator state | 13 oscs × ~64B state each × 5 voices | ~4 KB |
| Per-voice filter state | 4 filters × ~128B × 5 voices | ~2.5 KB |
| FX delay buffer | 1 sec × 48000 × 4B × 2ch | ~375 KB |
| FX reverb state | Dattorro (~8 delay lines × ~4096 × 4B) | ~128 KB |
| UI components | Estimated | ~5 MB |
| JUCE framework overhead | Estimated | ~15 MB |
| **Total estimate** | | **~25 MB** |

Well within the 100MB iOS AUv3 budget. Leaves headroom for factory presets and images.

---

## 7. Implementation Phases

### Phase 1: Foundation (Audio Skeleton)
- CMake project setup with JUCE
- PluginProcessor / PluginEditor scaffolding
- APVTS parameter layout (all 30 params)
- Basic sine oscillator producing sound
- **Milestone:** Plugin loads in DAW, produces a sine tone on MIDI note-on

### Phase 2: Core DSP
- WavetableBank (mip-mapped Sine/Saw/Square generation)
- Oscillator with wavetable morph
- Voice with 13 oscillators, proper tuning/detuning/panning
- VoiceAllocator (5-voice, oldest-stealing)
- Amp Envelope (ADSR)
- **Milestone:** Polyphonic playback with detuned unison sound

### Phase 3: Filters & Modulation
- LadderFilter (ZDF 4-pole)
- Filter Envelope
- Filter Key Tracking
- MojoEngine (Perlin drift + soft-clip)
- Mojo crossfade between analog/digital modes
- Velocity → amp/filter mapping
- Aftertouch → cutoff mapping
- **Milestone:** Full subtractive synth voice chain working

### Phase 4: Saturation & FX
- Saturation stage
- Bitcrusher
- Chorus
- PingPongDelay (with BPM sync)
- Reverb (Dattorro)
- BrickwallLimiter
- FXBus serial chain
- **Milestone:** Complete audio signal path from oscillator to output

### Phase 5: UI
- LookAndFeel_XObese (pop-art design system)
- MainLayout (percentage grid)
- NotePad with ScaleEngine (magnetic snap)
- FXPad
- TopBar (preset browser, scale selector, toggles)
- VoiceDrawer
- ReactionIcon (animated states)
- Cursor Lock (macOS only)
- **Milestone:** Fully interactive UI controlling all parameters

### Phase 6: State & Presets
- PresetManager (JSON read/write)
- ModDestinationMap (pad → parameter routing)
- Factory preset pack
- **Milestone:** Presets save, load, and recall all state correctly

### Phase 7: Platform Polish & QA
- iOS build (AUv3 + Standalone)
- Multi-touch testing
- Memory profiling (iOS 100MB budget)
- CPU profiling at 128-sample buffer
- Sample rate switching
- Final QA acceptance criteria (Sec. 9 of spec)
- **Milestone:** Release candidate

---

## 8. Key Design Decisions & Trade-offs

| Decision | Rationale |
|---|---|
| Per-sample envelope processing | Required for 5ms voice-steal fade accuracy. Block-based would introduce audible steps. |
| ZDF ladder filter (not SVF) | Matches the classic "fat" analog bass sound. More expensive than SVF but essential for the product identity. |
| Serial FX chain (not parallel) | Simpler routing, more predictable sound. Bitcrush → Chorus → Delay → Reverb is the expected signal flow for acid/bass music. |
| Dattorro reverb (not convolution) | Lower CPU cost, smaller memory footprint. Convolution quality not needed for a synth reverb. |
| No user-facing LFO in v1.0 | Keeps the UI minimal (two-pad interface). Pads provide real-time modulation instead. Architecture supports adding LFO in v1.1 via the modulation bus. |
| Wavetable mip levels at startup | Small one-time cost (~240KB) eliminates per-sample aliasing checks. Essential for real-time on iOS. |
| `std::atomic<float>` for pad values | Lock-free, single-writer (UI) / single-reader (audio). No need for FIFO or message queue for continuous pad data. |
| Brickwall limiter always-on | 65 oscillators can easily exceed 0dBFS. Making it bypassable invites user error and speaker damage. |
