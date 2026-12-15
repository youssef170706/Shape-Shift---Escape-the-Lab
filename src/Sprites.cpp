#include <GL/glut.h>
#include "Sprites.h"

const Sprite8 SPR_KEY = {{
    "..yyyy..", ".y....y.", ".y....y.", "..yyyy..",
    "...yy...", "...yy.y.", "...yyyy.", "...yy.y." }};

const Sprite8 SPR_DOOR = {{
    "kddddddk", "kdllllDk", "kdlyylDk", "kdlyylDk",
    "kdllllDk", "kdllllDk", "kdllllDk", "kddddddk" }};

const Sprite8 SPR_GATE = {{
    "kpPkkPpk", "kpPkkPpk", "kpPkkPpk", "kpPkkPpk",
    "kpPkkPpk", "kpPkkPpk", "kpPkkPpk", "kpPkkPpk" }};

const Sprite8 SPR_PLATE = {{
    "bbBBbbBB", "bBBbbBBb", "BBbbBBbb", "BbbBBbbB",
    "bbBBbbBB", "bBBbbBBb", "BBbbBBbb", "BbbBBbbB" }};

const Sprite8 SPR_EXIT1 = {{
    "..cccc..", ".cwwwwc.", "cwwbbwwc", "cwbbbbwc",
    "cwbbbbwc", "cwwbbwwc", ".cwwwwc.", "..cccc.." }};

const Sprite8 SPR_EXIT2 = {{
    "..cccc..", ".cbbbbc.", "cbbwwbbc", "cbwwwwbc",
    "cbwwwwbc", "cbbwwbbc", ".cbbbbc.", "..cccc.." }};

const Sprite8 SPR_CONSOLE = {{
    "kkkkkkkk", "kBBBBBBk", "kBcBwBck", "kBBgBBBk",
    "kBBBBrBk", "kkkkkkkk", "kdlldllk", "kddddddk" }};

const Sprite8 SPR_TUBE = {{
    "..kkkk..", ".kwgggk.", ".kgggGk.", ".kggGGk.",
    ".kgGGgk.", ".kGGggk.", ".kkkkkk.", "kdddddk." }};

const Sprite8 SPR_HEART_FULL = {{
    ".rr..rr.", "rwwrrRrr", "rwrRRrRr", "rrrrrrrr",
    ".rrRRrr.", "..rRRr..", "...rr...", "........" }};

const Sprite8 SPR_HEART_EMPTY = {{
    ".dd..dd.", "d..dd..d", "d......d", "d......d",
    ".d....d.", "..d..d..", "...dd...", "........" }};

// Patrol Robot enemy (security red/steel robot with glowing visor)
const Sprite8 SPR_ROBOT1 = {{
    "..kkkk..", ".kddddk.", "kdrrrrdk", "krwrrwrk",
    "kddddddk", "kdRkkRdk", ".kdDDdk.", "kD.kk.Dk" }};

const Sprite8 SPR_ROBOT2 = {{
    "..kkkk..", ".kddddk.", "kdrrrrdk", "krwrrwrk",
    "kddddddk", "kdRkkRdk", ".kDDddk.", ".kDkkDk." }};

static bool SetPalette(char c, float a) {
    switch (c) {
        case 'k': glColor4f(0.04f, 0.05f, 0.10f, a); return true;
        case 'w': glColor4f(0.96f, 0.96f, 0.96f, a); return true;
        case 'l': glColor4f(0.70f, 0.72f, 0.80f, a); return true;
        case 'd': glColor4f(0.35f, 0.37f, 0.45f, a); return true;
        case 'D': glColor4f(0.22f, 0.23f, 0.30f, a); return true;
        case 'r': glColor4f(0.92f, 0.22f, 0.22f, a); return true;
        case 'R': glColor4f(0.60f, 0.10f, 0.12f, a); return true;
        case 'o': glColor4f(1.00f, 0.60f, 0.15f, a); return true;
        case 'y': glColor4f(1.00f, 0.88f, 0.25f, a); return true;
        case 'g': glColor4f(0.25f, 0.85f, 0.40f, a); return true;
        case 'G': glColor4f(0.10f, 0.50f, 0.25f, a); return true;
        case 'c': glColor4f(0.25f, 0.88f, 0.96f, a); return true;
        case 't': glColor4f(0.14f, 0.65f, 0.68f, a); return true;
        case 'T': glColor4f(0.09f, 0.42f, 0.48f, a); return true;
        case 'b': glColor4f(0.20f, 0.45f, 0.90f, a); return true;
        case 'B': glColor4f(0.08f, 0.16f, 0.38f, a); return true;
        case 'p': glColor4f(0.85f, 0.30f, 0.90f, a); return true;
        case 'P': glColor4f(0.50f, 0.15f, 0.60f, a); return true;
    }
    return false;      // '.' = transparent
}

