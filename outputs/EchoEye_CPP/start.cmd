@echo off
"%~dp0echoeye.exe" "%~dp0models\haarcascade_frontalface_default.xml" %*
if errorlevel 1 pause
