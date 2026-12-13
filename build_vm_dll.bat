@echo off
cd /d "%~dp0"
for /f "usebackq tokens=*" %%i in (`"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if defined VSDIR call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat"
cl /nologo /O2 /arch:AVX512 /openmp /LD src\vm_engine.cpp /Fe:src\vm_engine.dll
if errorlevel 1 (
    echo [ERROR] vm_engine.dll build failed.
    exit /b 1
)
del /Q vm_engine.obj src\vm_engine.exp src\vm_engine.lib 2>nul
