# DMT Bundle v1.0 — Dioalex Music Tools

**One installer for three active VST3 plugins**: DC-23 v1.0 (vintage multi-effect), DioVERB v0.3 (reverse reverb), DioGain v1.2 (transparent microphone level analyzer with the user's red metallic texture and settings gear). DioCHORD X is **retired** and deliberately excluded.

- **macOS**: universal (Intel + Apple Silicon) PKG inside an easy-to-open DMG, installs three VST3 bundles in `/Library/Audio/Plug-Ins/VST3/`.
- **Windows**: x64 Inno Setup EXE, installs three VST3 bundles in `C:\Program Files\Common Files\VST3\`. Inno Setup provides an uninstaller.
- All three plugins use a common DMT identity adapted to their visual palettes.
- Compiler and DSP tests run for each plugin in both OS jobs before creating the installer.

**Signing:** If developer credentials are not configured via GitHub Actions secrets, the macOS build receives only ad-hoc VST3 signatures and the PKG is unsigned/not notarized; Gatekeeper may block it. Windows EXE remains unsigned (SmartScreen warning). The build workflow supports optional Developer ID certificate & Apple notarization and an optional Windows Authenticode PFX. No secret or key is committed.

Source branches: [DioGain red](https://github.com/DioalexMusicTools/navaja/tree/dmt-diogain-v1.2-red), [DioVERB](https://github.com/DioalexMusicTools/navaja/tree/dmt-dioverb-branded), [DC-23](https://github.com/DioalexMusicTools/navaja/tree/dmt-dc23-branded).

**To build:** Actions → DMT Bundle v1.0 → download macOS and Windows artifacts after successful jobs. Preserve plugin IDs and settings of existing projects; back up projects and presets before replacing earlier plugin versions.

Build-source fix: branded editors explicitly include JUCE-generated BinaryData.h for consistent compilation on both platforms.
