#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Game.h"
#include "Level.h"
#include "Player.h"
#include "Collision.h"
#include "Input.h"
#include "Render.h"
#include "Audio.h"

Game gGame;

/* ----- scoring rules (preserved unchanged) ----- */
static const int SCORE_KEY = 100, SCORE_DOOR = 150, SCORE_GATE = 100;
static const int SCORE_ROOM = 500, SCORE_LIFE_LEFT = 200, SCORE_DEATH = 100;
static const float PAR_TIME = 90.0f;           // seconds; each second under par is worth 5 points
static const char* HIGHSCORE_FILE = "highscore.txt";

/* ----- puzzle banks ----- */
static const MathPuzzleData MATH_BANK[] = {
    { "12 + 8 * 2 = ?",     { "40", "28", "32", "20" }, 1 },
    { "(15 - 3) / 4 = ?",   { "3",  "4",  "12", "6"  }, 0 },
    { "7 * 6 - 10 = ?",     { "24", "42", "32", "36" }, 2 },
    { "9 + 4 * 5 = ?",      { "65", "29", "25", "45" }, 1 },
    { "36 / 6 + 7 = ?",     { "13", "11", "4",  "15" }, 0 },
    { "5 * 5 - 9 = ?",      { "14", "20", "15", "16" }, 3 }
};
static const int MATH_COUNT = (int)(sizeof(MATH_BANK) / sizeof(MATH_BANK[0]));

static const SeqPuzzleData SEQ_BANK[] = {
    { "2, 4, 8, 16, ?",      { "18", "24", "32", "20" }, 2 },
    { "1, 4, 9, 16, ?",      { "20", "25", "24", "32" }, 1 },
    { "3, 6, 12, 24, ?",     { "48", "36", "30", "42" }, 0 },
    { "1, 1, 2, 3, 5, ?",    { "7",  "9",  "6",  "8"  }, 3 },
    { "5, 10, 7, 14, 11, ?", { "18", "22", "15", "20" }, 1 }
};
static const int SEQ_COUNT = (int)(sizeof(SEQ_BANK) / sizeof(SEQ_BANK[0]));

static const LogicPuzzleData LOGIC_BANK[] = {
    {
        { "1) BLUE NEEDS RED POWER FIRST",
          "2) GREEN ONLY RUNS AFTER BLUE",
          "3) START WITH THE RED BREAKER" },
        { 0, 1, 2 }   // RED -> BLUE -> GREEN
    },
    {
        { "1) GREEN MUST RUN BEFORE RED",
          "2) BLUE SWITCH IS ALWAYS LAST",
          "3) DO NOT START WITH RED" },
        { 2, 0, 1 }   // GREEN -> RED -> BLUE
    },
    {
        { "1) BLUE ACTIVATES BEFORE RED",
          "2) GREEN IS LAST IN SEQUENCE",
          "3) RED IS BETWEEN BLUE AND GREEN" },
        { 1, 0, 2 }   // BLUE -> RED -> GREEN
    }
};
static const int LOGIC_COUNT = (int)(sizeof(LOGIC_BANK) / sizeof(LOGIC_BANK[0]));

// 3x3 pattern recognition grids (values: 0=empty, 1=cyan, 2=yellow)
static const PatternPuzzleData PATTERN_BANK[] = {
    {   // Clockwise rotating corner block: TL -> TR -> BR -> ? (BL)
        {
            { 1,1,0, 1,0,0, 0,0,0 },
            { 0,1,1, 0,0,1, 0,0,0 },
            { 0,0,0, 0,0,1, 0,1,1 }
        },
        {
            { 1,1,0, 1,0,0, 0,0,0 },
            { 0,0,0, 1,0,0, 1,1,0 },   // correct (BL)
            { 0,1,0, 1,1,1, 0,1,0 },
            { 0,0,0, 0,0,1, 0,1,1 }
        },
        1
    },
    {   // Expanding horizontal bar from top row down: row0 -> row0+1 -> row0+1+2 -> wait: shifting bar row0 -> row1 -> row2 -> ? (row0) or growing
        // Step 0: top row; Step 1: top+mid; Step 2: all 3? Better: vertical column shifting left->mid->right, then center cross!
        // Let's do clear diagonal growth: 1 dot -> 2 dots -> 3 dots -> ? (4-dot / full X or shifted)
        // Even clearer: bar shifting down: row 0 -> row 1 -> row 2 -> ? wait: row 0, col 0 -> col 1 -> col 2 -> ? (center cross or alternating)
        // Pattern: 1 corner, 2 corners, 3 corners -> 4 corners!
        {
            { 2,0,0, 0,1,0, 0,0,0 },
            { 2,0,2, 0,1,0, 0,0,0 },
            { 2,0,2, 0,1,0, 0,0,2 }
        },
        {
            { 2,0,2, 0,1,0, 2,0,2 },   // correct (all 4 corners + center)
            { 0,2,0, 2,1,2, 0,2,0 },
            { 2,2,2, 0,1,0, 0,0,0 },
            { 2,0,0, 0,1,0, 2,0,2 }
        },
        0
    },
    {   // Alternating shapes: Cross -> Ring -> Cross -> ? (Ring)
        {
            { 0,1,0, 1,1,1, 0,1,0 },
            { 2,2,2, 2,0,2, 2,2,2 },
            { 0,1,0, 1,1,1, 0,1,0 }
        },
        {
            { 0,1,0, 1,1,1, 0,1,0 },
            { 1,1,1, 0,0,0, 1,1,1 },
            { 2,2,2, 2,0,2, 2,2,2 },   // correct (Ring)
            { 2,0,2, 0,2,0, 2,0,2 }
        },
        2
    }
};
static const int PATTERN_COUNT = (int)(sizeof(PATTERN_BANK) / sizeof(PATTERN_BANK[0]));

