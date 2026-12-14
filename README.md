# SmallStone by oncTom

A vintage-flavoured, four-stage OTA phaser inspired by the classic Small Stone pedal — rebuilt as a
cross-platform audio plug-in with a fully custom, aged 3D interface.

![SmallStone interface](docs/screenshot.png)

## Features

- **Four detuned all-pass stages** with a soft, asymmetric LFO for the slow, vocal sweep associated
  with the original circuit.
- **Color switch** engages a resonant feedback path around the all-pass network for a deeper,
  more pronounced phase.
- **One rate control** (0.05 – 8 Hz, reverse-log taper) plus an authentic footswitch-style bypass.
- **Soft, click-free bypass** with parameter smoothing; the host bypass parameter is exposed too.
- **Mono and stereo** layouts. Subtle per-channel stage tolerances give stereo sources a little
  natural width without turning the effect into a stereo chorus.
- **Custom 3D GUI**: extruded enclosure, chrome hardware, knurled knob, brushed and chipped paint,
  grime, scratches and a small oncTom badge. Fully resizable with a locked aspect ratio.
- **VST3 + Standalone** on Linux / Windows, **AU + VST3 + Standalone** on macOS.
- Built with CMake, with DSP unit tests, an offline UI previewer and GitHub Actions CI.

## Controls

| Control | What it does |
| --- | --- |
| **RATE** | LFO speed, from a very slow drift to a fast wobble. Double-click to return to the default (0.6 Hz). |
| **COLOR** | Up engages the feedback loop. Down is the classic, gentler four-stage sweep. |
| **Footswitch** | Toggles the effect. The small amber jewel above the switch shows the active state. |

All three controls are host-automatable and saved with the session.

## Building

### Requirements

- CMake 3.25 or newer for the bundled presets (a manual configure works from CMake 3.22)
- A C++17 compiler (GCC, Clang, Apple Clang or MSVC)
- JUCE 9 (the project is developed against JUCE 9.0.7)
- Platform SDKs:
  - **Linux:** ALSA, X11, Xrandr, Xinerama, Xcursor, FreeType, Fontconfig and OpenGL headers
  - **macOS:** full Xcode (the Command Line Tools alone are not sufficient for the Xcode generator)
  - **Windows:** Visual Studio 2022 (Desktop development with C++)

JUCE can be supplied in any of these ways:

1. Install it so that `find_package(JUCE CONFIG REQUIRED)` works.
2. Set `SMALLSTONE_JUCE_DIR` to a JUCE source checkout.
3. Set the `JUCE_DIR` environment variable to a checkout.
4. Put a checkout at `~/JUCE` (the default used by the development environment).

### Linux / macOS

```bash
git clone https://github.com/oncTom/SmallStone.git
cd SmallStone

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSMALLSTONE_JUCE_DIR=~/JUCE
cmake --build build --parallel

ctest --test-dir build --output-on-failure
```

The plug-ins are written to:

```text
build/SmallStone_artefacts/Release/
├── Standalone/SmallStone
└── VST3/SmallStone.vst3
```

On macOS the same folder also contains `AU/SmallStone.component`. For an Apple Silicon–specific
walkthrough — Xcode, Homebrew, JUCE, AU validation and DAW installation — see
**[docs/BUILD-macOS.md](docs/BUILD-macOS.md)**.

To install the plug-ins into your user plug-in folders, either copy them manually or configure with
`-DCOPY_PLUGIN_AFTER_BUILD=TRUE` (uses JUCE's default copy locations).

### Windows

```powershell
git clone https://github.com/oncTom/SmallStone.git
cd SmallStone

cmake -B build -G "Visual Studio 17 2022" -A x64 -DSMALLSTONE_JUCE_DIR=C:\JUCE
cmake --build build --config Release --parallel

ctest --test-dir build -C Release --output-on-failure
```

Artifacts appear under `build\SmallStone_artefacts\Release\`.

### CMake presets

`CMakePresets.json` contains `linux-release`, `linux-debug`, `macos-release` and
`windows-release` presets:

```bash
export JUCE_DIR=~/JUCE
cmake --preset linux-release
cmake --build --preset linux-release
ctest --preset linux-release
```

## Development

### DSP tests

```bash
ctest --test-dir build --output-on-failure
```

The tests cover bypass transparency, the Color feedback path, DC blocking, mono/stereo operation,
and stability across sample rates from 8 kHz to 192 kHz.

### Headless UI preview

The `SmallStonePreview` utility renders the editor to a PNG without opening a window. This is handy
for documentation and visual review:

```bash
build/SmallStonePreview_artefacts/Release/SmallStonePreview \
    --output docs/screenshot.png --width 900 --height 1125

# Alternate states
build/SmallStonePreview_artefacts/Release/SmallStonePreview \
    --colour --rate 3.2 --output docs/screenshot-colour.png --width 900 --height 1125
```

### Validation

The VST3 build passes [pluginval](https://github.com/Tracktion/pluginval) at strictness level 7,
including its editor automation, parameter, state and bus tests:

```bash
pluginval --strictness-level 7 --validate \
    build/SmallStone_artefacts/Release/VST3/SmallStone.vst3
```

## Project layout

```text
.
├── assets/                  Embedded logo and Quicksand fonts (OFL)
├── docs/                    Screenshots and platform build guides
├── Source/
│   ├── PluginProcessor.*    Parameters, state, bus configuration
│   ├── PluginEditor.*       Resizable host editor and scaling
│   ├── dsp/                 Four-stage phaser implementation
│   └── gui/                 Custom-drawn pedal, knob, switch and footswitch
├── tests/                   DSP unit tests
├── tools/                   Offline GUI renderer
├── .github/workflows/       Linux, macOS and Windows CI
├── CMakeLists.txt
└── CMakePresets.json
```

## Design notes

The phaser uses four first-order all-pass sections whose coefficients are derived from a
rounded-triangle LFO. Stage frequencies are intentionally mismatched by a few percent to emulate
component tolerances. The Color switch feeds the fourth stage back into the first through a
one-pole low-pass and a gentle saturator, which gives the resonance its slightly organic, vintage
edge. A shared dry/phase mix and a small output soft-clip complete the signal path.

All artwork is drawn procedurally at runtime; only the oncTom logo and the two Quicksand fonts are
embedded binary assets. The panel texture, chips, scratches, rust and lighting are regenerated
deterministically from a fixed seed, so the aged look is stable from session to session.

## Credits and licensing

- Code and artwork: **oncTom**, licensed under **AGPL-3.0-or-later** (see `LICENSE`).
- Built with [JUCE](https://juce.com), used under its AGPLv3 open-source option.
- Quicksand font by The Quicksand Project Authors, licensed under the SIL Open Font License 1.1
  (`assets/fonts/OFL.txt`).
- oncTom logo © oncTom. The brand badge is included with the project for use in this plug-in.

Small Stone is a trademark of its respective owner. This project is an independent homage and is
not affiliated with, endorsed by, or sponsored by Electro-Harmonix / New Sensor.
