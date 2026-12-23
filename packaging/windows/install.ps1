<#
Installs GameNode Desktop (Blood) for the current user. No administrator rights are necessary.
The released GameNode Desktop has another folder, shortcut and data, so both can stay installed.
The sign-in address (app.gamenode) is not registered here: the program takes it during a sign-in
and gives it back afterwards.
#>
[CmdletBinding()]
param(
    [string]$SourceDirectory = '',
    [string]$InstallDirectory = (Join-Path $env:LOCALAPPDATA 'Programs\GameNode Desktop Blood'),
    [string]$ShortcutDirectory = [Environment]::GetFolderPath('Programs')
)
$ErrorActionPreference = 'Stop'
# Windows PowerShell 5.1 does not know $PSScriptRoot yet while it reads the parameters.
if (!$SourceDirectory) { $SourceDirectory = $PSScriptRoot }
$product = 'app.gamenode.desktop.blood'
$names = @('gamenode.exe', 'gamenode-login.exe', 'WebView2Loader.dll', 'plugins', 'assets', 'backup-assets', 'LICENSE.txt', 'install.ps1', 'uninstall.ps1')
$marker = Join-Path $InstallDirectory '.gamenode-desktop-install.json'
$binary = Join-Path $InstallDirectory 'gamenode.exe'

# Look at everything before the first change, so a bad package leaves the installed copy as it is.
foreach ($name in $names) {
    if (!(Test-Path -LiteralPath (Join-Path $SourceDirectory $name))) { throw "The package does not contain $name" }
}
if ((Resolve-Path -LiteralPath $SourceDirectory).Path.TrimEnd('\') -eq $InstallDirectory.TrimEnd('\')) { throw 'Run install.ps1 from the extracted package, not from the installed folder' }
if (Test-Path -LiteralPath $InstallDirectory) {
    if (Test-Path -LiteralPath $marker) {
        if ((Get-Content -LiteralPath $marker -Raw | ConvertFrom-Json).product -ne $product) { throw "$InstallDirectory belongs to another program" }
    } elseif (Get-ChildItem -LiteralPath $InstallDirectory -Force) { throw "$InstallDirectory is not empty and was not made by this installer" }
}
foreach ($process in @(Get-Process -Name 'gamenode', 'gamenode-*' -ErrorAction SilentlyContinue)) {
    if ($process.Path -and $process.Path.StartsWith($InstallDirectory.TrimEnd('\') + '\', 'OrdinalIgnoreCase')) { throw 'GameNode Desktop is running. Quit it from the tray icon, then start the installer again' }
}

New-Item -ItemType Directory -Path $InstallDirectory -Force | Out-Null
# The mark comes first: an installation that stops halfway can be repeated or removed.
@{ product = $product; binary = $binary } | ConvertTo-Json | Set-Content -LiteralPath $marker -Encoding UTF8
foreach ($name in $names) {
    $target = Join-Path $InstallDirectory $name
    if (Test-Path -LiteralPath $target -PathType Container) { Remove-Item -LiteralPath $target -Recurse -Force }
    Copy-Item -LiteralPath (Join-Path $SourceDirectory $name) -Destination $InstallDirectory -Recurse -Force
}
$shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut((Join-Path $ShortcutDirectory 'GameNode Desktop (Blood).lnk'))
$shortcut.TargetPath = $binary
$shortcut.IconLocation = "$binary,0"
$shortcut.WorkingDirectory = $InstallDirectory
$shortcut.Description = 'GameNode Desktop'
$shortcut.Save()
Write-Output "Installed: $binary"
