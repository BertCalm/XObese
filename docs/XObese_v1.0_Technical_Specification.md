# XObese v1.0: Technical & Design Specification

**Vendor:** XO_OX | **Status:** Pre-Build Specification

**Format:** AU, VST3, Standalone (macOS) / AUv3, Standalone App (iOS)

---

## 1. DSP Architecture & Signal Flow

The engine relies on a **13-oscillator-per-voice architecture** with a maximum polyphony of **5 voices** (65 oscillators total). Voice allocation uses an oldest-voice-stealing strategy with a 5ms amplitude fade on stolen voices to prevent popping.

### 1.1 Oscillator Block

- **Osc 0 (Sub):** Bandlimited Triangle wave. Tracks MIDI Note at **-12st (one octave below root)**. Bypasses the main filter array to maintain low-end phase alignment. Routed directly to Master VCA. Octave offset is configurable via `p_sub_oct`.
- **Osc 1-12 (The Triplets):** Divided into 4 Groups (G1, G2, G3, G4).
  - Each group contains 3 oscillators: **Root**, **Root + 12st**, **Root - 12st**.
  - Detune Spread: G1 (Center), G2 (-5 cents), G3 (+5 cents), G4 (Stereo Wide, ±10 cents L/R).
  - **Stereo Panning:** G1 panned Center (0.0). G2 panned Left (-0.3). G3 panned Right (+0.3). G4's 3 oscillators are hard-panned: Root at Center, +12st hard-Left (-1.0), -12st hard-Right (+1.0) to achieve stereo width.

- **Mojo Engine (Crossfade Logic):**
  - **Value 0.0 (Analog):** Introduces a slow 0.1Hz Perlin noise LFO to oscillator pitch (±3 cents) and soft-clips the oscillator output.
  - **Value 1.0 (Digital):** Pure wavetable read. Morph targets: Sine (0.0) → Saw (0.33) → Square (0.66) → Noise (1.0). **Note:** The Noise position (1.0) crossfades from the Square wavetable into a white noise generator. Noise is not read from the wavetable — it is a separate stochastic source blended via equal-power crossfade at morph values > 0.66.

### 1.2 Filter Array

- **Configuration:** 4x Zero-Delay Feedback (ZDF) 4-pole lowpass ladder filters.
- **Routing:** Triplet Group 1 feeds Filter 1, Group 2 feeds Filter 2, etc.
- **Drive:** Internal saturation pre-filter to prevent volume loss at high resonance. Self-oscillation enabled at resonance > 0.95.

### 1.3 Amplitude Envelope (ADSR)

Each voice has a dedicated amplitude envelope applied at the Master VCA stage.

- **Attack:** Linear ramp from 0 to full amplitude.
- **Decay:** Exponential fall from peak to Sustain level.
- **Sustain:** Held level while note is active.
- **Release:** Exponential fall from Sustain to 0, triggered on note-off.

### 1.4 Filter Envelope

A dedicated decay envelope modulates the filter cutoff per-voice, adding timbral shape to each note.

- **Depth (`p_filt_env_amt`):** Bipolar control. Positive values sweep cutoff up from the base `p_filt_cut` value; negative values sweep down.
- **Attack:** Linear ramp to peak filter offset.
- **Decay:** Exponential fall from peak offset to 0.
- **Filter Key Tracking (`p_filt_ktrk`):** At 0.0, cutoff is static across the keyboard. At 1.0, cutoff tracks pitch 1:1 (one semitone of cutoff per semitone of pitch). Default 0.5 provides natural brightness scaling without extreme thinning at high notes.

### 1.5 Master "Obese" Saturation Stage

- **Algorithm:** Asymmetric waveshaper (polynomial soft-clipper) applied post-VCA, pre-FX.
- **Parameter:** `DriveAmt` controls the input gain to the waveshaper, compensating output volume inversely to maintain perceived loudness.

### 1.6 FX Bus

Signal chain is **serial**, processed in the following fixed order post-saturation:

