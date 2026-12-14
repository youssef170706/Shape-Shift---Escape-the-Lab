/*
UI.cpp - pixel font, HUD, menu, help, intro, pause, game-over and victory screens.
Text is drawn with our own 3 x 5 pixel font (GL_QUADS) so it matches the pixel-art style
and needs no GLUT bitmap fonts.
*/
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "UI.h"
#include "Game.h"
#include "Render.h"
#include "Sprites.h"
#include "Audio.h"

struct Glyph { char ch; const char* rows[5]; };
static const Glyph GLYPHS[] = {
 {'A',{".#.","#.#","###","#.#","#.#"}}, {'B',{"##.","#.#","##.","#.#","##."}},
 {'C',{".##","#..","#..","#..",".##"}}, {'D',{"##.","#.#","#.#","#.#","##."}},
 {'E',{"###","#..","##.","#..","###"}}, {'F',{"###","#..","##.","#..","#.."}},
 {'G',{".##","#..","#.#","#.#",".##"}}, {'H',{"#.#","#.#","###","#.#","#.#"}},
 {'I',{"###",".#.",".#.",".#.","###"}}, {'J',{"..#","..#","..#","#.#",".#."}},
 {'K',{"#.#","#.#","##.","#.#","#.#"}}, {'L',{"#..","#..","#..","#..","###"}},
 {'M',{"#.#","###","###","#.#","#.#"}}, {'N',{"##.","#.#","#.#","#.#","#.#"}},
 {'O',{".#.","#.#","#.#","#.#",".#."}}, {'P',{"##.","#.#","##.","#..","#.."}},
 {'Q',{".#.","#.#","#.#","###",".##"}}, {'R',{"##.","#.#","##.","#.#","#.#"}},
 {'S',{".##","#..",".#.","..#","##."}}, {'T',{"###",".#.",".#.",".#.",".#."}},
 {'U',{"#.#","#.#","#.#","#.#","###"}}, {'V',{"#.#","#.#","#.#","#.#",".#."}},
 {'W',{"#.#","#.#","###","###","#.#"}}, {'X',{"#.#","#.#",".#.","#.#","#.#"}},
 {'Y',{"#.#","#.#",".#.",".#.",".#."}}, {'Z',{"###","..#",".#.","#..","###"}},
 {'0',{"###","#.#","#.#","#.#","###"}}, {'1',{".#.","##.",".#.",".#.","###"}},
 {'2',{"##.","..#",".#.","#..","###"}}, {'3',{"##.","..#",".#.","..#","##."}},
 {'4',{"#.#","#.#","###","..#","..#"}}, {'5',{"###","#..","##.","..#","##."}},
 {'6',{".##","#..","###","#.#","###"}}, {'7',{"###","..#",".#.",".#.",".#."}},
 {'8',{"###","#.#","###","#.#","###"}}, {'9',{"###","#.#","###","..#","##."}},
 {'!',{".#.",".#.",".#.","...",".#."}}, {':',{"...",".#.","...",".#.","..."}},
 {'-',{"...","...","###","...","..."}}, {'.',{"...","...","...","...",".#."}},
 {'/',{"..#","..#",".#.","#..","#.."}}, {',',{"...","...","...",".#.","#.."}},
 {'+',{"...",".#.","###",".#.","..."}}, {'=',{"...","###","...","###","..."}},
};
static const int GLYPH_COUNT = sizeof(GLYPHS) / sizeof(GLYPHS[0]);

float PixelTextWidth(const char* s, float px) {
    int n = (int)strlen(s);
    return n > 0 ? n * 4 * px - px : 0;
}

void DrawPixelText(const char* s, float x, float y, float px) {
    glBegin(GL_QUADS);
    for (; *s; s++, x += 4 * px) {
        char ch = (char)toupper((unsigned char)*s);
        const Glyph* g = 0;
        for (int i = 0; i < GLYPH_COUNT; i++) if (GLYPHS[i].ch == ch) { g = &GLYPHS[i]; break; }
        if (!g) continue;                                   // space / unknown
        for (int r = 0; r < 5; r++)
            for (int c = 0; c < 3; c++)
                if (g->rows[r][c] == '#') {
                    float qx = x + c * px, qy = y + (4 - r) * px;
                    glVertex2f(qx, qy);        glVertex2f(qx + px, qy);
                    glVertex2f(qx + px, qy + px); glVertex2f(qx, qy + px);
                }
    }
    glEnd();
}

