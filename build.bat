@echo off
where cl >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Compiling with Microsoft MSVC ^(rc.exe + cl.exe^)...
    rc /nologo /fo "%~dp0alt_cv.res" "%~dp0alt_cv.rc"
    if %ERRORLEVEL% NEQ 0 goto :done
    cl /nologo /O1 /MT /W4 /utf-8 "%~dp0alt_cv.c" "%~dp0alt_cv.res" /Fe:"%~dp0alt_cv.exe" /Fo:"%~dp0alt_cv.obj" /link /SUBSYSTEM:WINDOWS /MANIFEST:NO
    if exist "%~dp0alt_cv.obj" del /q "%~dp0alt_cv.obj"
    if exist "%~dp0alt_cv.res" del /q "%~dp0alt_cv.res"
    goto :done
)

where gcc >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Compiling with MinGW ^(windres + gcc^)...
    windres "%~dp0alt_cv.rc" -O coff -o "%~dp0alt_cv.res.o"
    if %ERRORLEVEL% NEQ 0 goto :done
    gcc -Wall -Wextra -Os -s -municode -mwindows "%~dp0alt_cv.c" "%~dp0alt_cv.res.o" -o "%~dp0alt_cv.exe" -luser32 -lgdi32 -ladvapi32 -lshell32 -lole32 -luuid
    if exist "%~dp0alt_cv.res.o" del /q "%~dp0alt_cv.res.o"
    goto :done
)

echo Error: No C compiler ^(cl or gcc^) found in PATH.
exit /b 1

:done
if %ERRORLEVEL% EQU 0 (
    echo Build succeeded: alt_cv.exe
) else (
    echo Build failed.
    exit /b %ERRORLEVEL%
)
