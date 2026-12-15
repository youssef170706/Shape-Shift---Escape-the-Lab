/*
Level.cpp - the four laboratory rooms.

Maps are built with small helper functions instead of long strings:
    Fill(...)  carves floor ('.') or places walls ('#') on the 40 x 30 tile grid
               (column 0 = left, row 0 = TOP; rows 0-3 are the HUD wall).
    Add...()   places interactive objects using tile coordinates.
Every call uses tile units, so designing a room is like drawing on graph paper.
*/
#include <string.h>
#include "Level.h"

static Rect TR(int c0, int r0, int c1, int r1) {       // tile rectangle -> world Rect
    Rect r;
    r.x = c0 * TILE;  r.y = (GRID_H - 1 - r1) * TILE;
    r.w = (c1 - c0 + 1) * TILE;  r.h = (r1 - r0 + 1) * TILE;
    return r;
}
static Vec2 TileCenter(float col, float row) {
    Vec2 v = { col * TILE + TILE / 2.0f, (GRID_H - 1.0f - row) * TILE + TILE / 2.0f };
    return v;
}
static void Fill(Room& rm, int c0, int r0, int c1, int r1, char ch) {
    for (int r = r0; r <= r1; r++)
        for (int c = c0; c <= c1; c++) rm.tiles[r][c] = ch;
}
static void Put(Room& rm, int c, int r, char ch) { rm.tiles[r][c] = ch; }

static void SetSpawn(Room& rm, int c, int r) {
    rm.spawn.x = c * TILE + TILE / 2;  rm.spawn.y = (GRID_H - 1 - r) * TILE + TILE / 2;
}
static void SetExit(Room& rm, const Rect& r, int c0, int r0, int c1, int r1) {
    rm.exitRect = r; Fill(rm, c0, r0, c1, r1, '.');
}
static void SetFinalGate(Room& rm, PuzzleType pt, int c0, int r0, int c1, int r1) {
    rm.finalGate.r = TR(c0, r0, c1, r1);
    rm.finalGate.puzzleType = pt;
    rm.finalGate.unlocked = false;
    Fill(rm, c0, r0, c1, r1, '.');
}
static void AddKey(Room& rm, int c, int r) {
    KeyItem k; k.pos.x = c * TILE + TILE / 2; k.pos.y = (GRID_H - 1 - r) * TILE + TILE / 2;
    k.taken = false; rm.keys.push_back(k);
}
static void AddDoor(Room& rm, int c0, int r0, int c1, int r1) {
    KeyDoor d; d.r = TR(c0, r0, c1, r1); d.open = false; rm.doors.push_back(d);
    Fill(rm, c0, r0, c1, r1, '.');
}
static void AddGate(Room& rm, int id, int c0, int r0, int c1, int r1) {
    Gate g; g.id = id; g.r = TR(c0, r0, c1, r1); g.open = false; rm.gates.push_back(g);
    Fill(rm, c0, r0, c1, r1, '.');
}
static void AddSwitch(Room& rm, SwitchType t, int target, int c0, int r0, int c1, int r1) {
    Switch s; s.type = t; s.target = target; s.r = TR(c0, r0, c1, r1); s.active = false;
    rm.switches.push_back(s);
}
static void AddLaser(Room& rm, int c0, int r0, int c1, int r1, float period, float onTime, float phase) {
    Laser l; l.r = TR(c0, r0, c1, r1); l.period = period; l.onTime = onTime;
    l.phase = phase; l.on = false; rm.lasers.push_back(l);
}
static void AddPatrolRobot(Room& rm, float colA, float rowA, float colB, float rowB, float speed) {
    PatrolRobot rb;
    rb.a = TileCenter(colA, rowA);
    rb.b = TileCenter(colB, rowB);
    rb.pos = rb.a;
    rb.speed = speed;
    rb.dir = 1;
    rb.facing = 3;
    rb.state = 0;
    rb.stateTimer = 0.0f;
    rb.fireTimer = 0.0f;
    rb.aimEnd = rb.pos;
    rb.laserOn = false;
    rb.hitPlayer = false;
    rm.robots.push_back(rb);
}

