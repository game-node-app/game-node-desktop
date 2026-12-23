<#
Removes what install.ps1 made. The library, the settings and the saved sign-ins stay.
#>
[CmdletBinding()]
param(
    [string]$InstallDirectory = (Join-Path $env:LOCALAPPDATA 'Programs\GameNode Desktop Blood'),
    [string]$ShortcutDirectory = [Environment]::GetFolderPath('Programs')
)
$ErrorActionPreference = 'Stop'
$marker = Join-Path $InstallDirectory '.gamenode-desktop-install.json'
$binary = Join-Path $InstallDirectory 'gamenode.exe'
if (!(Test-Path -LiteralPath $marker)) { throw "GameNode Desktop is not installed in $InstallDirectory" }
if ((Get-Content -LiteralPath $marker -Raw | ConvertFrom-Json).product -ne 'app.gamenode.desktop.blood') { throw "$InstallDirectory belongs to another program" }
foreach ($process in @(Get-Process -Name 'gamenode', 'gamenode-*' -ErrorAction SilentlyContinue)) {
    if ($process.Path -and $process.Path.StartsWith($InstallDirectory.TrimEnd('\') + '\', 'OrdinalIgnoreCase')) { throw 'GameNode Desktop is running. Quit it from the tray icon, then try again' }
}

# Each mark on the computer goes only when it names this copy.
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$start = (Get-ItemProperty -Path $run -ErrorAction SilentlyContinue).'GameNode Desktop Blood'
if ($start -and $start.StartsWith('"' + $binary + '"', 'OrdinalIgnoreCase')) { Remove-ItemProperty -Path $run -Name 'GameNode Desktop Blood' }
$scheme = 'HKCU:\Software\Classes\app.gamenode'
$command = "$scheme\shell\open\command"
if ((Test-Path $command) -and (Get-Item $command).GetValue('') -eq ('"' + $binary + '" "%1"')) { Remove-Item $scheme -Recurse }
$link = Join-Path $ShortcutDirectory 'GameNode Desktop (Blood).lnk'
if ((Test-Path -LiteralPath $link) -and (New-Object -ComObject WScript.Shell).CreateShortcut($link).TargetPath -eq $binary) { Remove-Item -LiteralPath $link }

foreach ($name in @('gamenode.exe', 'gamenode-login.exe', 'WebView2Loader.dll', 'plugins', 'assets', 'backup-assets', 'LICENSE.txt', 'install.ps1', 'uninstall.ps1', '.gamenode-desktop-install.json')) {
    $path = Join-Path $InstallDirectory $name
    if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force }
}
if (!(Get-ChildItem -LiteralPath $InstallDirectory -Force)) { Remove-Item -LiteralPath $InstallDirectory }
Write-Output 'Removed GameNode Desktop. Your library and settings were kept.'
