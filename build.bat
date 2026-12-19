@echo off
REM Build script for P19 CPU Scheduling Simulator (Windows / MinGW g++)
echo Compiling P19 CPU Scheduling Simulator...
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o scheduler.exe
if %ERRORLEVEL% NEQ 0 (
    echo Build FAILED!
    exit /b %ERRORLEVEL%
)
echo Build succeeded: scheduler.exe
echo Run with: scheduler.exe
