# Building SmallStone on macOS

This guide walks through setting up an Apple Silicon Mac (M1/M2/M3/M4) to build
SmallStone with the bundled `macos-release` CMake preset. The same steps work on
Intel Macs; only the Homebrew prefix may differ.

The result is a universal (arm64 + x86_64) build of:

- the **Standalone** application,
- the **VST3** plug-in,
- the **AU** (Audio Unit) plug-in.

## Requirements

- macOS 13 Ventura or newer (older versions may work but are untested)
- Xcode (the full application, not only the Command Line Tools)
- CMake 3.25 or newer
- About 25 GB of free disk space for Xcode, JUCE and the build tree
- The SmallStone source tree
- Internet access for the initial JUCE checkout

Rosetta is **not** required to compile universal binaries on Apple Silicon. It is
only needed to run Intel-only tools.

## 1. Install Xcode

1. Open the **App Store**, search for **Xcode** and install it.
2. Launch Xcode once, accept the licence agreement, and let it finish installing
   additional components.
3. Point the command-line tools at Xcode and verify the installation:

```bash
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
sudo xcodebuild -license accept
sudo xcodebuild -runFirstLaunch

xcode-select -p
xcodebuild -version
xcrun --sdk macosx --show-sdk-version
```

`xcode-select -p` must print `/Applications/Xcode.app/Contents/Developer`. If it
prints `/Library/Developer/CommandLineTools`, the CMake Xcode generator will not
work until it is changed.

## 2. Install Homebrew and CMake

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Apple Silicon installs Homebrew in /opt/homebrew
echo 'eval "$(/opt/homebrew/bin/brew shellenv)"' >> ~/.zprofile
eval "$(/opt/homebrew/bin/brew shellenv)"

brew install cmake
cmake --version
```

The presets use CMake preset format 6, which requires CMake 3.25 or newer. Git is
provided by Xcode; check it with `git --version`.

## 3. Install JUCE 9.0.7

```bash
git clone --depth 1 --branch 9.0.7 \
  https://github.com/juce-framework/JUCE.git "$HOME/JUCE"

grep -E "JUCE_(MAJOR|MINOR|BUILDNUMBER)_VERSION" \
  "$HOME/JUCE/modules/juce_core/system/juce_StandardHeader.h"
```

The last command should print `9`, `0` and `7`.

## 4. Get the SmallStone source

Clone the repository:

```bash
mkdir -p "$HOME/Projets"
git clone https://github.com/oncTom/SmallStone.git "$HOME/Projets/SmallPhase"
cd "$HOME/Projets/SmallPhase"
```

If the project is not on GitHub yet, copy the folder from the development machine
instead, excluding the Linux/macOS build directory:

```bash
rsync -av --exclude build \
  /path/to/SmallPhase/ user@mac:~/Projets/SmallPhase/
```

Any directory name works; the commands below assume `~/Projets/SmallPhase`.

## 5. Configure

```bash
cd "$HOME/Projets/SmallPhase"
export JUCE_DIR="$HOME/JUCE"

cmake --preset macos-release
```

This uses the Xcode generator, creates `build/macos-release`, and enables the AU,
VST3 and Standalone formats for both `arm64` and `x86_64`. The first configure
takes a couple of minutes because CMake builds JUCE's helper tool.

To make `JUCE_DIR` permanent:

```bash
echo 'export JUCE_DIR="$HOME/JUCE"' >> ~/.zshrc
```

Alternatively, point the build at a different JUCE checkout explicitly:

```bash
cmake --preset macos-release -DSMALLSTONE_JUCE_DIR="$HOME/JUCE"
```

## 6. Build

```bash
cmake --build --preset macos-release
```

This builds the Release configuration. Link-time optimisation is enabled, so the
first build can take several minutes.

For a faster development build that targets only the current Apple Silicon Mac:

```bash
cmake --preset macos-release -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build --preset macos-release
```

Remember to configure the universal build again before publishing binaries.

## 7. Run the DSP tests

```bash
ctest --preset macos-release
```

The tests cover bypass transparency, the Color feedback path, DC blocking,
mono/stereo operation and stability from 8 kHz to 192 kHz.

## 8. Launch the standalone

```bash
open build/macos-release/SmallStone_artefacts/Release/Standalone/SmallStone.app
```

## 9. Install the AU and VST3 plug-ins

Quit any open DAW first. The user-level plug-in folders do not require `sudo`:

```bash
mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" \
         "$HOME/Library/Audio/Plug-Ins/Components"

