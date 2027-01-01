# Run in an x64 VS Developer PowerShell. A text file must fail before
# environment creation, downloads or builds. Use an incomplete pair too,
# so that bypassing the ROM check cannot make this test start setup.
$ErrorActionPreference = 'Stop'
$setup = Join-Path $PSScriptRoot '../tools/setup_windows.ps1'
$refusedRom = $false
$location = Get-Location
try {
    & $setup -Rom $PSCommandPath -ReferenceDir $PSScriptRoot
} catch {
    if ($_.Exception.Message -notlike '*python.exe failed with exit code 2. Setup stopped.') {
        throw
    }
    $refusedRom = $true
}
if (!$refusedRom) {
    throw 'Setup accepted a text file instead of the USA ROM.'
}
if ((Get-Location).Path -ne $location.Path) {
    throw 'Setup did not restore the calling directory after an input error.'
}
Write-Host 'Setup stopped on invalid ROM input before dependency acquisition.'
exit 0
