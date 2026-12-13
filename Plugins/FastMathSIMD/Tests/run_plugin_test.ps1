$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$pluginRoot = Split-Path -Parent $PSScriptRoot
$moduleRoot = Join-Path $pluginRoot 'Source\FastMathSIMD'
$sourceRoot = Join-Path $pluginRoot 'Source'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'

if (-not (Test-Path -LiteralPath $vswhere)) {
    throw "Visual Studio locator was not found: $vswhere"
}

$vsRoot = & $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsRoot) {
    throw 'Visual Studio C++ Build Tools (x64) are required.'
}

$devCmd = Join-Path $vsRoot 'Common7\Tools\VsDevCmd.bat'
$environmentLines = & $env:ComSpec /d /s /c ('call "' + $devCmd + '" -arch=x64 -host_arch=x64 >nul && set')
if ($LASTEXITCODE -ne 0) {
    throw "Failed to initialize the Visual Studio x64 compiler environment ($LASTEXITCODE)."
}
foreach ($line in $environmentLines) {
    if ($line -match '^([A-Za-z_][A-Za-z0-9_]*)=(.*)$') {
        Set-Item -Path ("Env:" + $matches[1]) -Value $matches[2]
    }
}

$compiler = Get-Command cl.exe -ErrorAction SilentlyContinue
if (-not $compiler) {
    throw 'cl.exe was not found after initializing Visual Studio.'
}

$buildRoot = Join-Path $env:TEMP ("FastMathSIMD-standalone-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $buildRoot | Out-Null

try {
    $common = @(
        '/nologo',
        '/std:c++20',
        '/O2',
        '/W4',
        '/wd4101',
        '/wd4244',
        '/EHsc',
        '/DFASTMATHSIMD_STANDALONE=1',
        ("/I" + (Join-Path $moduleRoot 'Public')),
        ("/I" + (Join-Path $moduleRoot 'Private'))
    )
    $units = @(
        @{
            Name = 'FastMath_AVX512'
            Source = Join-Path $sourceRoot 'FastMathSIMDAVX512\Private\FastMath_AVX512.cpp'
            Architecture = '/arch:AVX512'
        },
        @{
            Name = 'FastMath_AVX2'
            Source = Join-Path $sourceRoot 'FastMathSIMDAVX2\Private\FastMath_AVX2.cpp'
            Architecture = '/arch:AVX2'
        },
        @{
            Name = 'FastMath_Scalar'
            Source = Join-Path $moduleRoot 'Private\FastMath_Scalar.cpp'
            Architecture = $null
        },
        @{
            Name = 'FastMathDispatch'
            Source = Join-Path $moduleRoot 'Private\FastMathDispatch.cpp'
            Architecture = $null
        },
        @{
            Name = 'test_plugin_standalone'
            Source = Join-Path $PSScriptRoot 'test_plugin_standalone.cpp'
            Architecture = $null
        }
    )

    $objects = @()
    foreach ($unit in $units) {
        if (-not (Test-Path -LiteralPath $unit.Source)) {
            throw "Source file not found: $($unit.Source)"
        }
        $object = Join-Path $buildRoot ($unit.Name + '.obj')
        $arguments = @($common)
        if ($unit.Architecture) {
            $arguments += $unit.Architecture
        }
        $arguments += @('/c', $unit.Source, ("/Fo" + $object))
        Write-Host ("Compiling {0} {1}" -f $unit.Name, $(if ($unit.Architecture) { $unit.Architecture } else { '(default ISA)' }))
        & $compiler.Source @arguments
        if ($LASTEXITCODE -ne 0) {
            throw "Compilation failed for $($unit.Name) ($LASTEXITCODE)."
        }
        $objects += $object
    }

    $executable = Join-Path $buildRoot 'test_plugin_standalone.exe'
    Write-Host 'Linking standalone verification executable'
    & $compiler.Source /nologo @objects ("/Fe:" + $executable)
    if ($LASTEXITCODE -ne 0) {
        throw "Link failed ($LASTEXITCODE)."
    }

    Write-Host 'Running standalone verification and benchmark'
    & $executable
    if ($LASTEXITCODE -ne 0) {
        throw "Standalone verification failed ($LASTEXITCODE)."
    }
}
finally {
    if (Test-Path -LiteralPath $buildRoot) {
        Remove-Item -LiteralPath $buildRoot -Recurse -Force
    }
}
