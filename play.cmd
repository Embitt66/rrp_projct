@echo off
cd /d "%~dp0build"
start "Stack Shift Server" /min server.exe
timeout /t 1 /nobreak >nul
start "" client.exe 127.0.0.1 Pilot
