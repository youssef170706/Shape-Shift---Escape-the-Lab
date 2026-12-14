/*
Level.cpp - the six laboratory rooms.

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
static void AddDrone(Room& rm, float minX, float maxX, int row, float speed) {
    Drone d; d.r.x = minX; d.r.y = (GRID_H - 1 - row) * TILE; d.r.w = TILE; d.r.h = TILE;
    d.minX = minX; d.maxX = maxX; d.speed = speed; d.dir = 1; rm.drones.push_back(d);
}

static void Describe(Room& rm, const char* name, const char* hint,
                     const char* i1, const char* i2, int abilities) {
    rm.name = name; rm.hint = hint; rm.intro1 = i1; rm.intro2 = i2; rm.abilities = abilities;
}

/* ---------- Room 1: translation ---------- */
static void BuildRoom0(Room& rm) {
    Describe(rm, "BOOT ROOM", "TAKE THE KEY, OPEN THE DOOR, TIME THE LASER, ENTER THE PORTAL",
             "MOVE WITH WASD OR THE ARROW KEYS", "FIND THE KEY AND REACH THE PORTAL", 0);
    Fill(rm, 3, 4, 14, 27, '.');        // left lab
    Fill(rm, 15, 15, 24, 16, '.');      // corridor
    Fill(rm, 25, 4, 36, 27, '.');       // right lab
    Fill(rm, 7, 9, 8, 19, '#');         // pillar
    Fill(rm, 29, 9, 30, 22, '#');       // pillar
    Put(rm, 3, 4, 'C'); Put(rm, 4, 4, 'C'); Put(rm, 5, 4, 'C');
    Put(rm, 14, 4, 'T'); Put(rm, 3, 27, 'T'); Put(rm, 36, 27, 'T');
    SetSpawn(rm, 5, 25);
    AddKey(rm, 12, 6);
    AddDoor(rm, 18, 15, 18, 16);
    AddLaser(rm, 22, 15, 22, 16, 2.4f, 1.2f, 0.0f);
    SetExit(rm, TR(34, 5, 35, 6), 34, 5, 35, 6);
}

/* ---------- Room 2: scaling ---------- */
static void BuildRoom1(Room& rm) {
    Describe(rm, "VENT CORRIDOR", "X: GROW TO PRESS THE HEAVY PLATE. Z: SHRINK TO FIT THE VENT",
             "NEW ABILITY: SCALE  (Z SHRINK, X GROW)", "GROW FOR HEAVY PLATES, SHRINK FOR TINY VENTS",
             ABIL_SCALE);
    Fill(rm, 3, 4, 12, 27, '.');        // plate room
    Fill(rm, 13, 15, 16, 16, '.');      // corridor
    Fill(rm, 17, 8, 26, 24, '.');       // middle chamber
    Fill(rm, 27, 18, 32, 18, '.');      // vent tunnel (one tile = 8 units tall)
    Fill(rm, 33, 4, 37, 27, '.');       // right room
    Fill(rm, 33, 12, 37, 12, '#');      // divider (door goes here)
    Fill(rm, 23, 10, 24, 13, '#');
    Put(rm, 3, 4, 'C'); Put(rm, 4, 4, 'C'); Put(rm, 12, 27, 'T'); Put(rm, 17, 8, 'T');
    SetSpawn(rm, 5, 6);
    AddSwitch(rm, SWITCH_HEAVY, 1, 6, 20, 7, 21);
    AddGate(rm, 1, 14, 15, 14, 16);
    AddDrone(rm, 144.0f, 200.0f, 17, 35.0f);
    AddDoor(rm, 34, 12, 36, 12);
    AddKey(rm, 35, 24);
    SetExit(rm, TR(35, 5, 36, 6), 35, 5, 36, 6);
}

