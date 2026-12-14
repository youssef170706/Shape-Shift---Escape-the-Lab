# Build and run Shape Shift - Escape the Lab (PowerShell, MSYS2 MinGW64 + FreeGLUT)
$gpp = "C:\msys64\mingw64\bin\g++.exe"
$env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH      # so ShapeShift.exe finds libfreeglut.dll

& $gpp -std=c++11 -O2 -Wall -o ShapeShift.exe `
    src\main.cpp src\Game.cpp src\Level.cpp src\Player.cpp src\Collision.cpp `
    src\Input.cpp src\Render.cpp src\Sprites.cpp src\UI.cpp src\Audio.cpp `
    -lfreeglut -lopengl32 -lglu32 -lwinmm

if ($LASTEXITCODE -eq 0) { Write-Host "Build OK - starting game..."; .\ShapeShift.exe }
else { Write-Host "Build FAILED" }
