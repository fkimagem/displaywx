param(
    [string]$ArduinoRoot = 'C:/arduino_edgewx',
    [string]$Fqbn = 'esp32:esp32:esp32s3:PSRAM=opi',
    [int]$Jobs = 8,
    [string]$SketchPath = '',
    [string]$BuildName = 'arduino-smoke',
    [switch]$CompactFonts
)
$ErrorActionPreference = 'Stop'
$libraryRoot = Split-Path -Parent $PSScriptRoot
if (-not $SketchPath) { $SketchPath = "$PSScriptRoot/sketches/compile_smoke/compile_smoke.ino" }
if ($BuildName -notmatch '^[a-zA-Z0-9_-]+$') { throw 'BuildName must be a simple directory name' }
$buildRoot = Join-Path $libraryRoot "tmp/$BuildName-build"
$buildLog = Join-Path $libraryRoot "tmp/$BuildName.log"
New-Item -ItemType Directory -Force $buildRoot | Out-Null
$arguments = @(
    '-compile', '-logger=human', "-jobs=$Jobs",
    '-hardware', "$ArduinoRoot/hardware",
    '-hardware', "$ArduinoRoot/portable/packages",
    '-tools', "$ArduinoRoot/tools-builder",
    '-tools', "$ArduinoRoot/hardware/tools/avr",
    '-tools', "$ArduinoRoot/portable/packages",
    '-built-in-libraries', "$ArduinoRoot/libraries",
    '-libraries', (Split-Path -Parent $libraryRoot),
    "-fqbn=$Fqbn", '-ide-version=10819', '-warnings=default',
    '-build-path', $buildRoot,
    $SketchPath
)
if ($CompactFonts) { $arguments = @('-prefs=compiler.cpp.extra_flags=-DDFK_COMPACT_FONTS') + $arguments }
$ErrorActionPreference = 'Continue' # Windows PowerShell treats native stderr as an error stream.
& "$ArduinoRoot/arduino-builder.exe" @arguments *> $buildLog
$buildExit = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($buildExit -ne 0) {
    Get-Content $buildLog -Tail 60
    throw "Arduino compile/link failed ($buildExit). Log: $buildLog"
}
Get-Content $buildLog -Tail 12
Write-Output "PASS: Arduino compile/link. Artifacts: $buildRoot"
