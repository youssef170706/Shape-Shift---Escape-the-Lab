/*
Input.cpp - GLUT keyboard / mouse callbacks (same On... naming as the labs).
ADDITIONAL techniques: glutKeyboardUpFunc / glutSpecialUpFunc keep a table of HELD keys
so movement is smooth, and mouse pixels are converted to world units.
*/
#include <GL/glut.h>
#include <ctype.h>
#include "Input.h"
#include "Game.h"

static bool gKeys[256];
static bool gSpecial[256];
static int  gWinW = WINDOW_W, gWinH = WINDOW_H, gVX = 0, gVY = 0, gVW = WINDOW_W, gVH = WINDOW_H;

void SetViewportInfo(int winW, int winH, int vx, int vy, int vw, int vh) {
    gWinW = winW; gWinH = winH; gVX = vx; gVY = vy; gVW = vw; gVH = vh;
}

bool InputHeld(char k) { return gKeys[(unsigned char)k]; }
bool InputLeft()  { return gKeys[(unsigned char)'a'] || gSpecial[GLUT_KEY_LEFT]; }
bool InputRight() { return gKeys[(unsigned char)'d'] || gSpecial[GLUT_KEY_RIGHT]; }
bool InputUp()    { return gKeys[(unsigned char)'w'] || gSpecial[GLUT_KEY_UP]; }
bool InputDown()  { return gKeys[(unsigned char)'s'] || gSpecial[GLUT_KEY_DOWN]; }

void OnKeyPress(unsigned char key, int x, int y) {
    (void)x; (void)y;
    unsigned char k = (unsigned char)tolower(key);
    gKeys[k] = true;
    HandleKeyPress(k);
}

void OnKeyRelease(unsigned char key, int x, int y) {
    (void)x; (void)y;
    gKeys[(unsigned char)tolower(key)] = false;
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
