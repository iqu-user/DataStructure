$ErrorActionPreference = 'Stop'

$root = $PSScriptRoot
$srcDir = Join-Path $root 'src'
$commonNames = @(
    'hash_util', 'student', 'course', 'codeset', 'waitlist', 'offering',
    'selection', 'app', 'csv', 'fileio', 'catalog', 'enrollment', 'query'
)
$common = $commonNames | ForEach-Object { Join-Path $srcDir ($_ + '.c') }
$console = $common + @((Join-Path $srcDir 'ui.c'), (Join-Path $srcDir 'main.c'))
$gui = $common + @((Join-Path $srcDir 'gui.c'))
$consoleOutput = Join-Path $root 'course_system.exe'
$guiOutput = Join-Path $root 'course_system_gui.exe'

& gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror "-I$srcDir" @console -o $consoleOutput
if ($LASTEXITCODE -ne 0) {
    throw 'Console build failed. Make sure gcc is available in PATH.'
}

& gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror "-I$srcDir" @gui `
    -mwindows -lcomctl32 -lgdi32 -luser32 -o $guiOutput
if ($LASTEXITCODE -ne 0) {
    throw 'GUI build failed. Check the Win32 toolchain.'
}

Write-Host "Built console: $consoleOutput"
Write-Host "Built GUI:     $guiOutput"
