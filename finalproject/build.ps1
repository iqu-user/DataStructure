$ErrorActionPreference = 'Stop'

$root = $PSScriptRoot
$srcDir = Join-Path $root 'src'
$sources = Get-ChildItem -LiteralPath $srcDir -Filter '*.c' | ForEach-Object { $_.FullName }
$output = Join-Path $root 'course_system.exe'

& gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror "-I$srcDir" @sources -o $output
if ($LASTEXITCODE -ne 0) {
    throw 'Build failed. Make sure gcc is available in PATH.'
}
Write-Host "Built: $output"
