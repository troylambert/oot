@echo off
rem Launch the OoT room actor editor inside WSL and open it in a browser.
rem Default URL is http://localhost:8777/ ; pass extra args through, e.g.
rem   run.cmd --port 8778
rem Adjust REPO below if the repository lives somewhere other than ~/oot.
setlocal
set "REPO=~/oot"

rem cmd.exe cannot use a \\wsl.localhost path as its working directory, so run
rem the launcher from a real Windows folder.
pushd "%TEMP%" >nul 2>&1

wsl.exe -d Ubuntu -- bash -lc "cd %REPO% && exec python3 -u tools/actor_editor/server.py --open %*"
set "CODE=%ERRORLEVEL%"

popd >nul 2>&1
if not "%CODE%"=="0" (
  echo.
  echo The editor exited with code %CODE%.  The message above says why.
  echo Default address: http://localhost:8777/
  pause
)
endlocal