1. **Bitcrusher:** Sample-rate reducer + bit-depth reducer. Applied first to preserve the grit of the saturation stage. When both Depth and Rate are at maximum (16-bit, 44.1kHz), the effect is bypassed (zero CPU cost).
2. **Chorus:** Stereo dual-voice chorus with independent L/R LFO phase offset (90 degrees). Adds width without mud. Bypassed when `p_fx_chorus_depth` = 0.0.
3. **Delay:** Mono-in, stereo-out ping-pong delay. Tap time can be free-running (ms) or synced to host BPM (1/4, 1/8, 1/8T, 1/16). Feedback is clamped at 0.95 to prevent runaway. Bypassed when `p_fx_delay_mix` = 0.0.
4. **Reverb:** Algorithmic stereo reverb (Dattorro topology). Size controls both room size and decay time proportionally. Bypassed when `p_fx_reverb_mix` = 0.0.

All FX operate at the session sample rate. No internal oversampling in the FX bus.

### 1.7 Master Output Stage

- **Master Volume (`p_master_vol`):** Final output gain control applied after the FX bus.
- **Brickwall Limiter:** A true-peak brickwall limiter at **0dBFS** on the final stereo output. Always active, not bypassable. 0.1ms lookahead, 50ms release. Prevents DAW bus clipping and speaker damage from stacked oscillator peaks.

### 1.8 MIDI Response

- **Velocity:** MIDI velocity (0-127) scales the amplitude envelope peak linearly. Velocity 127 = 0dB (full amplitude), Velocity 1 = -24dB. Additionally, velocity modulates filter envelope depth by 50% (i.e., soft hits open the filter less).
- **Aftertouch (Channel Pressure):** Mapped to filter cutoff offset. At max aftertouch, cutoff is boosted by +2 octaves from the current `p_filt_cut` value. Smoothed with a 10ms slew to prevent zipper noise.
- **Pitch Bend:** Standard ±2 semitone range (configurable, not exposed as automatable parameter).

---

## 2. Wavetable Format & Oscillator Detail

### 2.1 Wavetable Storage

- **Format:** Single-cycle waveforms stored as 2048-sample, 32-bit float arrays.
- **Built-in Tables:** Sine, Saw, Square are generated at startup via additive synthesis (bandlimited to Nyquist / 2 at each MIDI note to prevent aliasing). No external `.wav` files required for v1.0.
- **Interpolation:** Linear interpolation between adjacent wavetable positions during morph. Cubic interpolation on the sample-level read to reduce quantisation noise.
- **Anti-Aliasing:** Each waveform is pre-computed at multiple bandwidth-limited mip levels (one per octave, 10 levels for MIDI 0-127). The oscillator selects the appropriate mip level based on current pitch to suppress harmonics above Nyquist.

### 2.2 Analog Drift Model (Mojo = 0.0)

- **Pitch Drift:** Per-oscillator Perlin noise sampled at 0.1Hz, amplitude ±3 cents. Each of the 13 oscillators in a voice uses a different noise seed to prevent correlated drift.
- **Soft-Clip:** `tanh()` waveshaper applied per-oscillator at unity gain. Adds subtle even harmonics without changing perceived loudness.

### 2.3 LFO (Internal — Non-User-Facing)

The Mojo analog drift uses a single internal LFO per oscillator. No user-facing LFO is exposed in v1.0. Future versions may add a dedicated modulation LFO; the architecture should accommodate this via the modulation bus (see Architecture doc).

---

## 3. Parameter Dictionary

All parameters exposed to the host DAW for automation. Range format: [Min, Max] (Default).

### 3.1 Oscillator & Mix

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_mojo` | Mojo Blend | 0.0 to 1.0 | 0.5 | Analog drift vs. Digital wavetable |
| `p_sub_lvl` | Sub Level | -inf to +6dB | 0dB | Master volume of Triangle sub |
| `p_sub_oct` | Sub Octave | -2, -1, 0 (selector) | -1 | Sub oscillator octave offset from root (-24st, -12st, or unison) |
| `p_grp_mix` | Triplet Group Mix | 0.0 to 1.0 | 1.0 | Scales volume of Groups 2, 3, 4 |

### 3.2 Amplitude Envelope

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_amp_a` | Amp Attack | 0ms to 5000ms | 5ms | Time from note-on to peak amplitude |
| `p_amp_d` | Amp Decay | 0ms to 5000ms | 200ms | Time from peak to sustain level |
| `p_amp_s` | Amp Sustain | 0.0 to 1.0 | 0.8 | Held amplitude level while note is active |
| `p_amp_r` | Amp Release | 0ms to 10000ms | 150ms | Time from note-off to silence |

