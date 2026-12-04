@echo off
echo Arret de l enregistrement des mesures...
powershell -NoProfile -Command "Get-CimInstance Win32_Process | Where-Object { $_.CommandLine -like '*analyse_reseau.py*capture*' } | ForEach-Object { Stop-Process -Id $_.ProcessId -Force }"
echo Termine.
timeout /t 2 >nul
