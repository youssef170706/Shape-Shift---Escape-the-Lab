/*
UI.cpp - HUD, menu, settings, help, intro, puzzle, pause, game-over and victory screens.
Letters are drawn with the "Game Paused DEMO" font (baked into UIFont.h as triangles).
That demo font has no digits or punctuation, so those still use the old 3 x 5 pixel glyphs below.
Everything is drawn with plain OpenGL, no GLUT bitmap fonts and no font file needed at run time.
*/
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include "UI.h"
#include "UIFont.h"
#include "Game.h"
#include "Render.h"
#include "Sprites.h"
#include "Audio.h"

/* Old 3 x 5 pixel glyphs: only used for characters the demo font does not have (digits, punctuation). */
struct Glyph { char ch; const char* rows[5]; };
static const Glyph GLYPHS[] = {
 {'0',{"###","#.#","#.#","#.#","###"}}, {'1',{".#.","##.",".#.",".#.","###"}},
 {'2',{"##.","..#",".#.","#..","###"}}, {'3',{"##.","..#",".#.","..#","##."}},
 {'4',{"#.#","#.#","###","..#","..#"}}, {'5',{"###","#..","##.","..#","##."}},
 {'6',{".##","#..","###","#.#","###"}}, {'7',{"###","..#",".#.",".#.",".#."}},
 {'8',{"###","#.#","###","#.#","###"}}, {'9',{"###","#.#","###","..#","##."}},
 {'!',{".#.",".#.",".#.","...",".#."}}, {':',{"...",".#.","...",".#.","..."}},
 {'-',{"...","...","###","...","..."}}, {'.',{"...","...","...","...",".#."}},
 {'/',{"..#","..#",".#.","#..","#.."}}, {',',{"...","...","...",".#.","#.."}},
 {'+',{"...",".#.","###",".#.","..."}}, {'=',{"...","###","...","###","..."}},
 {'?',{"##.","..#",".#.","...",".#."}}, {'*',{"#.#",".#.","###",".#.","#.#"}},
 {'(',{"..#",".#.",".#.",".#.","..#"}}, {')',{"#..",".#.",".#.",".#.","#.."}},
 {'%',{"#.#","..#",".#.","#..","#.#"}}, {'<',{"..#",".#.","#..",".#.","..#"}},
 {'>',{"#..",".#.","..#",".#.","#.."}}, {'[',{"##.","#..","#..","#..","##."}},
 {']',{".##","..#","..#","..#",".##"}}
};
static const int GLYPH_COUNT = sizeof(GLYPHS) / sizeof(GLYPHS[0]);

/*
Text layout: a capital letter is 5 * px tall (same as the old font), so every position in the
game stays valid. Letters have their own widths; digits/punctuation keep the old 4 * px cell.
*/
static void GlyphMetrics(char ch, float px, float& adv, float& lsb, float& rsb) {
    float k = px * 5.0f / UIFONT_CAP_H;
    if (ch >= 'A' && ch <= 'Z') {
        const UIFontGlyph& g = UIFONT_GLYPHS[ch - 'A'];
        adv = (g.adv + UIFONT_TRACK) * k;
        lsb = g.xmin * k;
        rsb = (g.adv - g.xmax + UIFONT_TRACK) * k;
    } else if (ch == ' ') {
        adv = UIFONT_SPACE * k; lsb = 0; rsb = 0;
    } else {                       /* pixel glyph or unknown character: 3 columns + 1 gap */
        adv = 4 * px; lsb = 0; rsb = px;
    }
}

float PixelTextWidth(const char* s, float px) {
    float w = 0, firstLsb = 0, lastRsb = 0;
    bool first = true;
    for (; *s; s++) {
        float adv, lsb, rsb;
        GlyphMetrics((char)toupper((unsigned char)*s), px, adv, lsb, rsb);
        if (first) { firstLsb = lsb; first = false; }
        lastRsb = rsb;
        w += adv;
    }
    return first ? 0.0f : w - firstLsb - lastRsb;
}