### 3.3 Filter

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_filt_cut` | Master Cutoff | 20Hz to 20kHz | 2000Hz | Macro controlling all 4 Group filters |
| `p_filt_res` | Master Resonance | 0.0 to 1.0 | 0.2 | Macro controlling all 4 Group filters |
| `p_filt_ktrk` | Filter Key Track | 0.0 to 1.0 | 0.5 | Keyboard tracking amount (1.0 = 1:1 pitch tracking) |
| `p_filt_env_amt` | Filter Env Depth | -1.0 to 1.0 | 0.5 | Bipolar cutoff modulation from filter envelope |
| `p_filt_env_a` | Filter Env Attack | 0ms to 5000ms | 1ms | Filter envelope attack time |
| `p_filt_env_d` | Filter Env Decay | 0ms to 5000ms | 300ms | Filter envelope decay time |

### 3.4 Saturation & Output

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_drive` | Obese Drive | 0.0 to 1.0 | 0.3 | Master asymmetric saturation |
| `p_master_vol` | Master Volume | -inf to 0dB | -6dB | Final output gain (post-FX, pre-limiter) |

### 3.5 FX Parameters

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_fx_crush_depth` | Bitcrush Depth | 16-bit to 2-bit | 16-bit (off) | Bit reduction depth |
| `p_fx_crush_rate` | Bitcrush Rate | 44100Hz to 500Hz | 44100Hz (off) | Sample rate reduction |
| `p_fx_chorus_rate` | Chorus Rate | 0.1Hz to 5.0Hz | 0.8Hz | Chorus LFO speed |
| `p_fx_chorus_depth` | Chorus Depth | 0.0 to 1.0 | 0.0 (off) | Chorus modulation depth |
| `p_fx_delay_time` | Delay Time | 1ms to 1000ms | 250ms | Delay tap time (sync-able to host BPM) |
| `p_fx_delay_fb` | Delay Feedback | 0.0 to 0.95 | 0.3 | Delay regeneration amount |
| `p_fx_delay_mix` | Delay Mix | 0.0 to 1.0 | 0.0 (off) | Dry/wet blend for delay |
| `p_fx_reverb_size` | Reverb Size | 0.0 to 1.0 | 0.5 | Room size / decay length |
| `p_fx_reverb_mix` | Reverb Mix | 0.0 to 1.0 | 0.0 (off) | Dry/wet blend for reverb |

### 3.6 Playable Surfaces

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_pad1_x` | Note Pad X-Axis | 0.0 to 1.0 | 0.5 | Target assignable via UI dropdown (see Sec. 3.7) |
| `p_pad1_y` | Note Pad Y-Axis | Note 24 to 96 | C3 | Pitch control |
| `p_pad2_x` | FX Pad X-Axis | 0.0 to 1.0 | 0.5 | Target assignable via UI dropdown (see Sec. 3.7) |
| `p_pad2_y` | FX Pad Y-Axis | 0.0 to 1.0 | 0.5 | Target assignable via UI dropdown (see Sec. 3.7) |

### 3.7 Modulation Destination Enum

The following parameter IDs are valid targets for the Pad X/Y axis assignment dropdowns. The UI dropdown renders these as human-readable names.

| Destination ID | Display Name |
|---|---|
| `p_mojo` | Mojo Blend |
| `p_sub_lvl` | Sub Level |
| `p_grp_mix` | Triplet Mix |
| `p_filt_cut` | Filter Cutoff |
| `p_filt_res` | Filter Resonance |
| `p_filt_env_amt` | Filter Env Depth |
| `p_drive` | Obese Drive |
| `p_fx_crush_depth` | Bitcrush Depth |
| `p_fx_crush_rate` | Bitcrush Rate |
| `p_fx_chorus_depth` | Chorus Depth |
| `p_fx_delay_time` | Delay Time |
| `p_fx_delay_fb` | Delay Feedback |
| `p_fx_delay_mix` | Delay Mix |
| `p_fx_reverb_size` | Reverb Size |
| `p_fx_reverb_mix` | Reverb Mix |

---

## 4. Playable Surface Algorithms (Note Pad)

The Note Pad requires specific logic to handle the "Fret" system and Magnetic Snapping.

### 4.1 Scale Library Arrays

Scales are defined as arrays of semitone intervals from the root.

- **Major Pentatonic:** `[0, 2, 4, 7, 9]`
- **Minor Pentatonic:** `[0, 3, 5, 7, 10]`
- **Natural Minor:** `[0, 2, 3, 5, 7, 8, 10]`
- **Dorian:** `[0, 2, 3, 5, 7, 9, 10]`
- **Acid (Hexatonic):** `[0, 1, 3, 7, 8, 10]`

