<#
Edition:
##  23/12/2026 by Tsukini

File Name:
##  install.ps1

File Description:
##  Install a program on Windows from its zip (beside this script, local or of the latest release):
##  files, PATH, Start menu, autostart, firewall; -Uninstall removes them
##  A downloaded zip is unpacked only when its SHA-256 is the expected one: -Sha256 (from a signed
##  document), else the SHA256SUMS of the release, which proves the download and not its publisher
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Name, # the program: <Name>.exe
    [string]$Repo = "",                  # owner/repository of the releases, when there is no local zip
    [string]$Zip = "",                   # local zip (default: the folder of this script, else the latest release)
    [string]$Asset = "",                 # asset of the release (default: <Name>-windows-x64.zip)
    [string]$Sha256 = "",                # expected SHA-256 of the zip, local or downloaded
    [string]$Prefix = "",                # default: %LOCALAPPDATA%\Programs\<Name>
    [string[]]$Shortcuts = @(),          # "<label>=<arguments>" of the Start menu (default: one, without argument)
    [string]$Autostart = "",             # arguments of the start at login; empty: no autostart
    [int]$Port = 0,                      # TCP port opened on the private networks; 0: none
    [int]$UdpPort = 0,
    [switch]$Uninstall
)
$ErrorActionPreference = "Stop"

if (-not $Prefix) { $Prefix = Join-Path $env:LOCALAPPDATA "Programs\$Name" }
if (-not $Asset) { $Asset = "$Name-windows-x64.zip" }
if ($Shortcuts.Count -eq 0) { $Shortcuts = @("$Name=") }
$StartMenu = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\$Name"
$Startup = Join-Path $env:APPDATA "Microsoft\Windows\Start Menu\Programs\Startup\$Name.lnk"

function Say([string]$Text) { Write-Host "$Name " -ForegroundColor Blue -NoNewline; Write-Host $Text }
function Firewall([string]$Arguments) { Start-Process -Verb RunAs -Wait -WindowStyle Hidden netsh -ArgumentList "advfirewall firewall $Arguments" }

# ===== Uninstall =====
if ($Uninstall) {
    Get-Process $Name -ErrorAction SilentlyContinue | Stop-Process -Force
    Remove-Item -Recurse -Force $Prefix, $StartMenu -ErrorAction SilentlyContinue
    Remove-Item -Force $Startup -ErrorAction SilentlyContinue
    $path = [Environment]::GetEnvironmentVariable("Path", "User") -split ";" | Where-Object { $_ -and $_ -ne $Prefix }
    [Environment]::SetEnvironmentVariable("Path", ($path -join ";"), "User")
    if ($Port -or $UdpPort) { try { Firewall "delete rule name=$Name" } catch { Say "firewall rule kept (administrator refused)" } }
    Say "removed (settings and logs are kept)"
    exit 0
}

# ===== Files =====
if ($Sha256 -and $Sha256 -notmatch "^[0-9a-fA-F]{64}$") { throw "-Sha256 is not a SHA-256: 64 hexadecimal digits" }
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Zip -and (Test-Path (Join-Path $here "$Name.exe"))) {
    if ($Sha256) { throw "-Sha256 checks a zip: give it with -Zip, or -Repo from a folder without $Name.exe" }
    $source = $here                     # run from the extracted zip
} else {
    # A new folder each time: the file checked is the file unpacked
    $work = Join-Path $env:TEMP ([IO.Path]::GetRandomFileName())
    New-Item -ItemType Directory $work | Out-Null
    $archive = Join-Path $work "$Name.zip"
    $expected = $Sha256
    if ($Zip) {
        Copy-Item -LiteralPath $Zip -Destination $archive
    } else {
        if (-not $Repo) { throw "No zip given and no -Repo to download it from" }
        Say "downloading the latest release of $Repo"
        $release = Invoke-RestMethod "https://api.github.com/repos/$Repo/releases/latest"
        $found = $release.assets | Where-Object { $_.name -eq $Asset } | Select-Object -First 1
        if (-not $found) { throw "No $Asset in the latest release of $Repo" }
        Invoke-WebRequest $found.browser_download_url -OutFile $archive -UseBasicParsing
        if (-not $expected) {
            $sums = $release.assets | Where-Object { $_.name -eq "SHA256SUMS" } | Select-Object -First 1
            if (-not $sums) { throw "No SHA256SUMS in the latest release of ${Repo}: nothing installed (or give -Sha256)" }
            $list = Join-Path $work "SHA256SUMS"
            Invoke-WebRequest $sums.browser_download_url -OutFile $list -UseBasicParsing
            $lines = @(Get-Content -LiteralPath $list | Where-Object {
                $_ -cmatch "^[0-9a-f]{64} [ *]" -and $_.Substring(66) -ceq $Asset })
            if ($lines.Count -ne 1) { throw "SHA256SUMS does not give one checksum for ${Asset}: nothing installed" }
            $expected = $lines[0].Substring(0, 64)
        }
    }
    if ($expected) {
        $digest = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        if ($digest -ne $expected) {
            Remove-Item -Recurse -Force $work
            throw "$Asset is not the published file (SHA-256 $digest): nothing installed"
        }
        Say "checksum verified"
    } else {
        Say "local zip, no -Sha256: not checked"
    }
    $extract = Join-Path $work "files"
    Expand-Archive -LiteralPath $archive -DestinationPath $extract
    $source = (Get-ChildItem $extract -Recurse -Filter "$Name.exe" | Select-Object -First 1).DirectoryName
    if (-not $source) { throw "No $Name.exe in the zip" }
}
Get-Process $Name -ErrorAction SilentlyContinue | Stop-Process -Force
New-Item -ItemType Directory -Force $Prefix | Out-Null
Copy-Item -Recurse -Force (Join-Path $source "*") $Prefix
if ($work) { Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue }
Say "files in $Prefix"

# ===== PATH =====
$userPath = [Environment]::GetEnvironmentVariable("Path", "User")
if (($userPath -split ";") -notcontains $Prefix) {
    [Environment]::SetEnvironmentVariable("Path", "$userPath;$Prefix", "User")
    Say "added to the PATH (new terminals)"
}

# ===== Shortcuts =====
$shell = New-Object -ComObject WScript.Shell
function Link([string]$Path, [string]$Arguments) {
    $link = $shell.CreateShortcut($Path)
    $link.TargetPath = Join-Path $Prefix "$Name.exe"
    $link.Arguments = $Arguments
    $link.WorkingDirectory = $Prefix
    $link.Save()
}
New-Item -ItemType Directory -Force $StartMenu | Out-Null
foreach ($shortcut in $Shortcuts) {
    $label, $arguments = $shortcut -split "=", 2
    Link (Join-Path $StartMenu "$label.lnk") $arguments
}
if ($Autostart) { Link $Startup $Autostart; Say "starts at login" }

# ===== Firewall (LAN clients) =====
if ($Port -or $UdpPort) {
    $program = Join-Path $Prefix "$Name.exe"
    try {
        Firewall "delete rule name=$Name"
        if ($Port) { Firewall "add rule name=$Name dir=in action=allow program=`"$program`" protocol=TCP localport=$Port profile=private,domain" }
        if ($UdpPort) { Firewall "add rule name=$Name dir=in action=allow program=`"$program`" protocol=UDP localport=$UdpPort profile=private,domain" }
        Say "firewall opened for the private networks"
    } catch { Say "firewall not changed (administrator refused): LAN clients may be blocked" }
}
Say "installed"