/* Vertices are collected for the whole string and drawn with one glDrawArrays call. */
#define TEXT_BUF_FLOATS 8192
static float gTextBuf[TEXT_BUF_FLOATS];
static int   gTextN = 0;

static void FlushText() {
    if (gTextN == 0) return;
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 0, gTextBuf);
    glDrawArrays(GL_TRIANGLES, 0, gTextN / 2);
    glDisableClientState(GL_VERTEX_ARRAY);
    gTextN = 0;
}

static void PushVertex(float x, float y) { gTextBuf[gTextN++] = x; gTextBuf[gTextN++] = y; }

void DrawPixelText(const char* s, float x, float y, float px) {
    const float k = px * 5.0f / UIFONT_CAP_H;
    const int maxFloats = (UIFONT_MAX_TRIS * 6 > 180) ? UIFONT_MAX_TRIS * 6 : 180;
    gTextN = 0;
    bool first = true;
    float pen = x;
    for (; *s; s++) {
        char ch = (char)toupper((unsigned char)*s);
        float adv, lsb, rsb;
        GlyphMetrics(ch, px, adv, lsb, rsb);
        if (first) { pen -= lsb; first = false; }   /* first visible pixel lands exactly on x */
        if (gTextN + maxFloats > TEXT_BUF_FLOATS) FlushText();

        if (ch >= 'A' && ch <= 'Z') {
            const UIFontGlyph& g = UIFONT_GLYPHS[ch - 'A'];
            const short* v = UIFONT_VERTS + g.first * 2;
            for (int i = 0; i < g.count; i++, v += 2)
                PushVertex(pen + v[0] * k, y + v[1] * k);
        } else {
            const Glyph* g = 0;
            for (int i = 0; i < GLYPH_COUNT; i++) if (GLYPHS[i].ch == ch) { g = &GLYPHS[i]; break; }
            if (g) {
                for (int r = 0; r < 5; r++)
                    for (int c = 0; c < 3; c++)
                        if (g->rows[r][c] == '#') {
                            float qx = pen + c * px, qy = y + (4 - r) * px;
                            PushVertex(qx, qy);      PushVertex(qx + px, qy);      PushVertex(qx + px, qy + px);
                            PushVertex(qx, qy);      PushVertex(qx + px, qy + px); PushVertex(qx, qy + px);
                        }
            }
        }
        pen += adv;
    }
    FlushText();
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
        bool sel = (gGame.state == STATE_SETTINGS) ? (gGame.settingsSel == 2) : (i == gGame.menuSel);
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
    snprintf(buf, sizeof(buf), "SCORE %d  KEYS %d  TIME %s", g.score, p.keys, tm);
    DrawTextRight(buf, 314, 229, 1.0f, 1.0f, 1.0f, 1.0f);
    DrawTextShadow(rm.hint.c_str(), 6, 220, 1.0f, 0.75f, 0.8f, 0.9f);

    // 3 Hearts (Lives)
    for (int i = 0; i < START_LIVES; i++) {
        DrawSprite8(i < g.lives ? SPR_HEART_FULL : SPR_HEART_EMPTY, 6.0f + i * 10.0f, 209.0f);
    }

    // Health Bar (0% - 100%)
    float hpFrac = p.health / MAX_HEALTH;
    if (hpFrac < 0.0f) hpFrac = 0.0f;
    if (hpFrac > 1.0f) hpFrac = 1.0f;
    DrawTextShadow("HP", 40, 211, 1.0f, 0.85f, 0.9f, 1.0f);
    glColor3f(0.14f, 0.15f, 0.22f);
    DrawQuad(52, 210, 82, 7);
    if (p.health <= LOW_HEALTH_THRESHOLD) {
        float pulse = 0.65f + 0.35f * sinf(g.animTime * 10.0f);
        glColor3f(1.0f * pulse, 0.18f, 0.18f);
    } else if (p.health <= 50.0f) {
        glColor3f(0.95f, 0.75f, 0.20f);
    } else {
        glColor3f(0.25f, 0.88f, 0.45f);
    }
    DrawQuad(53, 211, 80.0f * hpFrac, 5);
    DrawFrame(52, 210, 82, 7, 0.45f, 0.55f, 0.75f);
    int hpPct = (int)(p.health + 0.5f);
    snprintf(buf, sizeof(buf), "%d%%", hpPct);
    DrawTextShadow(buf, 138, 211, 1.0f,
                   p.health <= LOW_HEALTH_THRESHOLD ? 1.0f : 0.9f,
                   p.health <= LOW_HEALTH_THRESHOLD ? 0.35f : 0.95f,
                   p.health <= LOW_HEALTH_THRESHOLD ? 0.35f : 1.0f);

    DrawTextRight("[P] PAUSE", 314, 211, 1.0f, 0.6f, 0.7f, 0.85f);

    if (g.state == STATE_PLAYING && g.nearFinalGate && !rm.finalGate.unlocked) {
        if (((int)(g.animTime * 3.0f) % 2) == 0) {
            glColor4f(0.05f, 0.12f, 0.22f, 0.88f); DrawQuad(48, 16, 224, 14);
            DrawFrame(48, 16, 224, 14, 0.35f, 0.95f, 1.0f);
            DrawTextCentered("PRESS E TO SOLVE FINAL GATE PUZZLE", WORLD_W / 2, 20, 1.0f, 0.4f, 1.0f, 0.9f);
        }
    }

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

static void DrawAudioStatus(float y) {
    char buf[64];
    snprintf(buf, sizeof(buf), "M: MUSIC %s   B: SOUND %s", MusicEnabled() ? "ON" : "OFF", SfxEnabled() ? "ON" : "OFF");
    DrawTextCentered(buf, WORLD_W / 2, y, 1.0f, 0.5f, 0.6f, 0.8f);
}

void DrawMenuScreen() {
    float t = gGame.animTime;
    DrawCheckerBackground();
    DrawTextCentered("SHAPE SHIFT", WORLD_W / 2, 198, 5.0f, 0.35f, 0.95f, 1.0f);
    DrawTextCentered("ESCAPE THE LAB", WORLD_W / 2, 176, 3.0f, 1.0f, 0.75f, 0.25f);

    // Showcase Small Lab Robot (Bolt) & Patrol Robot
    glPushMatrix();
        glTranslatef(128.0f, 148.0f, 0.0f);
        glScalef(2.0f, 2.0f, 1.0f);
        DrawSmallLabRobot(3, true, t);
    glPopMatrix();
    glPushMatrix();
        glTranslatef(192.0f, 148.0f, 0.0f);
        glScalef(2.0f, 2.0f, 1.0f);
        DrawSprite8(((int)(t * 5.0f) % 2) ? SPR_ROBOT1 : SPR_ROBOT2, -4.0f, -4.0f);
    glPopMatrix();

    DrawButtons();
    char best[48];
    snprintf(best, sizeof(best), "BEST SCORE: %d", gGame.bestScore);
    DrawTextCentered(best, WORLD_W / 2, 30, 1.0f, 1.0f, 0.85f, 0.3f);
    DrawAudioStatus(18);
    DrawTextCentered("W/S OR MOUSE + ENTER OR CLICK", WORLD_W / 2, 8, 1.0f, 0.5f, 0.55f, 0.7f);
}

static void DrawSliderRow(int idx, const char* label, float val, float y) {
    bool sel = (gGame.settingsSel == idx);
    DrawTextShadow(label, 38, y + 3, 1.0f, sel ? 1.0f : 0.8f, sel ? 0.95f : 0.85f, sel ? 0.4f : 0.95f);

    float bx = 130.0f, bw = 130.0f, bh = 10.0f;
    glColor3f(0.10f, 0.13f, 0.22f);
    DrawQuad(bx, y, bw, bh);
    glColor3f(sel ? 0.25f : 0.18f, sel ? 0.88f : 0.65f, sel ? 0.95f : 0.75f);
    DrawQuad(bx + 1, y + 1, (bw - 2) * val, bh - 2);
    DrawFrame(bx, y, bw, bh, sel ? 1.0f : 0.35f, sel ? 0.95f : 0.45f, sel ? 0.5f : 0.70f);

    // Slider knob
    float kx = bx + (bw - 4) * val;
    glColor3f(1.0f, 0.95f, 0.5f);
    DrawQuad(kx, y - 1, 4, bh + 2);

    char pct[16];
    snprintf(pct, sizeof(pct), "%d%%", (int)(val * 100.0f + 0.5f));
    DrawTextShadow(pct, 268, y + 3, 1.0f, 1.0f, 1.0f, 1.0f);
}

void DrawSettingsScreen() {
    if (gGame.settingsReturnState == STATE_PAUSED) {
        DrawWorld();
        DrawHUD();
        DrawOverlay(0.0f, 0.0f, 0.05f, 0.82f);
    } else {
        DrawCheckerBackground();
    }
    glColor3f(0.08f, 0.10f, 0.18f); DrawQuad(24, 32, 272, 166);
    DrawFrame(24, 32, 272, 166, 0.35f, 0.95f, 1.0f);
    DrawTextCentered("SETTINGS", WORLD_W / 2, 174, 3.0f, 0.35f, 0.95f, 1.0f);

    DrawSliderRow(0, "MASTER VOLUME", GetMasterVolume(), 134.0f);
    DrawSliderRow(1, "MUSIC VOLUME",  GetMusicVolume(),  104.0f);
    DrawAudioStatus(76.0f);
    DrawButtons();
    DrawTextCentered("UP/DOWN SELECT   LEFT/RIGHT OR CLICK ADJUST", WORLD_W / 2, 18, 1.0f, 0.6f, 0.7f, 0.85f);
}

void DrawHelpScreen() {
    DrawCheckerBackground();
    DrawTextCentered("HOW TO PLAY", WORLD_W / 2, 215, 3.0f, 0.35f, 0.95f, 1.0f);
    const char* keys[] = { "WASD / ARROWS", "E / ENTER", "1 - 4", "R", "ESC / P", "RIGHT CLICK", "M", "B" };
    const char* what[] = { "MOVE ROBOT", "SOLVE FINAL GATE", "PICK PUZZLE ANSWER",
                           "RESTART ROOM", "PAUSE", "POP-UP MENU", "MUSIC ON / OFF", "SOUND ON / OFF" };
    for (int i = 0; i < 8; i++) {
        float y = 190 - i * 11.0f;
        DrawTextShadow(keys[i], 10, y, 1.0f, 1.0f, 0.85f, 0.3f);
        DrawTextShadow(what[i], 72, y, 1.0f, 0.85f, 0.9f, 1.0f);
    }
    struct Leg { const Sprite8* s; const char* text; char sf, st; };
    Leg legend[] = {
        { &SPR_KEY,        "KEY - OPENS LOCKED DOOR", 0, 0 },
        { &SPR_DOOR,       "LOCKED DOOR", 0, 0 },
        { &SPR_PLATE,      "PLATE - OPENS GATE", 0, 0 },
        { &SPR_GATE,       "FINAL GATE - SOLVE PUZZLE", 'p', 'y' },
        { &SPR_EXIT1,      "PORTAL = NEXT ROOM", 0, 0 },
        { &SPR_ROBOT1,     "PATROL ROBOT FIRES LASERS", 0, 0 },
        { &SPR_HEART_FULL, "3 HEARTS (100% HP EACH)", 0, 0 }
    };
    for (int i = 0; i < 7; i++) {
        float y = 190 - i * 12.0f;
        DrawSprite8(*legend[i].s, 168, y - 1, 1.0f, legend[i].sf, legend[i].st);
        DrawTextShadow(legend[i].text, 180, y + 1, 1.0f, 0.85f, 0.9f, 1.0f);
    }
    DrawTextCentered("ESCAPE ALL 4 ROOMS. AVOID LASERS AND SOLVE GATE PUZZLES.", WORLD_W / 2, 74, 1.0f, 0.5f, 1.0f, 0.6f);
    DrawTextCentered("LOW HEALTH (<20%) TRIGGERS RED WARNING BORDER.", WORLD_W / 2, 64, 1.0f, 1.0f, 0.45f, 0.45f);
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

static void DrawPatternGrid3x3(const unsigned char cells[9], float x, float y, float cellSize) {
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            unsigned char v = cells[r * 3 + c];
            float cx = x + c * cellSize;
            float cy = y + (2 - r) * cellSize;
            if (v == 1)      glColor3f(0.25f, 0.90f, 0.98f);
            else if (v == 2) glColor3f(1.00f, 0.85f, 0.25f);
            else             glColor3f(0.14f, 0.17f, 0.26f);
            DrawQuad(cx + 0.5f, cy + 0.5f, cellSize - 1.0f, cellSize - 1.0f);
        }
    }
}

