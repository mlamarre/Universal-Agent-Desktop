# Waits until Pi Desktop is closed, installs the given build over the per-user installation
# (install-unpacked.ps1 keeps the previous runtime as a backup), then relaunches Pi Desktop.
param([Parameter(Mandatory = $true)][string]$Source, [int]$TimeoutHours = 12)
$ErrorActionPreference = 'Stop'
$log = Join-Path $PSScriptRoot 'update.log'
function Log($m) { "$(Get-Date -Format s)  $m" | Tee-Object -FilePath $log -Append }
$installed = Join-Path $env:LOCALAPPDATA 'Programs\Pi Desktop\runtime\Pi Desktop.exe'
Log "Waiting for Pi Desktop to close (source: $Source)"
$deadline = (Get-Date).AddHours($TimeoutHours)
while (Get-Process -Name 'Pi Desktop' -ErrorAction SilentlyContinue) {
  if ((Get-Date) -gt $deadline) { Log 'Timed out waiting; nothing installed.'; exit 1 }
  Start-Sleep -Seconds 3
}
Start-Sleep -Seconds 2
try {
  & (Join-Path $PSScriptRoot 'install-unpacked.ps1') -Source $Source *>&1 | ForEach-Object { Log $_ }
  if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) { throw "installer exited $LASTEXITCODE" }
  Log 'Install finished. Relaunching Pi Desktop.'
} catch { Log "Install failed: $($_.Exception.Message)" }
if (Test-Path -LiteralPath $installed) { Start-Process -FilePath $installed }
