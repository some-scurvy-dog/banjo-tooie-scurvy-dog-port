# Build the sample without relinking the player. Run tools/build_native_codegen.ps1 -WithModTool first.
[CmdletBinding()]
param([ValidateRange(1, 65535)] [int] $Tag = 1)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '../..')
try {
    $llvm = 'deps/LLVM-19.1.3-Windows-X64/bin'
    $out = 'build/state-mod'
    New-Item -ItemType Directory -Force -Path $out | Out-Null
    $flags = @('-target', 'mips', '-EB', '-mips2', '-mabi=32', '-G0', '-O2', '-mno-abicalls', '-mno-odd-spreg')
    & "$llvm/clang.exe" @flags -ffreestanding -nostdinc -ffunction-sections "-DSAMPLE_TAG=$Tag" -c tools/state_mod/sample.c -o "$out/sample.o"
    if ($LASTEXITCODE) { throw 'State sample compile failed' }
    & "$llvm/ld.lld.exe" -m elf32btsmip -T tools/state_mod/mod.ld --emit-relocs --gc-sections -e 0 --no-nmagic "$out/sample.o" -o "$out/sample.elf"
    if ($LASTEXITCODE) { throw 'State sample link failed' }
    & './build/native-codegen/RecompModTool.exe' tools/state_mod/mod.toml $out
    if ($LASTEXITCODE) { throw 'State sample packaging failed' }
    Get-FileHash -LiteralPath "$out/bt_state_sample.nrm" -Algorithm SHA256
} finally {
    Pop-Location
}
