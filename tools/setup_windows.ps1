# Build the player from local US inputs in an x64 Developer PowerShell.
# Use the separate windows-tests preset for the regression suite.
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [string] $Rom,
    [string] $ReferenceDir = (Join-Path $PSScriptRoot '../inputs/us-references'),
    [string] $ReferenceElf
)

$ErrorActionPreference = 'Stop'

function Invoke-PlayerSetupCommand([string] $Program, [string[]] $Arguments = @()) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed with exit code $LASTEXITCODE. Setup stopped."
    }
}

# Resolve caller-supplied paths before changing to the checkout for the presets.
$Rom = (Resolve-Path -LiteralPath $Rom).ProviderPath
$ReferenceDir = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($ReferenceDir)
if ($ReferenceElf) {
    $ReferenceElf = (Resolve-Path -LiteralPath $ReferenceElf).ProviderPath
}
Push-Location -LiteralPath (Join-Path $PSScriptRoot '..')
try {
    if ($env:OS -ne 'Windows_NT' -or $env:VSCMD_ARG_TGT_ARCH -notin 'x64', 'amd64') {
        throw 'Run setup from an x64 Visual Studio 2022 Developer PowerShell.'
    }
    foreach ($tool in 'git.exe', 'cmake.exe', 'ninja.exe', 'cl.exe', 'mt.exe') {
        Get-Command $tool -CommandType Application -ErrorAction Stop | Out-Null
    }
    $version = (& cmake.exe --version) -join ' '
    if ($LASTEXITCODE -ne 0 -or $version -notmatch '^cmake version (\d+\.\d+\.\d+)') {
        throw 'Cannot determine the installed CMake version.'
    }
    if ([version] $Matches[1] -lt [version] '3.25.0') {
        throw 'CMake 3.25 or later is required.'
    }

    $python = Join-Path $PWD 'build/python-tools/Scripts/python.exe'
    $createEnvironment = !(Test-Path -LiteralPath $python -PathType Leaf)
    $interpreter = if ($createEnvironment) { 'python.exe' } else { $python }
    # Reuse the real input check before downloading anything. Do not duplicate
    # the ROM digest, decode headers here or guess missing symbol addresses.
    $checkInput = @'
import sys
if sys.version_info < (3, 10):
    sys.exit('Python 3.10 or later is required.')
from pathlib import Path
from tools import generate_local
try:
    generate_local.require_hash(Path(sys.argv[1]), generate_local.ROM_SHA256, 'NTSC-U ROM')
except (OSError, RuntimeError) as error:
    print(error, file=sys.stderr)
    sys.exit(2)
'@
    Invoke-PlayerSetupCommand $interpreter @('-B', '-c', $checkInput, $Rom)

    if (Test-Path -LiteralPath $ReferenceDir) {
        foreach ($name in 'functions.toml', 'addresses.json') {
            if (!(Test-Path -LiteralPath (Join-Path $ReferenceDir $name) -PathType Leaf)) {
                throw "Incomplete original references. Missing $name in $ReferenceDir."
            }
        }
    } elseif (!$ReferenceElf -and !(Test-Path -LiteralPath 'deps/banjo-tooie/build/us/banjotooie_decompressed.elf' -PathType Leaf)) {
        throw "Supply -ReferenceDir with functions.toml and addresses.json or -ReferenceElf with the matching original ELF."
    }

    if ($createEnvironment) {
        Invoke-PlayerSetupCommand $interpreter @('-m', 'venv', 'build/python-tools')
    }
    Invoke-PlayerSetupCommand $python @(
        '-m', 'pip', 'install', '--disable-pip-version-check',
        'toml==0.10.2', 'pyelftools==0.33', "tomli==2.2.1; python_version < '3.11'"
    )
    Invoke-PlayerSetupCommand $python @(
        'tools/bootstrap_dependencies.py', '--only', 'n64modernruntime', '--only', 'rt64',
        '--only', 'n64recomp_codegen', '--only', 'dxc_windows', '--only', 'llvm_windows',
        '--with-windows-toolchain'
    )
    Invoke-PlayerSetupCommand '.\tools\build_native_codegen.ps1'
    $inputs = @('tools/generate_local.py', '--player', '--stage', 'inputs', '--rom', $Rom,
                '--reference-dir', $ReferenceDir)
    if ($ReferenceElf) { $inputs += @('--reference-elf', $ReferenceElf) }
    Invoke-PlayerSetupCommand $python $inputs
    Invoke-PlayerSetupCommand 'cmake.exe' @('--preset', 'windows-dev', "-DPython3_EXECUTABLE=$($python.Replace('\', '/'))")
    Invoke-PlayerSetupCommand 'cmake.exe' @('--build', '--preset', 'windows-dev')
} finally {
    Pop-Location
}