const MathPuzzleData& GetCurrentMathPuzzle() {
    return MATH_BANK[(gGame.puzzleIndex % MATH_COUNT + MATH_COUNT) % MATH_COUNT];
}
const SeqPuzzleData& GetCurrentSeqPuzzle() {
    return SEQ_BANK[(gGame.puzzleIndex % SEQ_COUNT + SEQ_COUNT) % SEQ_COUNT];
}
const LogicPuzzleData& GetCurrentLogicPuzzle() {
    return LOGIC_BANK[(gGame.puzzleIndex % LOGIC_COUNT + LOGIC_COUNT) % LOGIC_COUNT];
}
const PatternPuzzleData& GetCurrentPatternPuzzle() {
    return PATTERN_BANK[(gGame.puzzleIndex % PATTERN_COUNT + PATTERN_COUNT) % PATTERN_COUNT];
}

static void AddScore(int n) { gGame.score += n; gGame.roomScore += n; }

static void LoadBest() {
    FILE* f = fopen(HIGHSCORE_FILE, "r");
    if (!f) return;
    int v = 0;
    if (fscanf(f, "%d", &v) == 1 && v > 0) gGame.bestScore = v;
    fclose(f);
}

static void UpdateBest() {
    if (gGame.score > gGame.bestScore) {
        gGame.bestScore = gGame.score;
        FILE* f = fopen(HIGHSCORE_FILE, "w");
        if (f) { fprintf(f, "%d\n", gGame.bestScore); fclose(f); }
    }
}

/* ------------------------------------------------------------------ */
/* State helpers                                                       */
/* ------------------------------------------------------------------ */
void ShowMessage(const char* text) {
    snprintf(gGame.msg, sizeof(gGame.msg), "%s", text);
    gGame.msgTimer = 2.2f;
}

void SetState(GameState s) {
    gGame.state = s;
    gGame.menuSel = 0;
    if (s == STATE_INTRO) gGame.stateTimer = 4.0f;
    // Background music starts ONLY when gameplay begins (never in Main Menu or Lobby/Intro)
    switch (s) {
        case STATE_PLAYING:
        case STATE_PUZZLE:
        case STATE_PAUSED:
            SetMusic(MUSIC_GAME);
            break;
        case STATE_SETTINGS:
            SetMusic(gGame.settingsReturnState == STATE_PAUSED ? MUSIC_GAME : MUSIC_NONE);
            break;
        default:
            SetMusic(MUSIC_NONE);
            break;
    }
}

void InitGame() {
    gGame.state = STATE_MENU;
    gGame.settingsReturnState = STATE_MENU;
    gGame.roomIndex = 0;
    gGame.lives = START_LIVES; gGame.deaths = 0;
    gGame.score = gGame.roomScore = gGame.bestScore = 0;
    gGame.totalTime = gGame.roomTime = gGame.animTime = 0.0f;
    gGame.stateTimer = gGame.msgTimer = gGame.flashTimer = 0.0f;
    gGame.bumpTimer = gGame.damageSfxTimer = gGame.lowHealthWarnTimer = 0.0f;
    gGame.nearFinalGate = false;
    gGame.puzzleType = PUZZLE_MATH;
    gGame.puzzleTimeLimit = PUZZLE_TIME_LIMIT;
    gGame.puzzleTimer = PUZZLE_TIME_LIMIT;
    gGame.puzzleIndex = 0;
    gGame.puzzleSel = 0;
    gGame.logicEntered[0] = gGame.logicEntered[1] = gGame.logicEntered[2] = -1;
    gGame.logicStep = 0;
    gGame.puzzleErrorTimer = 0.0f;
    gGame.msg[0] = 0; gGame.menuSel = 0; gGame.settingsSel = 0;
    LoadBest();
    LoadRoom(gGame.room, 0);
    ResetPlayer(gGame.player, gGame.room);
    BuildRoomBackground(gGame.room);
    SetMusic(MUSIC_NONE);
}

