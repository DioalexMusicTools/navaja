#define BundleVersion "1.0.0"
[Setup]
AppId={{8BB713A4-ECD2-495E-9C60-A8CB36692A61}
AppName=DMT Bundle
AppVersion={#BundleVersion}
AppPublisher=Dioalex Music Tools
DefaultDirName={autopf}\Dioalex Music Tools\DMT Bundle
DefaultGroupName=Dioalex Music Tools
DisableDirPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
OutputDir=..\..\dist
OutputBaseFilename=DMT-Bundle-v1.0-Windows-x64-Setup
Compression=lzma2
SolidCompression=yes
UninstallDisplayName=DMT Bundle (DC-23, DioVERB, DioGain)
WizardStyle=modern
[Files]
Source: "payload\DioGain.vst3\*"; DestDir: "{commoncf64}\VST3\DioGain.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "payload\DioVERB.vst3\*"; DestDir: "{commoncf64}\VST3\DioVERB.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "payload\DC-23.vst3\*"; DestDir: "{commoncf64}\VST3\DC-23.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\DioGain.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\DioVERB.vst3"
Type: filesandordirs; Name: "{commoncf64}\VST3\DC-23.vst3"
