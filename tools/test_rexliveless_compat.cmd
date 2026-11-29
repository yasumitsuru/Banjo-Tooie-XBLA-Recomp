@echo off
rem Missao 02 (plano RexLiveless): compila e roda os testes da camada de compatibilidade propria
rem (banjotooie_rexliveless_tests). Nao roda o jogo, nao toca saves reais nem a pasta de dados.
rem Uso: tools\test_rexliveless_compat.cmd [pasta de saida]
rem   saida padrao: out\tests\rexliveless (resultado.json + work\ com as copias isoladas)
rem   corpus de saves (so leitura, opcional): _audit\out\m04\B\corpus-reais
rem Requer out\native ja configurado por tools\build_native.cmd (npm run build).
rem Codigos: 0 todos passaram; 1 algum caso falhou; 10 ferramentas; 11 build nao configurado;
rem 12 falha ao compilar os testes.
setlocal EnableExtensions
set "APP=%~dp0.."
for %%I in ("%APP%") do set "APP=%%~fI"
set "BUILD=%APP%\out\native"
set "OUT=%~1"
if "%OUT%"=="" set "OUT=%APP%\out\tests\rexliveless"

call "%APP%\tools\toolchain_env.cmd"
if errorlevel 1 exit /b 10
if not exist "%BUILD%\build.ninja" (
  echo [ERRO] out\native nao configurado. Rode tools\build_native.cmd primeiro.
  exit /b 11
)
call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 10
for %%I in ("%CMAKE%") do set "PATH=%LLVM%;%%~dpI;%PATH%"

"%CMAKE%" --build "%BUILD%" --target banjotooie_rexliveless_tests --parallel 4
if errorlevel 1 exit /b 12

if not exist "%OUT%" mkdir "%OUT%"
set "CORPUS="
if exist "%APP%\_audit\out\m04\B\corpus-reais" set "CORPUS=%APP%\_audit\out\m04\B\corpus-reais"
"%BUILD%\banjotooie_rexliveless_tests.exe" "%OUT%\resultado.json" "%OUT%\work" "%CORPUS%"
exit /b %ERRORLEVEL%
