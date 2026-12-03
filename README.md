# Beat — rhythmic time, pitch and glitch processor

Beat is an original JUCE VST3 effect for rhythmic performance and sound design. It provides five tempo-aware lanes: Beat Repeat, Stutter, Gate, Pitch and Glitch. Each lane has an enable switch, mix, a focused control, and a beat-division selector (whole through 1/64 notes, plus triplets). The 16-step Parameter Grid lets you pick any effect parameter (On, Mix, core control, or division) or Output Mix, draw its own repeating pattern, and map it to the effect. The grid loop has its own tempo division selector. The waveform library includes ramps, triangle, sine and pulse patterns, Beat Repeat burst/build patterns, and Time Stretch slowdown curves. Choose a target and preset, then Apply + Map to write the 16 steps and enable that target. Points snap to steps; Snap + Quantize rounds values to 1/16 increments. All 336 grid steps and 21 mapping switches are host-automatable and saved with plugin state. A Randomize All button generates a new value for every plugin parameter on each click. Pitch alternates between positive and negative shifts on each selected division. Beat Repeat passes the first half of each selected beat interval, then retriggers a captured slice during the second half; its repeat count ranges from 2 to 16; Stutter repeats a synchronized slice; Gate chops to a beat grid; Glitch combines beat-synced retriggering with bit reduction.

The interface uses a dark, minimal layout with a bright accent color. Timing follows host tempo and beat position; when tempo is unavailable, Beat uses 120 BPM. Each effect has its own synced cycle division. The grid can target every effect On, Mix, main control, and division parameter, plus Output Mix; each target has its own 16-step pattern and MAP switch. Select a grid loop division, choose a waveform preset and target, then Apply + Map; or click and drag to draw. Host automation can control grid steps and effect parameters. Randomize All changes the full parameter state, including mappings and patterns.

## Build on Windows

Requirements: Visual Studio 2022 with the **Desktop development with C++** workload, CMake 3.22+, Git, and an internet connection on the first configure (CMake fetches JUCE 8.0.6).

From Developer PowerShell in this folder:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Beat_VST3
```

The VST3 bundle is created at `build/Beat_artefacts/Release/VST3/Beat.vst3`. To build on GitHub, push this folder to a repository. The included GitHub Actions workflow builds x64 on pushes and pull requests and uploads the VST3 bundle as an artifact.

This source project does not include a prebuilt binary.