# Remove previous installs so bundles are not nested
rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/SmallStone.vst3" \
       "$HOME/Library/Audio/Plug-Ins/Components/SmallStone.component"

cp -R build/macos-release/SmallStone_artefacts/Release/VST3/SmallStone.vst3 \
      "$HOME/Library/Audio/Plug-Ins/VST3/"

cp -R build/macos-release/SmallStone_artefacts/Release/AU/SmallStone.component \
      "$HOME/Library/Audio/Plug-Ins/Components/"
```

## 10. Validate the AU

```bash
auval -v aufx SmlS OncT
```

- `aufx` is the Audio Unit type for an effect.
- `SmlS` is the plug-in code (`PLUGIN_CODE SmlS`).
- `OncT` is the manufacturer code (`PLUGIN_MANUFACTURER_CODE OncT`).

A successful run ends with `AU VALIDATION SUCCEEDED`. To check what macOS can
enumerate:

```bash
auval -a | grep -i smallstone
```

To validate the VST3 build as well:

```bash
brew install --cask pluginval

"/Applications/pluginval.app/Contents/MacOS/pluginval" \
  --strictness-level 7 \
  --validate "$HOME/Library/Audio/Plug-Ins/VST3/SmallStone.vst3"
```

Alternatively, open `pluginval.app` and validate the VST3 from its window.

## 11. Open SmallStone in a DAW

- **Logic Pro and GarageBand** load the Audio Unit. Rescan plug-ins under
  *Logic Pro → Settings → Plug-in Manager* if necessary.
- **Ableton Live, Reaper, Cubase** and other hosts can load the VST3 or the AU.
  Enable the relevant format in the plug-in preferences and rescan.
- If the plug-in does not appear, quit the host, run
  `killall -9 AudioComponentRegistrar`, then reopen it.

## 12. Regenerate the interface screenshots

The offline previewer renders the editor without a host:

```bash
./build/macos-release/SmallStonePreview_artefacts/Release/SmallStonePreview \
  --output docs/screenshot.png --width 900 --height 1125

./build/macos-release/SmallStonePreview_artefacts/Release/SmallStonePreview \
  --colour --rate 3.2 \
  --output docs/screenshot-colour.png --width 900 --height 1125
```

## Troubleshooting

| Symptom | Resolution |
| --- | --- |
| CMake reports that the Xcode generator or SDK is unavailable | Run `sudo xcode-select -s /Applications/Xcode.app/Contents/Developer` and `sudo xcodebuild -runFirstLaunch` |
| `JUCE was not found` during configure | Export `JUCE_DIR` or pass `-DSMALLSTONE_JUCE_DIR="$HOME/JUCE"` |
| The AU is missing from Logic or `auval` | Quit the host, run `killall -9 AudioComponentRegistrar`, retry `auval -v aufx SmlS OncT` |
| The standalone is reported as damaged | This only affects downloaded or copied bundles: `xattr -dr com.apple.quarantine <bundle>` |
| The plug-in must run on older Macs | Configure with `-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0` |
| A clean rebuild is needed | Delete `build/macos-release` and repeat the configure and build steps |

## Distribution notes

Local builds open without a Developer ID. Distributing the AU or VST3 to other
people requires code signing with an Apple Developer ID certificate and
notarisation. When preparing a release, configure a universal build and set a
deployment target explicitly, for example:

```bash
cmake --preset macos-release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
```

SmallStone is licensed under AGPL-3.0-or-later. Binary distributions must comply
with that licence and with JUCE's AGPLv3 terms.
