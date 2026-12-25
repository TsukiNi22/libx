<#
Edition:
##  25/12/2026 by Tsukini

File Name:
##  install_script.ps1

File Description:
##  Test of ci/scripts/install.ps1, install and -Uninstall in a temporary folder: only the installed files are removed
##  pwsh -File install_script.ps1 (Windows, or PowerShell of Linux where the shortcuts are simulated)
#>
$ErrorActionPreference = "Stop"

$script = Join-Path $PSScriptRoot "../../ci/scripts/install.ps1"
$work = Join-Path ([IO.Path]::GetTempPath()) ([IO.Path]::GetRandomFileName())
$name = "x-install-test"
$env:APPDATA = Join-Path $work "roaming"
$env:LOCALAPPDATA = Join-Path $work "local"
$env:TEMP = Join-Path $work "temp"
New-Item -ItemType Directory -Force $env:TEMP | Out-Null
$startMenu = Join-Path $env:APPDATA "Microsoft/Windows/Start Menu/Programs/$name"
$failures = 0

function Make([string]$Path) {
    New-Item -ItemType Directory -Force (Split-Path -Parent $Path) | Out-Null
    Set-Content -LiteralPath $Path -Value "x"
}
function Zip([string]$Folder, [string[]]$Files) {
    $source = Join-Path $work $Folder
    foreach ($file in $Files) { Make (Join-Path $source $file) }
    $zip = "$source.zip"
    Compress-Archive -Path (Join-Path $source "*") -DestinationPath $zip
    $zip
}
function Check([string]$What, [bool]$Ok) {
    if ($Ok) { return }
    Write-Host "FAIL: $What"
    $script:failures++
}
function Present([string]$Base, [string[]]$Files) {
    foreach ($file in $Files) { Check "$file is kept" (Test-Path -LiteralPath (Join-Path $Base $file)) }
}
function Absent([string]$Base, [string[]]$Files) {
    foreach ($file in $Files) { Check "$file is removed" (-not (Test-Path -LiteralPath (Join-Path $Base $file))) }
}
# The messages of the script, Write-Host being the information stream
function Run([hashtable]$Arguments) {
    # No COM out of Windows: the script finds this function before the cmdlet (defined here only, the archive cmdlets
    # keep the real one)
    if ($PSVersionTable.PSEdition -eq "Core" -and -not $IsWindows) {
        function New-Object {
            $shell = [pscustomobject]@{}
            $shell | Add-Member -MemberType ScriptMethod -Name CreateShortcut -Value {
                param($path)
                $link = [pscustomobject]@{ Path = $path; TargetPath = ""; Arguments = ""; WorkingDirectory = "" }
                $link | Add-Member -MemberType ScriptMethod -Name Save -Value { Set-Content -LiteralPath $this.Path -Value "lnk" }
                $link
            }
            $shell
        }
    }
    (& $script -Name $name @Arguments 6>&1 | Out-String)
}

try {
    $first = Zip "first" @("$name.exe", "lib/a.dll", "plugins/deep/old.dll")
    $second = Zip "second" @("$name.exe", "lib/a.dll", "lib/b.dll")

    # A folder which held files before: they stay, the files of the two versions go
    $prefix = Join-Path $work "used"
    $mine = @("notes.txt", "data/keep.db", "lib/mine.dll")
    foreach ($file in $mine) { Make (Join-Path $prefix $file) }
    Run @{ Zip = $first; Prefix = $prefix } | Out-Null
    Run @{ Zip = $second; Prefix = $prefix } | Out-Null
    Make (Join-Path $startMenu "readme.txt")
    $said = Run @{ Prefix = $prefix; Uninstall = $true }
    Present $prefix $mine
    Absent $prefix @("$name.exe", "lib/a.dll", "lib/b.dll", "plugins", "$name-files.txt")
    Present $startMenu @("readme.txt")
    Absent $startMenu @("$name.lnk")
    Check "what stays is said: $said" ($said -match "kept in" -and $said -match "notes\.txt")

    # A folder of the program only: removed whole
    Remove-Item -Recurse -Force $startMenu
    $prefix = Join-Path $work "own"
    Run @{ Zip = $second; Prefix = $prefix } | Out-Null
    Run @{ Prefix = $prefix; Uninstall = $true } | Out-Null
    Absent $work @("own")
    Check "the Start menu folder is removed" (-not (Test-Path -LiteralPath $startMenu))

    # No list of files (install of an older script): nothing of the folder is deleted
    $prefix = Join-Path $work "old"
    $mine = @("$name.exe", "notes.txt")
    foreach ($file in $mine) { Make (Join-Path $prefix $file) }
    $said = Run @{ Prefix = $prefix; Uninstall = $true }
    Present $prefix $mine
    Check "the missing list is said: $said" ($said -match "nothing deleted")

    # An entry which leads out of the prefix is ignored
    $prefix = Join-Path $work "changed"
    Run @{ Zip = $second; Prefix = $prefix } | Out-Null
    Make (Join-Path $work "outside.txt")
    Add-Content -LiteralPath (Join-Path $prefix "$name-files.txt") -Value "../outside.txt", (Join-Path $work "outside.txt")
    Run @{ Prefix = $prefix; Uninstall = $true } | Out-Null
    Present $work @("outside.txt")
} finally {
    Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
if ($failures) { Write-Host "$failures failure(s)"; exit 1 }
Write-Host "install.ps1: ok"
exit 0
