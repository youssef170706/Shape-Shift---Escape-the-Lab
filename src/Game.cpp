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

/* ----- scoring rules (change here) ----- */
static const int SCORE_KEY = 100, SCORE_DOOR = 150, SCORE_GATE = 100;
static const int SCORE_ROOM = 500, SCORE_LIFE_LEFT = 200, SCORE_DEATH = 100;
static const float PAR_TIME = 90.0f;           // seconds; each second under par is worth 5 points
static const char* HIGHSCORE_FILE = "highscore.txt";

static float Clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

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
    switch (s) {                                            // background music per screen
        case STATE_MENU: case STATE_HELP: SetMusic(MUSIC_MENU); break;
        case STATE_INTRO: case STATE_PLAYING: case STATE_PAUSED: SetMusic(MUSIC_GAME); break;
        default: SetMusic(MUSIC_NONE); break;
    }
}

void InitGame() {
    gGame.state = STATE_MENU;
    gGame.roomIndex = 0;
    gGame.lives = START_LIVES; gGame.deaths = 0;
    gGame.score = gGame.roomScore = gGame.bestScore = 0;
    gGame.totalTime = gGame.roomTime = gGame.animTime = 0.0f;
    gGame.stateTimer = gGame.msgTimer = gGame.flashTimer = 0.0f;
    gGame.tickTimer = gGame.bumpTimer = 0.0f;
    gGame.msg[0] = 0; gGame.menuSel = 0;
    LoadBest();
    LoadRoom(gGame.room, 0);                    // something to draw behind the menu
    ResetPlayer(gGame.player, gGame.room);
    BuildRoomBackground(gGame.room);
    SetMusic(MUSIC_MENU);
}

