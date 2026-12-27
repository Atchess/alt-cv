@echo off
gcc -Wall -Wextra -Os -s -municode -mwindows "%~dp0alt_cv.c" -o "%~dp0alt_cv.exe" -luser32 -lkernel32
if %ERRORLEVEL% EQU 0 (
    echo Build succeeded: alt_cv.exe
) else (
    echo Build failed.
    exit /b %ERRORLEVEL%
)
