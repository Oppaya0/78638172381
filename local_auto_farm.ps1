[CmdletBinding()]
param(
    [ValidateSet("Auto", "MSVC", "Clang", "GCC")]
    [string]$Compiler = "Auto"
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$source = Join-Path $root "bench\bench_zen4.cpp"
$exe = Join-Path $root "bench\bench_zen4.exe"
$includeDir = Join-Path $root "include"

function Find-VsDevCmd {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path -LiteralPath $vswhere)) {
        return $null
    }
    $installation = & $vswhere -latest -products "*" `
        -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
        -property installationPath
    if (-not $installation) {
        return $null
    }
    $vcvars = Join-Path $installation "VC\Auxiliary\Build\vcvars64.bat"
    if (Test-Path -LiteralPath $vcvars) {
        return $vcvars
    }
    return $null
}

function Invoke-MsvcBuild {
    param([string]$VcVars)

    $compile = 'call "' + $VcVars + '" >nul && cd /d "' + $root +
        '" && cl.exe /nologo /std:c++20 /O2 /arch:AVX512 /fp:fast ' +
        '/EHsc /I"' + $includeDir + '" /Fe:"' + $exe + '" "' + $source + '"'
    & $env:ComSpec /d /c $compile
    if ($LASTEXITCODE -ne 0) {
        throw "MSVC compilation failed with exit code $LASTEXITCODE."
    }
}

Push-Location $root
try {
    if (-not (Test-Path -LiteralPath $source)) {
        throw "Missing benchmark source: $source"
    }

    $selected = $Compiler
    if ($selected -eq "Auto") {
        if (Get-Command cl.exe -ErrorAction SilentlyContinue) {
            $selected = "MSVC"
        } elseif (Get-Command clang++ -ErrorAction SilentlyContinue) {
            $selected = "Clang"
        } elseif (Get-Command g++ -ErrorAction SilentlyContinue) {
            $selected = "GCC"
        } elseif (Find-VsDevCmd) {
            $selected = "MSVC"
        } else {
            throw "No supported C++ compiler found. Install MSVC Build Tools, Clang, or GCC."
        }
    }

    if ($selected -eq "MSVC") {
        $vcvars = Find-VsDevCmd
        if (Get-Command cl.exe -ErrorAction SilentlyContinue) {
            $vcvars = $null
        } elseif (-not $vcvars) {
            throw "MSVC selected, but cl.exe and vcvars64.bat were not found."
        }
        if ($vcvars) {
            Invoke-MsvcBuild -VcVars $vcvars
        } else {
            $compile = 'cl.exe /nologo /std:c++20 /O2 /arch:AVX512 /fp:fast ' +
                '/EHsc /I"' + $includeDir + '" /Fe:"' + $exe + '" "' + $source + '"'
            & $env:ComSpec /d /c $compile
            if ($LASTEXITCODE -ne 0) {
                throw "MSVC compilation failed with exit code $LASTEXITCODE."
            }
        }
    } elseif ($selected -eq "Clang") {
        $compilerPath = (Get-Command clang++ -ErrorAction Stop).Source
        $previousErrorAction = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        & $compilerPath -std=c++20 -O3 -march=znver4 -ffast-math `
            -I $includeDir $source -o $exe
        $compilerExitCode = $LASTEXITCODE
        $ErrorActionPreference = $previousErrorAction
        if ($compilerExitCode -ne 0) {
            throw "Clang compilation failed with exit code $compilerExitCode."
        }
    } elseif ($selected -eq "GCC") {
        $compilerPath = (Get-Command g++ -ErrorAction Stop).Source
        $previousErrorAction = $ErrorActionPreference
        $ErrorActionPreference = "Continue"
        & $compilerPath -std=c++20 -O3 -march=znver4 -ffast-math `
            -I $includeDir $source -o $exe
        $compilerExitCode = $LASTEXITCODE
        $ErrorActionPreference = $previousErrorAction
        if ($compilerExitCode -ne 0) {
            throw "GCC compilation failed with exit code $compilerExitCode."
        }
    }

    if (-not (Test-Path -LiteralPath $exe)) {
        throw "Compilation did not produce $exe"
    }
    # The benchmark writes native_bench_results.json into its working directory;
    # run it from bench/ so the tracked bench/native_bench_results.json (read by
    # scripts/generate_report.py) is refreshed instead of a stray root-level copy.
    Push-Location (Join-Path $root "bench")
    try {
        & $exe
    } finally {
        Pop-Location
    }
    if ($LASTEXITCODE -ne 0) {
        throw "Benchmark exited with code $LASTEXITCODE."
    }
} finally {
    Pop-Location
}