void DrawTextShadow(const char* s, float x, float y, float px, float r, float g, float b) {
    glColor3f(0.02f, 0.02f, 0.05f);
    DrawPixelText(s, x + px * 0.7f, y - px * 0.7f, px);
    glColor3f(r, g, b);
    DrawPixelText(s, x, y, px);
}

void DrawTextCentered(const char* s, float cx, float y, float px, float r, float g, float b) {
    DrawTextShadow(s, cx - PixelTextWidth(s, px) / 2, y, px, r, g, b);
}

static void DrawTextRight(const char* s, float rx, float y, float px, float r, float g, float b) {
    DrawTextShadow(s, rx - PixelTextWidth(s, px), y, px, r, g, b);
}

static void DrawFrame(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    DrawQuad(x, y, w, 1); DrawQuad(x, y + h - 1, w, 1);
    DrawQuad(x, y, 1, h); DrawQuad(x + w - 1, y, 1, h);
}

static void DrawButtons() {
    Button b[4];
    int n = BuildButtons(b);
    for (int i = 0; i < n; i++) {
        bool sel = (i == gGame.menuSel);
        if (sel) glColor3f(0.15f, 0.55f, 0.65f); else glColor3f(0.10f, 0.13f, 0.24f);
        DrawQuad(b[i].r.x, b[i].r.y, b[i].r.w, b[i].r.h);
        if (sel) DrawFrame(b[i].r.x, b[i].r.y, b[i].r.w, b[i].r.h, 1.0f, 0.95f, 0.5f);
        else     DrawFrame(b[i].r.x, b[i].r.y, b[i].r.w, b[i].r.h, 0.35f, 0.45f, 0.70f);
        DrawTextCentered(b[i].label, b[i].r.x + b[i].r.w / 2, b[i].r.y + 3, 2.0f,
                         sel ? 1.0f : 0.8f, sel ? 0.95f : 0.85f, sel ? 0.5f : 0.95f);
    }
}

static void FormatTime(char* out, size_t n, float t) {
    int s = (int)t;
    snprintf(out, n, "%02d:%02d", s / 60, s % 60);
}

/* ------------------------------ HUD ------------------------------ */
void DrawHUD() {
    Game& g = gGame; const Room& rm = g.room; const Player& p = g.player;
    char buf[96], tm[16];
    glColor3f(0.06f, 0.07f, 0.11f); DrawQuad(0, 208, WORLD_W, 32);
    glColor3f(0.35f, 0.40f, 0.55f); DrawQuad(0, 207, WORLD_W, 1);

    snprintf(buf, sizeof(buf), "ROOM %d/%d  %s", g.roomIndex + 1, ROOM_COUNT, rm.name.c_str());
    DrawTextShadow(buf, 6, 229, 1.0f, 1.0f, 0.85f, 0.3f);
    FormatTime(tm, sizeof(tm), g.totalTime);
    snprintf(buf, sizeof(buf), "SCORE %d  LIVES %d  KEYS %d  TIME %s", g.score, g.lives, p.keys, tm);
    DrawTextRight(buf, 314, 229, 1.0f, 1.0f, 1.0f, 1.0f);
    DrawTextShadow(rm.hint.c_str(), 6, 220, 1.0f, 0.75f, 0.8f, 0.9f);

    // transformation read-out: grey = locked in this room
    const float on[3] = { 0.4f, 1.0f, 0.9f }, off[3] = { 0.33f, 0.35f, 0.42f };
    int ab = rm.abilities;
    int deg = ((int)(p.rot + 0.5f)) % 360;
    snprintf(buf, sizeof(buf), "ROT %d", deg);
    DrawTextShadow(buf, 6, 211, 1.0f, (ab & ABIL_ROTATE) ? on[0] : off[0], (ab & ABIL_ROTATE) ? on[1] : off[1], (ab & ABIL_ROTATE) ? on[2] : off[2]);
    snprintf(buf, sizeof(buf), "SCALE %.2f", p.scale);
    DrawTextShadow(buf, 84, 211, 1.0f, (ab & ABIL_SCALE) ? on[0] : off[0], (ab & ABIL_SCALE) ? on[1] : off[1], (ab & ABIL_SCALE) ? on[2] : off[2]);
    snprintf(buf, sizeof(buf), "SHEAR %.2f", p.shear);
    DrawTextShadow(buf, 162, 211, 1.0f, (ab & ABIL_SHEAR) ? on[0] : off[0], (ab & ABIL_SHEAR) ? on[1] : off[1], (ab & ABIL_SHEAR) ? on[2] : off[2]);
    snprintf(buf, sizeof(buf), "FLIP %s", p.flip ? "YES" : "NO");
    DrawTextShadow(buf, 240, 211, 1.0f, (ab & ABIL_FLIP) ? on[0] : off[0], (ab & ABIL_FLIP) ? on[1] : off[1], (ab & ABIL_FLIP) ? on[2] : off[2]);

    if (g.msgTimer > 0.0f && g.msg[0]) {
        glColor4f(0.03f, 0.03f, 0.06f, 0.85f); DrawQuad(0, 0, WORLD_W, 14);
        DrawTextCentered(g.msg, WORLD_W / 2, 5, 1.0f, 1.0f, 0.9f, 0.3f);
    }
}