void DrawPuzzleOverlay() {
    Game& g = gGame;
    DrawOverlay(0.0f, 0.0f, 0.05f, 0.78f);

    float mx = 30, my = 26, mw = 260, mh = 180;
    glColor3f(0.07f, 0.09f, 0.16f); DrawQuad(mx, my, mw, mh);
    if (g.puzzleErrorTimer > 0.0f) DrawFrame(mx, my, mw, mh, 1.0f, 0.25f, 0.25f);
    else                           DrawFrame(mx, my, mw, mh, 0.35f, 0.95f, 1.0f);

    const char* title = "FINAL GATE PUZZLE";
    if (g.puzzleType == PUZZLE_MATH)          title = "MATH PUZZLE";
    else if (g.puzzleType == PUZZLE_SEQUENCE) title = "SEQUENCE PUZZLE";
    else if (g.puzzleType == PUZZLE_LOGIC)    title = "LOGIC PUZZLE - ORDER";
    else                                      title = "PATTERN RECOGNITION";
    DrawTextShadow(title, 46, 188, 2.0f, 0.35f, 0.95f, 1.0f);

    // Countdown bar + numeric timer
    char tbuf[16];
    snprintf(tbuf, sizeof(tbuf), "%.1fS", g.puzzleTimer > 0 ? g.puzzleTimer : 0.0f);
    DrawTextRight(tbuf, 274, 189, 1.5f, g.puzzleTimer <= 3.0f ? 1.0f : 1.0f,
                  g.puzzleTimer <= 3.0f ? 0.3f : 0.9f, g.puzzleTimer <= 3.0f ? 0.3f : 0.35f);

    float frac = g.puzzleTimeLimit > 0 ? g.puzzleTimer / g.puzzleTimeLimit : 0.0f;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    glColor3f(0.14f, 0.16f, 0.25f); DrawQuad(46, 176, 228, 6);
    if (frac <= 0.3f) glColor3f(1.0f, 0.25f, 0.25f);
    else              glColor3f(0.30f, 0.88f, 0.55f);
    DrawQuad(47, 177, 226.0f * frac, 4);

    if (g.puzzleType == PUZZLE_LOGIC) {
        const LogicPuzzleData& lp = GetCurrentLogicPuzzle();
        DrawTextCentered("ACTIVATE SWITCHES IN THE CORRECT ORDER", WORLD_W / 2, 160, 1.0f, 1.0f, 0.85f, 0.3f);
        for (int i = 0; i < 3; i++) {
            DrawTextShadow(lp.clues[i], 46, 144 - i * 12.0f, 1.0f, 0.88f, 0.92f, 1.0f);
        }
        const char* names[3] = { "1: RED", "2: BLUE", "3: GREEN" };
        const float col[3][3] = { {0.9f, 0.25f, 0.25f}, {0.25f, 0.55f, 0.95f}, {0.25f, 0.85f, 0.45f} };
        for (int i = 0; i < 3; i++) {
            float bx = 46.0f + i * 80.0f, by = 52.0f, bw = 68.0f, bh = 44.0f;
            bool sel = (g.puzzleSel == i);
            int orderPos = 0;
            for (int k = 0; k < g.logicStep; k++) if (g.logicEntered[k] == i) orderPos = k + 1;

            glColor3f(orderPos ? col[i][0] * 0.45f : 0.10f,
                      orderPos ? col[i][1] * 0.45f : 0.13f,
                      orderPos ? col[i][2] * 0.45f : 0.23f);
            DrawQuad(bx, by, bw, bh);
            DrawFrame(bx, by, bw, bh, sel ? 1.0f : col[i][0], sel ? 0.95f : col[i][1], sel ? 0.4f : col[i][2]);
            DrawTextCentered(names[i], bx + bw / 2, by + 26, 1.5f, col[i][0], col[i][1], col[i][2]);
            if (orderPos > 0) {
                char ob[16];
                snprintf(ob, sizeof(ob), "STEP %d", orderPos);
                DrawTextCentered(ob, bx + bw / 2, by + 10, 1.0f, 1.0f, 1.0f, 1.0f);
            } else {
                DrawTextCentered("OFF", bx + bw / 2, by + 10, 1.0f, 0.55f, 0.6f, 0.7f);
            }
        }
    } else if (g.puzzleType == PUZZLE_PATTERN) {
        const PatternPuzzleData& pp = GetCurrentPatternPuzzle();
        DrawTextCentered("WHICH PATTERN COMES NEXT?", WORLD_W / 2, 162, 1.0f, 1.0f, 0.85f, 0.3f);
        for (int s = 0; s < 3; s++) {
            float sx = 54.0f + s * 56.0f;
            DrawFrame(sx - 2, 124, 28, 28, 0.35f, 0.45f, 0.70f);
            DrawPatternGrid3x3(pp.steps[s], sx, 126, 8.0f);
            DrawTextShadow(">", sx + 34, 134, 2.0f, 0.6f, 0.8f, 0.95f);
        }
        DrawFrame(220, 124, 28, 28, 1.0f, 0.85f, 0.3f);
        DrawTextCentered("?", 234, 133, 2.0f, 1.0f, 0.85f, 0.3f);

        const char* tag[4] = { "1", "2", "3", "4" };
        for (int i = 0; i < 4; i++) {
            float bx = (i % 2 == 0) ? 46.0f : 166.0f;
            float by = (i < 2) ? 78.0f : 42.0f;
            bool sel = (g.puzzleSel == i);
            glColor3f(sel ? 0.15f : 0.10f, sel ? 0.45f : 0.13f, sel ? 0.55f : 0.24f);
            DrawQuad(bx, by, 108, 28);
            DrawFrame(bx, by, 108, 28, sel ? 1.0f : 0.35f, sel ? 0.95f : 0.45f, sel ? 0.5f : 0.70f);
            DrawTextShadow(tag[i], bx + 10, by + 10, 1.5f, 1.0f, 0.85f, 0.3f);
            DrawPatternGrid3x3(pp.opts[i], bx + 52, by + 3, 7.0f);
        }
    } else {
        const char* prompt = (g.puzzleType == PUZZLE_MATH)
            ? GetCurrentMathPuzzle().question
            : GetCurrentSeqPuzzle().sequence;
        const char* const* opts = (g.puzzleType == PUZZLE_MATH)
            ? GetCurrentMathPuzzle().opts
            : GetCurrentSeqPuzzle().opts;

        DrawTextCentered(g.puzzleType == PUZZLE_MATH ? "SOLVE THE EQUATION:" : "FIND THE NEXT NUMBER:",
                         WORLD_W / 2, 158, 1.0f, 0.75f, 0.85f, 0.95f);
        DrawTextCentered(prompt, WORLD_W / 2, 132, 2.5f, 1.0f, 0.95f, 0.45f);

        const char* tag[4] = { "1)", "2)", "3)", "4)" };
        for (int i = 0; i < 4; i++) {
            float bx = (i % 2 == 0) ? 46.0f : 166.0f;
            float by = (i < 2) ? 78.0f : 42.0f;
            bool sel = (g.puzzleSel == i);
            glColor3f(sel ? 0.15f : 0.10f, sel ? 0.45f : 0.13f, sel ? 0.55f : 0.24f);
            DrawQuad(bx, by, 108, 28);
            DrawFrame(bx, by, 108, 28, sel ? 1.0f : 0.35f, sel ? 0.95f : 0.45f, sel ? 0.5f : 0.70f);
            char line[32];
            snprintf(line, sizeof(line), "%s %s", tag[i], opts[i]);
            DrawTextCentered(line, bx + 54, by + 10, 2.0f,
                             sel ? 1.0f : 0.85f, sel ? 0.95f : 0.9f, sel ? 0.5f : 1.0f);
        }
    }

    if (g.puzzleErrorTimer > 0.0f) {
        DrawTextCentered("WRONG ANSWER - TRY AGAIN!", WORLD_W / 2, 31, 1.0f, 1.0f, 0.3f, 0.3f);
    } else {
        DrawTextCentered("ARROWS/WASD OR 1-4 OR CLICK   ESC CLOSE", WORLD_W / 2, 31, 1.0f, 0.6f, 0.7f, 0.85f);
    }
}

