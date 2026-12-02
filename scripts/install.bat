@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if %errorlevel%==0 (
    py -3 "%~dp0install.py" %*
    goto :done
)
where python >nul 2>nul
if %errorlevel%==0 (
    python "%~dp0install.py" %*
    goto :done
)
echo Python 3 is required to run the auto-installer.
echo Download it from https://www.python.org/downloads/
:done
echo.
pause
