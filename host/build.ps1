param(
    # Path to arm-none-linux-gnueabihf-gcc(.exe). If empty, search PATH and the
    # common toolchain folder under the user profile.
    [string]$Compiler = '',
    # Output directory (default: ..\build next to this repo).
    [string]$OutDir = '',
    # Order-0 reclaim geometry: matches the measured mm_struct slab
    # (8 x 512 B in one 4 KB page). This is the high-hit-rate variant.
    [switch]$Order0
)
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
if (-not $OutDir) { $OutDir = Join-Path $repo 'build' }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

function Find-Compiler {
    param([string]$given)
    if ($given) {
        if (Test-Path $given) { return (Resolve-Path $given).Path }
        throw "compiler not found: $given"
    }
    $cmd = Get-Command 'arm-none-linux-gnueabihf-gcc' -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $cmd = Get-Command 'arm-none-linux-gnueabihf-gcc.exe' -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $roots = @(
        (Join-Path $env:USERPROFILE 'Downloads\arm-toolchain'),
        (Join-Path $env:USERPROFILE 'arm-toolchain'),
        'C:\arm-toolchain'
    ) | Where-Object { Test-Path $_ }
    foreach ($r in $roots) {
        $hit = Get-ChildItem -Path $r -Recurse -Filter 'arm-none-linux-gnueabihf-gcc.exe' -ErrorAction SilentlyContinue |
               Select-Object -First 1
        if ($hit) { return $hit.FullName }
    }
    throw 'arm-none-linux-gnueabihf-gcc not found. Pass -Compiler <path>.'
}

$cc = Find-Compiler $Compiler
$sources = @(
    (Join-Path $repo 'src\gl_root.c'),
    (Join-Path $repo 'src\gl_profile.c'),
    (Join-Path $repo 'src\gl_prop_shim.c')
)
$args = @(
    '-O2','-g0','-Wall','-Wextra','-Wno-unused-parameter','-Wno-sign-compare',
    '-static','-pthread','-fPIE','-pie',
    "-I$(Join-Path $repo 'src')"
)
if ($Order0) {
    $args += @('-DMM_OBJS=8','-DMM_SLAB_SIZE=4096','-DRECLAIM_DATA=3840')
}
$name = if ($Order0) { 'glv8_order0' } else { 'glv8' }
$out  = Join-Path $OutDir $name
$args += $sources
$args += @('-o', $out)

Write-Host "compiler: $cc"
Write-Host "order   : $(if ($Order0) {'0 (8 objs / 4 KB / 3840 B)'} else {'1 (16 objs / 8 KB / 8 KB)'})"
Write-Host "output  : $out"
& $cc @args
if ($LASTEXITCODE -ne 0) { throw "compile failed ($LASTEXITCODE)" }
$len = (Get-Item $out).Length
Write-Host ("built {0} bytes" -f $len)
