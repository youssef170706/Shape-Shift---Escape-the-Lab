/*
headless_test.cpp - plays the game WITHOUT a window to verify rooms, puzzles,
patrol robot laser damage, health/hearts/respawn, scoring, and timer.
*/
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <vector>
#include "../src/Game.h"
#include "../src/Level.h"
#include "../src/Player.h"
#include "../src/Collision.h"
#include "../src/Audio.h"

// ---- stubs -------------------------------------------------------------
static bool gHeld[256]; static bool gL, gR, gU, gD;
bool InputHeld(char c) { return gHeld[(unsigned char)c]; }
bool InputLeft() { return gL; }  bool InputRight() { return gR; }
bool InputUp() { return gU; }    bool InputDown() { return gD; }
void BuildRoomBackground(const Room&) {}

// ---- helpers -----------------------------------------------------------
struct Step { float col, row; };
static float PX(float col) { return col * TILE + TILE / 2; }
static float PY(float row) { return (GRID_H - 1 - row) * TILE + TILE / 2; }

static int gFails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); gFails++; } } while (0)

static void ReleaseAll() { memset(gHeld, 0, sizeof(gHeld)); gL = gR = gU = gD = false; }

static bool WalkTo(const Step& s, int room, float maxSeconds = 25.0f) {
    const float dt = 0.016f;
    Player& p = gGame.player;
    float tx = PX(s.col), ty = PY(s.row);
    for (float t = 0; t < maxSeconds; t += dt) {
        if (gGame.state != STATE_PLAYING || gGame.roomIndex != room) return true;
        gGame.player.invuln = 99.0f;   // bot ignores patrol lasers while pathing
        ReleaseAll();
        if (p.x < tx - 0.8f) gR = true; else if (p.x > tx + 0.8f) gL = true;
        if (p.y < ty - 0.8f) gU = true; else if (p.y > ty + 0.8f) gD = true;
        UpdateGame(dt);
        if (fabsf(p.x - tx) <= 1.0f && fabsf(p.y - ty) <= 1.0f) return true;
    }
    ReleaseAll();
    return false;
}

static void SolveCurrentFinalPuzzle() {
    CHECK(gGame.nearFinalGate, "player should be near final gate");
    HandleKeyPress('e');
    CHECK(gGame.state == STATE_PUZZLE, "pressing E near final gate must open puzzle");
    CHECK(fabsf(gGame.puzzleTimer - 10.0f) < 0.01f, "puzzle timer must start at 10s");

    if (gGame.puzzleType == PUZZLE_LOGIC) {
        const LogicPuzzleData& lp = GetCurrentLogicPuzzle();
        for (int i = 0; i < 3; i++) SubmitPuzzleChoice(lp.order[i]);
    } else if (gGame.puzzleType == PUZZLE_MATH) {
        SubmitPuzzleChoice(GetCurrentMathPuzzle().correct);
    } else if (gGame.puzzleType == PUZZLE_SEQUENCE) {
        SubmitPuzzleChoice(GetCurrentSeqPuzzle().correct);
    } else {
        SubmitPuzzleChoice(GetCurrentPatternPuzzle().correct);
    }
    CHECK(gGame.state == STATE_PLAYING && gGame.room.finalGate.unlocked, "puzzle solution must unlock final gate");
}

static void PlayRoom(int room, const std::vector<Step>& beforeGate, const Step& exitStep) {
    printf("Room %d\n", room + 1);
    gGame.lives = START_LIVES;
    LoadLevel(room);
    SetState(STATE_PLAYING);
    for (size_t i = 0; i < beforeGate.size(); i++) {
        bool ok = WalkTo(beforeGate[i], room);
        CHECK(ok, "room %d step %d not reached (at %.1f,%.1f)", room + 1, (int)i, gGame.player.x, gGame.player.y);
        if (!ok) return;
    }
    SolveCurrentFinalPuzzle();
    bool exited = WalkTo(exitStep, room);
    CHECK(exited, "room %d exit not reached", room + 1);
}

