param([string]$Summary = 'probe73.summary.txt')

# Correlate reclaim-slab geometry with hit/miss.
#
# probe73 netlogs "leak mm=<hex> slab_page=<hex> slot=<hex> index=<n>" before
# the trigger. The mm_struct slab is 8 objects / 4 KB (order-0) per live
# /proc/slabinfo, but the exploit's geometry is a 16-slot / 8 KB block, so
# index==15 is the only case where the 16 freed objects exactly fill one 8 KB
# buddy block. This script tests that hypothesis against real attempts.

$ErrorActionPreference = 'Stop'
$path = if (Test-Path $Summary) { $Summary } else { Join-Path $PSScriptRoot $Summary }
if (-not (Test-Path $path)) { Write-Output "no summary: $path"; exit 1 }

$rows = New-Object System.Collections.ArrayList
$cur = $null

foreach ($line in (Get-Content $path)) {
    if ($line -match 'attempt (\d+): launch') {
        if ($cur) { [void]$rows.Add($cur) }
        $cur = [pscustomobject]@{ Attempt=[int]$matches[1]; Index=$null; Slot=$null; Hit=$false; Miss=$false; Root=$false; Win=$false }
        continue
    }
    if (-not $cur) { continue }
    if ($line -match '(?:\[leak\] child mm=|leak mm=)[0-9a-f]+ slab_page=[0-9a-f]+ slot=([0-9a-f]+) index=(\d+)') {
        $cur.Slot = $matches[1]; $cur.Index = [int]$matches[2]; continue
    }
    if ($line -match 'ROOT uid=0') { $cur.Root = $true; $cur.Hit = $true; continue }
    if ($line -match 'm probe ok=1') { $cur.Hit = $true; continue }
    if ($line -match 'scan done hit=(-?\d+)') {
        if ([int]$matches[1] -ge 0) { $cur.Hit = $true } else { $cur.Miss = $true }
        continue
    }
    if ($line -match 'attempt \d+: HIT\b') {
        $cur.Hit = $true; $cur.Root = $true; $cur.Win = $true
        [void]$rows.Add($cur); $cur = $null; continue
    }
    if ($line -match 'attempt \d+: (miss|REBOOT|still alive)') {
        if ($matches[1] -eq 'miss') { $cur.Miss = $true }
        [void]$rows.Add($cur); $cur = $null; continue
    }
}
if ($cur) { [void]$rows.Add($cur) }

$withGeom = @($rows | Where-Object { $null -ne $_.Index })
Write-Output ("attempts with leak geometry: {0} / {1}" -f $withGeom.Count, $rows.Count)
if ($withGeom.Count -eq 0) { Write-Output 'no geometry lines (was the build probe73+?)'; exit 0 }

Write-Output ''
Write-Output 'index  n   hit  miss  root   hit%'
foreach ($g in ($withGeom | Group-Object Index | Sort-Object {[int]$_.Name})) {
    $n=$g.Count
    $h=@($g.Group|Where-Object Hit).Count
    $m=@($g.Group|Where-Object Miss).Count
    $r=@($g.Group|Where-Object Root).Count
    $pct = if ($n) { 100.0*$h/$n } else { 0 }
    Write-Output ("{0,5} {1,3} {2,5} {3,5} {4,5}   {5,5:N0}%" -f $g.Name,$n,$h,$m,$r,$pct)
}
$totH=@($withGeom|Where-Object Hit).Count
Write-Output ''
Write-Output ("overall: hit={0} / {1} = {2:N1}%" -f $totH,$withGeom.Count,(100.0*$totH/[Math]::Max(1,$withGeom.Count)))
$i15=@($withGeom|Where-Object { $_.Index -eq 15 })
if ($i15.Count) {
    $h15=@($i15|Where-Object Hit).Count
    Write-Output ("index==15: hit={0}/{1} = {2:N1}%  (others {3:N1}%)" -f $h15,$i15.Count,(100.0*$h15/$i15.Count),(100.0*($totH-$h15)/[Math]::Max(1,$withGeom.Count-$i15.Count)))
}