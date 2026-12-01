# Shared path resolution for the host tooling. Dot-source it from a script in
# this directory:  . (Join-Path $PSScriptRoot '_common.ps1')
#
# It defines:
#   $repo    the repository root (parent of host/)
#   $work    working/output directory (the repository root)
#   $binDir  where built binaries are pushed from (build/ or legacy build_probe/)
#   $devDir  the device/ helper scripts
#   $adb     the adb executable (from $env:ADB, PATH, or plain "adb")

$repo = Split-Path -Parent $PSScriptRoot
$work = $repo
if (Test-Path (Join-Path $repo 'build')) {
    $binDir = Join-Path $repo 'build'
} elseif (Test-Path (Join-Path $repo 'build_probe')) {
    $binDir = Join-Path $repo 'build_probe'
} else {
    $binDir = Join-Path $repo 'build'
}
$devDir = Join-Path $repo 'device'

$adb = $env:ADB
if (-not $adb) {
    $c = Get-Command 'adb' -ErrorAction SilentlyContinue
    if ($c) { $adb = $c.Source }
}
if (-not $adb) {
    $c = Get-Command 'adb.exe' -ErrorAction SilentlyContinue
    if ($c) { $adb = $c.Source }
}
if (-not $adb) { $adb = 'adb' }
