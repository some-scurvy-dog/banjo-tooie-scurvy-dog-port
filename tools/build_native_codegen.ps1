# Build the corrected generator from the ordinary bootstrapped checkout.
# Run from an x64 Visual Studio Developer PowerShell with CMake and Ninja on PATH.
[CmdletBinding()]
param(
    [string] $SourceDirectory = (Join-Path $PSScriptRoot '../deps/N64Recomp-codegen'),
    [string] $BuildDirectory = (Join-Path $PSScriptRoot '../build/native-codegen'),
    [switch] $WithModTool
)

$ErrorActionPreference = 'Stop'
& cmake -S $SourceDirectory -B $BuildDirectory -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

$targets = @('N64RecompCLI', 'RSPRecomp')
if ($WithModTool) { $targets += 'RecompModTool' }
& cmake --build $BuildDirectory --config Release --target @targets --parallel
exit $LASTEXITCODE
