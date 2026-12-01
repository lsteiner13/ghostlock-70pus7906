param(
    [string[]]$Files = @('grind4.summary.txt','probe74.summary.txt','probe75.summary.txt')
)

# Combined index<->hit correlation across several runs.
#
# The leak geometry emitted before the trigger is (slot, index) inside the
# mm_struct slab. Hypothesis under test: index==15 (16 x 0x200 = 0x2000, one
# whole 8 KB buddy block) is required for the skb reclaim to grab it. A single
# reported hit at another index falsifies that, so it matters that hits are
# attributed to the right attempt -- the grinder marks them 'attempt N: HIT'.

$rows = New-Object System.Collections.ArrayList
foreach ($f in $Files) {
    $path = if (Test-Path $f) { $f } else { Join-Path $PSScriptRoot $f }
    if (-not (Test-Path $path)) { Write-Output "missing: $path"; continue }
    $cur = $null; $file = Split-Path $path -Leaf
    foreach ($line in (Get-Content $path)) {
        if ($line -match 'attempt (\d+): launch') {
            if ($cur) { [void]$rows.Add($cur) }
            $cur = [pscustomobject]@{ File=$file; Attempt=[int]$matches[1]; Index=$null; Hit=$false }
            continue
        }
        if (-not $cur) { continue }
        if ($line -match 'leak mm=[0-9a-f]+ slab_page=[0-9a-f]+ slot=[0-9a-f]+ index=(\d+)') {
            $cur.Index = [int]$matches[1]; continue
        }
        if ($line -match 'attempt \d+: HIT\b' -or $line -match 'ROOT uid=0 euid=0' -or $line -match 'm probe ok=1' -or $line -match 'scan done hit=[0-9]') {
            $cur.Hit = $true; continue
        }
        if ($line -match 'attempt \d+: (miss|REBOOT|still alive)') {
            [void]$rows.Add($cur); $cur = $null; continue
        }
    }
    if ($cur) { [void]$rows.Add($cur) }
}

$geom = @($rows | Where-Object { $null -ne $_.Index })
Write-Output ("files: {0}" -f ($Files -join ', '))
Write-Output ("attempts parsed: {0}; with geometry: {1}; hits: {2}" -f $rows.Count,$geom.Count,(@($geom|Where-Object Hit).Count))
Write-Output ''
Write-Output 'index   n   hit  hit%'
foreach ($g in ($geom | Group-Object Index | Sort-Object {[int]$_.Name})) {
    $n=$g.Count; $h=@($g.Group|Where-Object Hit).Count
    Write-Output ("{0,5} {1,4} {2,5}  {3,4:N0}%" -f $g.Name,$n,$h,(100.0*$h/$n))
}
Write-Output ''
Write-Output '--- the hits (decisive for the index==15 hypothesis) ---'
foreach ($h in ($geom | Where-Object Hit | Sort-Object File,Attempt)) {
    Write-Output ("  {0,-20} attempt {1,-3} index={2}" -f $h.File,$h.Attempt,$h.Index)
}
$hits = @($geom | Where-Object Hit)
if ($hits.Count) {
    $idx = ($hits | ForEach-Object Index) -join ','
    Write-Output ("hit indices: {0}   |  index==15 hits: {1}" -f $idx, (@($hits|Where-Object {$_.Index -eq 15}).Count))
}