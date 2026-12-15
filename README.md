# Shape Shift – Escape the Lab


You play **Bolt**, a small lab robot trapped in a laboratory. Collect keys, open doors, step on plates, dodge laser beams and patrol robots, and solve a **puzzle at the final gate** of each room to reach the exit portal. Escape all **4 rooms** to win.

## Build and run (PowerShell, MSYS2 MinGW64)

You need MSYS2 with the MinGW64 toolchain and FreeGLUT (`pacman -S mingw-w64-x86_64-freeglut`).

From the project folder (the one containing `src\`):

```powershell
& "C:\msys64\mingw64\bin\g++.exe" -std=c++11 -O2 -Wall -o ShapeShift.exe src\main.cpp src\Game.cpp src\Level.cpp src\Player.cpp src\Collision.cpp src\Input.cpp src\Render.cpp src\Sprites.cpp src\UI.cpp src\Audio.cpp -lfreeglut -lopengl32 -lglu32 -lwinmm
.\ShapeShift.exe
```

Or run `.\build.ps1` (builds and starts the game), or press **Ctrl+Shift+B** in VS Code (`.vscode/tasks.json`).

If Windows says `libfreeglut.dll` is missing, run `$env:PATH = "C:\msys64\mingw64\bin;" + $env:PATH` first (`build.ps1` does it for you).

No image or sound files are needed: the pixel art is defined in code (`Sprites.cpp`) and all sound effects and music are synthesized at start-up (`Audio.cpp`). The only extra linker flag for sound is `-lwinmm` (part of Windows).

## How to play

Move around the room, collect the **key**, touch the **locked door** with the key to open it, and step on the **plate** to open its **gate**. Patrol robots and blinking lasers drain your health. When you reach the **final gate**, press **E** to open its puzzle. Solve it to unlock the gate, then walk into the **portal** to go to the next room.

### Controls

| Key | Action |
|---|---|
| W A S D / Arrow keys | Move the robot |
| E / Enter | Solve the final gate (when standing next to it) |
| 1 – 4 | Pick a puzzle answer (1 – 3 in the logic puzzle) |
| R | Restart the room |
| Esc / P | Pause (Esc also closes a puzzle) |
| Right mouse button | Pop-up menu: Pause / Resume, Restart Room, Main Menu, Music On / Off, Sound Effects On / Off, Quit |
| M | Music on / off |
| B | Sound effects on / off |
| N | Skip the current room (testing helper, not shown in the in-game help) |

Menus: **W / S** or the **Up / Down arrows** select, **Enter / Space** or a **mouse click** confirm. In Settings, **Left / Right** (or click and drag) change the sliders. In a puzzle you can also use the arrows / WASD and Enter, or click an answer.

### Objects

| Object | What it does |
|---|---|
| Key | Opens one locked door |
| Locked door | Opens when you touch it while carrying a key |
| Plate | Stand on it to open its gate |
| Final gate | Press **E** next to it to open a puzzle; solving it unlocks the gate |
| Portal | The room exit: go in to reach the next room |
| Blinking laser | Fixed laser that switches on and off; damages you while it is on |
| Patrol robot | Walks a route, spots you within range, flashes an alert, then fires a laser at you (walls block it, so use cover) |

### Health, hearts and lives

* You have **3 hearts**. Each heart is **100% HP**.
* Blinking lasers and patrol-robot lasers drain HP over time.
* Below **20% HP** the screen gets a **red warning border** and a warning beep repeats.
* At 0% HP you **lose a heart**: your HP is restored, you respawn at the start of the room with a short moment of invulnerability, and the patrol robots reset.
* Losing all 3 hearts is **Game Over**. **Try Again** restarts the current room with 3 hearts.

## The rooms

| # | Room | Final gate puzzle | What is in it |
|---|---|---|---|
| 1 | Boot Room | Math | Take the key, open the door in the corridor, time the blinking laser, avoid the patrol robot |
| 2 | Vent Corridor | Number sequence | Step on the floor plate to open the gate, dodge the patrol robot, get the key and open the door |
| 3 | Pipe Hall | Logic (order of switches) | Use the walls as cover from the patrol robot's laser, grab the key, open the door |
| 4 | Slant Lab | Pattern recognition | Final sector: plate, gate, key, door and patrol robot, then the pattern puzzle |

Each room starts with an intro card (it closes after a few seconds, or press **Enter / Space** or click).

### Final gate puzzles

You get **10 seconds** per puzzle. If time runs out you are sent back to the room and can press **E** again for a new question. A wrong answer just flashes red and you can try again while time remains.

| Puzzle | How it works |
|---|---|
| Math | Pick the right answer to an equation |
| Sequence | Pick the next number in the sequence |
| Logic | Read 3 clues and press the 3 breakers in the correct order (a wrong press resets the order) |
| Pattern | Pick the grid that completes the pattern |

## Score and timer

| Event | Points |
|---|---|
| Key collected | +100 |
| Door unlocked | +150 |
| Gate opened (plate) | +100 |
| Final gate puzzle solved | +100 |
| Room cleared | +500, plus a time bonus of 5 points for every second under 90 s in that room |
| Every heart left when you finish the last room | +200 |
| Heart lost | −100 |
| Restarting a room, or Game Over | The points earned in that room are lost (restarting cannot be used to farm points) |

The HUD shows the room number and name, a hint, your score, keys, total time, your hearts and the **HP bar** with its percentage. The **best score** is saved in `highscore.txt` (in the folder you run the game from) and shown on the menu and end screens.

## Screens

Main menu (Play, Settings, How to Play, Quit), Settings (master volume and music volume sliders), How to Play, room intro card, game HUD, final gate puzzle, Pause (Resume, Settings, Restart Room, Main Menu), Game Over (Try Again, Main Menu) and the victory screen (Play Again, Main Menu).

## Sound

All sounds are generated by the program (8-bit style, 22,050 Hz, mono) and mixed in real time through the Windows `waveOut` API, so the music and effects play together.

Effects: menu move / select, key pickup, door unlock, gate open, plate pressed, wall bump, blocked, damage, heart lost, enemy detects you, enemy laser, low-health warning, puzzle correct / wrong, room cleared, victory fanfare and game-over jingle. There is one looping in-game music track; the menus are silent.

`M` toggles music and `B` toggles effects (also in the right-click menu). Master and music volume are in **Settings**.

## Project structure

```
src/
  main.cpp        window, callbacks, 60 FPS timer loop, viewport letterboxing
  Config.h        constants: world size, speeds, health, laser damage, puzzle time
  Types.h         shared structs and enums (Player, Room, Gate, PatrolRobot, ...)
  Game.h/.cpp     state machine, scoring, hearts, patrol robot AI, puzzles, menu logic (no OpenGL)
  Level.h/.cpp    the 4 rooms, built with Fill() / AddKey() / AddGate() / AddPatrolRobot() ...
  Player.h/.cpp   player reset and player collision polygon
  Collision.h/.cpp  SAT polygon-vs-rectangle collision, line of sight and laser ray casting
  Render.h/.cpp   tiles, room objects, lasers, robots, player drawing, low-health border
  Sprites.h/.cpp  pixel-art sprites stored as character grids
  UI.h/.cpp       pixel font, HUD and all screens (menu, settings, help, intro, puzzle, pause, end)
  Input.h/.cpp    keyboard, mouse and the right-click pop-up menu
  Audio.h/.cpp    synthesized sound effects and music, winmm mixer
tests/
  headless_test.cpp   automatic playthrough test (no window)
  audio_dump.cpp      writes every sound as .wav so you can listen to them
build.ps1             build and run script
.vscode/tasks.json    VS Code build task
highscore.txt         best score (created and updated by the game)
```

Modules talk to each other only through `Types.h` and the functions declared in each header.

### Who owns what (four-person split)

| Person | Area | Files |
|---|---|---|
| 1 | Game rules and puzzles | `Game.h`, `Game.cpp`, `highscore.txt` |
| 2 | World, player and physics | `Types.h`, `Level.*`, `Player.*`, `Collision.*`, `tests/headless_test.cpp` |
| 3 | Graphics and screens | `Render.*`, `Sprites.*`, `UI.*` |
| 4 | Window, input, audio and build | `main.cpp`, `Config.h`, `Input.*`, `Audio.*`, `tests/audio_dump.cpp`, `build.ps1`, `.vscode/tasks.json`, `README.md`, `.gitignore` |

## Lab techniques used

`glutInit`, `glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA)`, `glutCreateWindow`, `glutDisplayFunc`, `glutMainLoop`, `gluOrtho2D` logical coordinates (320 × 240 world), `glBegin/glEnd` (`GL_QUADS`, lines), `glColor`, `glLineWidth`, `glPushMatrix/glPopMatrix`, `glTranslatef`, `glScalef`, `glutKeyboardFunc`, `glutSpecialFunc`, `glutMouseFunc`, `glutMotionFunc`, `glutPassiveMotionFunc`, and pop-up menus (`glutCreateMenu`, `glutAttachMenu`).

## Additional techniques (not in the labs) and why

* **`glutTimerFunc` game loop + delta time**: the game runs at the same speed on every PC.
* **`glutKeyboardUpFunc` / `glutSpecialUpFunc` / `glutIgnoreKeyRepeat`**: a table of held keys gives smooth movement and combined keys.
* **Separating Axis Theorem collision** (`Collision.cpp`): exact polygon-vs-rectangle collision, with sliding movement (X and Y are tested separately). Pure math, no library.
* **Line of sight and laser ray casting** (`Collision.cpp`): patrol robots only see you when no wall is between you, and their laser stops at walls.
* **Display list** (`glGenLists`, `glNewList`, `glCallList`): the static wall and floor tiles are compiled once per room.
* **Alpha blending** (`glEnable(GL_BLEND)`): pause, game-over and low-health overlays.
* **Viewport letterboxing** (`glutReshapeFunc`): the window can be resized while keeping the 4:3 pixel-art look, and mouse pixels are converted to world units.
* **Own 3 × 5 pixel font** drawn with quads (instead of GLUT bitmap fonts) to match the style.
* **Synthesized audio** (`Audio.cpp`): waveforms are added together into 16-bit samples and mixed in a background thread.
* Textures and the stencil buffer were **not** used: sprites are drawn procedurally from character grids.

## Developer tests (optional)

Automatic playthrough with no window. A bot plays the rooms through the real collision, puzzle, patrol-robot, health, hearts and scoring code:

```powershell
& "C:\msys64\mingw64\bin\g++.exe" -std=c++11 -O1 -o logic_test.exe tests\headless_test.cpp src\Game.cpp src\Level.cpp src\Player.cpp src\Collision.cpp src\Audio.cpp -lwinmm
.\logic_test.exe
```

To listen to the sounds as files:

```powershell
New-Item -ItemType Directory -Force wav | Out-Null
& "C:\msys64\mingw64\bin\g++.exe" -std=c++11 -o audio_dump.exe tests\audio_dump.cpp src\Audio.cpp -lwinmm
.\audio_dump.exe wav
```

## Notes

* The project targets **Windows** (MinGW-w64 + FreeGLUT). Sound uses the Windows `winmm` API; if no sound card is found the game simply stays silent.
* The bot test walks through the rooms with invulnerability on, so laser and robot timing is verified only by playing.