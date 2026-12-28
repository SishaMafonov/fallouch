$ErrorActionPreference = 'Stop'
& "$PSScriptRoot\Check.ps1" -Mode test
exit $LASTEXITCODE