void RestartRoom() {
    Game& g = gGame;
    g.score -= g.roomScore;                     // points earned in this room are lost on reset (no farming)
    if (g.score < 0) g.score = 0;
    g.roomScore = 0;
    LoadRoom(g.room, g.roomIndex);
    ResetPlayer(g.player, g.room);
    g.roomTime = 0.0f;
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

static void KillPlayer() {
    Game& g = gGame;
    g.lives--; g.deaths++; g.flashTimer = 0.5f;
    PlaySfx(SND_HURT);
    if (g.lives <= 0) {
        g.score -= g.roomScore; if (g.score < 0) g.score = 0;
        UpdateBest();
        SetState(STATE_GAMEOVER);
        PlaySfx(SND_GAMEOVER);
        return;
    }
    RestartRoom();
    g.score -= SCORE_DEATH; if (g.score < 0) g.score = 0;
    g.player.invuln = 1.5f;
    ShowMessage("OUCH! ROOM RESET - LIFE AND POINTS LOST");
}

/* ------------------------------------------------------------------ */
/* Gameplay                                                            */
/* ------------------------------------------------------------------ */
/** Applies a transformed copy of the player only if it does not hit a wall. */
static bool TryTransform(const Player& candidate) {
    if (!PlayerHitsSolid(candidate, gGame.room)) { gGame.player = candidate; return true; }
    if (gGame.msgTimer <= 0.0f) { ShowMessage("NO SPACE TO TRANSFORM HERE"); PlaySfx(SND_BLOCKED); }
    return false;
}

static void TransformTick() {                    // soft click while a transformation is changing
    if (gGame.tickTimer <= 0.0f) { PlaySfx(SND_TRANSFORM); gGame.tickTimer = 0.11f; }
}

static bool SwitchSatisfied(const Switch& s, const Player& p) {
    if (!PlayerOverlapsRect(p, s.r)) return false;
    switch (s.type) {
        case SWITCH_HEAVY:  return p.scale >= HEAVY_SCALE - 0.001f;
        case SWITCH_MIRROR: return p.flip;
        case SWITCH_NORMAL: return !p.flip;
        default:            return true;
    }
}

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
    // switches and gates (a gate opens when ALL its switches are active together)
    for (size_t i = 0; i < rm.switches.size(); i++) {
        bool was = rm.switches[i].active;
        rm.switches[i].active = SwitchSatisfied(rm.switches[i], p);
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
    // lasers blink, drones patrol
    for (size_t i = 0; i < rm.lasers.size(); i++) {
        Laser& l = rm.lasers[i];
        l.on = fmodf(g.roomTime + l.phase, l.period) < l.onTime;
    }
    for (size_t i = 0; i < rm.drones.size(); i++) {
        Drone& d = rm.drones[i];
        d.r.x += d.dir * d.speed * dt;
        if (d.r.x > d.maxX) { d.r.x = d.maxX; d.dir = -1; }
        if (d.r.x < d.minX) { d.r.x = d.minX; d.dir = 1; }
    }
    // hazards
    if (p.invuln <= 0.0f) {
        for (size_t i = 0; i < rm.lasers.size(); i++) {
            Rect beam = { rm.lasers[i].r.x + 2, rm.lasers[i].r.y, rm.lasers[i].r.w - 4, rm.lasers[i].r.h };
            if (rm.lasers[i].on && PlayerOverlapsRect(p, beam)) { KillPlayer(); return; }
        }
        for (size_t i = 0; i < rm.drones.size(); i++) {
            Rect dr = { rm.drones[i].r.x + 1, rm.drones[i].r.y + 1, rm.drones[i].r.w - 2, rm.drones[i].r.h - 2 };
            if (PlayerOverlapsRect(p, dr)) { KillPlayer(); return; }
        }
    }
    // exit portal
    if (PlayerOverlapsRect(p, rm.exitRect)) CompleteRoom();
}

static void UpdatePlaying(float dt) {
    Game& g = gGame; Player& p = g.player; Room& rm = g.room;
    g.totalTime += dt; g.roomTime += dt;
    if (g.msgTimer > 0.0f) g.msgTimer -= dt;
    if (g.flashTimer > 0.0f) g.flashTimer -= dt;
    if (g.tickTimer > 0.0f) g.tickTimer -= dt;
    if (g.bumpTimer > 0.0f) g.bumpTimer -= dt;
    if (p.invuln > 0.0f) p.invuln -= dt;

    // --- translation (sliding collision: X and Y are tested separately) ---
    float dx = 0, dy = 0;
    if (InputLeft())  dx -= 1;
    if (InputRight()) dx += 1;
    if (InputDown())  dy -= 1;
    if (InputUp())    dy += 1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0) { dx /= len; dy /= len; }
    float oldX = p.x, oldY = p.y;
    Player t = p;
    t.x += dx * MOVE_SPEED * dt;
    if (!PlayerHitsSolid(t, rm)) p.x = t.x;
    t = p;
    t.y += dy * MOVE_SPEED * dt;
    if (!PlayerHitsSolid(t, rm)) p.y = t.y;
    if (len > 0 && p.x == oldX && p.y == oldY && g.bumpTimer <= 0.0f) {      // pushed into a wall
        PlaySfx(SND_BUMP); g.bumpTimer = 0.3f;
    }

    // --- rotation (E = counter-clockwise like Lab 2, Q = clockwise) ---
    float rd = (InputHeld('e') ? 1.0f : 0.0f) - (InputHeld('q') ? 1.0f : 0.0f);
    if ((rm.abilities & ABIL_ROTATE) && rd != 0.0f) {
        t = p;
        t.rot += rd * ROT_SPEED * dt;
        while (t.rot >= 360.0f) t.rot -= 360.0f;
        while (t.rot < 0.0f)    t.rot += 360.0f;
        if (TryTransform(t)) TransformTick();
    }
    // --- scaling (Z shrink, X grow) ---
    float sd = (InputHeld('x') ? 1.0f : 0.0f) - (InputHeld('z') ? 1.0f : 0.0f);
    if ((rm.abilities & ABIL_SCALE) && sd != 0.0f) {
        t = p;
        t.scale = Clampf(t.scale + sd * SCALE_SPEED * dt, MIN_SCALE, MAX_SCALE);
        if (t.scale != p.scale && TryTransform(t)) TransformTick();
    }
    // --- shearing (C left, V right) ---
    float hd = (InputHeld('v') ? 1.0f : 0.0f) - (InputHeld('c') ? 1.0f : 0.0f);
    if ((rm.abilities & ABIL_SHEAR) && hd != 0.0f) {
        t = p;
        t.shear = Clampf(t.shear + hd * SHEAR_SPEED * dt, -MAX_SHEAR, MAX_SHEAR);
        if (t.shear != p.shear && TryTransform(t)) TransformTick();
    }
    UpdateInteractions(dt);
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
            AddButton(out, n, "PLAY", ACT_PLAY, 88);
            AddButton(out, n, "HOW TO PLAY", ACT_HELP, 66);
            AddButton(out, n, "QUIT", ACT_QUIT, 44); break;
        case STATE_HELP:
            AddButton(out, n, "BACK", ACT_BACK, 8); break;
        case STATE_PAUSED:
            AddButton(out, n, "RESUME", ACT_RESUME, 112);
            AddButton(out, n, "RESTART ROOM", ACT_RESTART_ROOM, 90);
            AddButton(out, n, "MAIN MENU", ACT_MENU, 68); break;
        case STATE_GAMEOVER:
            AddButton(out, n, "TRY AGAIN", ACT_RETRY, 84);
            AddButton(out, n, "MAIN MENU", ACT_MENU, 62); break;
        case STATE_WIN:
            AddButton(out, n, "PLAY AGAIN", ACT_PLAY, 70);
            AddButton(out, n, "MAIN MENU", ACT_MENU, 48); break;
        default: break;
    }
    return n;
}

