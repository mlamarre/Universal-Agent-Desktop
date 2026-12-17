# Waits until Pi Desktop is closed, installs the given build over the per-user installation
# (install-unpacked.ps1 keeps the previous runtime as a backup), then relaunches Pi Desktop.
param([Parameter(Mandatory = $true)][string]$Source, [int]$TimeoutHours = 12, [string]$ReadyFile = '')
$ErrorActionPreference = 'Stop'
$log = Join-Path $PSScriptRoot 'update.log'
function Log($m) {
  $line = "$(Get-Date -Format s)  $m"
  Add-Content -LiteralPath $log -Value $line -Encoding UTF8
  Write-Output $line
}
# Ensure only one updater waiter runs at a time.
Get-CimInstance Win32_Process -Filter "Name='powershell.exe'" -ErrorAction SilentlyContinue | Where-Object {
  $_.ProcessId -ne $PID -and $_.CommandLine -match '(?i)-File\s+["'']?[^"'']*update-when-closed\.ps1'
} | ForEach-Object {
  Stop-Process -Id $_.ProcessId -Force -ErrorAction SilentlyContinue
}
$target = Join-Path $env:LOCALAPPDATA 'Programs\Pi Desktop'
$installed = Join-Path $target 'runtime\Pi Desktop.exe'
$prefix = $target.TrimEnd('\') + '\'
$deadline = (Get-Date).AddHours($TimeoutHours)

# Same test as install-unpacked.ps1: the app itself, or any process started from the install folder.
function Get-Blockers {
  @(Get-Process -ErrorAction SilentlyContinue | Where-Object {
    $path = try { [string]$_.Path } catch { '' }
    $_.Name -eq 'Pi Desktop' -or ($path -and $path.StartsWith($prefix, [StringComparison]::OrdinalIgnoreCase))
  })
}

# The window can close while helpers it started (terminal hosts, crash handler) linger. Give them
# 20 seconds, then stop only processes whose executable lives inside the install folder.
function Wait-Closed {
  $closedAt = $null
  while ($true) {
    $blockers = Get-Blockers
    if (-not $blockers.Count) { return $true }
    if ($blockers | Where-Object Name -eq 'Pi Desktop') { $closedAt = $null }
    elseif (-not $closedAt) {
      $closedAt = Get-Date
      Log ('Pi Desktop closed; waiting for helpers: ' + (($blockers | ForEach-Object { "$($_.Name) ($($_.Id))" }) -join ', '))
    } elseif (((Get-Date) - $closedAt).TotalSeconds -gt 20) {
      Log 'Stopping leftover helpers from the install folder.'
      $blockers | Stop-Process -Force -ErrorAction SilentlyContinue
      Start-Sleep -Seconds 2
      continue
    }
    if ((Get-Date) -gt $deadline) { return $false }
    Start-Sleep -Milliseconds 500
  }
}

Log "Waiting for Pi Desktop to close (source: $Source)"
if ($ReadyFile) { [IO.File]::WriteAllText($ReadyFile, "$PID") }
for ($attempt = 1; $attempt -le 5; $attempt++) {
  if (-not (Wait-Closed)) { Log 'Timed out waiting; nothing installed.'; exit 1 }
  Start-Sleep -Milliseconds 500
  try {
    $global:LASTEXITCODE = 0
    & (Join-Path $PSScriptRoot 'install-unpacked.ps1') -Source $Source *>&1 | ForEach-Object { Log $_ }
    if ($LASTEXITCODE -and $LASTEXITCODE -ne 0) { throw "installer exited $LASTEXITCODE" }
    Log 'Install finished. Relaunching Pi Desktop.'
    break
  } catch {
    $msg = $_.Exception.Message
    # Reopened or transient lock before the swap: nothing was written, so wait and retry.
    if ($attempt -lt 5 -and ((Get-Blockers).Count -or $msg -match 'in use|denied|running')) {
      Log "Install deferred ($msg); waiting for the next close (attempt $attempt/5)."
      Start-Sleep -Seconds 5
      continue
    }
    Log "Install failed: $msg"
    break
  }
}
if ((Test-Path -LiteralPath $installed) -and -not (Get-Process -Name 'Pi Desktop' -ErrorAction SilentlyContinue)) { Start-Process -FilePath $installed }
