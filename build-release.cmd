@echo off
setlocal
if /I not "%VSCMD_ARG_TGT_ARCH%"=="x64" exit /b 1
set "ROTATION_SOURCE=%~dp0"
set "ROTATION_SDK=%~1\include"
set "ROTATION_OUTPUT=%~2"
if not exist "%ROTATION_SDK%\D2RLPlugin\api.h" exit /b 2
if "%~2"=="" exit /b 3
if not exist "%ROTATION_OUTPUT%" mkdir "%ROTATION_OUTPUT%"
cl.exe /nologo /std:c++20 /W4 /WX /permissive- /EHsc /utf-8 /O2 /MT /DNDEBUG /DWIN32_LEAN_AND_MEAN /DNOMINMAX /I"%ROTATION_SDK%" /c "%ROTATION_SOURCE%src\plugin.cpp" /Fo"%ROTATION_OUTPUT%\plugin.obj"
if errorlevel 1 exit /b %errorlevel%
rc.exe /nologo /I"%ROTATION_SDK%" /I"%ROTATION_SOURCE%src" /fo"%ROTATION_OUTPUT%\plugin.res" "%ROTATION_SOURCE%src\plugin.rc"
if errorlevel 1 exit /b %errorlevel%
link.exe /nologo /DLL /INCREMENTAL:NO /Brepro /MACHINE:X64 /OUT:"%ROTATION_OUTPUT%\d2rl-character-rotation.dll" "%ROTATION_OUTPUT%\plugin.obj" "%ROTATION_OUTPUT%\plugin.res" user32.lib
exit /b %errorlevel%
