param(
    [ValidateRange(640, 3840)][int]$Width = 1536,
    [ValidateRange(480, 2160)][int]$Height = 864
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$engine = if ($env:UE4_ROOT) { $env:UE4_ROOT } else { 'C:\Program Files\Epic Games\UE_4.27' }
$editor = Join-Path $engine 'Engine\Binaries\Win64\UE4Editor-Cmd.exe'
$project = Join-Path $root 'Fallouch.uproject'
$reports = Join-Path $root "Saved\Verification\${Width}x${Height}"
$screens = Join-Path $root 'Saved\Screenshots\Windows'
$transfer = [guid]::NewGuid().ToString('N')
if (!(Test-Path -LiteralPath (Join-Path $root 'Binaries\Win64\UE4Editor-Fallouch.dll'))) {
    throw 'Build FallouchEditor in Development Editor / Win64 first.'
}
Add-Type -AssemblyName System.Drawing

function Invoke-FallouchScenario {
    param([string]$Scenario, [string]$Filter, [string[]]$Expected, [string[]]$Captures)

    $output = Join-Path $reports $Scenario
    New-Item -ItemType Directory -Force -Path $output | Out-Null
    $log = Join-Path $output 'Console.txt'
    $arguments = @(
        ('"{0}"' -f $project), '-game', '-windowed', "-ResX=$Width", "-ResY=$Height", '-ForceRes',
        '-unattended', '-nosplash', '-nosound', '-nohmd', '-DisablePlugins=OculusVR', '-nop4', '-NoScreenMessages',
        '-stdout', '-FullStdOutLogOutput', ('-ExecCmds="Automation RunTests {0}"' -f $Filter),
        '-TestExit="Automation Test Queue Empty"', ('-ReportExportPath="{0}"' -f $output), '-FallouchPreview',
        "-FallouchTransfer=$transfer"
    )
    if ($Scenario -eq 'Baseline') { $arguments += '-FallouchBaseline' }

    Write-Host "Running $Scenario at $Width x $Height"
    $start = [DateTime]::UtcNow
    $process = Start-Process -FilePath $editor -ArgumentList $arguments -Wait -WindowStyle Hidden -PassThru -RedirectStandardOutput $log
    $report = Get-Item -LiteralPath (Join-Path $output 'index.json') -ErrorAction SilentlyContinue
    if ($process.ExitCode -ne 0 -or !$report -or $report.LastWriteTimeUtc -lt $start) {
        throw "$Scenario failed or produced no fresh report. Check $log"
    }

    $result = Get-Content -Raw -LiteralPath $report.FullName | ConvertFrom-Json
    $result.tests | Format-Table fullTestPath, state, errors
    foreach ($name in $Expected) {
        $test = @($result.tests | Where-Object { $_.fullTestPath -ceq $name })
        if ($test.Count -ne 1 -or $test[0].state -ne 'Success' -or $test[0].errors) {
            throw "Expected one successful run of $name. Check $output"
        }
    }
    if ($result.failed -or $result.notRun -or $result.inProcess) {
        throw "Unfinished or failed tests in $output"
    }

    # Unreal reuses screenshot filenames. Preserve every view with its own run and resolution.
    foreach ($name in $Captures) {
        $file = Get-Item -LiteralPath (Join-Path $screens $name) -ErrorAction SilentlyContinue
        if (!$file -or $file.LastWriteTimeUtc -lt $start -or !$file.Length) {
            throw "No fresh $name for $Scenario. Check $log"
        }
        $image = [System.Drawing.Image]::FromFile($file.FullName)
        try {
            if ($image.Width -ne $Width -or $image.Height -ne $Height) {
                throw "$name was $($image.Width) x $($image.Height). Expected $Width x $Height."
            }
        }
        finally { $image.Dispose() }
        Copy-Item -LiteralPath $file.FullName -Destination $output -Force
    }
    Write-Host "Verified $Scenario and saved previews to $output"
}

$baselineTests = @(
    'Fallouch.Encounter.Movement', 'Fallouch.Encounter.Combat', 'Fallouch.Encounter.Restart', 'Fallouch.Game.Stage'
)
$chapterTests = @(
    'Fallouch.Chapter.Histories', 'Fallouch.Chapter.Interactions', 'Fallouch.Chapter.Diversion',
    'Fallouch.Chapter.Persistence', 'Fallouch.Chapter.BadSave', 'Fallouch.Chapter.Stage',
    'Fallouch.Chapter.TacticalSave', 'Fallouch.Chapter.Turns', 'Fallouch.Chapter.Routing', 'Fallouch.Chapter.Resources',
    'Fallouch.Chapter.HexGrid', 'Fallouch.Chapter.AttackRange', 'Fallouch.Chapter.TargetPreview',
    'Fallouch.Chapter.Profile', 'Fallouch.Chapter.Specialties', 'Fallouch.Chapter.ProfileSave'
)
$chapterCaptures = @(
    'ShaftNine.png', 'ShiftRadio.png', 'ShiftJournal.png', 'TunnelIX.png', 'TallyHouse.png',
    'Combat.png', 'Inventory.png', 'Skills.png', 'HexRange.png', 'StrikeRange.png',
    'ShotPreview.png', 'StrikePreview.png', 'CrewCard.png', 'Training.png'
)
Invoke-FallouchScenario -Scenario Baseline -Filter 'Fallouch.Encounter+Fallouch.Game.Stage' -Expected $baselineTests -Captures 'ShaftNineBaseline.png'
Invoke-FallouchScenario -Scenario Chapter -Filter 'Fallouch.Chapter' -Expected $chapterTests -Captures $chapterCaptures
