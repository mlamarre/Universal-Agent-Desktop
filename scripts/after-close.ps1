$ErrorActionPreference='Stop'
$deadline=(Get-Date).AddHours(12)
'Waiting for Pi Desktop to close' | Set-Content (Join-Path $PSScriptRoot 'update.log')
while (Get-Process -Name 'Pi Desktop' -ErrorAction SilentlyContinue) {
  if ((Get-Date) -gt $deadline) {exit 1}
  Start-Sleep -Seconds 2
}
# Child processes (engine, CLIs) can outlive the window briefly; retry instead of giving up.
for ($i = 0; $i -lt 24; $i++) {
  Start-Sleep -Seconds 5
  & "$PSScriptRoot\install-unpacked.ps1" -Source "$PSScriptRoot\UAD" *>&1 | Out-File "$PSScriptRoot\update.log" -Append
  if ($LASTEXITCODE -eq 0) { break }
  'Still in use, retrying' | Out-File "$PSScriptRoot\update.log" -Append
}
Start-Process "$env:LOCALAPPDATA\Programs\Pi Desktop\runtime\Pi Desktop.exe"
