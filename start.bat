@echo off
setlocal
pushd "%~dp0"
if exist "dist\Arc-Lite-v0.0.7.html" (
  start "" "dist\Arc-Lite-v0.0.7.html"
) else (
  node tools\serve.mjs --open
  if errorlevel 1 pause
)
popd
endlocal
