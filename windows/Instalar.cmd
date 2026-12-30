@echo off
rem Doble clic para instalar Kyorinrin en tu cuenta. No hace falta ser administrador.
chcp 65001 >nul
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File "%~dp0instalar.ps1" -Abrir %*
if errorlevel 1 pause
