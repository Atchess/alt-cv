@echo off
where cl >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Compiling with Microsoft MSVC ^(cl.exe^)...
    cl /nologo /O1 /W4 /utf-8 "%~dp0alt_cv.c" /Fe:"%~dp0alt_cv.exe" /Fo:"%~dp0alt_cv.obj" /link /SUBSYSTEM:WINDOWS
    if exist "%~dp0alt_cv.obj" del /q "%~dp0alt_cv.obj"
    goto :done
)

where gcc >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Compiling with GCC...
    gcc -Wall -Wextra -Os -s -municode -mwindows "%~dp0alt_cv.c" -o "%~dp0alt_cv.exe" -luser32 -ladvapi32
    goto :done
)

where clang >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Compiling with Clang...
    clang -Wall -Wextra -Os -municode -mwindows "%~dp0alt_cv.c" -o "%~dp0alt_cv.exe" -luser32 -ladvapi32
    goto :done
)

echo Error: No C compiler ^(cl, gcc, or clang^) found in PATH.
exit /b 1

:done
if %ERRORLEVEL% EQU 0 (
    echo Build succeeded: alt_cv.exe
) else (
    echo Build failed.
    exit /b %ERRORLEVEL%
)
