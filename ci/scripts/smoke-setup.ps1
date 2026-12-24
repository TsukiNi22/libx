<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke-setup.ps1

File Description:
##  Check of a setup.exe of make-setup.sh on a Windows of the CI, before anything is published:
##  - a folder which holds something else is refused (exit code 2) and left as it was
##  - silent install, --version and --help of the installed program, the command of the application, its windows
##    stay open
##  - an update runs the former uninstaller only when it is marked as following a list of files
##  - silent uninstall: a file added in the folder stays, nothing else is left in Program Files, the Start menu,
##    the registry, the PATH and the firewall
##  - a folder given with /D= is kept by the update
##  It installs and removes for the whole machine: only for a throwaway runner, as administrator
#>
param(
    [Parameter(Mandatory)][string]$Setup,
    [Parameter(Mandatory)][string]$App,
    [Parameter(Mandatory)][string]$Exe,          # main program, from the install folder
    [string]$PathEntry = 'false',                # 'true': the setup adds the install folder to the PATH
    [string]$AppCommand = '',                    # PowerShell code, with SMOKE_EXE and SMOKE_FOLDER
    [string]$Window = '',                        # one run by line, its arguments ('""': none), stays open
    [int]$Seconds = 8
)

$ErrorActionPreference = 'Stop'
$uninstallKey = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\$App"
$appKey = "HKLM:\Software\$App"
$startMenu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\$App"
$startup = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\StartUp\$App.lnk"

function Get-MachinePath { [Environment]::GetEnvironmentVariable('Path', 'Machine') -split ';' }

$setupFile = (Resolve-Path $Setup).Path
$temp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }

function Invoke-Setup([string]$Folder = '') {
    $arguments = @('/S')
    if ($Folder) { $arguments += "/D=$Folder" } # last and never quoted, spaces included
    (Start-Process -FilePath $setupFile -ArgumentList $arguments -Wait -PassThru).ExitCode
}

function Install-App([string]$Folder = '') {
    $code = Invoke-Setup $Folder
    if ($code -ne 0) { throw "the silent install failed with code $code" }
}

# The uninstaller goes on in a copy of itself, the key of the program is removed last
function Uninstall-App([string]$Folder) {
    $process = Start-Process -FilePath (Join-Path $Folder 'uninstall.exe') -ArgumentList '/S' -Wait -PassThru
    if ($process.ExitCode -ne 0) { throw "the silent uninstall failed with code $($process.ExitCode)" }
    for ($i = 0; $i -lt 60 -and (Test-Path $appKey); $i++) { Start-Sleep -Seconds 1 }
    Start-Sleep -Seconds 2
}

# What must be gone after a refused setup or an uninstall
function Get-Left([string]$Folder) {
    $left = @($uninstallKey, $appKey, $startMenu, $startup | Where-Object { Test-Path $_ })
    if ((Get-MachinePath) -contains $Folder) { $left += "PATH: $Folder" }
    netsh advfirewall firewall show rule "name=$App" | Out-Null
    if ($LASTEXITCODE -eq 0) { $left += "firewall rule $App" }
    $left
}

