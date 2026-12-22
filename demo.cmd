@echo off
cd /d "%~dp0release"
start "Stack Shift Demo Server" /min stack_server.exe 127.0.0.1 --demo
timeout /t 2 /nobreak >nul
start "" arcade.exe 127.0.0.1 Ada demo JOIN 0
start "" arcade.exe 127.0.0.1 Max demo JOIN 0
start "" arcade.exe 127.0.0.1 Eve demo JOIN 1
start "" arcade.exe 127.0.0.1 Leo demo JOIN 1
timeout /t 2 /nobreak >nul
start "" arcade.exe 127.0.0.1 Guest demo WATCH 0
