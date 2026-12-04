param([string]$CompilerDirectory = '')
if (-not $CompilerDirectory) {
    $CompilerDirectory = 'C:/Program Files/LLVM/bin'
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (Test-Path -LiteralPath $vswhere) {
        $vsInstall = & $vswhere -latest -products '*' -property installationPath
        if ($vsInstall) {
            $llvmCandidate = Join-Path $vsInstall 'VC/Tools/Llvm/x64/bin'
            if (Test-Path -LiteralPath (Join-Path $llvmCandidate 'clang++.exe')) { $CompilerDirectory = $llvmCandidate }
        }
    }
}
$ErrorActionPreference = 'Stop'
$testRoot = Split-Path -Parent $PSScriptRoot
$testBuild = Join-Path $testRoot 'tmp/correcoes-validation'
New-Item -ItemType Directory -Force $testBuild | Out-Null
function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
$cc = Join-Path $CompilerDirectory 'clang.exe'
$cxx = Join-Path $CompilerDirectory 'clang++.exe'
foreach ($unit in @('dwx_safe', 'textmetrics')) {
    Invoke-Checked $cc @('-std=c17', '-Wall', '-Wextra', '-Werror', '-c', "$testRoot/src/extras/$unit.c", '-o', "$testBuild/$unit.obj")
}
Invoke-Checked $cxx @('-std=c++20', '-Wall', '-Wextra', '-Werror', "$PSScriptRoot/safe_algorithms_test.cpp", "$testBuild/dwx_safe.obj", "$testBuild/textmetrics.obj", '-o', "$testBuild/safe_algorithms_test.exe")
Invoke-Checked "$testBuild/safe_algorithms_test.exe" @()
Invoke-Checked $cxx @('-std=c++20', '-Wall', '-Wextra', '-Werror', "$PSScriptRoot/sd_contract_test.cpp", '-o', "$testBuild/sd_contract_test.exe")
Invoke-Checked "$testBuild/sd_contract_test.exe" @()

Invoke-Checked $cxx @('-std=c++17', '-Wall', '-Wextra', '-Wno-unused-variable', '-Wno-unused-parameter', "-I$PSScriptRoot/hardware_stubs", "$PSScriptRoot/rgb_ch422g_test.cpp", "$testRoot/src/boards/waveshare_rgb_ch422g.cpp", "$testRoot/src/io/ch422g.cpp", "$testRoot/src/io/gpio_expander.cpp", "$testRoot/src/touch/gt911/TAMC_GT911.cpp", '-o', "$testBuild/rgb_ch422g_test.exe")
Invoke-Checked "$testBuild/rgb_ch422g_test.exe" @()

Invoke-Checked $cxx @('-std=c++17', '-Wall', '-Wextra', '-Wno-unused-variable', '-Wno-unused-parameter', "-I$PSScriptRoot/hardware_stubs", "$PSScriptRoot/gpio_expander_test.cpp", "$testRoot/src/io/ch422g.cpp", "$testRoot/src/io/gpio_expander.cpp", "$testRoot/src/touch/gt911/TAMC_GT911.cpp", '-o', "$testBuild/gpio_expander_test.exe")
Invoke-Checked "$testBuild/gpio_expander_test.exe" @()

Invoke-Checked $cxx @('-std=c++17', '-funsigned-char', '-Wall', '-Wextra', '-Wno-unused-variable', '-Wno-unused-function', '-Wno-unused-parameter', '-Wno-unknown-pragmas', '-D_CRT_NONSTDC_NO_WARNINGS', "-I$PSScriptRoot/hardware_stubs", "$PSScriptRoot/expander_sd_test.cpp", "$testRoot/src/io/gpio_expander.cpp", '-o', "$testBuild/expander_sd_test.exe")
Invoke-Checked "$testBuild/expander_sd_test.exe" @()
