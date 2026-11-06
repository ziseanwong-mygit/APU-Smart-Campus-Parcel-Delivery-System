@echo off
rem Builds and runs the Task 5 automated tests. Exit code 0 = all tests passed.
rem Run from any folder. Uses cl.exe if it is already on PATH (Developer Command Prompt),
rem otherwise looks for Visual Studio, otherwise falls back to g++.
setlocal
cd /d "%~dp0"

set "EXE=task5_tests.exe"
if exist "%EXE%" del "%EXE%"

where cl >nul 2>nul
if %errorlevel%==0 goto build_msvc

set "VCVARS="
for %%E in (Community Professional Enterprise BuildTools) do (
  for %%V in (18 2022 2019 17) do (
    if exist "%ProgramFiles%\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat" (
      if not defined VCVARS set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\%%V\%%E\VC\Auxiliary\Build\vcvars64.bat"
    )
  )
)
if defined VCVARS (
  call "%VCVARS%" >nul
  goto build_msvc
)

where g++ >nul 2>nul
if %errorlevel%==0 goto build_gpp

echo No C++ compiler found. Open a "Developer Command Prompt for VS" and run this file again.
exit /b 2

:build_msvc
cl /nologo /EHsc /std:c++17 /W4 Task5Tests.cpp ParcelBST.cpp /Fe:%EXE%
if errorlevel 1 goto build_failed
goto run

:build_gpp
g++ -std=c++17 -Wall -Wextra -o %EXE% Task5Tests.cpp ParcelBST.cpp
if errorlevel 1 goto build_failed
goto run

:build_failed
echo BUILD FAILED
exit /b 3

:run
".\%EXE%"
set "RESULT=%errorlevel%"
del Task5Tests.obj ParcelBST.obj >nul 2>nul
exit /b %RESULT%
