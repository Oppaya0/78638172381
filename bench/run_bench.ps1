[CmdletBinding()]
param(
    [ValidateSet("Auto", "MSVC", "Clang", "GCC", "Both")]
    [string]$Compiler = "Auto",
    [ValidateSet("Auto", "ClangCL", "Clang")]
    [string]$ClangDriver = "Auto",
    [string]$OutputJson = ""
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$source = Join-Path $root "bench_zen4.cpp"
$exe = Join-Path $root "bench_zen4.exe"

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

function Find-ClangCl {
    $cmd = Get-Command clang-cl -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $llvm = Join-Path ${env:ProgramFiles} "LLVM\bin\clang-cl.exe"
    if (Test-Path -LiteralPath $llvm) { return $llvm }
    $vsRoot = Join-Path ${env:ProgramFiles} "Microsoft Visual Studio"
    if (Test-Path -LiteralPath $vsRoot) {
        $hit = Get-ChildItem -Path $vsRoot -Recurse -Filter "clang-cl.exe" -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match "\\VC\\Tools\\Llvm\\" } | Select-Object -First 1
        if ($hit) { return $hit.FullName }
    }
    return $null
}

function Find-ClangXX {
    $cmd = Get-Command clang++ -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    $llvm = Join-Path ${env:ProgramFiles} "LLVM\bin\clang++.exe"
    if (Test-Path -LiteralPath $llvm) { return $llvm }
    return $null
}

function Invoke-MsvcBuild {
    param([string]$VcVars, [string]$ExeOut = $exe)
    $compile = 'call "' + $VcVars + '" >nul && cd /d "' + $root +
        '" && cl.exe /nologo /std:c++20 /O2 /arch:AVX512 /fp:fast ' +
        '/EHsc /I"' + $root + '" /Fe:"' + $ExeOut + '" "' + $source + '"'
    & $env:ComSpec /d /c $compile
    if ($LASTEXITCODE -ne 0) {
        throw "MSVC compilation failed with exit code $LASTEXITCODE."
    }
}

function Invoke-ClangClBuild {
    param([string]$ClangCl, [string]$VcVars, [string]$ExeOut)
    $compile = 'call "' + $VcVars + '" >nul && cd /d "' + $root +
        '" && "' + $ClangCl + '" /nologo /std:c++20 /O2 -march=znver4 /clang:-O3 /clang:-ffast-math ' +
        '/clang:-fno-vectorize /clang:-fno-slp-vectorize /EHsc /I"' + $root +
        '" /Fe:"' + $ExeOut + '" "' + $source + '"'
    $oldEap = $ErrorActionPreference; $ErrorActionPreference = "Continue"
    & $env:ComSpec /d /c $compile 2>$null
    $ErrorActionPreference = $oldEap
    if ($LASTEXITCODE -ne 0) {
        throw "clang-cl compilation failed with exit code $LASTEXITCODE."
    }
}

function Invoke-ClangXXBuild {
    param([string]$ClangXX, [string]$ExeOut)
    & $ClangXX -std=c++20 -O3 -march=znver4 -ffast-math `
        -fno-vectorize -fno-slp-vectorize `
        -I $root $source -o $ExeOut
    if ($LASTEXITCODE -ne 0) {
        throw "Clang compilation failed with exit code $LASTEXITCODE."
    }
}

