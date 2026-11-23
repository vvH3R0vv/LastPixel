@echo off
rem Builds LastPixel.exe (one file, no extra dependencies) and zips it for sharing.
rem Needs: Visual Studio 2022 (C++ workload) and CMake. Nasa.ttf and try.ogg must sit next to this file.
cmake -S . -B build -A x64 || goto :fail
cmake --build build --config Release || goto :fail
if not exist dist mkdir dist
copy /Y build\Release\LastPixel.exe dist\LastPixel.exe >nul
for %%A in (dist\LastPixel.exe) do echo LastPixel.exe is %%~zA bytes (it should be about as large as the exe + Nasa.ttf + try.ogg together)
powershell -NoProfile -Command "Compress-Archive -Force -Path dist\LastPixel.exe -DestinationPath dist\LastPixel-win64.zip"
echo.
echo Done:  dist\LastPixel.exe   and   dist\LastPixel-win64.zip   (share the zip)
echo Optional check - the list should only contain Windows system DLLs:
echo     dumpbin /dependents dist\LastPixel.exe
exit /b 0
:fail
echo Build failed.
exit /b 1
