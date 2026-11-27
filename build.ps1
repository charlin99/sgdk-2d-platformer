param([switch]$DebugBuild)
$ErrorActionPreference = 'Stop'
$sdk = $env:GDK
if (-not $sdk) { $sdk = 'D:/sgdk211' }
$target = if ($DebugBuild) { 'debug' } else { 'release' }
& (Join-Path $sdk 'bin/make.exe') -C $PSScriptRoot -f makefile "GDK=$($sdk.Replace('\','/'))" $target
exit $LASTEXITCODE