void DrawSprite8(const Sprite8& s, float x, float y, float alpha, char swapFrom, char swapTo) {
    glBegin(GL_QUADS);
    for (int r = 0; r < 8; r++)
        for (int c = 0; c < 8; c++) {
            char ch = s.rows[r][c];
            if (swapFrom && ch == swapFrom) ch = swapTo;
            if (!SetPalette(ch, alpha)) continue;
            float px = x + c, py = y + (7 - r);
            glVertex2f(px, py);     glVertex2f(px + 1, py);
            glVertex2f(px + 1, py + 1);  glVertex2f(px, py + 1);
        }
    glEnd();
}

/*
Small Lab Robot ("Bolt" - Alternative A):
12 x 14 pixel art grid:
- Glowing yellow/orange antenna on top
- Teal head/body with dark screen face and cyan eyes
- Yellow chest trim + red/yellow status lights
- Grey animated treads at the bottom
*/
static const char* ROBOT_DOWN[14] = {
    ".....yy.....",
    ".....kk.....",
    "..kkkkkkkk..",
    ".kttttttttk.",
    ".ktBBBBBBtk.",
    ".ktBcBBcBtk.",
    ".ktBBBBBBtk.",
    ".kkyyyyyykk.",
    ".kttrtttytk.",
    ".kttttttttk.",
    "..kkkkkkkk..",
    ".kddDddDddk.",
    ".kDddDddDdk.",
    "..kkkkkkkk.."
};

static const char* ROBOT_UP[14] = {
    ".....yy.....",
    ".....kk.....",
    "..kkkkkkkk..",
    ".kttttttttk.",
    ".ktTTTTTTtk.",
    ".ktTTTTTTtk.",
    ".ktTTTTTTtk.",
    ".kkyyyyyykk.",
    ".ktTTTTTTtk.",
    ".kttttttttk.",
    "..kkkkkkkk..",
    ".kddDddDddk.",
    ".kDddDddDdk.",
    "..kkkkkkkk.."
};

static const char* ROBOT_SIDE[14] = {
    ".....yy.....",
    ".....kk.....",
    "..kkkkkkkk..",
    ".kttttttttk.",
    ".kttBBBBBBk.",
    ".kttBcBBcBk.",
    ".kttBBBBBBk.",
    ".kkyyyyyykk.",
    ".ktttttrytk.",
    ".kttttttttk.",
    "..kkkkkkkk..",
    ".kddDddDddk.",
    ".kDddDddDdk.",
    "..kkkkkkkk.."
};

void DrawSmallLabRobot(int facing, bool moving, float animTime) {
    const char** rows = ROBOT_DOWN;
    bool flipX = false;
    if (facing == 1) rows = ROBOT_UP;
    else if (facing == 2) { rows = ROBOT_SIDE; flipX = true; }
    else if (facing == 3) { rows = ROBOT_SIDE; flipX = false; }

    bool blinkAnt = ((int)(animTime * 3.0f) % 4) == 0;
    bool treadSwap = moving && (((int)(animTime * 10.0f) % 2) == 1);

    glBegin(GL_QUADS);
    for (int r = 0; r < 14; r++) {
        for (int c = 0; c < 12; c++) {
            int sc = flipX ? (11 - c) : c;
            char ch = rows[r][sc];
            if (r == 0 && blinkAnt && ch == 'y') ch = 'o';
            if ((r == 11 || r == 12) && treadSwap) {
                if (ch == 'd') ch = 'D';
                else if (ch == 'D') ch = 'd';
            }
            if (!SetPalette(ch, 1.0f)) continue;
            float px = -6.0f + c;
            float py = 6.0f - r;
            glVertex2f(px, py);
            glVertex2f(px + 1.0f, py);
            glVertex2f(px + 1.0f, py + 1.0f);
            glVertex2f(px, py + 1.0f);
        }
    }
    glEnd();
}