### 4.2 Magnetic Snap Logic (Coder Spec)

When `SnapToScale == true`:

1. Read raw Y-axis coordinate (0.0 to 1.0).
2. Map Y to MIDI Note float based on current Octave Range setting.
3. Calculate the nearest valid note from the active Scale Array.
4. Apply interpolation (Lerp) over **20ms** from current pitch to the snapped pitch to prevent audio clicking.
5. **Visual:** The corresponding Fret line's opacity jumps to 100%, and thickness expands from 2px to 4px.

### 4.3 Cursor Lock Mode (macOS UI Logic)

- **Trigger:** User clicks a "Padlock" icon in the UI header.
- **Action:** `juce::MouseInputSource::enableUnboundedMouseMovement(true)` is called. Cursor is hidden.
- **Exit:** User presses `ESC` or `Spacebar`.

---

## 5. UI/UX Blueprint & Component States

UI must be responsive. Grid is defined in **relative percentages**, not absolute pixels, to accommodate iPad and Mac windows.

### 5.1 Layout Grid

- **Top Bar (10% height):** Preset Browser, Scale Selector Dropdown, Snap Toggle, Cursor Lock Toggle.
- **Main Body (70% height):**
  - Left 55%: Note Pad (Surface 1).
  - Right 45%: FX Pad (Surface 2).
- **Drawer Handle (5% height):** A tab at the bottom.
- **Voice Drawer (Expanded, covers bottom 40%):** Reveals 4 columns (one for each Triplet Group) containing Cutoff, Resonance, and Volume sliders.

### 5.2 Pop-Art Design System (The "Graduation" Ruleset)

- **Backgrounds:** Flat `#1C1C1E` (Dark Grey). No gradients.
- **Borders:** All interactive elements must have a **3px solid `#000000`** border to mimic KAWS/Murakami ink lines.
- **Typography:** Helvetica Neue Bold or SF Pro Display Black. Always uppercase.
- **The Reaction Icon:** Placed centrally between the two pads.
  - **State 0 (Idle):** Smiling face, standard colors.
  - **State 1 (Drive > 0.5):** Eyes change shape (e.g., to "X"s), colors invert, icon scales up by 10% on beat transients.

---

## 6. File System & Metadata

Presets are stored locally and packaged with the plugin.

### 6.1 Directory Structure

- **macOS:** `~/Library/Audio/Presets/XO_OX/XObese/`
- **iOS:** Sandbox Documents Directory.

### 6.2 JSON Schema (`.xobmeta`)

```json
{
  "schema_version": "1.0",
  "preset_name": "Murakami Bass",
  "category": "Acid",
  "author": "XO_OX",
  "description": "Heavy 808 sub with aggressive acid triplets.",
  "scale_lock": true,
  "active_scale": "Minor Pentatonic",
  "root_note": "E",
  "pad1_x_dest": "p_drive",
  "pad1_y_dest": "p_pad1_y",
  "pad2_x_dest": "p_fx_crush_depth",
  "pad2_y_dest": "p_fx_reverb_size",
  "parameters": {
    "p_mojo": 0.3,
    "p_sub_lvl": 0.0,
    "p_sub_oct": -1,
    "p_grp_mix": 1.0,
    "p_amp_a": 5,
    "p_amp_d": 200,
    "p_amp_s": 0.8,
    "p_amp_r": 150,
    "p_filt_cut": 1200,
    "p_filt_res": 0.45,
    "p_filt_ktrk": 0.5,
    "p_filt_env_amt": 0.7,
    "p_filt_env_a": 1,
    "p_filt_env_d": 250,
    "p_drive": 0.6,
    "p_master_vol": -6,
    "p_fx_crush_depth": 16,
    "p_fx_crush_rate": 44100,
    "p_fx_chorus_rate": 0.8,
    "p_fx_chorus_depth": 0.0,
    "p_fx_delay_time": 250,
    "p_fx_delay_fb": 0.3,
    "p_fx_delay_mix": 0.0,
    "p_fx_reverb_size": 0.5,
    "p_fx_reverb_mix": 0.0
  }
}
```

All keys in the `parameters` object correspond 1:1 to the Parameter Dictionary IDs (Sec. 3). On load, any missing key uses the parameter's default value — this ensures forward-compatibility when new parameters are added in future versions.

---

