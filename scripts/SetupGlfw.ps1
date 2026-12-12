# Compatibility entry point. The cross-platform Python tool owns validation.
$ErrorActionPreference = 'Stop'
& python (Join-Path $PSScriptRoot 'SetupGlfw.py') @args
exit $LASTEXITCODE
