param(
    [int]$PerBinary = 12,
    [string]$BinA = 'glv8_order0',
    [string]$BinB = 'glv8',
    [string]$Tag = 'ab2'
)
# Interleaved per-attempt A/B hit-rate measurement.
#
# Each attempt runs the harmless selftest+direct mode (writes into our own
# reclaim page, returns before the real root path) with the FULL real-path env,
# so the box stays clean and many attempts run on one boot. A and B alternate
# every attempt to control for drift within the boot. Any wall-clock gap >120 s
# between steps is flagged as sleep-contaminated (laptop suspend).
$ErrorActionPreference = 'Continue'
. (Join-Path $PSScriptRoot '_common.ps1')
$serial = '192.168.188.29:5555'
$out    = Join-Path $work "$Tag.results.txt"
$netlog = Join-Path $work 'netlog20.txt'
$envFull = 'GL_FAST=1 GL_NO_PROBES=1 GL_NO_RETRY_EXEC=1 GL_NO_SYNC=1 GL_NO_RESTORE_FOPS=1 GL_KRW_TRACE=1 GL_SS_TRACE=1 GL_FILE_WARM=128 GL_PRE_LISTENER=1 GL_CONSUMER_DELAY_US=45000 GL_NETLOG=127.0.0.1:47777 GL_NO_DLOG_HOT=1 GL_HOT_OPEN=1 GL_HOT_NOOP=1 GL_HB_MS=100 GL_NO_FOPSDUMP=1 GL_FOPS_OPEN_ZERO=1 GL_FOPS_RELEASE_ZERO=1 GL_NO_GSZ=1 GL_NO_WARM_FREE=1 GL_RESTORE_EARLY=1 GL_NO_HOT_PIN=1 GL_SCAN_EARLY=1 GL_CONSUMER_TAIL_US=0 GL_MAIN_CORE=1 GL_OWNER_CORE=0 GL_HB_CORE=2 GL_KMSG=1 GL_SNAP=1 GL_KALLSYMS=1'

