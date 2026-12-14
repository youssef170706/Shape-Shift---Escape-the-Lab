/*
headless_test.cpp - plays the game WITHOUT a window to check the puzzles.
It links only the logic modules (Game, Level, Player, Collision) and replaces
input/rendering with stubs. A tiny "bot" walks waypoints and holds the same
keys a player would. Hazards are switched off (invulnerability) because the
bot cannot dodge; this test checks geometry, tolerances and progression.
Build/run:  see README ("Developer test") .
*/
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include "../src/Game.h"
#include "../src/Level.h"
#include <stdio.h>
#include "../src/Player.h"
#include "../src/Collision.h"

// ---- stubs -------------------------------------------------------------
static bool gHeld[256]; static bool gL, gR, gU, gD;
bool InputHeld(char c) { return gHeld[(unsigned char)c]; }
bool InputLeft() { return gL; }  bool InputRight() { return gR; }
bool InputUp() { return gU; }    bool InputDown() { return gD; }
void BuildRoomBackground(const Room&) {}

// ---- helpers -----------------------------------------------------------
struct Step { float col, row; float rot, scale, shear; int flip; };   // target tile coords + wanted shape
static float PX(float col) { return col * TILE + TILE / 2; }
static float PY(float row) { return (GRID_H - 1 - row) * TILE + TILE / 2; }

static int  gFails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); gFails++; } } while (0)

static void ReleaseAll() { memset(gHeld, 0, sizeof(gHeld)); gL = gR = gU = gD = false; }

// returns true when the step target (position + shape) is reached
static bool RunStep(const Step& s, int room, float maxSeconds = 25.0f) {
    const float dt = 0.016f;
    Player& p = gGame.player;
    float tx = PX(s.col), ty = PY(s.row);
    for (float t = 0; t < maxSeconds; t += dt) {
        if (gGame.state != STATE_PLAYING || gGame.roomIndex != room) return true;   // room finished
        gGame.player.invuln = 99.0f;                                              // ignore hazards
        ReleaseAll();
        // shape
        float dr = s.rot - p.rot;  while (dr > 180) dr -= 360;  while (dr < -180) dr += 360;
        if (dr > 1.5f) gHeld['e'] = true; else if (dr < -1.5f) gHeld['q'] = true;
        if (p.scale < s.scale - 0.02f) gHeld['x'] = true; else if (p.scale > s.scale + 0.02f) gHeld['z'] = true;
        if (p.shear < s.shear - 0.02f) gHeld['v'] = true; else if (p.shear > s.shear + 0.02f) gHeld['c'] = true;
        if (s.flip >= 0 && p.flip != (s.flip == 1)) HandleKeyPress('f');
        // movement
        if (p.x < tx - 0.8f) gR = true; else if (p.x > tx + 0.8f) gL = true;
        if (p.y < ty - 0.8f) gU = true; else if (p.y > ty + 0.8f) gD = true;
        UpdateGame(dt);
        bool shapeOk = fabsf(dr) <= 2.0f && fabsf(p.scale - s.scale) <= 0.03f && fabsf(p.shear - s.shear) <= 0.03f &&
                       (s.flip < 0 || p.flip == (s.flip == 1));
        if (fabsf(p.x - tx) <= 1.0f && fabsf(p.y - ty) <= 1.0f && shapeOk) return true;
    }
    ReleaseAll();
    return false;
}

static void PlayRoom(int room, const std::vector<Step>& steps) {
    printf("Room %d\n", room + 1);
    gGame.lives = 3;
    LoadLevel(room);
    SetState(STATE_PLAYING);
    for (size_t i = 0; i < steps.size(); i++) {
        bool ok = RunStep(steps[i], room);
        if (gGame.roomIndex != room || gGame.state != STATE_PLAYING) break;
        CHECK(ok, "step %d not reached (target %.1f,%.1f; stuck at x=%.1f y=%.1f rot=%.0f scale=%.2f shear=%.2f)",
              (int)i, steps[i].col, steps[i].row, gGame.player.x, gGame.player.y,
              gGame.player.rot, gGame.player.scale, gGame.player.shear);
        if (!ok) return;
    }
}