void RestartRoom() {
    Game& g = gGame;
    g.score -= g.roomScore;                     // points earned in this room are lost on reset (no farming)
    if (g.score < 0) g.score = 0;
    g.roomScore = 0;
    LoadRoom(g.room, g.roomIndex);
    ResetPlayer(g.player, g.room);
    g.roomTime = 0.0f;
    g.lowHealthWarnTimer = 0.0f;
    g.damageSfxTimer = 0.0f;
    g.nearFinalGate = false;
    BuildRoomBackground(g.room);
}

void LoadLevel(int index) {
    gGame.roomIndex = index;
    gGame.roomScore = 0;                        // points of the previous room are now banked
    RestartRoom();
    gGame.msgTimer = 0.0f;
    SetState(STATE_INTRO);
}

void StartNewGame() {
    gGame.lives = START_LIVES; gGame.deaths = 0;
    gGame.totalTime = 0.0f; gGame.score = 0;
    LoadLevel(0);
}

static void CompleteRoom() {
    Game& g = gGame;
    int timeBonus = (int)fmaxf(0.0f, PAR_TIME - g.roomTime) * 5;
    int bonus = SCORE_ROOM + timeBonus;
    AddScore(bonus);
    char buf[64];
    snprintf(buf, sizeof(buf), "ROOM CLEAR! +%d (TIME BONUS %d)", bonus, timeBonus);
    if (g.roomIndex >= ROOM_COUNT - 1) {
        AddScore(SCORE_LIFE_LEFT * g.lives);    // bonus for every life you still have
        UpdateBest();
        SetState(STATE_WIN);
        PlaySfx(SND_WIN);
    } else {
        LoadLevel(g.roomIndex + 1);
        ShowMessage(buf);
        PlaySfx(SND_ROOM_DONE);
    }
}

static void LoseHeart() {
    Game& g = gGame;
    g.lives--;
    g.deaths++;
    g.flashTimer = 0.5f;
    g.lowHealthWarnTimer = 0.0f;
    PlaySfx(SND_LOSE_HEART);
    g.score -= SCORE_DEATH;
    if (g.score < 0) g.score = 0;

    if (g.lives <= 0) {
        g.score -= g.roomScore;
        if (g.score < 0) g.score = 0;
        UpdateBest();
        SetState(STATE_GAMEOVER);
        PlaySfx(SND_GAMEOVER);
        return;
    }

    // Restore Health and respawn player at the starting point of the same room
    g.player.x = g.room.spawn.x;
    g.player.y = g.room.spawn.y;
    g.player.health = MAX_HEALTH;
    g.player.invuln = 1.5f;
    g.player.moving = false;
    for (size_t i = 0; i < g.room.robots.size(); i++) {
        PatrolRobot& rb = g.room.robots[i];
        rb.pos = rb.a;
        rb.dir = 1;
        rb.state = 0;
        rb.stateTimer = 0.0f;
        rb.laserOn = false;
        rb.hitPlayer = false;
    }
    ShowMessage("HEART LOST! HEALTH RESTORED - RESPAWNED");
}

static void ApplyLaserDamage(float amount) {
    Game& g = gGame;
    Player& p = g.player;
    if (p.invuln > 0.0f || amount <= 0.0f) return;

    bool wasLow = (p.health <= LOW_HEALTH_THRESHOLD);
    p.health -= amount;
    g.flashTimer = 0.14f;
    if (g.damageSfxTimer <= 0.0f) {
        PlaySfx(SND_DAMAGE);
        g.damageSfxTimer = 0.35f;
    }
    if (!wasLow && p.health > 0.0f && p.health <= LOW_HEALTH_THRESHOLD) {
        PlaySfx(SND_LOW_HEALTH);
        g.lowHealthWarnTimer = 0.85f;
    }
    if (p.health <= 0.0f) {
        p.health = 0.0f;
        LoseHeart();
    }
}

/* ------------------------------------------------------------------ */
/* Patrol Robot AI & Laser Attacks                                     */
/* ------------------------------------------------------------------ */
static int FacingFromDelta(float dx, float dy) {
    if (fabsf(dx) >= fabsf(dy)) return dx >= 0.0f ? 3 : 2;
    return dy >= 0.0f ? 1 : 0;
}

