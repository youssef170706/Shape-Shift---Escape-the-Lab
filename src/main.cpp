/*
Shape Shift - Escape the Lab
main.cpp: window creation, callback registration and the frame loop.
Same structure as the lab examples: main() -> InitGraphics() -> OnDisplay().
*/
#include <GL/glut.h>
#include "Config.h"
#include "Game.h"
#include "Input.h"
#include "Render.h"
#include "Audio.h"

#ifdef _MSC_VER
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#endif

void InitGraphics(int argc, char* argv[]);
void SetTransformations();
void OnDisplay();
void OnReshape(int w, int h);
void OnTimer(int value);

static int gWinW = WINDOW_W, gWinH = WINDOW_H;
static int gViewX = 0, gViewY = 0, gViewW = WINDOW_W, gViewH = WINDOW_H;
static int gLastTime = 0;

int main(int argc, char* argv[]) {
    InitGraphics(argc, argv);
    return 0;
}

void InitGraphics(int argc, char* argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);              // double buffer (Lab 2)
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Shape Shift - Escape the Lab");

    glutDisplayFunc(OnDisplay);
    glutReshapeFunc(OnReshape);
    glutKeyboardFunc(OnKeyPress);
    glutKeyboardUpFunc(OnKeyRelease);
    glutSpecialFunc(OnSpecialKeyPress);
    glutSpecialUpFunc(OnSpecialKeyRelease);
    glutMouseFunc(OnMouseButton);
    glutPassiveMotionFunc(OnMouseMove);
    glutMotionFunc(OnMouseDrag);
    glutIgnoreKeyRepeat(1);
    CreateGamePopupMenu();

    glEnable(GL_BLEND);                                        // alpha blending for overlays
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    SetTransformations();
    InitAudio();                                               // synthesize sounds, start the mixer
    InitGame();                                                // needs the GL context (display lists)
    gLastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(FRAME_MS, OnTimer, 0);
    glutMainLoop();
}

/** Logical coordinate system: [0, 320] x [0, 240], like gluOrtho2D in Labs 1 and 2. */
void SetTransformations() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WORLD_W, 0, WORLD_H);
    glMatrixMode(GL_MODELVIEW);
}

/** Keeps the 4:3 shape of the world; extra window space becomes black bars. */
void OnReshape(int w, int h) {
    if (h < 1) h = 1;
    gWinW = w; gWinH = h;
    if (w * 3 > h * 4) { gViewH = h; gViewW = h * 4 / 3; }
    else               { gViewW = w; gViewH = w * 3 / 4; }
    gViewX = (w - gViewW) / 2; gViewY = (h - gViewH) / 2;
    SetViewportInfo(gWinW, gWinH, gViewX, gViewY, gViewW, gViewH);
    glutPostRedisplay();
}

void OnDisplay() {
    glViewport(0, 0, gWinW, gWinH);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(gViewX, gViewY, gViewW, gViewH);
    SetTransformations();
    glLoadIdentity();
    RenderFrame();
    glutSwapBuffers();
}

/** Fixed-rate game loop: same speed on every computer. */
void OnTimer(int value) {
    (void)value;
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - gLastTime) / 1000.0f;
    gLastTime = now;
    if (dt > 0.05f) dt = 0.05f;
    UpdateGame(dt);
    glutPostRedisplay();
    glutTimerFunc(FRAME_MS, OnTimer, 0);
}
