@echo off
cd /d "%~dp0build"
start "Stack Shift Server" /min stack_server.exe
timeout /t 1 /nobreak >nul
start "" arcade.exe 127.0.0.1 Pilot