int main() {
    InitGame();
    ReleaseAll();

    // 1. Settings volume & puzzle time limit defaults
    SetMasterVolume(0.75f);
    SetMusicVolume(0.50f);
    CHECK(fabsf(GetMasterVolume() - 0.75f) < 0.01f, "master volume setter");
    CHECK(fabsf(GetMusicVolume() - 0.50f) < 0.01f, "music volume setter");
    CHECK(fabsf(gGame.puzzleTimeLimit - 10.0f) < 0.01f, "initial puzzle solving time must be 10s");

    // 2. Test Patrol Robot detection, gradual laser damage, low health, heart loss, respawn, and Game Over
    {
        StartNewGame();
        SetState(STATE_PLAYING);
        // Move player right in front of Room 1's Patrol Robot with clear line of sight
        PatrolRobot& rb = gGame.room.robots[0];
        gGame.player.x = rb.pos.x;
        gGame.player.y = rb.pos.y + 24.0f;
        gGame.player.invuln = 0.0f;

        bool sawAlert = false, sawLaser = false, sawGradualDmg = false, sawLowHealth = false, sawRespawn = false;
        for (int i = 0; i < 400; i++) {
            UpdateGame(0.016f);
            if (rb.state == 1) sawAlert = true;
            if (rb.state == 2 && rb.laserOn) sawLaser = true;
            if (gGame.player.health < 100.0f && gGame.player.health > 0.0f) sawGradualDmg = true;
            if (gGame.player.health > 0.0f && gGame.player.health <= 20.0f) sawLowHealth = true;
            if (gGame.lives == 2) {
                sawRespawn = (fabsf(gGame.player.x - gGame.room.spawn.x) < 0.1f &&
                              fabsf(gGame.player.y - gGame.room.spawn.y) < 0.1f &&
                              fabsf(gGame.player.health - 100.0f) < 0.1f);
                break;
            }
        }
        CHECK(sawAlert, "patrol robot must detect player and enter alert state");
        CHECK(sawLaser, "patrol robot must attack with laser");
        CHECK(sawGradualDmg, "laser attack must gradually decrease health bar");
        CHECK(sawLowHealth, "health must pass through <= 20%% low-health zone");
        CHECK(sawRespawn, "losing a heart must restore health to 100%% and respawn at room start");

        // Losing remaining 2 hearts -> Game Over
        for (int h = 0; h < 2; h++) {
            gGame.player.x = rb.pos.x;
            gGame.player.y = rb.pos.y + 24.0f;
            gGame.player.invuln = 0.0f;
            for (int i = 0; i < 400 && gGame.state == STATE_PLAYING; i++) UpdateGame(0.016f);
        }
        CHECK(gGame.lives == 0 && gGame.state == STATE_GAMEOVER, "losing all 3 hearts must trigger GAMEOVER");
    }

    // 3. Test puzzle timeout and wrong-answer handling
    {
        StartNewGame();
        SetState(STATE_PLAYING);
        gGame.player.x = PX(32.0f); gGame.player.y = PY(5.5f);
        UpdateGame(0.016f);
        HandleKeyPress('e');
        CHECK(gGame.state == STATE_PUZZLE, "puzzle opened");
        int wrong = (GetCurrentMathPuzzle().correct + 1) % 4;
        SubmitPuzzleChoice(wrong);
        CHECK(gGame.state == STATE_PUZZLE && !gGame.room.finalGate.unlocked, "wrong answer must not unlock gate");
        for (int i = 0; i < 700 && gGame.state == STATE_PUZZLE; i++) UpdateGame(0.016f);
        CHECK(gGame.state == STATE_PLAYING && !gGame.room.finalGate.unlocked, "10s timeout must close puzzle without unlocking");
    }

    // 4. Full playthrough of all 4 rooms + all 4 puzzle types
    StartNewGame();
    // Room 1: Boot Room (Math)
    PlayRoom(0, { {12, 24}, {12, 6}, {12, 15.5f}, {20, 15.5f}, {27, 15.5f}, {27, 5.5f}, {31.8f, 5.5f} }, {34.5f, 5.5f});
    CHECK(gGame.roomIndex == 1 && gGame.state == STATE_INTRO, "room 1 not completed");

    // Room 2: Vent Corridor (Sequence)
    PlayRoom(1, { {6.5f, 20.5f}, {6.5f, 15.5f}, {18, 15.5f}, {18, 17.5f}, {33.5f, 17.5f}, {35, 17.5f},
                  {35, 24}, {35, 15}, {35, 10}, {33.8f, 10}, {33.8f, 5.5f} }, {36.5f, 5.5f});
    CHECK(gGame.roomIndex == 2 && gGame.state == STATE_INTRO, "room 2 not completed");

    // Room 3: Pipe Hall (Logic)
    PlayRoom(2, { {7.5f, 24}, {7.5f, 8}, {15, 8}, {31.5f, 8}, {31.5f, 22}, {28, 26},
                  {31, 24.5f}, {34.5f, 24.5f}, {34.5f, 23.5f}, {36.5f, 23.8f} }, {36.5f, 26.5f});
    CHECK(gGame.roomIndex == 3 && gGame.state == STATE_INTRO, "room 3 not completed");

    // Room 4: Slant Lab (Pattern Recognition)
    PlayRoom(3, { {6, 15.5f}, {18, 15.5f}, {34, 15.5f}, {35, 24}, {34.5f, 15}, {34.5f, 10.2f} }, {34.5f, 7.5f});
    CHECK(gGame.state == STATE_WIN, "room 4 not completed (state %d)", (int)gGame.state);

    // 5. Existing Score & Timer preservation check
    CHECK(gGame.score > 2000, "full 4-room run should award score, got %d", gGame.score);
    CHECK(gGame.totalTime > 1.0f, "totalTime timer must advance");
    CHECK(gGame.bestScore >= gGame.score, "bestScore must update on win");
    {
        StartNewGame(); SetState(STATE_PLAYING);
        int before = gGame.score;
        gGame.player.x = gGame.room.keys[0].pos.x; gGame.player.y = gGame.room.keys[0].pos.y;
        UpdateGame(0.016f);
        CHECK(gGame.score == before + 100, "key should give +100 (got %d)", gGame.score - before);
        HandleKeyPress('r');
        CHECK(gGame.score == before, "restarting room must revert roomScore");
    }

    printf(gFails ? "\n%d CHECK(S) FAILED\n" : "\nALL LOGIC CHECKS PASSED\n", gFails);
    return gFails ? 1 : 0;
}
