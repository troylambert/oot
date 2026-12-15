@echo off
rem Launch the OoT room actor editor inside WSL and open it in a browser.
rem Adjust REPO below if the repository lives somewhere other than ~/oot.
setlocal
set REPO=~/oot
wsl.exe -d Ubuntu -- bash -lc "cd %REPO% && exec python3 tools/actor_editor/server.py --open %*"
endlocal
