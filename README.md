# Sky Runner — CG Group Project
### 2D Platformer in C++ / OpenGL (GLUT)

---

## Project structure

```
SkyRunner/
├── main.cpp               ← Entry point (ties everything together)
├── Makefile
└── include/
    ├── renderer.h         ← MEMBER 1 : Rendering Engine
    ├── filler.h           ← MEMBER 2 : Filling & Visual Styling
    ├── transform.h        ← MEMBER 3 : Transformations & Physics
    ├── camera.h           ← MEMBER 4 : Camera, Clipping & Viewport
    └── gameloop.h         ← MEMBER 5 : Animation & Game Loop
```

---

## Controls

| Key | Action |
|-----|--------|
| ← → Arrow keys | Move left / right |
| ↑ Arrow / Space | Jump |
| R | Restart (after Win / Game Over) |
| ESC | Quit |

---

## How to Run

### Linux (Ubuntu / Debian)

**Step 1 — Install dependencies**
```bash
sudo apt update
sudo apt install g++ freeglut3-dev libgl1-mesa-dev libglu1-mesa-dev
```

**Step 2 — Build**
```bash
cd SkyRunner
make
```

**Step 3 — Run**
```bash
./SkyRunner
```

Or build and run in one step:
```bash
make run
```

---

### macOS

**Step 1 — Install Xcode Command Line Tools**
```bash
xcode-select --install
```

**Step 2 — Install GLUT via Homebrew** (if not already installed)
```bash
brew install freeglut
```

**Step 3 — Build and run**
```bash
cd SkyRunner
make
./SkyRunner
```

---

### Windows (MinGW / MSYS2)

**Step 1 — Install MSYS2** from https://www.msys2.org/

**Step 2 — Open MSYS2 MinGW64 terminal and install packages**
```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-freeglut
```

**Step 3 — Build**
```bash
cd SkyRunner
make
```

**Step 4 — Run**
```bash
./SkyRunner.exe
```

---

### Windows (Code::Blocks IDE — alternative)

1. Open Code::Blocks → New → Empty Project
2. Add all files: `main.cpp` and all `include/*.h`
3. Go to **Project → Build Options → Linker Settings**
4. Add libraries:  `-lopengl32  -lglu32  -lfreeglut`
5. Go to **Search Directories → Compiler**, add the path to your FreeGLUT `include/` folder
6. Press **F9** to Build and Run

---

## CG Requirements Coverage

| Requirement | File | Where |
|---|---|---|
| Bresenham's Line Algorithm | `renderer.h` | `Renderer::bresenhamLine()` |
| Midpoint Circle + 8-way symmetry | `renderer.h` | `Renderer::midpointCircle()` |
| myPutPixel wrapper | `renderer.h` | `Renderer::myPutPixel()` |
| Double buffering | `main.cpp` | `GLUT_DOUBLE` + `glutSwapBuffers()` |
| Scan-line polygon fill | `filler.h` | `Filler::scanlineFill()` |
| Flood fill (8-connected) | `filler.h` | `Filler::floodFill8()` |
| Boundary fill (8-connected) | `filler.h` | `Filler::boundaryFill8()` |
| Homogeneous coordinates (3×3) | `transform.h` | `struct Mat3` |
| Translation matrix | `transform.h` | `Transform::translation()` |
| Rotation matrix | `transform.h` | `Transform::rotation()` |
| Scaling matrix | `transform.h` | `Transform::scaling()` |
| Reflection matrix | `transform.h` | `Transform::reflectX/Y()` |
| Shearing matrix | `transform.h` | `Transform::shear()` |
| Composite transformation | `transform.h` | `Transform::composite()` |
| Squash & Stretch | `transform.h` | `PlayerState::land()` + `triggerStretch()` |
| Window-to-Viewport mapping | `camera.h` | `Camera::worldToScreen()` |
| Cohen-Sutherland clipping | `camera.h` | `Camera::cohenSutherland()` |
| Liang-Barsky clipping | `camera.h` | `Camera::liangBarsky()` |
| Sutherland-Hodgman poly clip | `camera.h` | `Camera::sutherlandHodgman()` |
| 60 FPS real-time loop | `main.cpp` | `glutTimerFunc(16, ...)` |
| Delta-time physics | `gameloop.h` | `PlayerState::update(dt)` |
| Anticipation & Follow-through | `gameloop.h` | `Enemy::update()` state machine |
| Periodic motion / walk cycle | `gameloop.h` | `walkCycle` + `sinf()` leg swing |
| Parallax scroll background | `camera.h` | `Camera::drawParallaxBackground()` |
