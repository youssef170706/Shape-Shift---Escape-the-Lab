/*
Input.cpp - GLUT keyboard / mouse callbacks (same On... naming as the labs).
ADDITIONAL techniques: glutKeyboardUpFunc / glutSpecialUpFunc keep a table of HELD keys
so movement is smooth, and mouse pixels are converted to world units.
*/
#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/glut.h>
#include <ctype.h>
#include "Input.h"
#include "Game.h"

static bool gKeys[256];
static bool gSpecial[256];
static int  gWinW = WINDOW_W, gWinH = WINDOW_H, gVX = 0, gVY = 0, gVW = WINDOW_W, gVH = WINDOW_H;

#ifdef _WIN32
static bool PhysicalKeyDown(int vk) {
    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(fg, &pid);
    if (pid != GetCurrentProcessId()) return false;
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

static unsigned char NormalizeArabicKey(unsigned char key) {
    // Map physical key positions when Windows keyboard layout is Arabic (Windows-1256 / CP1256)
    if (PhysicalKeyDown('W')) return 'w';
    if (PhysicalKeyDown('A')) return 'a';
    if (PhysicalKeyDown('S')) return 's';
    if (PhysicalKeyDown('D')) return 'd';
    if (PhysicalKeyDown('E')) return 'e';
    if (PhysicalKeyDown('R')) return 'r';
    if (PhysicalKeyDown('P')) return 'p';
    if (PhysicalKeyDown('M')) return 'm';
    if (PhysicalKeyDown('B')) return 'b';
    return key;
}
#endif

void SetViewportInfo(int winW, int winH, int vx, int vy, int vw, int vh) {
    gWinW = winW; gWinH = winH; gVX = vx; gVY = vy; gVW = vw; gVH = vh;
}

bool InputHeld(char k) { return gKeys[(unsigned char)k]; }
bool InputLeft()  { return gKeys[(unsigned char)'a'] || gSpecial[GLUT_KEY_LEFT]  || PhysicalKeyDown('A'); }
bool InputRight() { return gKeys[(unsigned char)'d'] || gSpecial[GLUT_KEY_RIGHT] || PhysicalKeyDown('D'); }
bool InputUp()    { return gKeys[(unsigned char)'w'] || gSpecial[GLUT_KEY_UP]    || PhysicalKeyDown('W'); }
bool InputDown()  { return gKeys[(unsigned char)'s'] || gSpecial[GLUT_KEY_DOWN]  || PhysicalKeyDown('S'); }

void OnKeyPress(unsigned char key, int x, int y) {
    (void)x; (void)y;
    unsigned char k = (unsigned char)tolower(key);
#ifdef _WIN32
    k = NormalizeArabicKey(k);
#endif
    gKeys[k] = true;
    HandleKeyPress(k);
}

void OnKeyRelease(unsigned char key, int x, int y) {
    (void)x; (void)y;
    unsigned char k = (unsigned char)tolower(key);
    gKeys[k] = false;
#ifdef _WIN32
    if (!PhysicalKeyDown('W')) gKeys[(unsigned char)'w'] = false;
    if (!PhysicalKeyDown('A')) gKeys[(unsigned char)'a'] = false;
    if (!PhysicalKeyDown('S')) gKeys[(unsigned char)'s'] = false;
    if (!PhysicalKeyDown('D')) gKeys[(unsigned char)'d'] = false;
#endif
}

void OnSpecialKeyPress(int key, int x, int y) {
    (void)x; (void)y;
    if (key >= 0 && key < 256) gSpecial[key] = true;
    if (key == GLUT_KEY_UP)    HandleMenuNav(-1);
    if (key == GLUT_KEY_DOWN)  HandleMenuNav(1);
    if (key == GLUT_KEY_LEFT)  HandleMenuHorizontal(-1);
    if (key == GLUT_KEY_RIGHT) HandleMenuHorizontal(1);
}

void OnSpecialKeyRelease(int key, int x, int y) {
    (void)x; (void)y;
    if (key >= 0 && key < 256) gSpecial[key] = false;
}

static void ToWorld(int mx, int my, float& wx, float& wy) {
    float glY = (float)(gWinH - my);
    wx = (mx - gVX) * WORLD_W / (float)gVW;
    wy = (glY - gVY) * WORLD_H / (float)gVH;
}

void OnMouseMove(int x, int y) {
    float wx, wy; ToWorld(x, y, wx, wy);
    HandleMouseMove(wx, wy);
}

void OnMouseDrag(int x, int y) {
    float wx, wy; ToWorld(x, y, wx, wy);
    HandleMouseDrag(wx, wy);
}

void OnMouseButton(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float wx, wy; ToWorld(x, y, wx, wy);
        HandleMouseMove(wx, wy);
        HandleMouseClick(wx, wy);
    }
}

/* Pop-up menu on the right mouse button (Lab 5 technique). */
void OnMenu(int id) { HandlePopupMenu(id); }

void CreateGamePopupMenu() {
    glutCreateMenu(OnMenu);
    glutAddMenuEntry("Pause / Resume", 1);
    glutAddMenuEntry("Restart Room", 2);
    glutAddMenuEntry("Main Menu", 3);
    glutAddMenuEntry("Music On / Off", 5);
    glutAddMenuEntry("Sound Effects On / Off", 6);
    glutAddMenuEntry("Quit", 4);
    glutAttachMenu(GLUT_RIGHT_BUTTON);
}
