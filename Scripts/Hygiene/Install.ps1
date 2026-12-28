$ErrorActionPreference = 'Stop'
$root = (Get-Item -LiteralPath "$PSScriptRoot\..\..").FullName
Push-Location -LiteralPath $root
try {
    $top = git rev-parse --show-toplevel
    if ($LASTEXITCODE -ne 0 -or (Get-Item -LiteralPath $top).FullName -ne $root) {
        throw "Run this installer from a checkout of Fallouch."
    }
    if (-not (Test-Path -LiteralPath '.githooks/pre-commit' -PathType Leaf)) {
        throw "Missing .githooks/pre-commit."
    }
    $existing = git config --get core.hooksPath
    if ($LASTEXITCODE -gt 1) { throw "Cannot inspect Git hooks." }
    if ($LASTEXITCODE -eq 0) {
        if ($existing -ceq '.githooks') {
            Write-Host 'Fallouch hooks already active.'
            return
        }
        throw "Existing core.hooksPath '$existing' left unchanged. Chain .githooks/pre-commit from your existing hook."
    }
    $hooks = git rev-parse --git-path hooks
    if ($LASTEXITCODE -ne 0) { throw "Cannot locate Git hooks." }
    if (Test-Path -LiteralPath $hooks) {
        $custom = Get-ChildItem -Force -LiteralPath $hooks | Where-Object { $_.Name -notlike '*.sample' }
        if ($custom) {
            throw "Existing files in $hooks left active. Chain .githooks/pre-commit from your existing hook."
        }
    }
    git config --local core.hooksPath .githooks
    if ($LASTEXITCODE -ne 0) { throw "Git could not enable .githooks." }
    Write-Host 'Enabled Fallouch hooks in this checkout.'
} finally {
    Pop-Location
}