/* ------------------------------ Screens ------------------------------ */
static void DrawCheckerBackground() {
    for (int r = 0; r < 15; r++)
        for (int c = 0; c < 20; c++) {
            if (((r + c) & 1) != 0) glColor3f(0.07f, 0.08f, 0.14f); else glColor3f(0.06f, 0.07f, 0.12f);
            DrawQuad(c * 16.0f, r * 16.0f, 16, 16);
        }
}

static Player DemoPlayer(float x, float y) {
    Player p; p.x = x; p.y = y; p.rot = 0; p.scale = 1; p.shear = 0; p.flip = false; p.keys = 0; p.invuln = 0;
    return p;
}

static void DrawAudioStatus(float y) {
    char buf[64];
    snprintf(buf, sizeof(buf), "M: MUSIC %s   B: SOUND %s", MusicEnabled() ? "ON" : "OFF", SfxEnabled() ? "ON" : "OFF");
    DrawTextCentered(buf, WORLD_W / 2, y, 1.0f, 0.5f, 0.6f, 0.8f);
}

void DrawMenuScreen() {
    float t = gGame.animTime;
    DrawCheckerBackground();
    DrawTextCentered("SHAPE SHIFT", WORLD_W / 2, 196, 5.0f, 0.35f, 0.95f, 1.0f);
    DrawTextCentered("ESCAPE THE LAB", WORLD_W / 2, 174, 3.0f, 1.0f, 0.75f, 0.25f);

    // five demo characters showing the five transformations
    Player a = DemoPlayer(40, 135);  a.x += 0;                      // translation
    a.x = 40 + 18.0f * sinf(t * 2.0f);
    Player b = DemoPlayer(100, 135); b.rot = t * 90.0f;              // rotation
    Player c = DemoPlayer(160, 135); c.scale = 1.0f + 0.5f * sinf(t * 2.5f);   // scaling
    Player d = DemoPlayer(220, 135); d.shear = 1.2f * sinf(t * 2.0f);          // shearing
    Player e = DemoPlayer(280, 135); e.flip = ((int)(t * 1.5f) % 2) == 1;      // reflection
    a.scale = b.scale = d.scale = e.scale = 0.8f;
    DrawPlayer(a); DrawPlayer(b); DrawPlayer(c); DrawPlayer(d); DrawPlayer(e);
    DrawTextCentered("MOVE", 40, 112, 1.0f, 0.7f, 0.8f, 0.9f);
    DrawTextCentered("ROTATE", 100, 112, 1.0f, 0.7f, 0.8f, 0.9f);
    DrawTextCentered("SCALE", 160, 112, 1.0f, 0.7f, 0.8f, 0.9f);
    DrawTextCentered("SHEAR", 220, 112, 1.0f, 0.7f, 0.8f, 0.9f);
    DrawTextCentered("REFLECT", 280, 112, 1.0f, 0.7f, 0.8f, 0.9f);

    DrawButtons();
    char best[48];
    snprintf(best, sizeof(best), "BEST SCORE: %d", gGame.bestScore);
    DrawTextCentered(best, WORLD_W / 2, 30, 1.0f, 1.0f, 0.85f, 0.3f);
    DrawAudioStatus(18);
    DrawTextCentered("W/S OR MOUSE + ENTER OR CLICK", WORLD_W / 2, 8, 1.0f, 0.5f, 0.55f, 0.7f);
}