void DrawPauseOverlay() {
    DrawOverlay(0.0f, 0.0f, 0.05f, 0.7f);
    DrawTextCentered("PAUSED", WORLD_W / 2, 160, 5.0f, 1.0f, 0.85f, 0.3f);
    DrawButtons();
    DrawAudioStatus(40);
}

void DrawGameOverScreen() {
    Game& g = gGame;
    DrawOverlay(0.2f, 0.0f, 0.0f, 0.84f);
    DrawTextCentered("GAME OVER", WORLD_W / 2, 158, 5.0f, 1.0f, 0.25f, 0.25f);
    DrawTextCentered("YOU LOSE!", WORLD_W / 2, 136, 3.0f, 1.0f, 0.55f, 0.35f);
    char buf[64], tm[16];
    FormatTime(tm, sizeof(tm), g.totalTime);
    snprintf(buf, sizeof(buf), "ROOM %d   DEATHS %d   TIME %s", g.roomIndex + 1, g.deaths, tm);
    DrawTextCentered(buf, WORLD_W / 2, 118, 1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(buf, sizeof(buf), "SCORE %d   BEST %d", g.score, g.bestScore);
    DrawTextCentered(buf, WORLD_W / 2, 106, 1.0f, 1.0f, 0.85f, 0.3f);
    DrawButtons();
}

void DrawWinScreen() {
    Game& g = gGame; float t = gGame.animTime;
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
    DrawTextCentered("LAB SURVIVOR", WORLD_W / 2, 164, 2.0f, 1.0f, 0.85f, 0.3f);
    char buf[64], tm[16];
    FormatTime(tm, sizeof(tm), g.totalTime);
    snprintf(buf, sizeof(buf), "TIME %s   DEATHS %d   LIVES LEFT %d", tm, g.deaths, g.lives);
    DrawTextCentered(buf, WORLD_W / 2, 146, 1.0f, 1.0f, 1.0f, 1.0f);
    snprintf(buf, sizeof(buf), "FINAL SCORE %d", g.score);
    DrawTextCentered(buf, WORLD_W / 2, 130, 2.0f, 1.0f, 0.85f, 0.3f);
    if (g.score >= g.bestScore && g.score > 0 && ((int)(t * 2.0f)) % 2 == 0)
        DrawTextCentered("NEW BEST SCORE!", WORLD_W / 2, 116, 1.0f, 0.4f, 1.0f, 0.6f);
    else { snprintf(buf, sizeof(buf), "BEST %d", g.bestScore); DrawTextCentered(buf, WORLD_W / 2, 116, 1.0f, 0.7f, 0.8f, 0.9f); }

    for (int i = 0; i < 3; i++) {
        glPushMatrix();
            glTranslatef(95.0f + i * 65.0f, 100.0f + 3.0f * fabsf(sinf(t * 4.0f + i)), 0.0f);
            DrawSmallLabRobot(0, true, t);
        glPopMatrix();
    }
    DrawButtons();
}