## 7. Signal Flow Summary

```
MIDI Note-On
    │
    ▼
┌─────────────────────────────────────────────┐
│  VOICE (x5 max polyphony)                   │
│                                              │
│  Osc 0 (Sub) ──────────────────────┐        │
│       -12st, triangle, no filter   │        │
│                                    │        │
│  Osc 1-3 (G1) ─► Filter 1 ─┐     │        │
│  Osc 4-6 (G2) ─► Filter 2 ─┤     │        │
│  Osc 7-9 (G3) ─► Filter 3 ─┤     ▼        │
│  Osc 10-12(G4)─► Filter 4 ─┴─► Σ Mix      │
│                                    │        │
│  Amp Envelope (ADSR) ──────────► VCA        │
│  Filter Envelope ──────────► Filters        │
│  Velocity ─────────► Amp peak + Filt depth  │
│  Aftertouch ───────► Filter cutoff offset   │
└────────────────────────┬────────────────────┘
                         │ (per-voice stereo out)
                         ▼
                    Σ Voice Mix
                         │
                         ▼
                 Obese Saturation
                         │
                         ▼
              ┌─── FX Bus (serial) ───┐
              │ Bitcrusher             │
              │ Chorus                 │
              │ Delay                  │
              │ Reverb                 │
              └───────────┬───────────┘
                          │
                          ▼
                    Master Volume
                          │
                          ▼
                  Brickwall Limiter
                          │
                          ▼
                   Stereo Output
```

---

## 8. Platform-Specific Considerations

### 8.1 macOS (AU / VST3 / Standalone)

- **Minimum OS:** macOS 12 (Monterey). Required for native Apple Silicon support.
- **Buffer Sizes:** Must operate correctly at 64, 128, 256, 512, 1024, and 2048 samples.
- **Sample Rates:** 44.1kHz, 48kHz, 88.2kHz, 96kHz. DSP must be sample-rate agnostic (all time-based parameters converted to samples internally).
- **Cursor Lock:** Uses `juce::MouseInputSource::enableUnboundedMouseMovement(true)` — macOS only. Not available on iOS.

### 8.2 iOS (AUv3 / Standalone App)

- **Minimum OS:** iOS 16.
- **AUv3 Memory Limit:** Keep total memory footprint under **100MB** to avoid being killed by the host. Wavetable mip levels are the largest allocation (~2048 samples × 4 bytes × 10 levels × 3 waveforms × 13 oscillators × 5 voices ≈ 16MB peak).
- **Touch Input:** Multi-touch via `juce::Component::mouseDrag` per finger. Both pads must track independent fingers simultaneously. No gesture recognisers that would conflict with host app gestures.
- **Audio Session:** Standalone app configures `AVAudioSession` category `.playback` with `.mixWithOthers` option. AUv3 inherits the host's audio session.
- **Background Audio:** Standalone app requests background audio entitlement. Audio continues when app is backgrounded (essential for live performance use).
- **Screen Sizes:** Must render correctly on iPad mini (8.3") through iPad Pro 13". The percentage-based layout grid (Sec. 5.1) handles this, but minimum touch target size is **44×44pt** per Apple HIG.
- **No Cursor Lock:** The Padlock icon is hidden on iOS builds. Touch input is inherently "locked" (finger stays on surface).

---

## 9. QA Acceptance Criteria

Before release candidate approval, the build must pass the following hard constraints:

- **Multi-Touch (iOS):** App must register simultaneous distinct touches on Surface 1 (Pitch) and Surface 2 (FX) without coordinate cross-talk.
- **Voice Stealing:** In Key Mode, playing a 6th note (exceeding 5-voice max polyphony, 65 oscillators) must steal the oldest voice smoothly with a **5ms envelope fade** to prevent popping.
- **CPU Thrashing:** Rapid, erratic movement across the Note Pad with SnapToScale enabled must not cause buffer underruns at a **128-sample buffer size** on base Apple Silicon.
- **UI Redraw:** The Reaction Icon animation must run at **60fps** and not block the audio processing thread.
- **iOS Memory:** Total memory footprint must stay under **100MB** during sustained 5-voice polyphony with all FX active.
- **Sample Rate Switch:** Changing sample rate in the host must not produce audio glitches or crashes. All DSP state must reinitialise cleanly.
- **Preset Recall:** Loading a `.xobmeta` preset must restore all parameters within **1 audio buffer** (no audible transition artifacts on instant preset change).
