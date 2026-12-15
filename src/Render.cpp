/*
Render.cpp - everything that draws the game world.
Lab techniques used: glBegin/glEnd primitives, glColor, glPushMatrix/glPopMatrix,
glTranslatef, glRotatef, glScalef and a shear matrix applied with glMultMatrixf (Lab 5).
ADDITIONAL techniques: display list for the static tiles (glGenLists/glCallList)
and alpha blending (glEnable(GL_BLEND)) for overlays and ghost objects.
*/
#include <GL/glut.h>
#include <math.h>
#include "Render.h"
#include "Sprites.h"
#include "Game.h"
#include "UI.h"
#include "Collision.h"

static GLuint gBackgroundList = 0;

void DrawQuad(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
        glVertex2f(x, y);         glVertex2f(x + w, y);
        glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

void DrawOverlay(float r, float g, float b, float alpha) {
    glColor4f(r, g, b, alpha);
    DrawQuad(0, 0, WORLD_W, WORLD_H);
}

static unsigned int Hash2(int a, int b) {
    unsigned int h = (unsigned int)a * 73856093u ^ (unsigned int)b * 19349663u;
    h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15;
    return h;
}

static void DrawFloorTile(int col, int row) {
    float x = col * TILE, y = (GRID_H - 1 - row) * TILE;
    if (((col + row) & 1) != 0) glColor3f(0.17f, 0.19f, 0.26f); else glColor3f(0.15f, 0.17f, 0.23f);
    DrawQuad(x, y, TILE, TILE);
    glColor3f(0.20f, 0.22f, 0.30f);
    DrawQuad(x, y + TILE - 1, TILE, 1);
    DrawQuad(x, y, 1, TILE - 1);
    unsigned int h = Hash2(col, row);
    if ((h & 7) == 0) { glColor3f(0.11f, 0.13f, 0.19f); DrawQuad(x + 2 + ((h >> 4) & 3), y + 2 + ((h >> 8) & 3), 1, 1); }
}

static void DrawWallTile(int col, int row) {
    float x = col * TILE, y = (GRID_H - 1 - row) * TILE;
    glColor3f(0.33f, 0.36f, 0.46f);  DrawQuad(x, y, TILE, TILE);
    glColor3f(0.46f, 0.50f, 0.62f);  DrawQuad(x, y + 7, TILE, 1);
    glColor3f(0.20f, 0.22f, 0.30f);  DrawQuad(x, y, TILE, 1);
    glColor3f(0.24f, 0.26f, 0.35f);  DrawQuad(x, y + 3, TILE, 1);
    float vx = (row & 1) ? 2.0f : 6.0f;
    DrawQuad(x + vx, y + 4, 1, 3);
    DrawQuad(x + 8 - vx, y + 1, 1, 2);
}

void BuildRoomBackground(const Room& room) {
    if (gBackgroundList != 0) glDeleteLists(gBackgroundList, 1);
    gBackgroundList = glGenLists(1);
    glNewList(gBackgroundList, GL_COMPILE);
    for (int r = 0; r < GRID_H; r++)
        for (int c = 0; c < GRID_W; c++) {
            char t = room.tiles[r][c];
            if (t == '#') DrawWallTile(c, r);
            else {
                DrawFloorTile(c, r);
                float x = c * TILE, y = (GRID_H - 1 - r) * TILE;
                if (t == 'C') DrawSprite8(SPR_CONSOLE, x, y);
                if (t == 'T') DrawSprite8(SPR_TUBE, x, y);
            }
        }
    glEndList();
}

/** Repeats an 8 x 8 sprite over a rectangle of tiles. */
static void FillSprite(const Sprite8& s, const Rect& r, float alpha = 1.0f, char sf = 0, char st = 0) {
    for (float y = 0; y < r.h - 0.1f; y += TILE)
        for (float x = 0; x < r.w - 0.1f; x += TILE)
            DrawSprite8(s, r.x + x, r.y + y, alpha, sf, st);
}

void DrawPlayer(const Player& p) {
    if (p.invuln > 0.0f && ((int)(p.invuln * 10.0f) % 2) == 0) return;   // blink after respawn
    float bob = p.moving ? 0.5f * fabsf(sinf(gGame.animTime * 12.0f)) : 0.0f;
    glPushMatrix();
        glTranslatef(p.x, p.y + bob, 0);
        DrawSmallLabRobot(p.facing, p.moving, gGame.animTime);
    glPopMatrix();
}

static void DrawLaser(const Laser& l, float roomTime, float animTime) {
    const Rect& r = l.r;
    float cx = r.x + r.w / 2;
    float t = fmodf(roomTime + l.phase, l.period);
    bool warn = !l.on && t > l.period - 0.4f;
    glColor3f(0.30f, 0.31f, 0.38f);                       // emitters
    DrawQuad(r.x + 1, r.y + r.h - 3, r.w - 2, 3);
    DrawQuad(r.x + 1, r.y, r.w - 2, 3);
    glColor3f(0.8f, 0.2f, 0.2f);
    DrawQuad(cx - 1, r.y + r.h - 2, 2, 1);  DrawQuad(cx - 1, r.y + 1, 2, 1);
    if (l.on) {
        float f = 0.75f + 0.25f * sinf(animTime * 40.0f);
        glColor4f(1.0f, 0.15f, 0.15f, 0.45f * f);  DrawQuad(cx - 3, r.y + 3, 6, r.h - 6);
        glColor3f(1.0f, 0.35f * f, 0.3f * f);       DrawQuad(cx - 1.5f, r.y + 3, 3, r.h - 6);
        glColor3f(1.0f, 0.9f, 0.9f);                DrawQuad(cx - 0.5f, r.y + 3, 1, r.h - 6);
    } else {
        glColor4f(warn ? 1.0f : 0.6f, warn ? 0.6f : 0.15f, 0.15f, warn ? 0.9f : 0.5f);
        for (float y = r.y + 4; y < r.y + r.h - 4; y += (warn ? 3.0f : 6.0f)) DrawQuad(cx - 0.5f, y, 1, 1);
    }
}

void DrawRoom(const Room& rm, float roomTime, float animTime) {
    glColor3f(0.03f, 0.04f, 0.07f);
    DrawQuad(0, 0, WORLD_W, WORLD_H);
    glCallList(gBackgroundList);

    for (size_t i = 0; i < rm.switches.size(); i++) {           // floor plates
        const Switch& s = rm.switches[i];
        FillSprite(SPR_PLATE, s.r, 1.0f, s.active ? 'b' : 0, 'c');
    }
    FillSprite((int)(animTime * 3.0f) % 2 ? SPR_EXIT2 : SPR_EXIT1, rm.exitRect);

    for (size_t i = 0; i < rm.keys.size(); i++) {
        if (rm.keys[i].taken) continue;
        float bob = sinf(animTime * 4.0f) * 1.0f;
        DrawSprite8(SPR_KEY, rm.keys[i].pos.x - 4, rm.keys[i].pos.y - 4 + bob);
    }
    for (size_t i = 0; i < rm.gates.size(); i++)
        FillSprite(SPR_GATE, rm.gates[i].r, rm.gates[i].open ? 0.18f : 1.0f);
    for (size_t i = 0; i < rm.doors.size(); i++)
        FillSprite(SPR_DOOR, rm.doors[i].r, rm.doors[i].open ? 0.18f : 1.0f);
    if (rm.finalGate.r.w > 0) {
        FillSprite(SPR_GATE, rm.finalGate.r, rm.finalGate.unlocked ? 0.18f : 1.0f,
                   rm.finalGate.unlocked ? 0 : 'p', rm.finalGate.unlocked ? 0 : 'y');
        if (!rm.finalGate.unlocked) {
            float pulse = 0.6f + 0.4f * sinf(animTime * 5.0f);
            glColor4f(0.25f, 0.90f, 1.0f, 0.35f * pulse);
            DrawQuad(rm.finalGate.r.x - 1, rm.finalGate.r.y - 1, rm.finalGate.r.w + 2, rm.finalGate.r.h + 2);
        }
    }
    for (size_t i = 0; i < rm.lasers.size(); i++) DrawLaser(rm.lasers[i], roomTime, animTime);
    for (size_t i = 0; i < rm.robots.size(); i++) {
        const PatrolRobot& rb = rm.robots[i];
        if (rb.state == 2 && rb.laserOn) {
            glColor4f(1.0f, 0.15f, 0.15f, 0.45f);
            glLineWidth(4.0f);
            glBegin(GL_LINES);
                glVertex2f(rb.pos.x, rb.pos.y);
                glVertex2f(rb.aimEnd.x, rb.aimEnd.y);
            glEnd();
            glColor3f(1.0f, 0.85f, 0.65f);
            glLineWidth(1.5f);
            glBegin(GL_LINES);
                glVertex2f(rb.pos.x, rb.pos.y);
                glVertex2f(rb.aimEnd.x, rb.aimEnd.y);
            glEnd();
            glLineWidth(1.0f);
            glColor3f(1.0f, 0.4f, 0.2f);
            DrawQuad(rb.aimEnd.x - 1.5f, rb.aimEnd.y - 1.5f, 3.0f, 3.0f);
        }
        DrawSprite8(((int)(animTime * 6.0f) % 2) ? SPR_ROBOT1 : SPR_ROBOT2, rb.pos.x - 4.0f, rb.pos.y - 4.0f);
        if (rb.state == 1) {
            DrawTextCentered("!", rb.pos.x, rb.pos.y + 7.0f, 1.0f, 1.0f, 0.9f, 0.2f);
        } else if (rb.state == 2) {
            DrawTextCentered("!", rb.pos.x, rb.pos.y + 7.0f, 1.0f, 1.0f, 0.25f, 0.25f);
        }
    }
}

void DrawWorld() {
    DrawRoom(gGame.room, gGame.roomTime, gGame.animTime);
    DrawPlayer(gGame.player);
}

static void DrawLowHealthBorder() {
    float pulse = 0.45f + 0.35f * sinf(gGame.animTime * 9.0f);
    glColor4f(0.95f, 0.08f, 0.08f, pulse);
    float b = 6.0f;
    DrawQuad(0, 0, WORLD_W, b);                 // bottom
    DrawQuad(0, WORLD_H - b, WORLD_W, b);       // top
    DrawQuad(0, b, b, WORLD_H - 2 * b);         // left
    DrawQuad(WORLD_W - b, b, b, WORLD_H - 2 * b);// right
}

void RenderFrame() {
    Game& g = gGame;
    switch (g.state) {
        case STATE_MENU:     DrawMenuScreen(); break;
        case STATE_SETTINGS: DrawSettingsScreen(); break;
        case STATE_HELP:     DrawHelpScreen(); break;
        case STATE_INTRO:    DrawWorld(); DrawHUD(); DrawIntroOverlay(); break;
        case STATE_PLAYING:  DrawWorld(); DrawHUD(); break;
        case STATE_PUZZLE:   DrawWorld(); DrawHUD(); DrawPuzzleOverlay(); break;
        case STATE_PAUSED:   DrawWorld(); DrawHUD(); DrawPauseOverlay(); break;
        case STATE_GAMEOVER: DrawWorld(); DrawHUD(); DrawGameOverScreen(); break;
        case STATE_WIN:      DrawWinScreen(); break;
    }
    if ((g.state == STATE_PLAYING || g.state == STATE_PUZZLE) &&
        g.player.health > 0.0f && g.player.health <= LOW_HEALTH_THRESHOLD) {
        DrawLowHealthBorder();
    }
    if (g.flashTimer > 0.0f) DrawOverlay(1.0f, 0.1f, 0.1f, g.flashTimer * 0.8f);
}