#define S(c, r)                 { c, r, 0, 1, 0, -1 }
#define SS(c, r, rot, sc, sh, fl) { c, r, rot, sc, sh, fl }

int main() {
    InitGame();
    ReleaseAll();

    // Basic sanity: default shape cannot enter a 16-wide vertical shaft, can enter a 16-tall corridor.
    {
        Room rm; LoadRoom(rm, 2);
        Player p; ResetPlayer(p, rm);
        p.x = PX(7.5f) ; p.y = PY(14.5f);              // inside shaft 1 (cols 7-8, 16 wide)
        CHECK(PlayerHitsSolid(p, rm), "default shape must NOT fit the 16-wide shaft");
        p.rot = 90;  CHECK(!PlayerHitsSolid(p, rm), "shape rotated 90 deg must fit the shaft");
        p.rot = 70;  CHECK(PlayerHitsSolid(p, rm), "70 deg should still be too wide");
        p.rot = 80;  CHECK(!PlayerHitsSolid(p, rm), "80 deg should fit");
        LoadRoom(rm, 1);
        ResetPlayer(p, rm);
        p.x = PX(29.5f); p.y = PY(18);                 // vent tunnel (8 units tall)
        CHECK(PlayerHitsSolid(p, rm), "default shape must NOT fit the vent");
        p.scale = 0.8f;  CHECK(!PlayerHitsSolid(p, rm), "scale 0.8 must fit the vent");
        // shear puzzle: both plates need shear > 0.4 (and neither works with the default shape)
        LoadRoom(rm, 3);
        ResetPlayer(p, rm);
        p.y = PY(15.5f);
        bool solvedPlain = false, solvedSheared = false;
        for (float x = 100; x < 220; x += 0.5f) {
            p.x = x;
            p.shear = 0;
            if (PlayerOverlapsRect(p, rm.switches[0].r) && PlayerOverlapsRect(p, rm.switches[1].r)) solvedPlain = true;
            p.shear = 1.0f;
            if (PlayerOverlapsRect(p, rm.switches[0].r) && PlayerOverlapsRect(p, rm.switches[1].r)) solvedSheared = true;
        }
        CHECK(!solvedPlain, "plates must NOT be reachable without shear");
        CHECK(solvedSheared, "plates must be reachable with shear");
    }

    // Room 1: key, door, laser, portal
    PlayRoom(0, { S(12, 24), S(12, 6), S(12, 15.5f), S(20, 15.5f), S(27, 15.5f), S(27, 7), S(34.5f, 5.5f) });
    CHECK(gGame.roomIndex == 1 && gGame.state == STATE_INTRO, "room 1 not completed");

    // Room 2: grow on the plate, shrink for the vent, key, door, portal
    PlayRoom(1, { SS(6.5f, 20.5f, 0, 1.6f, 0, -1), SS(6.5f, 10, 0, 0.5f, 0, -1), SS(12, 15.5f, 0, 0.5f, 0, -1),
                  SS(18, 15.5f, 0, 0.5f, 0, -1), SS(19, 20, 0, 0.5f, 0, -1), SS(25, 20, 0, 0.5f, 0, -1),
                  SS(25, 18, 0, 0.5f, 0, -1), SS(33, 18, 0, 0.5f, 0, -1), SS(35, 18, 0, 0.5f, 0, -1),
                  SS(35, 24, 0, 0.5f, 0, -1), SS(35, 15, 0, 0.5f, 0, -1), SS(35, 6, 0, 0.5f, 0, -1) });
    CHECK(gGame.roomIndex == 2 && gGame.state == STATE_INTRO, "room 2 not completed");

    // Room 3: rotate to enter shafts
    PlayRoom(2, { SS(7.5f, 24, 90, 1, 0, -1), SS(7.5f, 8, 90, 1, 0, -1), SS(12, 7, 0, 1, 0, -1), SS(30, 7, 0, 1, 0, -1),
                  SS(31.5f, 7, 90, 1, 0, -1), SS(31.5f, 22, 90, 1, 0, -1), SS(30, 26, 0, 1, 0, -1), SS(29, 26, 0, 1, 0, -1),
                  SS(28, 26, 0, 1, 0, -1), SS(31, 24.5f, 0, 1, 0, -1), SS(36, 24.5f, 0, 1, 0, -1), SS(36.5f, 26.5f, 0, 1, 0, -1) });
    CHECK(gGame.roomIndex == 3 && gGame.state == STATE_INTRO, "room 3 not completed");

    // Room 4: shear to hit both plates, then unshear for the door
    PlayRoom(3, { S(6, 15.5f), S(13, 15.5f), SS(18.2f, 15.5f, 0, 1, 1.0f, -1), S(24, 15.5f), S(29, 15.5f), S(34, 15.5f),
                  S(34, 24), S(34, 15), S(34, 8) });
    CHECK(gGame.roomIndex == 4 && gGame.state == STATE_INTRO, "room 4 not completed");

    // Room 5: flip / unflip / flip on the three scanners
    PlayRoom(4, { SS(5.5f, 18.5f, 0, 1, 0, 1), S(8, 14.5f), SS(11, 14.5f, 0, 1, 0, 1), SS(14.5f, 14.5f, 0, 1, 0, 0),
                  SS(14.5f, 18.5f, 0, 1, 0, 0), SS(18, 14.5f, 0, 1, 0, 0), SS(21, 14.5f, 0, 1, 0, 0),
                  SS(24.5f, 18.5f, 0, 1, 0, 1), SS(27, 14.5f, 0, 1, 0, 1), SS(31, 14.5f, 0, 1, 0, 1), SS(35, 14.5f, 0, 1, 0, 1),
                  SS(35, 20, 0, 1, 0, 1), SS(35, 15, 0, 1, 0, 1), SS(35, 9.5f, 0, 1, 0, 1) });
    CHECK(gGame.roomIndex == 5 && gGame.state == STATE_INTRO, "room 5 not completed");

    // Room 6: everything
    PlayRoom(5, { SS(6.5f, 25, 90, 1, 0, 0), SS(6.5f, 14, 90, 1, 0, 0), SS(6.5f, 9, 90, 1, 0, 0), SS(11, 9, 0, 1.6f, 0, 0),
                  SS(10.5f, 8.5f, 0, 1.6f, 0, 0), SS(16, 8, 0, 0.5f, 0, 0), SS(24, 8, 0, 0.5f, 0, 0), SS(30, 8, 0, 0.5f, 0, 0),
                  SS(31.5f, 10, 0, 0.5f, 0, 0), SS(35.5f, 8, 0, 0.5f, 0, 0), SS(35.5f, 14, 90, 0.5f, 0, 0),
                  SS(35.5f, 24, 90, 0.5f, 0, 0), SS(33, 24.5f, 0, 1, 0, 0), SS(22, 24.5f, 0, 1, 0, 0),
                  SS(18.2f, 24.5f, 0, 1, 1.0f, 0), SS(16, 24.5f, 0, 1, 0, 0), SS(12.5f, 24.5f, 0, 1, 0, 1),
                  SS(9, 24.5f, 0, 1, 0, 1), SS(7.5f, 22.5f, 0, 1, 0, 1), SS(3.5f, 22.5f, 0, 1, 0, 1) });
    CHECK(gGame.state == STATE_WIN, "final room not completed (state %d)", (int)gGame.state);

    // scoring sanity
    CHECK(gGame.score > 3000, "score after a full run should be large, got %d", gGame.score);
    CHECK(gGame.bestScore >= gGame.score, "best score must be updated on victory (best %d, score %d)", gGame.bestScore, gGame.score);
    {   // restarting a room must not let the player farm points
        StartNewGame(); SetState(STATE_PLAYING);
        int before = gGame.score;
        gGame.player.x = gGame.room.keys[0].pos.x; gGame.player.y = gGame.room.keys[0].pos.y;
        UpdateGame(0.016f);
        CHECK(gGame.score == before + 100, "key should give +100 (got %d)", gGame.score - before);
        HandleKeyPress('r');
        CHECK(gGame.score == before, "restarting the room must remove the room's points");
    }

    printf(gFails ? "\n%d CHECK(S) FAILED\n" : "\nALL LOGIC CHECKS PASSED\n", gFails);
    return gFails ? 1 : 0;
}