void ActivateAction(int action) {
    PlaySfx(SND_MENU_SELECT);
    switch (action) {
        case ACT_PLAY:   StartNewGame(); break;
        case ACT_HELP:   SetState(STATE_HELP); break;
        case ACT_QUIT:   exit(0); break;
        case ACT_RESUME: SetState(STATE_PLAYING); break;
        case ACT_RESTART_ROOM: RestartRoom(); SetState(STATE_PLAYING); break;
        case ACT_MENU:   SetState(STATE_MENU); break;
        case ACT_RETRY:  gGame.lives = START_LIVES; LoadLevel(gGame.roomIndex); break;
        case ACT_BACK:   SetState(STATE_MENU); break;
    }
}

void HandleMenuNav(int delta) {
    Button b[4];
    int n = BuildButtons(b);
    if (n == 0) return;
    gGame.menuSel = (gGame.menuSel + delta + n) % n;
    PlaySfx(SND_MENU_MOVE);
}

void HandleMouseMove(float wx, float wy) {
    Button b[4];
    int n = BuildButtons(b);
    for (int i = 0; i < n; i++)
        if (wx >= b[i].r.x && wx <= b[i].r.x + b[i].r.w && wy >= b[i].r.y && wy <= b[i].r.y + b[i].r.h) {
            if (gGame.menuSel != i) { gGame.menuSel = i; PlaySfx(SND_MENU_MOVE); }
        }
}

void HandleMouseClick(float wx, float wy) {
    if (gGame.state == STATE_INTRO) { SetState(STATE_PLAYING); return; }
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
    else if (key == 13 || key == ' ') {
        Button b[4];
        int n = BuildButtons(b);
        if (gGame.menuSel < n) ActivateAction(b[gGame.menuSel].action);
    }
}

static void PlayingKeys(unsigned char key) {
    Game& g = gGame;
    int ab = g.room.abilities;
    switch (key) {
        case 27: case 'p': SetState(STATE_PAUSED); break;
        case 'r': RestartRoom(); ShowMessage("ROOM RESTARTED"); break;
        case 'n': CompleteRoom(); break;                       // skip room (demo / testing key)
        case 'f': {
            if (!(ab & ABIL_FLIP)) { ShowMessage("FLIP IS LOCKED IN THIS ROOM"); PlaySfx(SND_BLOCKED); break; }
            Player t = g.player; t.flip = !t.flip;
            if (TryTransform(t)) PlaySfx(SND_TRANSFORM);
            break;
        }
        case ' ': {
            Player t = g.player; ResetTransform(t);
            if (TryTransform(t)) PlaySfx(SND_TRANSFORM);
            break;
        }
        case 'e': case 'q': if (!(ab & ABIL_ROTATE)) { ShowMessage("ROTATE IS LOCKED IN THIS ROOM"); PlaySfx(SND_BLOCKED); } break;
        case 'z': case 'x': if (!(ab & ABIL_SCALE))  { ShowMessage("SCALE IS LOCKED IN THIS ROOM"); PlaySfx(SND_BLOCKED); } break;
        case 'c': case 'v': if (!(ab & ABIL_SHEAR))  { ShowMessage("SHEAR IS LOCKED IN THIS ROOM"); PlaySfx(SND_BLOCKED); } break;
    }
}

void HandleKeyPress(unsigned char key) {
    if (key == 'm') { ToggleMusic(); if (gGame.state == STATE_PLAYING) ShowMessage(MusicEnabled() ? "MUSIC ON" : "MUSIC OFF"); return; }
    if (key == 'b') { ToggleSfx();   if (gGame.state == STATE_PLAYING) ShowMessage(SfxEnabled() ? "SOUND EFFECTS ON" : "SOUND EFFECTS OFF"); return; }
    switch (gGame.state) {
        case STATE_MENU:  if (key == 27) exit(0); MenuKeys(key); break;
        case STATE_HELP:  if (key == 27 || key == 13 || key == ' ') SetState(STATE_MENU); break;
        case STATE_INTRO:
            if (key == 13 || key == ' ') SetState(STATE_PLAYING);
            else if (key == 27) SetState(STATE_MENU);
            break;
        case STATE_PLAYING: PlayingKeys(key); break;
        case STATE_PAUSED:
            if (key == 27 || key == 'p') SetState(STATE_PLAYING); else MenuKeys(key);
            break;
        case STATE_GAMEOVER: case STATE_WIN:
            if (key == 27) SetState(STATE_MENU); else MenuKeys(key);
            break;
    }
}
