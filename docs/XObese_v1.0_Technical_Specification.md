# XObese v1.0: Technical & Design Specification

**Vendor:** XO_OX | **Status:** Pre-Build Specification

**Format:** AU, VST3, Standalone (macOS) / AUv3, Standalone App (iOS)

---

## 1. DSP Architecture & Signal Flow

The engine relies on a **13-voice monophonic/polyphonic architecture**.

### 1.1 Oscillator Block

- **Osc 0 (Sub):** Bandlimited Triangle wave. Tracks MIDI Note. Bypasses the main filter array to maintain low-end phase alignment. Routed directly to Master VCA.
- **Osc 1-12 (The Triplets):** Divided into 4 Groups (G1, G2, G3, G4).
  - Each group contains 3 oscillators: **Root**, **Root + 12st**, **Root - 12st**.
  - Detune Spread: G1 (Center), G2 (-5 cents), G3 (+5 cents), G4 (Stereo Wide, ±10 cents L/R).

- **Mojo Engine (Crossfade Logic):**
  - **Value 0.0 (Analog):** Introduces a slow 0.1Hz Perlin noise LFO to oscillator pitch (±3 cents) and soft-clips the oscillator output.
  - **Value 1.0 (Digital):** Pure wavetable read. Morph targets: Sine (0.0) → Saw (0.33) → Square (0.66) → Noise (1.0).

### 1.2 Filter Array

- **Configuration:** 4x Zero-Delay Feedback (ZDF) 4-pole lowpass ladder filters.
- **Routing:** Triplet Group 1 feeds Filter 1, Group 2 feeds Filter 2, etc.
- **Drive:** Internal saturation pre-filter to prevent volume loss at high resonance. Self-oscillation enabled at resonance > 0.95.

### 1.3 Master "Obese" Saturation Stage

- **Algorithm:** Asymmetric waveshaper (polynomial soft-clipper) applied post-VCA, pre-FX.
- **Parameter:** `DriveAmt` controls the input gain to the waveshaper, compensating output volume inversely to maintain perceived loudness.

---

## 2. Parameter Dictionary

All parameters exposed to the host DAW for automation. Range format: [Min, Max] (Default).

| ID | Parameter Name | Range / Type | Default | Description |
|---|---|---|---|---|
| `p_mojo` | Mojo Blend | 0.0 to 1.0 | 0.5 | Analog drift vs. Digital wavetable |
| `p_sub_lvl` | Sub Level | -inf to +6dB | 0dB | Master volume of Triangle sub |
| `p_grp_mix` | Triplet Group Mix | 0.0 to 1.0 | 1.0 | Scales volume of Groups 2, 3, 4 |
| `p_filt_cut` | Master Cutoff | 20Hz to 20kHz | 2000Hz | Macro controlling all 4 Group filters |
| `p_filt_res` | Master Resonance | 0.0 to 1.0 | 0.2 | Macro controlling all 4 Group filters |
| `p_drive` | Obese Drive | 0.0 to 1.0 | 0.3 | Master asymmetric saturation |
| `p_pad1_x` | Note Pad X-Axis | 0.0 to 1.0 | 0.5 | Target assignable via UI dropdown |
| `p_pad1_y` | Note Pad Y-Axis | Note 24 to 96 | C3 | Pitch control |
| `p_pad2_x` | FX Pad X-Axis | 0.0 to 1.0 | 0.5 | Target assignable via UI dropdown |
| `p_pad2_y` | FX Pad Y-Axis | 0.0 to 1.0 | 0.5 | Target assignable via UI dropdown |

---

## 3. Playable Surface Algorithms (Note Pad)

The Note Pad requires specific logic to handle the "Fret" system and Magnetic Snapping.

### 3.1 Scale Library Arrays

Scales are defined as arrays of semitone intervals from the root.

