param([ValidateSet('check', 'cleanup', 'test')][string] $Mode = 'check')
$ErrorActionPreference = 'Stop'
$engine = if ($env:UE4_ROOT) { $env:UE4_ROOT } else { "$env:ProgramFiles\Epic Games\UE_4.27" }
$python = Join-Path $engine 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
if (-not (Test-Path -LiteralPath $python -PathType Leaf)) {
    throw "Can't find UE's Python. Set UE4_ROOT to the UE_4.27 installation directory."
}
$script = if ($Mode -eq 'test') { 'test_hygiene.py' } else { 'hygiene.py' }
& $python -E -s -B "$PSScriptRoot\$script" $Mode
exit $LASTEXITCODE