static void UpdatePatrolRobots(float dt) {
    Game& g = gGame;
    Room& rm = g.room;
    Player& p = g.player;
    Vec2 pCenter = { p.x, p.y };

    for (size_t i = 0; i < rm.robots.size(); i++) {
        PatrolRobot& rb = rm.robots[i];
        float pdx = p.x - rb.pos.x;
        float pdy = p.y - rb.pos.y;
        float pdist = sqrtf(pdx * pdx + pdy * pdy);
        bool canSee = (p.invuln <= 0.0f) && (pdist <= ENEMY_DETECT_RANGE) && LineOfSightClear(rb.pos, pCenter, rm);

        if (rb.state == 0) {
            // Patrol between a and b
            Vec2 target = (rb.dir > 0) ? rb.b : rb.a;
            float dx = target.x - rb.pos.x;
            float dy = target.y - rb.pos.y;
            float dist = sqrtf(dx * dx + dy * dy);
            float step = rb.speed * dt;
            if (dist <= step || dist < 0.01f) {
                rb.pos = target;
                rb.dir = -rb.dir;
            } else {
                rb.pos.x += (dx / dist) * step;
                rb.pos.y += (dy / dist) * step;
                rb.facing = FacingFromDelta(dx, dy);
            }
            rb.laserOn = false;
            rb.hitPlayer = false;

            if (canSee) {
                rb.state = 1;
                rb.stateTimer = 0.35f;
                rb.facing = FacingFromDelta(pdx, pdy);
                PlaySfx(SND_ENEMY_DETECT);
            }
        } else if (rb.state == 1) {
            // Brief alert telegraph before laser fires
            rb.facing = FacingFromDelta(pdx, pdy);
            rb.stateTimer -= dt;
            rb.laserOn = false;
            rb.hitPlayer = false;
            if (!canSee && pdist > ENEMY_DETECT_RANGE * 1.15f) {
                rb.state = 0;
            } else if (rb.stateTimer <= 0.0f) {
                rb.state = 2;
                rb.stateTimer = 1.1f;
                rb.fireTimer = 0.0f;
            }
        } else {
            // Attack state: aim and fire laser toward player
            rb.facing = FacingFromDelta(pdx, pdy);
            if (canSee) rb.stateTimer = 1.1f;
            else rb.stateTimer -= dt;

            float len = pdist > 0.001f ? pdist : 1.0f;
            Vec2 dir = { pdx / len, pdy / len };
            bool hit = false;
            rb.aimEnd = CastLaserRay(rb.pos, dir, ENEMY_LASER_RANGE, rm, p, hit);
            rb.laserOn = true;
            rb.hitPlayer = hit;

            rb.fireTimer -= dt;
            if (rb.fireTimer <= 0.0f) {
                PlaySfx(SND_ENEMY_LASER);
                rb.fireTimer = 0.40f;
            }
            if (hit && p.invuln <= 0.0f) {
                ApplyLaserDamage(LASER_DAMAGE_RATE * dt);
                if (g.state != STATE_PLAYING) return;
            }
            if (rb.stateTimer <= 0.0f || pdist > ENEMY_LASER_RANGE * 1.15f) {
                rb.state = 0;
                rb.laserOn = false;
                rb.hitPlayer = false;
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Final Gate Puzzles                                                  */
/* ------------------------------------------------------------------ */
void OpenFinalPuzzle() {
    Game& g = gGame;
    if (g.room.finalGate.unlocked) return;
    g.puzzleType = g.room.finalGate.puzzleType;
    g.puzzleTimer = g.puzzleTimeLimit;
    g.puzzleSel = 0;
    g.puzzleErrorTimer = 0.0f;
    g.logicStep = 0;
    g.logicEntered[0] = g.logicEntered[1] = g.logicEntered[2] = -1;
    SetState(STATE_PUZZLE);
}

void SubmitPuzzleChoice(int choice) {
    Game& g = gGame;
    if (g.state != STATE_PUZZLE) return;

    if (g.puzzleType == PUZZLE_LOGIC) {
        if (choice < 0 || choice > 2) return;
        const LogicPuzzleData& lp = GetCurrentLogicPuzzle();
        if (choice == lp.order[g.logicStep]) {
            g.logicEntered[g.logicStep] = choice;
            g.logicStep++;
            PlaySfx(SND_PLATE);
            if (g.logicStep >= 3) {
                PlaySfx(SND_PUZZLE_OK);
                g.room.finalGate.unlocked = true;
                AddScore(SCORE_GATE);
                SetState(STATE_PLAYING);
                ShowMessage("FINAL GATE UNLOCKED +100");
            }
        } else {
            PlaySfx(SND_PUZZLE_WRONG);
            g.puzzleErrorTimer = 0.45f;
            g.logicStep = 0;
            g.logicEntered[0] = g.logicEntered[1] = g.logicEntered[2] = -1;
        }
        return;
    }

    if (choice < 0 || choice > 3) return;
    int correct = 0;
    if (g.puzzleType == PUZZLE_MATH)          correct = GetCurrentMathPuzzle().correct;
    else if (g.puzzleType == PUZZLE_SEQUENCE) correct = GetCurrentSeqPuzzle().correct;
    else                                      correct = GetCurrentPatternPuzzle().correct;

    if (choice == correct) {
        PlaySfx(SND_PUZZLE_OK);
        g.room.finalGate.unlocked = true;
        AddScore(SCORE_GATE);
        SetState(STATE_PLAYING);
        ShowMessage("FINAL GATE UNLOCKED +100");
    } else {
        PlaySfx(SND_PUZZLE_WRONG);
        g.puzzleErrorTimer = 0.45f;
    }
}

/* ------------------------------------------------------------------ */
/* Gameplay                                                            */
/* ------------------------------------------------------------------ */
static void UpdateInteractions(float dt) {
    Game& g = gGame; Room& rm = g.room; Player& p = g.player;
    Vec2 poly[4];
    GetPlayerPolygon(p, poly);

    // keys
    for (size_t i = 0; i < rm.keys.size(); i++) {
        KeyItem& k = rm.keys[i];
        if (k.taken) continue;
        Rect kr = { k.pos.x - 3, k.pos.y - 3, 6, 6 };
        if (PolyRectOverlap(poly, kr)) {
            k.taken = true; p.keys++; AddScore(SCORE_KEY);
            ShowMessage("KEY COLLECTED +100"); PlaySfx(SND_KEY);
        }
    }
    // key doors: touching one with a key opens it
    Rect b; PolyBounds(poly, b);
    b.x -= 1.5f; b.y -= 1.5f; b.w += 3.0f; b.h += 3.0f;
    for (size_t i = 0; i < rm.doors.size(); i++) {
        KeyDoor& d = rm.doors[i];
        if (!d.open && p.keys > 0 && RectsOverlap(b, d.r)) {
            d.open = true; p.keys--; AddScore(SCORE_DOOR);
            ShowMessage("DOOR UNLOCKED +150"); PlaySfx(SND_DOOR);
        }
    }
    // switches and gates
    for (size_t i = 0; i < rm.switches.size(); i++) {
        bool was = rm.switches[i].active;
        rm.switches[i].active = PlayerOverlapsRect(p, rm.switches[i].r);
        if (!was && rm.switches[i].active) PlaySfx(SND_PLATE);
    }
    for (size_t gi = 0; gi < rm.gates.size(); gi++) {
        Gate& gt = rm.gates[gi];
        if (gt.open) continue;
        int total = 0, active = 0;
        for (size_t i = 0; i < rm.switches.size(); i++)
            if (rm.switches[i].target == gt.id) { total++; if (rm.switches[i].active) active++; }
        if (total > 0 && active == total) {
            gt.open = true; AddScore(SCORE_GATE);
            ShowMessage("GATE OPENED +100"); PlaySfx(SND_GATE);
        }
    }
    // check proximity to final gate
    g.nearFinalGate = false;
    if (!rm.finalGate.unlocked && rm.finalGate.r.w > 0) {
        Rect fgZone = { rm.finalGate.r.x - 8.0f, rm.finalGate.r.y - 8.0f,
                        rm.finalGate.r.w + 16.0f, rm.finalGate.r.h + 16.0f };
        g.nearFinalGate = PolyRectOverlap(poly, fgZone);
    }

    // static lasers blink
    for (size_t i = 0; i < rm.lasers.size(); i++) {
        Laser& l = rm.lasers[i];
        l.on = fmodf(g.roomTime + l.phase, l.period) < l.onTime;
        if (l.on && p.invuln <= 0.0f) {
            Rect beam = { l.r.x + 2, l.r.y, l.r.w - 4, l.r.h };
            if (PlayerOverlapsRect(p, beam)) {
                ApplyLaserDamage(STATIC_LASER_DPS * dt);
                if (g.state != STATE_PLAYING) return;
            }
        }
    }

    // patrol robots
    UpdatePatrolRobots(dt);
    if (g.state != STATE_PLAYING) return;

    // exit portal
    if (PlayerOverlapsRect(p, rm.exitRect)) CompleteRoom();
}

static void UpdatePlaying(float dt) {
    Game& g = gGame; Player& p = g.player; Room& rm = g.room;
    g.totalTime += dt; g.roomTime += dt;
    if (g.msgTimer > 0.0f) g.msgTimer -= dt;
    if (g.flashTimer > 0.0f) g.flashTimer -= dt;
    if (g.bumpTimer > 0.0f) g.bumpTimer -= dt;
    if (g.damageSfxTimer > 0.0f) g.damageSfxTimer -= dt;
    if (p.invuln > 0.0f) p.invuln -= dt;

    // Low-health periodic warning beep until player loses a heart and health is restored
    if (p.health > 0.0f && p.health <= LOW_HEALTH_THRESHOLD) {
        g.lowHealthWarnTimer -= dt;
        if (g.lowHealthWarnTimer <= 0.0f) {
            PlaySfx(SND_LOW_HEALTH);
            g.lowHealthWarnTimer = 0.85f;
        }
    }

    // --- normal movement (sliding collision: X and Y tested separately) ---
    float dx = 0, dy = 0;
    if (InputLeft())  dx -= 1;
    if (InputRight()) dx += 1;
    if (InputDown())  dy -= 1;
    if (InputUp())    dy += 1;
    p.moving = (dx != 0 || dy != 0);
    if (p.moving) p.facing = FacingFromDelta(dx, dy);

    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0) { dx /= len; dy /= len; }
    float oldX = p.x, oldY = p.y;
    Player t = p;
    t.x += dx * MOVE_SPEED * dt;
    if (!PlayerHitsSolid(t, rm)) p.x = t.x;
    t = p;
    t.y += dy * MOVE_SPEED * dt;
    if (!PlayerHitsSolid(t, rm)) p.y = t.y;
    if (len > 0 && p.x == oldX && p.y == oldY && g.bumpTimer <= 0.0f) {
        PlaySfx(SND_BUMP); g.bumpTimer = 0.3f;
    }

    UpdateInteractions(dt);
}

static void UpdatePuzzle(float dt) {
    Game& g = gGame;
    g.totalTime += dt;
    g.roomTime += dt;
    if (g.msgTimer > 0.0f) g.msgTimer -= dt;
    if (g.puzzleErrorTimer > 0.0f) g.puzzleErrorTimer -= dt;
    g.puzzleTimer -= dt;
    if (g.puzzleTimer <= 0.0f) {
        g.puzzleTimer = 0.0f;
        g.puzzleIndex++;
        PlaySfx(SND_PUZZLE_WRONG);
        SetState(STATE_PLAYING);
        ShowMessage("TIME UP! PRESS E TO TRY AGAIN");
    }
}

void UpdateGame(float dt) {
    Game& g = gGame;
    g.animTime += dt;
    if (g.flashTimer > 0.0f && g.state != STATE_PLAYING) g.flashTimer -= dt;
    if (g.state == STATE_INTRO) {
        g.stateTimer -= dt;
        if (g.stateTimer <= 0.0f) SetState(STATE_PLAYING);
    } else if (g.state == STATE_PLAYING) {
        UpdatePlaying(dt);
    } else if (g.state == STATE_PUZZLE) {
        UpdatePuzzle(dt);
    }
}

/* ------------------------------------------------------------------ */
/* Buttons and menus                                                   */
/* ------------------------------------------------------------------ */
static void AddButton(Button out[4], int& n, const char* label, int action, float y) {
    out[n].r.x = 105; out[n].r.y = y; out[n].r.w = 110; out[n].r.h = 16;
    out[n].label = label; out[n].action = action; n++;
}

int BuildButtons(Button out[4]) {
    int n = 0;
    switch (gGame.state) {
        case STATE_MENU:
            AddButton(out, n, "PLAY", ACT_PLAY, 110);
            AddButton(out, n, "SETTINGS", ACT_SETTINGS, 88);
            AddButton(out, n, "HOW TO PLAY", ACT_HELP, 66);
            AddButton(out, n, "QUIT", ACT_QUIT, 44);
            break;
        case STATE_SETTINGS:
            AddButton(out, n, "BACK", ACT_BACK, 44);
            break;
        case STATE_HELP:
            AddButton(out, n, "BACK", ACT_BACK, 8);
            break;
        case STATE_PAUSED:
            AddButton(out, n, "RESUME", ACT_RESUME, 126);
            AddButton(out, n, "SETTINGS", ACT_SETTINGS, 104);
            AddButton(out, n, "RESTART ROOM", ACT_RESTART_ROOM, 82);
            AddButton(out, n, "MAIN MENU", ACT_MENU, 60);
            break;
        case STATE_GAMEOVER:
            AddButton(out, n, "TRY AGAIN", ACT_RETRY, 78);
            AddButton(out, n, "MAIN MENU", ACT_MENU, 56);
            break;
        case STATE_WIN:
            AddButton(out, n, "PLAY AGAIN", ACT_PLAY, 70);
            AddButton(out, n, "MAIN MENU", ACT_MENU, 48);
            break;
        default: break;
    }
    return n;
}

void ActivateAction(int action) {
    PlaySfx(SND_MENU_SELECT);
    switch (action) {
        case ACT_PLAY:     StartNewGame(); break;
        case ACT_SETTINGS:
            gGame.settingsReturnState = (gGame.state == STATE_PAUSED) ? STATE_PAUSED : STATE_MENU;
            gGame.settingsSel = 0;
            SetState(STATE_SETTINGS);
            break;
        case ACT_HELP:     SetState(STATE_HELP); break;
        case ACT_QUIT:     exit(0); break;
        case ACT_RESUME:   SetState(STATE_PLAYING); break;
        case ACT_RESTART_ROOM: RestartRoom(); SetState(STATE_PLAYING); break;
        case ACT_MENU:     SetState(STATE_MENU); break;
        case ACT_RETRY:    gGame.lives = START_LIVES; LoadLevel(gGame.roomIndex); break;
        case ACT_BACK:
            if (gGame.state == STATE_SETTINGS) SetState(gGame.settingsReturnState);
            else SetState(STATE_MENU);
            break;
    }
}

void HandleMenuNav(int delta) {
    if (gGame.state == STATE_SETTINGS) {
        gGame.settingsSel = (gGame.settingsSel + delta + 3) % 3;
        PlaySfx(SND_MENU_MOVE);
        return;
    }
    if (gGame.state == STATE_PUZZLE) {
        if (gGame.puzzleType == PUZZLE_LOGIC) gGame.puzzleSel = (gGame.puzzleSel + delta + 3) % 3;
        else gGame.puzzleSel = (gGame.puzzleSel ^ 2);
        PlaySfx(SND_MENU_MOVE);
        return;
    }
    Button b[4];
    int n = BuildButtons(b);
    if (n == 0) return;
    gGame.menuSel = (gGame.menuSel + delta + n) % n;
    PlaySfx(SND_MENU_MOVE);
}

void HandleMenuHorizontal(int delta) {
    if (gGame.state == STATE_SETTINGS) {
        if (gGame.settingsSel == 0) {
            SetMasterVolume(GetMasterVolume() + delta * 0.05f);
            PlaySfx(SND_MENU_MOVE);
        } else if (gGame.settingsSel == 1) {
            SetMusicVolume(GetMusicVolume() + delta * 0.05f);
            PlaySfx(SND_MENU_MOVE);
        }
        return;
    }
    if (gGame.state == STATE_PUZZLE) {
        if (gGame.puzzleType == PUZZLE_LOGIC) gGame.puzzleSel = (gGame.puzzleSel + delta + 3) % 3;
        else gGame.puzzleSel = (gGame.puzzleSel ^ 1);
        PlaySfx(SND_MENU_MOVE);
    }
}

static bool ApplySliderAt(float wx, float wy, bool selectOnly) {
    if (gGame.state != STATE_SETTINGS) return false;
    if (wx >= 130.0f && wx <= 260.0f && wy >= 130.0f && wy <= 150.0f) {
        gGame.settingsSel = 0;
        if (!selectOnly) { SetMasterVolume((wx - 130.0f) / 130.0f); PlaySfx(SND_MENU_MOVE); }
        return true;
    }
    if (wx >= 130.0f && wx <= 260.0f && wy >= 100.0f && wy <= 120.0f) {
        gGame.settingsSel = 1;
        if (!selectOnly) { SetMusicVolume((wx - 130.0f) / 130.0f); PlaySfx(SND_MENU_MOVE); }
        return true;
    }
    return false;
}

static int PuzzleHitBox(float wx, float wy) {
    if (gGame.puzzleType == PUZZLE_LOGIC) {
        for (int i = 0; i < 3; i++) {
            float bx = 46.0f + i * 80.0f, by = 52.0f, bw = 68.0f, bh = 44.0f;
            if (wx >= bx && wx <= bx + bw && wy >= by && wy <= by + bh) return i;
        }
        return -1;
    }
    for (int i = 0; i < 4; i++) {
        float bx = (i % 2 == 0) ? 46.0f : 166.0f;
        float by = (i < 2) ? 78.0f : 42.0f;
        if (wx >= bx && wx <= bx + 108.0f && wy >= by && wy <= by + 28.0f) return i;
    }
    return -1;
}

void HandleMouseMove(float wx, float wy) {
    if (gGame.state == STATE_SETTINGS) {
        ApplySliderAt(wx, wy, true);
        Button b[4];
        if (BuildButtons(b) > 0 && wx >= b[0].r.x && wx <= b[0].r.x + b[0].r.w &&
            wy >= b[0].r.y && wy <= b[0].r.y + b[0].r.h) {
            if (gGame.settingsSel != 2) { gGame.settingsSel = 2; PlaySfx(SND_MENU_MOVE); }
        }
        return;
    }
    if (gGame.state == STATE_PUZZLE) {
        int hit = PuzzleHitBox(wx, wy);
        if (hit >= 0 && hit != gGame.puzzleSel) { gGame.puzzleSel = hit; PlaySfx(SND_MENU_MOVE); }
        return;
    }
    Button b[4];
    int n = BuildButtons(b);
    for (int i = 0; i < n; i++)
        if (wx >= b[i].r.x && wx <= b[i].r.x + b[i].r.w && wy >= b[i].r.y && wy <= b[i].r.y + b[i].r.h) {
            if (gGame.menuSel != i) { gGame.menuSel = i; PlaySfx(SND_MENU_MOVE); }
        }
}

void HandleMouseDrag(float wx, float wy) {
    if (gGame.state == STATE_SETTINGS) {
        if (wx >= 120.0f && wx <= 270.0f) {
            if (wy >= 130.0f && wy <= 150.0f) {
                gGame.settingsSel = 0;
                SetMasterVolume((wx - 130.0f) / 130.0f);
            } else if (wy >= 100.0f && wy <= 120.0f) {
                gGame.settingsSel = 1;
                SetMusicVolume((wx - 130.0f) / 130.0f);
            }
        }
    }
}

void HandleMouseClick(float wx, float wy) {
    if (gGame.state == STATE_INTRO) { SetState(STATE_PLAYING); return; }
    if (gGame.state == STATE_SETTINGS) {
        if (ApplySliderAt(wx, wy, false)) return;
        Button b[4];
        if (BuildButtons(b) > 0 && wx >= b[0].r.x && wx <= b[0].r.x + b[0].r.w &&
            wy >= b[0].r.y && wy <= b[0].r.y + b[0].r.h) {
            ActivateAction(b[0].action);
        }
        return;
    }
    if (gGame.state == STATE_PUZZLE) {
        int hit = PuzzleHitBox(wx, wy);
        if (hit >= 0) {
            gGame.puzzleSel = hit;
            SubmitPuzzleChoice(hit);
        }
        return;
    }
    Button b[4];
    int n = BuildButtons(b);
    for (int i = 0; i < n; i++)
        if (wx >= b[i].r.x && wx <= b[i].r.x + b[i].r.w && wy >= b[i].r.y && wy <= b[i].r.y + b[i].r.h) {
            ActivateAction(b[i].action);
            return;
        }
}

void HandlePopupMenu(int id) {
    GameState s = gGame.state;
    switch (id) {
        case 1: if (s == STATE_PLAYING) SetState(STATE_PAUSED); else if (s == STATE_PAUSED) SetState(STATE_PLAYING); break;
        case 2: if (s == STATE_PLAYING || s == STATE_PAUSED) { RestartRoom(); SetState(STATE_PLAYING); } break;
        case 3: if (s != STATE_MENU) SetState(STATE_MENU); break;
        case 4: exit(0); break;
        case 5: ToggleMusic(); break;
        case 6: ToggleSfx(); break;
    }
}

/* ------------------------------------------------------------------ */
/* One-shot key presses                                                */
/* ------------------------------------------------------------------ */
static void MenuKeys(unsigned char key) {
    if (key == 'w') HandleMenuNav(-1);
    else if (key == 's') HandleMenuNav(1);
    else if (key == 'a') HandleMenuHorizontal(-1);
    else if (key == 'd') HandleMenuHorizontal(1);
    else if (key == 13 || key == ' ') {
        if (gGame.state == STATE_SETTINGS) {
            if (gGame.settingsSel == 2) ActivateAction(ACT_BACK);
            return;
        }
        Button b[4];
        int n = BuildButtons(b);
        if (gGame.menuSel < n) ActivateAction(b[gGame.menuSel].action);
    }
}

static void PuzzleKeys(unsigned char key) {
    if (key == 27) { SetState(STATE_PLAYING); return; }
    if (key == 'w') { HandleMenuNav(-1); return; }
    if (key == 's') { HandleMenuNav(1); return; }
    if (key == 'a') { HandleMenuHorizontal(-1); return; }
    if (key == 'd') { HandleMenuHorizontal(1); return; }
    if (key >= '1' && key <= '4') {
        int idx = key - '1';
        int maxIdx = (gGame.puzzleType == PUZZLE_LOGIC) ? 2 : 3;
        if (idx <= maxIdx) { gGame.puzzleSel = idx; SubmitPuzzleChoice(idx); }
        return;
    }
    if (key == 13 || key == ' ') {
        SubmitPuzzleChoice(gGame.puzzleSel);
    }
}

static void PlayingKeys(unsigned char key) {
    Game& g = gGame;
    switch (key) {
        case 27: case 'p': SetState(STATE_PAUSED); break;
        case 'r': RestartRoom(); ShowMessage("ROOM RESTARTED"); break;
        case 'e': case 13:
            if (g.nearFinalGate && !g.room.finalGate.unlocked) OpenFinalPuzzle();
            break;
    }
}

void HandleKeyPress(unsigned char key) {
    if (key == 'm') { ToggleMusic(); if (gGame.state == STATE_PLAYING) ShowMessage(MusicEnabled() ? "MUSIC ON" : "MUSIC OFF"); return; }
    if (key == 'b') { ToggleSfx();   if (gGame.state == STATE_PLAYING) ShowMessage(SfxEnabled() ? "SOUND EFFECTS ON" : "SOUND EFFECTS OFF"); return; }
    switch (gGame.state) {
        case STATE_MENU:     if (key == 27) exit(0); MenuKeys(key); break;
        case STATE_SETTINGS: if (key == 27) ActivateAction(ACT_BACK); else MenuKeys(key); break;
        case STATE_HELP:     if (key == 27 || key == 13 || key == ' ') SetState(STATE_MENU); break;
        case STATE_INTRO:
            if (key == 13 || key == ' ') SetState(STATE_PLAYING);
            else if (key == 27) SetState(STATE_MENU);
            break;
        case STATE_PLAYING: PlayingKeys(key); break;
        case STATE_PUZZLE:  PuzzleKeys(key); break;
        case STATE_PAUSED:
            if (key == 27 || key == 'p') SetState(STATE_PLAYING); else MenuKeys(key);
            break;
        case STATE_GAMEOVER: case STATE_WIN:
            if (key == 27) SetState(STATE_MENU); else MenuKeys(key);
            break;
    }
}
