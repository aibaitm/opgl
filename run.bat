@echo off
cd /d "%~dp0"
set PATH=%~dp0;%PATH%
.\output\bin\opengl_app.exe
pause
