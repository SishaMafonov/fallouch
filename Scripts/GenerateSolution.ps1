$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$engine = if ($env:UE4_ROOT) { $env:UE4_ROOT } else { 'C:\Program Files\Epic Games\UE_4.27' }
$ubt = Join-Path $engine 'Engine\Binaries\DotNET\UnrealBuildTool.exe'
if (!(Test-Path -LiteralPath $ubt)) { throw "Set UE4_ROOT to the UE 4.27 installation folder." }

$project = Join-Path $root 'Fallouch.uproject'
New-Item -ItemType Directory -Force -Path (Join-Path $root 'References') | Out-Null
& $ubt -projectfiles "-project=$project" -game -rocket -2019 -progress
if ($LASTEXITCODE -ne 0) { throw "UnrealBuildTool failed with code $LASTEXITCODE." }
Write-Host "Open $(Join-Path $root 'Fallouch.sln') and select Development Editor / Win64."

