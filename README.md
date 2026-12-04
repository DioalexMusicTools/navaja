# DioGain v1.1 — Dioalex Music Tools

**DioGain** is a transparent, zero-latency microphone input level meter built with JUCE and C++17.

## V1.1 interface
- **PRACTICAL**: small vertical, hardware-style input meter with L/R LEDs, RMS readout, target brackets and a single level status.
- **ADVANCE**: full-width view with RMS, current peak, peak hold, persistent clipping alert, Hold and Reset switches, reference ranges and interface scaling 50–200%.
- UI is drawn in code (beveled brushed metal, screws, recessed glass, hardware switches). The reference hardware trademark is not reproduced and no proprietary texture assets are included.
- Mode, scale and peak-hold setting are saved in the DAW project. Old v1.0 presets remain readable. Mode starts in PRACTICAL.

## Measuring levels
- **Optimal**: −18 to −16 dBFS RMS.
- **Acceptable**: −20 to −14 dBFS RMS including ±2 dB tolerance.
- Outside that range the level status reads too low or too high.
- Peak and RMS are measured separately. Digital overs are latched until Reset.
- No output gain, filters or added latency. Does not repair clipping at the microphone preamp or ADC.

## Building
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release --target DioGain_VST3`

GitHub Actions workflow builds macOS Universal VST3 and Windows x64 VST3 and runs the metering tests.

## macOS signing and Gatekeeper
Without Apple Developer credentials the workflow applies **ad-hoc signing**, verifies the signature, and labels the result **not notarized**. Ad-hoc signing alone **does not** make Gatekeeper trust downloads. For trusted distribution, you must own an Apple Developer Program membership and place the following in **GitHub Actions secrets** (never send credentials, certificates or private keys through chat):

- `MACOS_CERTIFICATE_P12`: base64-encoded Developer ID Application signing certificate **including private key**.
- `MACOS_CERTIFICATE_PASSWORD`: password of the exported P12.
- `MACOS_SIGNING_IDENTITY`: Developer ID Application identity in certificate.
- `MACOS_KEYCHAIN_PASSWORD`: a unique temporary CI keychain password.
- `MACOS_NOTARY_APPLE_ID`: Apple ID email authorized to notarize.
- `MACOS_NOTARY_PASSWORD`: Apple app-specific password (or switch implementation to App Store Connect API keys).
- `MACOS_NOTARY_TEAM_ID`: Apple Developer Team ID.

With all secrets set, the workflow signs with hardened runtime, verifies, submits the packaged ZIP to Apple Notary Service and waits for approval. The ZIP is not stapled because a VST3 bundle is not a supported stapling container. For the best end-user experience, additionally distribute a signed and notarized installer package. Do not disable System Integrity Protection or Gatekeeper globally.

## Install
macOS: `~/Library/Audio/Plug-Ins/VST3/DioGain.vst3` (or system `/Library/Audio/Plug-Ins/VST3`).
Windows: `C:\Program Files\Common Files\VST3\DioGain.vst3`.

Rescan your plugins in the DAW. Final GUI and recording tests in FL Studio or Ableton are still required.