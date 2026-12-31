param([string]$WaitFor, [string]$TargetPlatform)

$TimeoutSec = 1800

if ($TargetPlatform -eq "Windows") {
    $p = Start-Process cmd.exe -ArgumentList '/c call .\Scripts\win32\Setup_Win.bat --Release --auto' -NoNewWindow -PassThru
} elseif ($TargetPlatform -eq "Web") {
    $p = Start-Process cmd.exe -ArgumentList '/c call .\Scripts\win32\Setup_Web.bat --Release --auto' -NoNewWindow -PassThru
} else {
    Write-Host "Unknown target platform: $TargetPlatform"
    exit 1
}

$deadline = (Get-Date).AddSeconds($TimeoutSec)

while (-not (Get-ChildItem $WaitFor -Recurse -File -ErrorAction SilentlyContinue | Where-Object Length -gt 0 | Select-Object -First 1)) {
    if ($p.HasExited) { Write-Host "Setup ended before the interrupt point"; exit 1 }
    if ((Get-Date) -gt $deadline) { taskkill /PID $p.Id /T /F; Write-Host "Timed out"; exit 1 }
    Start-Sleep -Milliseconds 50
}

if ($p.HasExited) { Write-Host "Setup ended before the interrupt point"; exit 1 }
taskkill /PID $p.Id /T /F
if (-not $p.WaitForExit(10000)) { Write-Host "Setup is still running after taskkill"; exit 1 }
exit 0