@echo off
cd /d "%~dp0"
echo Diagnostic USB en cours...
powershell -NoProfile -Command "Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -like 'USB*' -or $_.Class -eq 'Ports' } | Sort-Object Class | Format-Table -AutoSize Class,FriendlyName,Status,InstanceId | Out-String -Width 250 | Out-File -Encoding utf8 diag_usb.txt"
echo Termine : diag_usb.txt
timeout /t 3 >nul
