#!/bin/bash
set -e
echo "DMT Bundle - removes DC-23, DioVERB and DioGain from the system VST3 directory."
echo "To uninstall, an administrator password may be required."
sudo rm -rf "/Library/Audio/Plug-Ins/VST3/DC-23.vst3" \
            "/Library/Audio/Plug-Ins/VST3/DioVERB.vst3" \
            "/Library/Audio/Plug-Ins/VST3/DioGain.vst3"
echo "Removed DMT Bundle VST3 plugins. You may now close this window."
read -r -p "Press Enter to close: "