static void Describe(Room& rm, const char* name, const char* hint,
                     const char* i1, const char* i2) {
    rm.name = name; rm.hint = hint; rm.intro1 = i1; rm.intro2 = i2;
}

/* ---------- Room 1: Boot Room (Math Puzzle at Final Gate) ---------- */
static void BuildRoom0(Room& rm) {
    Describe(rm, "BOOT ROOM", "TAKE KEY, AVOID ROBOT LASER, PRESS E AT FINAL GATE",
             "MOVE WITH WASD OR ARROW KEYS", "WATCH OUT FOR THE PATROL ROBOT LASER");
    Fill(rm, 3, 4, 14, 27, '.');        // left lab
    Fill(rm, 15, 15, 24, 16, '.');      // corridor
    Fill(rm, 25, 4, 36, 27, '.');       // right lab
    Fill(rm, 7, 9, 8, 19, '#');         // pillar
    Fill(rm, 29, 9, 30, 22, '#');       // pillar (cover from robot)
    Fill(rm, 33, 4, 33, 7, '#');        // exit alcove wall
    Fill(rm, 34, 7, 36, 7, '#');
    Put(rm, 3, 4, 'C'); Put(rm, 4, 4, 'C'); Put(rm, 5, 4, 'C');
    Put(rm, 14, 4, 'T'); Put(rm, 3, 27, 'T'); Put(rm, 36, 27, 'T');
    SetSpawn(rm, 5, 25);
    AddKey(rm, 12, 6);
    AddDoor(rm, 18, 15, 18, 16);
    AddLaser(rm, 22, 15, 22, 16, 2.4f, 1.2f, 0.0f);
    AddPatrolRobot(rm, 31.5f, 23.0f, 31.5f, 11.0f, 32.0f);
    SetFinalGate(rm, PUZZLE_MATH, 33, 5, 33, 6);
    SetExit(rm, TR(34, 5, 35, 6), 34, 5, 35, 6);
}

/* ---------- Room 2: Vent Corridor (Sequence Puzzle at Final Gate) ---------- */
static void BuildRoom1(Room& rm) {
    Describe(rm, "VENT CORRIDOR", "STEP ON PLATE, DODGE ROBOT, SOLVE FINAL GATE",
             "STEP ON THE FLOOR PLATE TO OPEN THE GATE", "DODGE THE PATROL ROBOT AND REACH THE EXIT");
    Fill(rm, 3, 4, 12, 27, '.');        // plate room
    Fill(rm, 13, 15, 16, 16, '.');      // corridor
    Fill(rm, 17, 8, 26, 24, '.');       // middle chamber
    Fill(rm, 27, 17, 32, 18, '.');      // vent tunnel (2 tiles tall)
    Fill(rm, 33, 4, 37, 27, '.');       // right room
    Fill(rm, 33, 12, 37, 12, '#');      // divider (door goes here)
    Fill(rm, 23, 10, 24, 13, '#');      // pillar
    Fill(rm, 35, 4, 35, 7, '#');        // exit alcove wall (leaves cols 33-34 = 16 units wide)
    Fill(rm, 36, 7, 37, 7, '#');
    Put(rm, 3, 4, 'C'); Put(rm, 4, 4, 'C'); Put(rm, 12, 27, 'T'); Put(rm, 17, 8, 'T');
    SetSpawn(rm, 5, 6);
    AddSwitch(rm, SWITCH_PLATE, 1, 6, 20, 7, 21);
    AddGate(rm, 1, 14, 15, 14, 16);
    AddPatrolRobot(rm, 18.5f, 16.5f, 25.0f, 16.5f, 34.0f);
    AddDoor(rm, 34, 12, 36, 12);
    AddKey(rm, 35, 24);
    SetFinalGate(rm, PUZZLE_SEQUENCE, 35, 5, 35, 6);
    SetExit(rm, TR(36, 5, 37, 6), 36, 5, 37, 6);
}