void DrawHelpScreen() {
    DrawCheckerBackground();
    DrawTextCentered("HOW TO PLAY", WORLD_W / 2, 215, 3.0f, 0.35f, 0.95f, 1.0f);
    const char* keys[] = { "WASD / ARROWS", "E / Q", "Z / X", "C / V", "F", "SPACE", "R", "ESC / P", "RIGHT CLICK", "M", "B" };
    const char* what[] = { "MOVE", "ROTATE LEFT / RIGHT", "SHRINK / GROW", "SHEAR LEFT / RIGHT",
                           "FLIP (REFLECT)", "RESET YOUR SHAPE", "RESTART ROOM", "PAUSE", "POP-UP MENU", "MUSIC ON / OFF", "SOUND ON / OFF" };
    for (int i = 0; i < 11; i++) {
        float y = 192 - i * 9.0f;
        DrawTextShadow(keys[i], 10, y, 1.0f, 1.0f, 0.85f, 0.3f);
        DrawTextShadow(what[i], 72, y, 1.0f, 0.85f, 0.9f, 1.0f);
    }
    struct Leg { const Sprite8* s; const char* text; char sf, st; };
    Leg legend[] = {
        { &SPR_KEY, "KEY - OPENS A DOOR", 0, 0 },      { &SPR_DOOR, "LOCKED DOOR", 0, 0 },
        { &SPR_GATE, "ENERGY GATE", 0, 0 },            { &SPR_HEAVY, "HEAVY PLATE: GROW", 0, 0 },
        { &SPR_PLATE, "PLATES: TOUCH ALL AT ONCE", 0, 0 }, { &SPR_MIRROR, "MAGENTA: FLIP NEEDED", 0, 0 },
        { &SPR_NORMAL, "GREEN: NO FLIP", 0, 0 },       { &SPR_EXIT1, "PORTAL = EXIT", 0, 0 },
        { &SPR_DRONE1, "DRONES AND LASERS HURT", 0, 0 },
    };
    for (int i = 0; i < 9; i++) {
        float y = 190 - i * 11.0f;
        DrawSprite8(*legend[i].s, 168, y - 1, 1.0f, legend[i].sf, legend[i].st);
        DrawTextShadow(legend[i].text, 180, y + 1, 1.0f, 0.85f, 0.9f, 1.0f);
    }
    DrawTextCentered("GOAL: ESCAPE ALL 6 ROOMS. YOU HAVE 3 LIVES.", WORLD_W / 2, 74, 1.0f, 0.5f, 1.0f, 0.6f);
    DrawTextCentered("WALLS BLOCK YOUR REAL TRANSFORMED SHAPE.", WORLD_W / 2, 64, 1.0f, 0.75f, 0.8f, 0.9f);
    DrawTextCentered("SCORE: KEY +100  DOOR +150  GATE +100", WORLD_W / 2, 52, 1.0f, 1.0f, 0.85f, 0.3f);
    DrawTextCentered("ROOM +500 + TIME BONUS. DEATH -100. LIFE LEFT +200", WORLD_W / 2, 42, 1.0f, 1.0f, 0.85f, 0.3f);
    DrawButtons();
}

void DrawIntroOverlay() {
    Game& g = gGame;
    DrawOverlay(0.0f, 0.0f, 0.04f, 0.82f);
    glColor3f(0.08f, 0.10f, 0.18f); DrawQuad(20, 70, 280, 100);
    DrawFrame(20, 70, 280, 100, 0.35f, 0.95f, 1.0f);
    char buf[32];
    snprintf(buf, sizeof(buf), "ROOM %d", g.roomIndex + 1);
    DrawTextCentered(buf, WORLD_W / 2, 148, 2.0f, 1.0f, 0.75f, 0.25f);
    DrawTextCentered(g.room.name.c_str(), WORLD_W / 2, 124, 3.0f, 0.35f, 0.95f, 1.0f);
    DrawTextCentered(g.room.intro1.c_str(), WORLD_W / 2, 106, 1.0f, 1.0f, 1.0f, 1.0f);
    DrawTextCentered(g.room.intro2.c_str(), WORLD_W / 2, 96, 1.0f, 0.8f, 0.85f, 0.95f);
    if (((int)(g.animTime * 2.0f)) % 2 == 0)
        DrawTextCentered("PRESS ENTER OR CLICK", WORLD_W / 2, 78, 1.0f, 0.6f, 1.0f, 0.6f);
}

