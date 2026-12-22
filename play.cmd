@echo off
cd /d "%~dp0release"
start "Stack Shift Server" /min stack_server.exe
timeout /t 2 /nobreak >nul
start "" arcade.exe 127.0.0.1
