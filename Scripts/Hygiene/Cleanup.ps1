$ErrorActionPreference = 'Stop'
& "$PSScriptRoot\Check.ps1" -Mode cleanup
exit $LASTEXITCODE
