@echo off
setlocal
chcp 65001 >nul
title Agentes locales - Emulador NES (modelo Potente)
rem Enciende el modelo Potente si hace falta y atiende a los 2 agentes que programan el emulador.
curl.exe -s -o nul -m 3 http://127.0.0.1:8182/health
if errorlevel 1 (
  echo Encendiendo el modelo Potente...
  call strata launch --preset Potente --yes --no-tui >nul
)
node "%~dp0agentes.mjs"
echo.
echo Los agentes se detuvieron.
pause
