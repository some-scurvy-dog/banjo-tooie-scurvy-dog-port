# Build the corrected generator from the ordinary bootstrapped checkout.
# Run from an x64 Visual Studio Developer PowerShell with CMake and Ninja on PATH.
[CmdletBinding()]
param(
    [string] $SourceDirectory = (Join-Path $PSScriptRoot '../deps/N64Recomp-codegen'),
    [string] $BuildDirectory = (Join-Path $PSScriptRoot '../build/native-codegen')
)

$ErrorActionPreference = 'Stop'
& cmake -S $SourceDirectory -B $BuildDirectory -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& cmake --build $BuildDirectory --config Release --target N64RecompCLI RSPRecomp --parallel
exit $LASTEXITCODE
