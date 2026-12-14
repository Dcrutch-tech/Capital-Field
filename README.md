# Capital Field

Capital Field is a JUCE VST3 instrument that detects drum transients in an imported audio loop and recreates them as MIDI events and audio.

## Current prototype

- Load a WAV, AIFF, FLAC, or Ogg loop.
- Detect transient positions and heuristically classify kick, snare, and hi-hat hits.
- Play MIDI notes (36, 38, and 42) and simple synthesized drum sounds.
- Blend sliced hits from the imported loop with the synthesized layer using separate level controls.
- Start and stop pattern playback with the plug-in's Play pattern control.

The detector is a lightweight transient/energy heuristic, not a source-separation or machine-learning model. Results depend on the clarity of the loop and may need editing in a later version.

## Build

Requires CMake 3.22+, a C++17 compiler, and the platform dependencies documented by JUCE. CMake downloads JUCE 8.0.6 when configuring.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```