/* ---------- Room 3: Pipe Hall (Logic Puzzle at Final Gate) ---------- */
static void BuildRoom2(Room& rm) {
    Describe(rm, "PIPE HALL", "USE COVER IN TOP HALL, GRAB KEY, SOLVE GATE LOGIC",
             "USE WALLS AS COVER FROM PATROL LASERS", "UNLOCK THE FINAL GATE WITH THE LOGIC CLUES");
    Fill(rm, 3, 20, 12, 27, '.');       // chamber A
    Fill(rm, 7, 10, 8, 19, '.');        // shaft 1 (16 units wide)
    Fill(rm, 7, 4, 32, 9, '.');         // top corridor
    Fill(rm, 18, 4, 19, 6, '#');        // cover pillar in top corridor
    Fill(rm, 31, 10, 32, 19, '.');      // shaft 2
    Fill(rm, 27, 20, 32, 27, '.');      // chamber C1
    Fill(rm, 34, 20, 37, 27, '.');      // chamber C2 (exit)
    Fill(rm, 35, 26, 35, 27, '#');      // exit alcove left wall
    Put(rm, 3, 20, 'C'); Put(rm, 4, 20, 'C'); Put(rm, 12, 27, 'T'); Put(rm, 27, 20, 'T');
    SetSpawn(rm, 4, 26);
    AddPatrolRobot(rm, 11.0f, 7.5f, 28.0f, 7.5f, 38.0f);
    AddKey(rm, 28, 26);
    AddDoor(rm, 33, 24, 33, 25);
    SetFinalGate(rm, PUZZLE_LOGIC, 36, 25, 37, 25);
    SetExit(rm, TR(36, 26, 37, 27), 36, 26, 37, 27);
}

/* ---------- Room 4: Slant Lab (Pattern Recognition at Final Gate) ---------- */
static void BuildRoom3(Room& rm) {
    Describe(rm, "SLANT LAB", "PRESS PLATE, GRAB KEY, SOLVE PATTERN AT FINAL GATE",
             "FINAL SECTOR: ONE MORE GATE TO ESCAPE", "SOLVE THE PATTERN PUZZLE TO REACH THE EXIT");
    Fill(rm, 3, 6, 10, 25, '.');        // start lab
    Fill(rm, 11, 15, 30, 16, '.');      // corridor (16 units tall)
    Fill(rm, 31, 6, 37, 25, '.');       // right chamber
    Fill(rm, 31, 13, 37, 13, '#');      // divider
    Fill(rm, 33, 6, 33, 9, '#');        // exit alcove walls
    Fill(rm, 36, 6, 36, 9, '#');
    Fill(rm, 34, 9, 35, 9, '#');
    Put(rm, 3, 6, 'C'); Put(rm, 4, 6, 'C'); Put(rm, 10, 25, 'T'); Put(rm, 37, 25, 'T');
    SetSpawn(rm, 5, 20);
    AddSwitch(rm, SWITCH_PLATE, 1, 18, 15, 18, 16);
    AddGate(rm, 1, 26, 15, 26, 16);
    AddPatrolRobot(rm, 32.0f, 20.5f, 36.5f, 20.5f, 36.0f);
    AddDoor(rm, 33, 13, 35, 13);
    AddKey(rm, 35, 24);
    SetFinalGate(rm, PUZZLE_PATTERN, 34, 9, 35, 9);
    SetExit(rm, TR(34, 7, 35, 8), 34, 7, 35, 8);
}

void LoadRoom(Room& rm, int index) {
    rm.keys.clear(); rm.doors.clear(); rm.gates.clear();
    rm.switches.clear(); rm.lasers.clear(); rm.robots.clear();
    rm.finalGate.r.w = 0; rm.finalGate.unlocked = true;
    for (int r = 0; r < GRID_H; r++)
        for (int c = 0; c < GRID_W; c++) rm.tiles[r][c] = '#';
    switch (index) {
        case 0: BuildRoom0(rm); break;
        case 1: BuildRoom1(rm); break;
        case 2: BuildRoom2(rm); break;
        default: BuildRoom3(rm); break;
    }
}