/* ---------- Room 3: rotation ---------- */
static void BuildRoom2(Room& rm) {
    Describe(rm, "PIPE HALL", "Q / E: TURN SIDEWAYS TO FIT THE NARROW SHAFTS",
             "NEW ABILITY: ROTATE  (E LEFT, Q RIGHT)", "TURN SIDEWAYS TO SLIDE THROUGH NARROW SHAFTS",
             ABIL_ROTATE);
    Fill(rm, 3, 20, 12, 27, '.');       // chamber A
    Fill(rm, 7, 10, 8, 19, '.');        // shaft 1 (16 units wide)
    Fill(rm, 7, 4, 32, 9, '.');         // top corridor
    Fill(rm, 31, 10, 32, 19, '.');      // shaft 2
    Fill(rm, 27, 20, 32, 27, '.');      // chamber C1
    Fill(rm, 34, 20, 37, 27, '.');      // chamber C2 (exit)
    Put(rm, 3, 20, 'C'); Put(rm, 4, 20, 'C'); Put(rm, 12, 27, 'T'); Put(rm, 27, 20, 'T');
    SetSpawn(rm, 4, 26);
    AddDrone(rm, 80.0f, 224.0f, 7, 40.0f);
    AddKey(rm, 28, 26);
    AddDoor(rm, 33, 24, 33, 25);
    SetExit(rm, TR(36, 26, 37, 27), 36, 26, 37, 27);
}

/* ---------- Room 4: shearing ---------- */
static void BuildRoom3(Room& rm) {
    Describe(rm, "SLANT LAB", "C / V: SHEAR YOUR SHAPE TO TOUCH BOTH PLATES AT THE SAME TIME",
             "NEW ABILITY: SHEAR  (C LEFT, V RIGHT)", "A SHEARED SHAPE REACHES FARTHER SIDEWAYS",
             ABIL_SHEAR);
    Fill(rm, 3, 6, 10, 25, '.');        // start lab
    Fill(rm, 11, 15, 30, 16, '.');      // low corridor (16 units tall)
    Fill(rm, 31, 6, 37, 25, '.');       // right chamber
    Fill(rm, 31, 13, 37, 13, '#');      // divider
    Put(rm, 3, 6, 'C'); Put(rm, 4, 6, 'C'); Put(rm, 10, 25, 'T'); Put(rm, 37, 25, 'T');
    SetSpawn(rm, 5, 20);
    AddSwitch(rm, SWITCH_PLATE, 1, 16, 16, 16, 16);     // floor plate (bottom row)
    AddSwitch(rm, SWITCH_PLATE, 1, 20, 15, 20, 15);     // ceiling plate (top row)
    AddGate(rm, 1, 26, 15, 26, 16);
    AddDrone(rm, 248.0f, 296.0f, 19, 40.0f);
    AddDoor(rm, 33, 13, 35, 13);
    AddKey(rm, 35, 24);
    SetExit(rm, TR(34, 7, 35, 8), 34, 7, 35, 8);
}

/* ---------- Room 5: reflection ---------- */
static void BuildRoom4(Room& rm) {
    Describe(rm, "MIRROR ROOM", "F: MAGENTA LOCKS NEED A FLIPPED SHAPE, GREEN ONES A NORMAL ONE",
             "NEW ABILITY: REFLECT  (PRESS F TO FLIP)", "MAGENTA LOCKS NEED MIRROR, GREEN LOCKS NEED NORMAL",
             ABIL_FLIP);
    Fill(rm, 3, 8, 9, 21, '.');         Fill(rm, 13, 8, 19, 21, '.');
    Fill(rm, 23, 8, 29, 21, '.');       Fill(rm, 33, 8, 37, 21, '.');
    Fill(rm, 10, 14, 12, 15, '.');      Fill(rm, 20, 14, 22, 15, '.');
    Fill(rm, 30, 14, 32, 15, '.');
    Fill(rm, 33, 12, 37, 12, '#');
    Put(rm, 3, 8, 'C'); Put(rm, 4, 8, 'C'); Put(rm, 19, 8, 'T'); Put(rm, 23, 21, 'T');
    SetSpawn(rm, 4, 10);
    AddSwitch(rm, SWITCH_MIRROR, 1, 5, 18, 6, 19);      AddGate(rm, 1, 11, 14, 11, 15);
    AddSwitch(rm, SWITCH_NORMAL, 2, 15, 18, 16, 19);    AddGate(rm, 2, 21, 14, 21, 15);
    AddSwitch(rm, SWITCH_MIRROR, 3, 25, 18, 26, 19);    AddGate(rm, 3, 31, 14, 31, 15);
    AddDrone(rm, 104.0f, 152.0f, 17, 35.0f);
    AddLaser(rm, 28, 8, 28, 21, 3.0f, 1.4f, 0.7f);
    AddDoor(rm, 34, 12, 36, 12);
    AddKey(rm, 35, 20);
    SetExit(rm, TR(35, 9, 36, 10), 35, 9, 36, 10);
}

