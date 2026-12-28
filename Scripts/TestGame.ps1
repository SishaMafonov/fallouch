param(
    [ValidateRange(640, 3840)][int]$Width = 1536,
    [ValidateRange(480, 2160)][int]$Height = 864
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$engine = if ($env:UE4_ROOT) { $env:UE4_ROOT } else { 'C:\Program Files\Epic Games\UE_4.27' }
$editor = Join-Path $engine 'Engine\Binaries\Win64\UE4Editor-Cmd.exe'
$project = Join-Path $root 'Fallouch.uproject'
$output = Join-Path $root 'Saved\Verification'
$preview = Join-Path $root 'Saved\Screenshots\Windows\ShaftNine.png'
New-Item -ItemType Directory -Force $output | Out-Null
if (!(Test-Path -LiteralPath (Join-Path $root 'Binaries\Win64\UE4Editor-Fallouch.dll'))) {
    throw 'Build FallouchEditor in Development Editor / Win64 first.'
}

$arguments = @(
    ('"{0}"' -f $project), '-game', '-windowed', "-ResX=$Width", "-ResY=$Height", '-ForceRes',
    '-unattended', '-nosplash', '-nosound', '-nohmd', '-DisablePlugins=OculusVR', '-nop4', '-NoScreenMessages', '-stdout',
    '-FullStdOutLogOutput', '-ExecCmds="Automation RunTests Fallouch"',
    '-TestExit="Automation Test Queue Empty"', ('-ReportExportPath="{0}"' -f $output), '-FallouchPreview'
)
$start = [DateTime]::UtcNow
$log = Join-Path $output 'Console.txt'
$process = Start-Process -FilePath $editor -ArgumentList $arguments -Wait -WindowStyle Hidden -PassThru -RedirectStandardOutput $log
$report = Get-Item -LiteralPath (Join-Path $output 'index.json') -ErrorAction SilentlyContinue
if ($process.ExitCode -ne 0 -or !$report -or $report.LastWriteTimeUtc -lt $start) {
    throw "Run failed or no fresh test report. Check $log"
}
$result = Get-Content -Raw -LiteralPath $report.FullName | ConvertFrom-Json
$result.tests | Format-Table fullTestPath, state, errors
if ($result.failed -or $result.notRun -or $result.inProcess -or $result.succeeded -lt 4) {
    throw "Check the automation results in $output"
}
if (!(Test-Path -LiteralPath $preview) -or (Get-Item -LiteralPath $preview).LastWriteTimeUtc -lt $start) {
    throw "Tests passed but no fresh screenshot was saved. Check $log"
}
Write-Host "Preview saved to $preview"
