@echo off
set "PATH=%~dp0..\EchoEye_CPP;%PATH%"
"%~dp0echoeye_v02.exe" "%~dp0..\EchoEye_CPP\models\haarcascade_frontalface_default.xml" %*
if errorlevel 1 pause
