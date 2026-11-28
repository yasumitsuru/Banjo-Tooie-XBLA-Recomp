@echo off
rem ===========================================================================
rem Descobre a toolchain do port (Missao 01 do plano RexLiveless: sem caminhos fixos).
rem Uso: call "%~dp0toolchain_env.cmd"   (define VSROOT, LLVM, CMAKE, NINJA, PYTHON; ERRORLEVEL 0 = ok)
rem
rem Ordem de busca (a primeira que existir vale):
rem   VSROOT  1) BANJO_VSROOT  2) vswhere: Visual Studio 2022 (17.x) com o Clang do VS
rem           (componente Microsoft.VisualStudio.Component.VC.Llvm.Clang). O VS 2026 (18.x) nao serve:
rem           o projeto e verificado com MSVC 14.44 + Clang 19.1.5 do VS 2022.
rem   LLVM    VSROOT\VC\Tools\Llvm\x64\bin (clang/clang++/lld-link do proprio VS)
rem   CMAKE   1) BANJO_CMAKE  2) cmake do PATH  3) CMake que vem com o VS
rem   NINJA   1) BANJO_NINJA  2) ninja do PATH  3) MSYS2 clang64 (o usado ate a Missao 01; um
rem           Ninja mais antigo pode recusar o .ninja_log ja existente em out\native)  4) Ninja do VS
rem   PYTHON  1) BANJO_PYTHON  2) python do PATH (so biblioteca padrao)
rem Blocos entre parenteses nao recebem caminhos com "(x86)": o cmd fecharia o bloco no ")".
rem ===========================================================================
set "VSROOT="
set "LLVM="
set "CMAKE="
set "NINJA="
set "PYTHON="

if defined BANJO_VSROOT set "VSROOT=%BANJO_VSROOT%"
if defined VSROOT goto :vs_ok
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :vs_ok
for /f "usebackq delims=" %%P in (`"%VSWHERE%" -latest -version [17.0^,18.0^) -products * -requires Microsoft.VisualStudio.Component.VC.Llvm.Clang -property installationPath`) do if not defined VSROOT set "VSROOT=%%P"
:vs_ok
rem O VsDevCmd do vcvars64 procura o vswhere no PATH (sem isso imprime "vswhere.exe nao e
rem reconhecido", inofensivo mas ruido nos logs).
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" set "PATH=%PATH%;%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not defined VSROOT goto :no_vs
if not exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" goto :no_vs
set "LLVM=%VSROOT%\VC\Tools\Llvm\x64\bin"
if not exist "%LLVM%\clang++.exe" goto :no_vs

if defined BANJO_CMAKE set "CMAKE=%BANJO_CMAKE%"
if not defined CMAKE for /f "delims=" %%P in ('where cmake 2^>nul') do if not defined CMAKE set "CMAKE=%%P"
if not defined CMAKE if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" set "CMAKE=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if not defined CMAKE goto :no_tool

if defined BANJO_NINJA set "NINJA=%BANJO_NINJA%"
if not defined NINJA for /f "delims=" %%P in ('where ninja 2^>nul') do if not defined NINJA set "NINJA=%%P"
if not defined NINJA if exist "%SystemDrive%\msys64\clang64\bin\ninja.exe" set "NINJA=%SystemDrive%\msys64\clang64\bin\ninja.exe"
if not defined NINJA if exist "%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe" set "NINJA=%VSROOT%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
if not defined NINJA goto :no_tool

if defined BANJO_PYTHON set "PYTHON=%BANJO_PYTHON%"
rem O "python.exe" de WindowsApps e so o atalho da Microsoft Store (abre a loja): pula.
if not defined PYTHON for /f "delims=" %%P in ('where python 2^>nul ^| findstr /v /i /l /c:"\WindowsApps\"') do if not defined PYTHON set "PYTHON=%%P"
if not defined PYTHON goto :no_tool

if not exist "%CMAKE%" goto :no_tool
if not exist "%NINJA%" goto :no_tool
if not exist "%PYTHON%" goto :no_tool
echo [toolchain] VS=%VSROOT%
echo [toolchain] LLVM=%LLVM%
echo [toolchain] CMAKE=%CMAKE%
echo [toolchain] NINJA=%NINJA%
echo [toolchain] PYTHON=%PYTHON%
exit /b 0

:no_vs
echo [ERRO] Visual Studio 2022 (17.x) com o Clang do VS nao encontrado ou incompleto: "%VSROOT%"
echo        Instale o componente "C++ Clang Compiler for Windows" ou defina BANJO_VSROOT.
exit /b 10

:no_tool
echo [ERRO] ferramenta nao encontrada: CMAKE="%CMAKE%" NINJA="%NINJA%" PYTHON="%PYTHON%"
echo        Coloque-a no PATH ou defina BANJO_CMAKE / BANJO_NINJA / BANJO_PYTHON.
exit /b 10
