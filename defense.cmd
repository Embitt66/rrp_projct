@echo off
cd /d "%~dp0"
pwsh.exe -NoProfile -File make-docs.ps1
start "" "https://github.com/Embitt66/rrp_projct"
start "" "https://github.com/Embitt66/rrp_projct/commits/master/"
for %%p in (README COMMITS PROTOCOL DEFENSE) do start "" "%~dp0release\docs\%%p.html"