/* ---------- Room 6: everything together ---------- */
static void BuildRoom5(Room& rm) {
    Describe(rm, "CORE LAB", "COMBINE EVERYTHING. TAKE THE KEY AND REACH THE PORTAL",
             "ALL ABILITIES UNLOCKED", "COMBINE EVERYTHING YOU LEARNED TO ESCAPE",
             ABIL_ROTATE | ABIL_SCALE | ABIL_SHEAR | ABIL_FLIP);
    Fill(rm, 3, 22, 10, 27, '.');       // A: start chamber
    Fill(rm, 6, 12, 7, 21, '.');        // S1: shaft up
    Fill(rm, 3, 5, 19, 11, '.');        // H1: upper hall
    Fill(rm, 20, 8, 27, 8, '.');        // vent tunnel
    Fill(rm, 28, 5, 36, 11, '.');       // H2: upper right hall
    Fill(rm, 35, 12, 36, 21, '.');      // S2: shaft down
    Fill(rm, 21, 22, 36, 27, '.');      // LH: lower hall
    Fill(rm, 12, 24, 20, 25, '.');      // low corridor back to the start
    Fill(rm, 3, 24, 5, 24, '#');        // seals the exit alcove
    Put(rm, 10, 27, 'T'); Put(rm, 3, 5, 'C'); Put(rm, 4, 5, 'C'); Put(rm, 36, 5, 'T');
    SetSpawn(rm, 8, 26);
    AddSwitch(rm, SWITCH_HEAVY, 1, 10, 8, 11, 9);       AddGate(rm, 1, 20, 8, 20, 8);
    AddDrone(rm, 104.0f, 144.0f, 6, 35.0f);
    AddKey(rm, 31, 10);
    AddLaser(rm, 28, 22, 28, 27, 3.0f, 1.4f, 0.7f);
    AddSwitch(rm, SWITCH_PLATE, 2, 15, 25, 15, 25);     // floor plate
    AddSwitch(rm, SWITCH_PLATE, 2, 19, 24, 19, 24);     // ceiling plate
    AddGate(rm, 2, 14, 24, 14, 25);
    AddSwitch(rm, SWITCH_MIRROR, 3, 12, 24, 13, 25);    AddGate(rm, 3, 11, 24, 11, 25);
    AddDoor(rm, 5, 22, 5, 23);
    SetExit(rm, TR(3, 22, 4, 23), 3, 22, 4, 23);
}

void LoadRoom(Room& rm, int index) {
    rm.keys.clear(); rm.doors.clear(); rm.gates.clear();
    rm.switches.clear(); rm.lasers.clear(); rm.drones.clear();
    for (int r = 0; r < GRID_H; r++)
        for (int c = 0; c < GRID_W; c++) rm.tiles[r][c] = '#';
    switch (index) {
        case 0: BuildRoom0(rm); break;
        case 1: BuildRoom1(rm); break;
        case 2: BuildRoom2(rm); break;
        case 3: BuildRoom3(rm); break;
        case 4: BuildRoom4(rm); break;
        default: BuildRoom5(rm); break;
    }
}