void DrawPauseOverlay() {
    DrawOverlay(0.0f, 0.0f, 0.05f, 0.7f);
    DrawTextCentered("PAUSED", WORLD_W / 2, 150, 5.0f, 1.0f, 0.85f, 0.3f);
    DrawButtons();
    DrawAudioStatus(40);
}

void DrawGameOverScreen() {
    Game& g = gGame;
    DrawOverlay(0.2f, 0.0f, 0.0f, 0.82f);
    DrawTextCentered("GAME OVER", WORLD_W / 2, 150, 6.0f, 1.0f, 0.25f, 0.25f);
    char buf[64], tm[16];
    FormatTime(tm, sizeof(tm), g.totalTime);
    snprintf(buf, sizeof(buf), "ROOM %d   DEATHS %d   TIME %s", g.roomIndex + 1, g.deaths, tm);
    DrawTextCentered(buf, WORLD_W / 2, 124, 1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(buf, sizeof(buf), "SCORE %d   BEST %d", g.score, g.bestScore);
    DrawTextCentered(buf, WORLD_W / 2, 112, 1.0f, 1.0f, 0.85f, 0.3f);
    DrawTextCentered("THE LAB KEEPS YOU... FOR NOW", WORLD_W / 2, 100, 1.0f, 0.8f, 0.6f, 0.6f);
    DrawButtons();
}

void DrawWinScreen() {
    Game& g = gGame; float t = g.animTime;
    DrawCheckerBackground();
    for (int i = 0; i < 48; i++) {                          // confetti
        float sp = 20.0f + (i * 37 % 40);
        float x = fmodf(i * 53.0f, WORLD_W);
        float y = WORLD_H - fmodf(t * sp + i * 29.0f, WORLD_H + 20.0f);
        switch (i % 4) { case 0: glColor3f(1, 0.4f, 0.4f); break; case 1: glColor3f(0.4f, 1, 0.6f); break;
                         case 2: glColor3f(0.4f, 0.7f, 1); break; default: glColor3f(1, 0.9f, 0.3f); }
        DrawQuad(x, y, 3, 3);
    }
    DrawTextCentered("YOU ESCAPED!", WORLD_W / 2, 186, 5.0f, 0.35f, 1.0f, 0.6f);
    DrawTextCentered("SHAPE SHIFT MASTER", WORLD_W / 2, 164, 2.0f, 1.0f, 0.85f, 0.3f);
    char buf[64], tm[16];
    FormatTime(tm, sizeof(tm), g.totalTime);
    snprintf(buf, sizeof(buf), "TIME %s   DEATHS %d   LIVES LEFT %d", tm, g.deaths, g.lives);
    DrawTextCentered(buf, WORLD_W / 2, 146, 1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(buf, sizeof(buf), "FINAL SCORE %d", g.score);
    DrawTextCentered(buf, WORLD_W / 2, 130, 2.0f, 1.0f, 0.85f, 0.3f);
    if (g.score >= g.bestScore && g.score > 0 && ((int)(t * 2.0f)) % 2 == 0)
        DrawTextCentered("NEW BEST SCORE!", WORLD_W / 2, 116, 1.0f, 0.4f, 1.0f, 0.6f);
    else { snprintf(buf, sizeof(buf), "BEST %d", g.bestScore); DrawTextCentered(buf, WORLD_W / 2, 116, 1.0f, 0.7f, 0.8f, 0.9f); }
    for (int i = 0; i < 5; i++) {                           // dancing shapes
        Player p = DemoPlayer(50.0f + i * 55.0f, 100);
        p.scale = 0.7f; p.rot = 25.0f * sinf(t * 3.0f + i); p.shear = 0.6f * sinf(t * 2.0f + i * 2); p.flip = (i % 2) == 1;
        DrawPlayer(p);
    }
    DrawButtons();
}
