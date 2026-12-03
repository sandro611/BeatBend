# Beat — rhythmic time, pitch and glitch processor

Beat is an original JUCE VST3 effect for rhythmic performance and sound design. It provides five tempo-aware lanes: Tape Stop, Stutter, Gate, Pitch and Glitch. Each lane has an enable switch, mix, a focused control, and a beat-division selector (whole through 1/64 notes, plus triplets). The 16-point Shape Grid lets you draw a repeating modulation curve for the selected lane. Points snap to steps; Snap + Quantize rounds values to 1/16 increments. All 80 grid points are host-automatable and saved with plugin state. Pitch alternates between positive and negative shifts on each selected division. Tape Stop brakes playback near the end of each division; Stutter repeats a synchronized slice; Gate chops to a beat grid; Glitch combines beat-synced retriggering with bit reduction.

The interface uses a dark, minimal layout with a bright accent color. Timing follows host tempo and beat position; when tempo is unavailable, Beat uses 120 BPM. Each lane has its own synced cycle division, and its drawn 16-point pattern repeats over that cycle. Click or drag to draw; host automation can target each grid point and all lane controls.

## Build on Windows

Requirements: Visual Studio 2022 with the **Desktop development with C++** workload, CMake 3.22+, Git, and an internet connection on the first configure (CMake fetches JUCE 8.0.6).

From Developer PowerShell in this folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Beat_VST3
```

The VST3 bundle is created at `build/Beat_artefacts/Release/VST3/Beat.vst3`. To build on GitHub, push this folder to a repository. The included GitHub Actions workflow builds x64 on pushes and pull requests and uploads the VST3 bundle as an artifact.

This source project does not include a prebuilt binary.
