$ErrorActionPreference = 'Stop'
$names = @(
  @{Name='DioGain'; Path='build/diogain/DioGain_artefacts/Release/VST3/DioGain.vst3'; Binary='Contents/x86_64-win/DioGain.vst3'},
  @{Name='DioVERB'; Path='build/dioverb/DioVERBPlugin_artefacts/Release/VST3/DioVERB.vst3'; Binary='Contents/x86_64-win/DioVERB.vst3'},
  @{Name='DC-23'; Path='build/dc23/DC23Plugin_artefacts/Release/VST3/DC-23.vst3'; Binary='Contents/x86_64-win/DC-23.vst3'}
)
New-Item -ItemType Directory -Force -Path 'packaging/windows/payload' | Out-Null
foreach ($item in $names) {
  if (-not (Test-Path -LiteralPath $item.Path -PathType Container)) {throw "Missing VST3 bundle $($item.Path)"}
  $bin = Join-Path $item.Path $item.Binary
  if (-not (Test-Path -LiteralPath $bin -PathType Leaf)) {throw "Missing VST3 binary $bin"}
  if ((Get-Item -LiteralPath $bin).Length -lt 100000) {throw "Suspiciously small VST3 binary $bin"}
  Copy-Item -LiteralPath $item.Path -Destination 'packaging/windows/payload' -Recurse -Force
}
$iscc = 'C:\Program Files (x86)\Inno Setup 6\ISCC.exe'
if (-not (Test-Path $iscc)) {
  choco install innosetup --yes --no-progress
  if ($LASTEXITCODE -ne 0) {throw 'Inno Setup installation failed'}
}
if (-not (Test-Path $iscc)) {throw 'Missing Inno Setup 6 compiler'}
New-Item -ItemType Directory -Force -Path dist | Out-Null
& $iscc 'packaging\windows\DMTBundle.iss'
if ($LASTEXITCODE -ne 0) {throw 'Inno Setup failed'}
$exe='dist/DMT-Bundle-v1.0-Windows-x64-Setup.exe'
if (-not (Test-Path $exe)) {throw 'Setup EXE not generated'}
if ((Get-Item $exe).Length -lt 100000) {throw 'Setup EXE too small'}
if (-not [string]::IsNullOrWhiteSpace($env:DMT_WINDOWS_PFX_BASE64)) {
  if ([string]::IsNullOrWhiteSpace($env:DMT_WINDOWS_PFX_PASSWORD)) {throw 'PFX password secret is empty'}
  $pfx=Join-Path $env:RUNNER_TEMP 'dmt-sign.pfx'
  [System.IO.File]::WriteAllBytes($pfx,[Convert]::FromBase64String($env:DMT_WINDOWS_PFX_BASE64))
  $sign = Get-ChildItem 'C:\Program Files (x86)\Windows Kits\10\bin' -Recurse -Filter signtool.exe -File |
    Where-Object {$_.FullName -match 'x64\\signtool.exe$'} |
    Select-Object -Last 1 -ExpandProperty FullName
  if (-not $sign) {throw 'signtool missing'}
  & $sign sign /f $pfx /p $env:DMT_WINDOWS_PFX_PASSWORD /fd SHA256 /tr 'http://timestamp.digicert.com' /td SHA256 $exe
  if ($LASTEXITCODE -ne 0) {throw 'Installer signing failed'}
} else { Write-Warning 'Unsigned Windows EXE. SmartScreen may show warning.' }
Get-FileHash -Algorithm SHA256 $exe | Format-List
