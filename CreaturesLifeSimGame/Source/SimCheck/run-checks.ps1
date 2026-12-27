# Builds the simulation core and SimCheck WITHOUT Unreal, then runs the checks
# that creatures live and learn well (scope doc, Step 11).
#
#   Simulation code:  Source\SimCore\Public\*.h  and  Source\SimCore\Private\*.cpp
#   The checks:       Source\SimCheck\*.cpp
#   Output:           Intermediate\SimCheck\          (ignored by git)
#   Graphs and logs:  Intermediate\SimCheck\output\   unless --out says otherwise
#
# Anything after the script's name is passed on to SimCheck, for example:
#   .\run-checks.ps1 --full
#   .\run-checks.ps1 --only word
#
# Passed when the output ends with "Result: Succeeded" and the exit code is 0.

$ErrorActionPreference = 'Stop'

$checkDir = $PSScriptRoot
$sourceDir = Split-Path -Parent $checkDir
$projectDir = Split-Path -Parent $sourceDir
$simDir = Join-Path $sourceDir 'SimCore'
$publicDir = Join-Path $simDir 'Public'
$privateDir = Join-Path $simDir 'Private'
$outDir = Join-Path $projectDir 'Intermediate\SimCheck'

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
$sources += Get-ChildItem -LiteralPath $privateDir -Recurse -Filter *.cpp | Sort-Object FullName
$sources += Get-ChildItem -LiteralPath $checkDir -Filter *.cpp | Sort-Object FullName

# Start from an empty output folder so nothing stale is linked or run.
if (Test-Path -LiteralPath $outDir) {
    Remove-Item -LiteralPath $outDir -Recurse -Force
}
New-Item -ItemType Directory -Path $outDir | Out-Null

# Compiler options go in a response file, so paths with spaces are safe.
# /O2: the checks run whole lifetimes, so this build is optimised.
$outSlash = $outDir.Replace('\', '/')
$options = @(
    '/nologo', '/std:c++20', '/W4', '/WX', '/EHsc', '/permissive-', '/utf-8', '/O2',
    "/Fo`"$outSlash/`"",
    "/Fe`"$outSlash/SimCheck.exe`"",
    "/I`"$($publicDir.Replace('\', '/'))`""
)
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
    Write-Output 'SimCheck: BUILD FAILED'
    Write-Output 'Result: Failed'
    exit 1
}

Write-Output ''
$checkArgs = @($args)
if ($checkArgs -notcontains '--out' -and $checkArgs -notcontains '--no-files') {
    $checkArgs += @('--out', (Join-Path $outDir 'output'))
}
& (Join-Path $outDir 'SimCheck.exe') @checkArgs
exit $LASTEXITCODE
