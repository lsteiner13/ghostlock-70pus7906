param(
    [int]$Port = 47777,
    [string]$Out = 'netlog.txt'
)
# TCP telemetry sink for the exploit. The device connects out to this PC and
# streams short lines, so post-hit progress survives even when the diag fsync
# stalls or the box resets.
$ErrorActionPreference = 'Stop'
$full = Join-Path (Get-Location) $Out
$listener = [System.Net.Sockets.TcpListener]::new([System.Net.IPAddress]::Any, $Port)
$listener.Start()
# Append, but allow readers to open the file while the listener is running.
$fs = [System.IO.FileStream]::new($full, [System.IO.FileMode]::Append,
    [System.IO.FileAccess]::Write, [System.IO.FileShare]::ReadWrite)
$log = [System.IO.StreamWriter]::new($fs)
$log.AutoFlush = $true
$log.WriteLine("$(Get-Date -Format 'HH:mm:ss.fff') LISTENING $Port")
while ($true) {
    $client = $listener.AcceptTcpClient()
    $peer = $client.Client.RemoteEndPoint.ToString()
    $log.WriteLine("$(Get-Date -Format 'HH:mm:ss.fff') CONNECT $peer")
    $reader = [System.IO.StreamReader]::new($client.GetStream())
    try {
        while ($true) {
            $line = $reader.ReadLine()
            if ($null -eq $line) { break }
            $log.WriteLine("$(Get-Date -Format 'HH:mm:ss.fff') $line")
        }
    } catch {
        $log.WriteLine("$(Get-Date -Format 'HH:mm:ss.fff') READERR $($_.Exception.Message)")
    }
    $log.WriteLine("$(Get-Date -Format 'HH:mm:ss.fff') DISCONNECT $peer")
    try { $client.Close() } catch {}
}
