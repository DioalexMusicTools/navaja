#!/usr/bin/env bash
set -euo pipefail
mkdir -p dist "dmt-staging/Library/Audio/Plug-Ins/VST3" dmt-disk

for name in DioGain DioVERB DC-23; do
 case "$name" in
  DioGain) src="build/diogain/DioGain_artefacts/Release/VST3/DioGain.vst3" ;;
  DioVERB) src="build/dioverb/DioVERBPlugin_artefacts/Release/VST3/DioVERB.vst3" ;;
  DC-23) src="build/dc23/DC23Plugin_artefacts/Release/VST3/DC-23.vst3" ;;
 esac
 [[ -d "$src" ]] || { echo "MISSING PLUGIN: $src"; exit 1; }
 [[ -f "$src/Contents/MacOS/$name" ]] || exit 1
 lipo "$src/Contents/MacOS/$name" -verify_arch arm64 x86_64
 if [[ -n "${DMT_MAC_P12_BASE64:-}" && -n "${DMT_MAC_P12_PASSWORD:-}" && -n "${DMT_MAC_DEVELOPER_ID:-}" && -n "${DMT_MAC_INSTALLER_ID:-}" ]]; then
   if [[ -z "${DMT_SIGNING_READY:-}" ]]; then
     echo "$DMT_MAC_P12_BASE64" | base64 -D > "$RUNNER_TEMP/dmt.p12"
     security create-keychain -p dmt-ci-only "$RUNNER_TEMP/dmt-build.keychain-db"
     security unlock-keychain -p dmt-ci-only "$RUNNER_TEMP/dmt-build.keychain-db"
     security set-keychain-settings -lut 18000 "$RUNNER_TEMP/dmt-build.keychain-db"
     security import "$RUNNER_TEMP/dmt.p12" -k "$RUNNER_TEMP/dmt-build.keychain-db" -P "$DMT_MAC_P12_PASSWORD" -T /usr/bin/codesign -T /usr/bin/productsign
     security set-key-partition-list -S apple-tool:,apple:,codesign: -s -k dmt-ci-only "$RUNNER_TEMP/dmt-build.keychain-db"
     security list-keychains -d user -s "$RUNNER_TEMP/dmt-build.keychain-db"
     DMT_SIGNING_READY=1
   fi
   codesign --force --deep --options runtime --timestamp --sign "$DMT_MAC_DEVELOPER_ID" "$src"
 else
   codesign --force --deep --sign - "$src"
 fi
 codesign --verify --deep --strict --verbose=2 "$src"
 ditto "$src" "dmt-staging/Library/Audio/Plug-Ins/VST3/$name.vst3"
done

pkgbuild --root dmt-staging --identifier com.dioalexmusictools.dmtbundle.vst3 --version 1.0.0 --install-location / dist/DMT-Bundle-v1.0-unsigned.pkg
if [[ -n "${DMT_SIGNING_READY:-}" ]]; then
 productsign --sign "$DMT_MAC_INSTALLER_ID" dist/DMT-Bundle-v1.0-unsigned.pkg dist/DMT-Bundle-v1.0-macOS.pkg
 rm dist/DMT-Bundle-v1.0-unsigned.pkg
else
 echo "::warning::Ad-hoc plug-ins only: unsigned/unnotarized PKG. Gatekeeper may block downloaded installer."
 mv dist/DMT-Bundle-v1.0-unsigned.pkg dist/DMT-Bundle-v1.0-macOS.pkg
fi

if [[ -n "${DMT_SIGNING_READY:-}" && -n "${DMT_APPLE_ID:-}" && -n "${DMT_APP_PASSWORD:-}" && -n "${DMT_TEAM_ID:-}" ]]; then
 xcrun notarytool submit dist/DMT-Bundle-v1.0-macOS.pkg --apple-id "$DMT_APPLE_ID" --password "$DMT_APP_PASSWORD" --team-id "$DMT_TEAM_ID" --wait
 xcrun stapler staple dist/DMT-Bundle-v1.0-macOS.pkg
 xcrun stapler validate dist/DMT-Bundle-v1.0-macOS.pkg
else
 echo "::warning::DMT Bundle macOS PKG is NOT notarized."
fi
cp dist/DMT-Bundle-v1.0-macOS.pkg "dmt-disk/Install DMT Bundle.pkg"
cp packaging/macos/INSTALL.txt "dmt-disk/README.txt"
cp packaging/macos/Uninstall_DMT_Bundle.command "dmt-disk/Uninstall DMT Bundle.command"
chmod +x "dmt-disk/Uninstall DMT Bundle.command"
hdiutil create -volname "DMT Bundle v1.0" -srcfolder dmt-disk -format UDZO -ov dist/DMT-Bundle-v1.0-macOS.dmg
hdiutil verify dist/DMT-Bundle-v1.0-macOS.dmg