- **Major Pentatonic:** `[0, 2, 4, 7, 9]`
- **Minor Pentatonic:** `[0, 3, 5, 7, 10]`
- **Natural Minor:** `[0, 2, 3, 5, 7, 8, 10]`
- **Dorian:** `[0, 2, 3, 5, 7, 9, 10]`
- **Acid (Hexatonic):** `[0, 1, 3, 7, 8, 10]`

### 3.2 Magnetic Snap Logic (Coder Spec)

When `SnapToScale == true`:

1. Read raw Y-axis coordinate (0.0 to 1.0).
2. Map Y to MIDI Note float based on current Octave Range setting.
3. Calculate the nearest valid note from the active Scale Array.
4. Apply interpolation (Lerp) over **20ms** from current pitch to the snapped pitch to prevent audio clicking.
5. **Visual:** The corresponding Fret line's opacity jumps to 100%, and thickness expands from 2px to 4px.

### 3.3 Cursor Lock Mode (macOS UI Logic)

- **Trigger:** User clicks a "Padlock" icon in the UI header.
- **Action:** `juce::MouseInputSource::enableUnboundedMouseMovement(true)` is called. Cursor is hidden.
- **Exit:** User presses `ESC` or `Spacebar`.

---

## 4. UI/UX Blueprint & Component States

UI must be responsive. Grid is defined in **relative percentages**, not absolute pixels, to accommodate iPad and Mac windows.

### 4.1 Layout Grid

- **Top Bar (10% height):** Preset Browser, Scale Selector Dropdown, Snap Toggle, Cursor Lock Toggle.
- **Main Body (70% height):**
  - Left 55%: Note Pad (Surface 1).
  - Right 45%: FX Pad (Surface 2).
- **Drawer Handle (5% height):** A tab at the bottom.
- **Voice Drawer (Expanded, covers bottom 40%):** Reveals 4 columns (one for each Triplet Group) containing Cutoff, Resonance, and Volume sliders.

### 4.2 Pop-Art Design System (The "Graduation" Ruleset)

- **Backgrounds:** Flat `#1C1C1E` (Dark Grey). No gradients.
- **Borders:** All interactive elements must have a **3px solid `#000000`** border to mimic KAWS/Murakami ink lines.
- **Typography:** Helvetica Neue Bold or SF Pro Display Black. Always uppercase.
- **The Reaction Icon:** Placed centrally between the two pads.
  - **State 0 (Idle):** Smiling face, standard colors.
  - **State 1 (Drive > 0.5):** Eyes change shape (e.g., to "X"s), colors invert, icon scales up by 10% on beat transients.

---

## 5. File System & Metadata

Presets are stored locally and packaged with the plugin.

### 5.1 Directory Structure

- **macOS:** `~/Library/Audio/Presets/XO_OX/XObese/`
- **iOS:** Sandbox Documents Directory.

### 5.2 JSON Schema (`.xobmeta`)

```json
{
  "preset_name": "Murakami Bass",
  "category": "Acid",
  "author": "XO_OX",
  "scale_lock": true,
  "active_scale": "Minor Pentatonic",
  "root_note": "E",
  "pad1_x_dest": "p_drive",
  "pad2_x_dest": "fx_bitcrush_depth",
  "pad2_y_dest": "fx_reverb_size",
  "description": "Heavy 808 sub with aggressive acid triplets."
}
```

---

## 6. QA Acceptance Criteria

Before release candidate approval, the build must pass the following hard constraints:

- **Multi-Touch (iOS):** App must register simultaneous distinct touches on Surface 1 (Pitch) and Surface 2 (FX) without coordinate cross-talk.
- **Voice Stealing:** In Key Mode, playing a 5th note (triggering 65 oscillators total) must steal the oldest voice smoothly with a **5ms envelope fade** to prevent popping.
- **CPU Thrashing:** Rapid, erratic movement across the Note Pad with SnapToScale enabled must not cause buffer underruns at a **128-sample buffer size** on base Apple Silicon.
- **UI Redraw:** The Reaction Icon animation must run at **60fps** and not block the audio processing thread.
