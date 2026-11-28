# styr

One-shot sample morpher (VST3 instrument + Standalone). Drop up to 3 one-shots, fragment them, granulate them,
and morph them together in the spectral domain. Every parameter is shown as a percentage.

## Build

Needs CMake 3.22+, a C++17 compiler (VS 2022 / Xcode / gcc) and git (JUCE 8 is fetched automatically).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

The VST3 is copied to your system VST3 folder after the build. A standalone app is built too, which is the
quickest way to test (play it with a MIDI keyboard or the on-screen keyboard in the standalone settings).

## How it sounds

Each MIDI note triggers all loaded slots. Per slot, the signal path is:

0. **Trim**: drag the two amber handles on a slot's waveform to set where the one-shot starts (START) and ends (END), in % of its length. Playback, LOOP, FRAG, SCATTER and the granulizer all stay inside that region, and G-POS is relative to it. Double-click a handle to reset it. DICE leaves the trim alone, INIT resets it.
0b. **Envelopes**: every slot has its own ADSR (ENVELOPE row), and the LAYER ENVELOPE under the monitor shapes all three slots together. ATTACK 1 ms-2 s, DECAY 5 ms-3 s, SUSTAIN 0-100 %, RELEASE 5 ms-4 s. Releasing a key starts the release of the layer and of every slot, so a one-shot is cut by its release when the note is shorter than the sample (raise RELEASE to let it ring). The monitor curve is drawn on a real time axis with the exact times underneath. DICE leaves the envelopes, the trim and OUTPUT alone.
1. **Playback**: pitch +/-24 semitones (PITCH) plus the MIDI note (C3 = original pitch), REV, LOOP, FREEZE.
2. **FRAG / SCATTER**: Hann-windowed fragments (400 ms down to 12 ms). FRAG also adds stutter repeats; SCATTER makes fragments jump to random positions and play backwards.
3. **GRANULIZER** (GRAIN button): replaces step 2 with a grain cloud. G-SIZE 5-250 ms, G-RATE 2-80 grains/s, G-POS = where in the sample, G-SPRAY = position and pitch scatter. Gain is normalised by grain overlap.
4. **Spectral morph** (shared by all 3 slots, 2048-point STFT, 75% overlap):
   * magnitudes are blended geometrically + arithmetically, so the slots merge instead of stacking
   * MORPH 0% = plain weighted blend, 100% = each frequency bin is "painted" by whichever slot dominates it
   * the phase of each bin comes from the dominant slot, which keeps transients coherent
   * SMEAR holds and decays the spectrum across frames, TONE tilts it (+/-6 dB/oct at the extremes)
5. **INSANITY** (TV knob): spectral warping, random band holes, phase scatter and frame stutter.
6. **Output**: DC blocker, then a fast peak limiter with a soft-knee tanh clipper (it can't exceed 0 dBFS), then OUTPUT.

Latency is 2048 samples (about 46 ms at 44.1 kHz) and is reported to the host for compensation.

## Presets

SAVE / LOAD on the TV write `.styr` files holding all knob values and the file paths of the three samples.
Your DAW project also stores everything automatically (sample paths included). Keep the sample files where they are.

## Status

The sources compile cleanly against JUCE 8.0.4, but the plugin has not been fully built, run or listened to yet. Likely first-build tweaks:
* if the output level is wrong by a constant factor, change `kIfftScale` in `Dsp.h`
* the output is mono (duplicated to both channels)
* the audio thread may free an old sample when you replace one mid-playback (rare; fine for now)