function AdbRaw([string[]]$argList, [int]$timeoutSec = 20) {
    $so = [System.IO.Path]::GetTempFileName(); $se = [System.IO.Path]::GetTempFileName()
    try {
        $p = Start-Process -FilePath $adb -ArgumentList $argList -NoNewWindow -PassThru `
             -RedirectStandardOutput $so -RedirectStandardError $se
        if (-not $p.WaitForExit($timeoutSec * 1000)) { try { $p.Kill() } catch {}; return '' }
        try { return [System.IO.File]::ReadAllText($so) } catch { return '' }
    } catch { return '' } finally { Remove-Item $so,$se -ErrorAction SilentlyContinue }
}
function Raw([string]$c) { return (AdbRaw @('shell', $c) 20) }
function Sh([string]$c)  { return (Raw $c).Trim() }
function W([string]$m)   { (("{0} {1}" -f (Get-Date -Format 'HH:mm:ss'), $m)) | Out-File -Append -Encoding utf8 $out; Write-Host ("{0} {1}" -f (Get-Date -Format 'HH:mm:ss'), $m) }
function BootId { return (Sh 'cat /proc/sys/kernel/random/boot_id') }
function PidOf([string]$name) { $r = Sh "pidof $name"; if ($r -match '^\d+') { return $Matches[0] }; return '' }
function ReadAllShared([string]$path) {
    if (-not (Test-Path $path)) { return '' }
    try {
        $fs = [System.IO.FileStream]::new($path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
        $sr = [System.IO.StreamReader]::new($fs); $s = $sr.ReadToEnd(); $sr.Close(); $fs.Close(); return $s
    } catch { return '' }
}
function NetLen { return (ReadAllShared $netlog).Length }
function ReadFrom([int]$off) { $all = ReadAllShared $netlog; if ($all.Length -le $off) { return '' }; return $all.Substring($off) }
function EnsureListener {
    if (Get-NetTCPConnection -LocalPort 47777 -State Listen -ErrorAction SilentlyContinue) { return }
    Start-Process -FilePath 'powershell.exe' -ArgumentList @('-NoProfile','-ExecutionPolicy','Bypass','-File',(Join-Path $PSScriptRoot 'gl_netlog.ps1'),'-Port','47777','-Out','netlog20.txt') -WorkingDirectory $work -WindowStyle Hidden
    Start-Sleep -Seconds 2
}
function DevReady {
    AdbRaw @('connect', $serial) 10 | Out-Null
    if (((AdbRaw @('devices') 15) -match [regex]::Escape($serial) + '\s+device')) {
        return ((Sh 'getprop sys.boot_completed') -eq '1')
    }
    return $false
}

"=== $Tag interleaved selftest A/B  A=$BinA B=$BinB per=$PerBinary $(Get-Date -Format 'HH:mm:ss') ===" | Out-File -Encoding utf8 $out
EnsureListener
$deadline = (Get-Date).AddSeconds(300)
while ((Get-Date) -lt $deadline -and -not (DevReady)) { Start-Sleep -Seconds 5 }
if (-not (DevReady)) { W 'device never became ready'; return }

foreach ($b in @($BinA,$BinB)) {
    AdbRaw @('push', (Join-Path $binDir $b), "/data/local/tmp/gl/$b.run") 120 | Out-Null
    Sh "cp -f /data/local/tmp/gl/$b.run /data/local/tmp/gl/$b; chmod 755 /data/local/tmp/gl/$b" | Out-Null
}
W "pushed $BinA and $BinB"

$bid0 = BootId
$stats = @{}
$stats[$BinA] = @{ hit = 0; miss = 0; idx = @() }
$stats[$BinB] = @{ hit = 0; miss = 0; idx = @() }
$contaminated = 0
$lastTick = Get-Date

for ($i = 1; $i -le (2 * $PerBinary); $i++) {
    $bin  = if ($i % 2 -eq 1) { $BinA } else { $BinB }
    $logRemote  = "/data/local/tmp/gl/$Tag.$bin.run.log"
    $diagRemote = '/data/local/tmp/gl/diag.txt'

    $now = Get-Date
    $gap = ($now - $lastTick).TotalSeconds
    $sleepFlag = ''
    if ($gap -gt 120) { $sleepFlag = " [SLEEP-GAP ${gap:N0}s]"; $contaminated++ }
    $lastTick = $now

    if (-not (DevReady)) { W "attempt ${i} ($bin): device lost"; break }
    $p = PidOf $bin
    if ($p) { W "attempt ${i} ($bin): previous pid=$p alive; stopping (will not kill)"; break }

    AdbRaw @('reverse', '--remove-all') 15 | Out-Null
    AdbRaw @('reverse', 'tcp:47777', 'tcp:47777') 15 | Out-Null
    Sh "rm -f $diagRemote $logRemote" | Out-Null

    $startOff = NetLen
    $eenv = "GL_PRE_OBJS=2 GL_RECLAIM_PAGES=2048 GL_SELFTEST_WRITE=1 GL_DIRECT_WRITE=1 $envFull"
    $launch = "cd /data/local/tmp/gl && setsid sh -c 'nohup env $eenv ./$bin --profile profiles/ph0m_200715.conf --tries 1 > $logRemote 2>&1 </dev/null &' ; echo LAUNCHED"
    $lp = Start-Process -FilePath $adb -ArgumentList @('shell', $launch) -NoNewWindow -PassThru
    $null = $lp.WaitForExit(20000)
    if (-not $lp.HasExited) { try { $lp.Kill() } catch {} }

    $hit = $null; $text = ''
    $waitStart = Get-Date
    while (((Get-Date) - $waitStart).TotalSeconds -lt 60) {
        Start-Sleep -Milliseconds 700
        $text = ReadFrom $startOff
        if ($text -match 'm scan done hit=(-?\d+)') { $hit = [int]$Matches[1]; break }
        if (-not (PidOf $bin)) { $text = ReadFrom $startOff; if ($text -match 'm scan done hit=(-?\d+)') { $hit = [int]$Matches[1] }; break }
    }
    if ($hit -eq $null) {
        $text = ReadFrom $startOff
        if ($text -match 'm scan done hit=(-?\d+)') { $hit = [int]$Matches[1] }
    }
    if ($hit -eq $null) {
        $rl = Sh "cat $logRemote"
        if ($rl -match 'reclaim socket=(-?\d+) \(selftest\)') { $hit = [int]$Matches[1] }
        if ($text -eq '') { $text = $rl }
    }
    $idx = ''
    if ($text -match 'leak mm=\S+ .*index=(\d+)') { $idx = $Matches[1] }
    if ($idx -eq '') { $rl2 = Sh "cat $logRemote"; if ($rl2 -match 'leak mm=\S+ .*index=(\d+)') { $idx = $Matches[1] } }

    $exitDeadline = (Get-Date).AddSeconds(40)
    while ((Get-Date) -lt $exitDeadline -and (PidOf $bin)) { Start-Sleep -Seconds 1 }
    $stillAlive = [bool](PidOf $bin)

    $bid1 = BootId
    $rebooted = ((-not $bid1) -or ($bid0 -and $bid1 -ne $bid0))
    if ($rebooted) {
        W ("attempt {0} ({1}): REBOOT {2} -> {3}" -f $i, $bin, ($bid0 -replace '^(.{8}).*','$1'), ($bid1 -replace '^(.{8}).*','$1'))
        $d2 = (Get-Date).AddSeconds(420)
        while ((Get-Date) -lt $d2 -and -not (DevReady)) { Start-Sleep -Seconds 5 }
        $bid0 = BootId
    }
    if ($hit -ne $null) {
        if ($hit -ge 0) { $stats[$bin].hit++ } else { $stats[$bin].miss++ }
        if ($idx -ne '') { $stats[$bin].idx += [int]$idx }
    }
    W ("attempt {0}: {1} hit={2} idx={3}{4}{5}" -f $i, $bin, $hit, $idx, $(if($stillAlive){' STILLALIVE'}), $sleepFlag)
    if ($stillAlive) { W "process still alive after scan (not killing); stopping"; break }
    if ($contaminated -gt 0 -and $sleepFlag -ne '') { W "aborting: sleep contamination detected" ; break }
}

foreach ($b in @($BinA,$BinB)) {
    $h = $stats[$b].hit; $m = $stats[$b].miss; $t = $h + $m
    $rate = if ($t -gt 0) { 100.0 * $h / $t } else { 0 }
    W ("RESULT {0}: hits={1} misses={2} total={3} rate={4:N1}% indices={5}" -f $b, $h, $m, $t, $rate, ($stats[$b].idx -join ','))
}
W "contaminated_steps=$contaminated"