# A folder which holds something else is refused and left as it was
$other = Join-Path $temp 'smoke occupied é'
New-Item -ItemType Directory -Force $other | Out-Null
Set-Content -Path (Join-Path $other 'keep.txt') -Value "not of $App"
$code = Invoke-Setup $other
if ($code -ne 2) { throw "a folder which holds something else was not refused (code $code)" }
$content = @(Get-ChildItem $other -Recurse -Force -Name)
if (($content -join ',') -ne 'keep.txt') { throw "the refused folder was changed: $($content -join ', ')" }
$left = @(Get-Left $other)
if ($left) { throw "written by a refused setup:`n$($left -join "`n")" }
Remove-Item -Recurse -Force $other

# Install
Install-App
if (-not (Test-Path $uninstallKey)) { throw "no 'Apps and features' key: $uninstallKey" }
$folder = (Get-ItemProperty $uninstallKey).InstallLocation
$program = Join-Path $folder $Exe
if (-not (Test-Path $program)) { throw "not installed: $program" }
if ($PathEntry -eq 'true' -and (Get-MachinePath) -notcontains $folder) { throw "$folder is not in the PATH" }

# The program answers
foreach ($argument in '--version', '--help') {
    & $program $argument | Out-Host # the pipe waits for a program without console
    if ($LASTEXITCODE -ne 0) { throw "$Exe $argument failed with code $LASTEXITCODE" }
}

if ($AppCommand.Trim()) {
    $env:SMOKE_EXE = $program
    $env:SMOKE_FOLDER = $folder
    $script = Join-Path ([IO.Path]::GetTempPath()) 'smoke-command.ps1'
    Set-Content -Path $script -Encoding utf8BOM -Value "`$ErrorActionPreference = 'Stop'`n$AppCommand`nexit `$LASTEXITCODE"
    & pwsh -NoProfile -File $script
    if ($LASTEXITCODE -ne 0) { throw "the command of the application failed with code $LASTEXITCODE" }
}

# The windows open and stay
foreach ($line in ($Window -split "`r?`n" | Where-Object { $_.Trim() })) {
    $start = @{ FilePath = $program; WorkingDirectory = $folder; PassThru = $true }
    if ($line.Trim() -ne '""') { $start.ArgumentList = $line.Trim() }
    $process = Start-Process @start
    Start-Sleep -Seconds $Seconds
    if ($process.HasExited) { throw "$Exe $line stopped with code $($process.ExitCode)" }
    $process.Kill($true)
    $process.WaitForExit()
}

# What these runs left running keeps its files locked
Get-Process | Where-Object { $_.Path -and $_.Path.StartsWith("$folder\", 'OrdinalIgnoreCase') } | Stop-Process -Force
Start-Sleep -Seconds 2

# An update runs the former uninstaller, which removes the key of the program with all it holds: a value added there
# tells if it ran. Without its marker, or with the one of another version, it must never be run
function Test-Update([bool]$Runs, [string]$Case) {
    Set-ItemProperty -Path $appKey -Name 'Smoke' -Value 'here'
    Install-App
    $gone = $null -eq (Get-ItemProperty $appKey).PSObject.Properties['Smoke']
    if ($gone -ne $Runs) { throw "update $($Case): the former uninstaller $(if ($gone) { 'ran' } else { 'did not run' })" }
    if (-not (Test-Path $program)) { throw "update $($Case): not installed: $program" }
}

Test-Update $true 'of a marked install'
Remove-ItemProperty -Path $appKey -Name 'ListUninstall'
Test-Update $false 'without marker'
Set-ItemProperty -Path $uninstallKey -Name 'DisplayVersion' -Value '0.0.0'
Test-Update $false 'over another version'
if ($PathEntry -eq 'true' -and (Get-MachinePath) -notcontains $folder) { throw "$folder left the PATH by an update" }

# Uninstall: the files added in the folder stay, with their folders and nothing else
$added = 'keep.txt', 'keep é\keep.txt'
New-Item -ItemType Directory -Force (Join-Path $folder 'keep é') | Out-Null
foreach ($file in $added) { Set-Content -Path (Join-Path $folder $file) -Value "not of $App" }
Uninstall-App $folder
$left = @(Get-Left $folder)
$content = @(Get-ChildItem $folder -Recurse -Force -Name | Sort-Object)
$wanted = @($added + 'keep é' | Sort-Object)
if (($content -join ',') -ne ($wanted -join ',')) { $left += "in $($folder): $($content -join ', ')" }
if ($left) { throw "left after the uninstall, or removed while not installed:`n$($left -join "`n")" }
Remove-Item -Recurse -Force $folder

# A folder given with /D= (read back in the 64-bit view of the registry), kept by the update, then fully removed
$chosen = Join-Path $temp 'smoke chosen é'
Install-App $chosen
Install-App
$folder = (Get-ItemProperty $uninstallKey).InstallLocation
if ($folder -ne $chosen) { throw "the update went to $folder instead of $chosen" }
Uninstall-App $chosen
$left = @(Get-Left $chosen)
if (Test-Path $chosen) { $left += @($chosen) + @((Get-ChildItem $chosen -Recurse -Force).FullName) }
if ($left) { throw "left after the uninstall:`n$($left -join "`n")" }

Write-Host "smoke-setup: ok"
exit 0 # not the code of netsh