Push-Location $root
try {
    if (-not (Test-Path -LiteralPath $source)) {
        throw "Missing benchmark source: $source"
    }

    function Invoke-BuildAndRun {
        param([string]$Kind, [string]$ExeOut, [string]$JsonOut)
        Write-Host "=== Building ($Kind) -> $([System.IO.Path]::GetFileName($ExeOut)) ==="
        if ($Kind -eq "MSVC") {
            $vcvars = Find-VsDevCmd
            if (-not $vcvars -and -not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
                throw "MSVC selected, but cl.exe and vcvars64.bat were not found."
            }
            if ($vcvars) { Invoke-MsvcBuild -VcVars $vcvars -ExeOut $ExeOut }
            else {
                & cl.exe /nologo /std:c++20 /O2 /arch:AVX512 /fp:fast /EHsc "/I$root" "/Fe:$ExeOut" $source
                if ($LASTEXITCODE -ne 0) { throw "MSVC compilation failed with exit code $LASTEXITCODE." }
            }
        } elseif ($Kind -eq "Clang") {
            $driver = $ClangDriver
            if ($driver -eq "Auto") { if (Find-ClangCl) { $driver = "ClangCL" } else { $driver = "Clang" } }
            if ($driver -eq "ClangCL") {
                $clangCl = Find-ClangCl; $vcvars = Find-VsDevCmd
                if (-not $clangCl) { throw "clang-cl not found (install LLVM or VS Llvm component)." }
                if (-not $vcvars) { throw "clang-cl needs vcvars64.bat (MSVC SDK)." }
                Invoke-ClangClBuild -ClangCl $clangCl -VcVars $vcvars -ExeOut $ExeOut
            } else {
                $clangXX = Find-ClangXX
                if (-not $clangXX) { throw "clang++ not found. Install LLVM (winget install LLVM.LLVM)." }
                Invoke-ClangXXBuild -ClangXX $clangXX -ExeOut $ExeOut
            }
        } elseif ($Kind -eq "GCC") {
            $compilerPath = (Get-Command g++ -ErrorAction Stop).Source
            & $compilerPath -std=c++20 -O3 -march=znver4 -ffast-math -fno-tree-vectorize -fno-tree-slp-vectorize -I $root $source -o $ExeOut
            if ($LASTEXITCODE -ne 0) { throw "GCC compilation failed with exit code $LASTEXITCODE." }
        }
        if (-not (Test-Path -LiteralPath $ExeOut)) { throw "Compilation did not produce $ExeOut" }
        & $ExeOut
        if ($LASTEXITCODE -ne 0) { throw "Benchmark ($Kind) exited with code $LASTEXITCODE." }
        if ($JsonOut) {
            $def = Join-Path $root "native_bench_results.json"
            $dst = if ([System.IO.Path]::IsPathRooted($JsonOut)) { $JsonOut } else { Join-Path $root $JsonOut }
            if ((Test-Path -LiteralPath $def) -and ($dst -ne $def)) {
                Move-Item -LiteralPath $def -Destination $dst -Force
                Write-Host "JSON -> $dst"
            }
        }
    }

    if ($Compiler -eq "Both") {
        $j1 = if ($OutputJson) { $OutputJson } else { "native_bench_results_clang.json" }
        $j2 = if ($OutputJson) { $OutputJson } else { "native_bench_results_msvc.json" }
        Invoke-BuildAndRun -Kind "Clang" -ExeOut (Join-Path $root "bench_zen4_clang.exe") -JsonOut $j1
        Invoke-BuildAndRun -Kind "MSVC" -ExeOut (Join-Path $root "bench_zen4_msvc.exe") -JsonOut $j2
    } else {
        $selected = $Compiler
        if ($selected -eq "Auto") {
            if (Find-ClangCl) { $selected = "Clang" }
            elseif (Find-ClangXX) { $selected = "Clang" }
            elseif (Get-Command cl.exe -ErrorAction SilentlyContinue) { $selected = "MSVC" }
            elseif (Get-Command g++ -ErrorAction SilentlyContinue) { $selected = "GCC" }
            elseif (Find-VsDevCmd) { $selected = "MSVC" }
            else { throw "No compiler found. Install LLVM (winget install LLVM.LLVM) or MSVC Build Tools." }
        }
        $json = if ($OutputJson) { $OutputJson } else { "native_bench_results.json" }
        Invoke-BuildAndRun -Kind $selected -ExeOut $exe -JsonOut $json
    }
} finally {
    Pop-Location
}
