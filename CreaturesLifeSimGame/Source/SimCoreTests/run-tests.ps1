# Builds the simulation core and its tests WITHOUT Unreal, then runs the tests.
#
#   Simulation code:  Source\SimCore\Public\*.h  and  Source\SimCore\Private\*.cpp
#   Tests:            Source\SimCoreTests\*.cpp
#   Output:           Intermediate\SimCoreTests\   (ignored by git)
#
# Passed when the output ends with "Result: Succeeded" and the exit code is 0.

$ErrorActionPreference = 'Stop'

$testsDir = $PSScriptRoot
$sourceDir = Split-Path -Parent $testsDir
$projectDir = Split-Path -Parent $sourceDir
$simDir = Join-Path $sourceDir 'SimCore'
$publicDir = Join-Path $simDir 'Public'
$privateDir = Join-Path $simDir 'Private'
$outDir = Join-Path $projectDir 'Intermediate\SimCoreTests'

# Find the Visual Studio C++ tools.
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere)) {
    Write-Output 'vswhere.exe not found: Visual Studio is not installed.'
    Write-Output 'Result: Failed'
    exit 1
}
$vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$vcvars = Join-Path $vsPath 'VC\Auxiliary\Build\vcvars64.bat'
if (-not $vsPath -or -not (Test-Path -LiteralPath $vcvars)) {
    Write-Output 'Visual Studio C++ tools not found.'
    Write-Output 'Result: Failed'
    exit 1
}

# Collect the sources.
$sources = @()
if (Test-Path -LiteralPath $privateDir) {
    $sources += Get-ChildItem -LiteralPath $privateDir -Recurse -Filter *.cpp | Sort-Object FullName
}
$sources += Get-ChildItem -LiteralPath $testsDir -Filter *.cpp | Sort-Object FullName

# Start from an empty output folder so nothing stale is linked or run.
if (Test-Path -LiteralPath $outDir) {
    Remove-Item -LiteralPath $outDir -Recurse -Force
}
New-Item -ItemType Directory -Path $outDir | Out-Null

# Compiler options go in a response file, so paths with spaces are safe.
# /W4 /WX: every warning is an error.  /std:c++20: the standard Unreal 5.9 uses.
$outSlash = $outDir.Replace('\', '/')
$options = @(
    '/nologo', '/std:c++20', '/W4', '/WX', '/EHsc', '/permissive-', '/utf-8', '/O2', '/Zi',
    "/Fo`"$outSlash/`"",
    "/Fd`"$outSlash/SimCoreTests.pdb`"",
    "/Fe`"$outSlash/SimCoreTests.exe`"",
    "/I`"$($testsDir.Replace('\', '/'))`""
)
if (Test-Path -LiteralPath $publicDir) {
    $options += "/I`"$($publicDir.Replace('\', '/'))`""
}
foreach ($source in $sources) {
    $options += "`"$($source.FullName.Replace('\', '/'))`""
}
$responseFile = Join-Path $outDir 'cl.rsp'
Set-Content -LiteralPath $responseFile -Value $options -Encoding Ascii

$buildScript = Join-Path $outDir 'build.bat'
Set-Content -LiteralPath $buildScript -Encoding Ascii -Value @(
    '@echo off',
    "call `"$vcvars`" >nul 2>nul",
    'if errorlevel 1 exit /b 1',
    "cl @`"$responseFile`"",
    'exit /b %errorlevel%'
)

Write-Output "Building $($sources.Count) source file(s)..."
& $buildScript
if ($LASTEXITCODE -ne 0) {
    Write-Output ''
    Write-Output 'SimCore tests: BUILD FAILED'
    Write-Output 'Result: Failed'
    exit 1
}

Write-Output ''
& (Join-Path $outDir 'SimCoreTests.exe')
exit $LASTEXITCODE
