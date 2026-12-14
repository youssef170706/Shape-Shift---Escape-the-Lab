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

const Sprite8 SPR_HEAVY = {{
    "yykkyykk", "ykkyykky", "kkyykkyy", "kyykkyyk",
    "yykkyykk", "ykkyykky", "kkyykkyy", "kyykkyyk" }};

const Sprite8 SPR_PLATE = {{
    "bbBBbbBB", "bBBbbBBb", "BBbbBBbb", "BbbBBbbB",
    "bbBBbbBB", "bBBbbBBb", "BBbbBBbb", "BbbBBbbB" }};

const Sprite8 SPR_MIRROR = {{
    "PPPPPPPP", "PppwpppP", "PpwwpppP", "PwwwwwpP",
    "PwwwwwpP", "PpwwpppP", "PppwpppP", "PPPPPPPP" }};

const Sprite8 SPR_NORMAL = {{
    "GGGGGGGG", "GgggwggG", "GgggwwgG", "GgwwwwwG",
    "GgwwwwwG", "GgggwwgG", "GgggwggG", "GGGGGGGG" }};

const Sprite8 SPR_EXIT1 = {{
    "..cccc..", ".cwwwwc.", "cwwbbwwc", "cwbbbbwc",
    "cwbbbbwc", "cwwbbwwc", ".cwwwwc.", "..cccc.." }};

const Sprite8 SPR_EXIT2 = {{
    "..cccc..", ".cbbbbc.", "cbbwwbbc", "cbwwwwbc",
    "cbwwwwbc", "cbbwwbbc", ".cbbbbc.", "..cccc.." }};

const Sprite8 SPR_DRONE1 = {{
    "..kkkk..", ".krrrrk.", "krwwwwrk", "krwkkwrk",
    "krwwwwrk", ".krrrrk.", ".k.oo.k.", "k..oo..k" }};

const Sprite8 SPR_DRONE2 = {{
    "..kkkk..", ".krrrrk.", "krwwwwrk", "krwkkwrk",
    "krwwwwrk", ".krrrrk.", "k.koo.k.", ".k.oo.k." }};

const Sprite8 SPR_CONSOLE = {{
    "kkkkkkkk", "kBBBBBBk", "kBcBwBck", "kBBgBBBk",
    "kBBBBrBk", "kkkkkkkk", "kdlldllk", "kddddddk" }};

const Sprite8 SPR_TUBE = {{
    "..kkkk..", ".kwgggk.", ".kgggGk.", ".kggGGk.",
    ".kgGGgk.", ".kGGggk.", ".kkkkkk.", "kdddddk." }};

static bool SetPalette(char c, float a) {
    switch (c) {
        case 'k': glColor4f(0.04f, 0.04f, 0.08f, a); return true;
        case 'w': glColor4f(0.96f, 0.96f, 0.96f, a); return true;
        case 'l': glColor4f(0.70f, 0.72f, 0.80f, a); return true;
        case 'd': glColor4f(0.35f, 0.37f, 0.45f, a); return true;
        case 'D': glColor4f(0.22f, 0.23f, 0.30f, a); return true;
        case 'r': glColor4f(0.90f, 0.20f, 0.20f, a); return true;
        case 'R': glColor4f(0.60f, 0.10f, 0.12f, a); return true;
        case 'o': glColor4f(1.00f, 0.60f, 0.15f, a); return true;
        case 'y': glColor4f(1.00f, 0.88f, 0.25f, a); return true;
        case 'g': glColor4f(0.25f, 0.85f, 0.40f, a); return true;
        case 'G': glColor4f(0.10f, 0.50f, 0.25f, a); return true;
        case 'c': glColor4f(0.25f, 0.85f, 0.95f, a); return true;
        case 'b': glColor4f(0.20f, 0.45f, 0.90f, a); return true;
        case 'B': glColor4f(0.10f, 0.20f, 0.50f, a); return true;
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

/* The player is asymmetric on purpose (orange battery on the left, eyes on the
   right) so a reflection is clearly visible. */
static char PlayerPixel(int c, int r) {
    if (r == 0 || r == 9 || c == 0 || c == 19) return 'k';
    if (r >= 3 && r <= 5) {
        if (c >= 11 && c <= 13) return (c == 13) ? 'k' : 'w';
        if (c >= 15 && c <= 17) return (c == 17) ? 'k' : 'w';
    }
    if (r >= 2 && r <= 7 && c >= 2 && c <= 5) return (c == 2 || r == 2) ? 'y' : 'o';
    if (r == 1 && c >= 1 && c <= 4) return 'w';
    if (r >= 7) return 'b';
    return 'c';
}

void DrawPlayerSprite() {
    glBegin(GL_QUADS);
    for (int r = 0; r < 10; r++)
        for (int c = 0; c < 20; c++) {
            SetPalette(PlayerPixel(c, r), 1.0f);
            float px = -10.0f + c, py = 5.0f - r - 1.0f;       // row 0 is the top row
            glVertex2f(px, py);     glVertex2f(px + 1, py);
            glVertex2f(px + 1, py + 1);  glVertex2f(px, py + 1);
        }
    glEnd();
}
