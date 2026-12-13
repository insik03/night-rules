@echo off
setlocal
cd /d "%~dp0"
set "reviewIndex=7"
if not "%~1"=="" set "reviewIndex=%~1"
start "" "Builds\Windows\NightRulesPrototype.exe" -NRRepairedReview -NRRepairIndex=%reviewIndex% -NRRepairOpen -windowed -ResX=1600 -ResY=900
