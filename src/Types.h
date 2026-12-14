/**
Types.h - shared data structures. This file is the "contract" between the
modules: every teammate includes it, nobody changes it without telling the team.
*/
#ifndef TYPES_H
#define TYPES_H

#include <vector>
#include <string>
#include "Config.h"

struct Vec2 { float x, y; };
struct Rect { float x, y, w, h; };      // x,y = bottom-left corner (world units)

enum GameState {
    STATE_MENU, STATE_HELP, STATE_INTRO, STATE_PLAYING,
    STATE_PAUSED, STATE_GAMEOVER, STATE_WIN
};

// NOTE: not named SW_* because windows.h already defines SW_NORMAL, SW_HIDE...
enum SwitchType {
    SWITCH_PLATE,    // any contact activates it
    SWITCH_HEAVY,    // needs scale >= HEAVY_SCALE
    SWITCH_MIRROR,   // needs the shape to be flipped (reflected)
    SWITCH_NORMAL    // needs the shape NOT flipped
};

// Bit flags: which transformations a room allows.
enum Ability { ABIL_ROTATE = 1, ABIL_SCALE = 2, ABIL_SHEAR = 4, ABIL_FLIP = 8 };

enum ButtonAction {
    ACT_PLAY, ACT_HELP, ACT_QUIT, ACT_RESUME,
    ACT_RESTART_ROOM, ACT_MENU, ACT_RETRY, ACT_BACK
};

/** The player's shape = position + the five transformations of the course. */
struct Player {
    float x, y;        // translation (centre of the shape)
    float rot;         // rotation in degrees (counter-clockwise)
    float scale;       // uniform scale
    float shear;       // x-shear factor:  x' = x + shear * y
    bool  flip;        // reflection (mirror on the shape's own Y axis)
    int   keys;        // keys carried
    float invuln;      // seconds of invulnerability left after respawn
};

struct KeyItem { Vec2 pos; bool taken; };
struct KeyDoor { Rect r; bool open; };
struct Gate    { int id; Rect r; bool open; };
struct Switch  { SwitchType type; int target; Rect r; bool active; };
struct Laser   { Rect r; float period, onTime, phase; bool on; };
struct Drone   { Rect r; float minX, maxX, speed; int dir; };

struct Room {
    std::string name, hint, intro1, intro2;
    int   abilities;
    char  tiles[GRID_H][GRID_W];   // '#' wall, '.' floor, 'C' console, 'T' tube
    Vec2  spawn;
    Rect  exitRect;
    std::vector<KeyItem> keys;
    std::vector<KeyDoor> doors;
    std::vector<Gate>    gates;
    std::vector<Switch>  switches;
    std::vector<Laser>   lasers;
    std::vector<Drone>   drones;
};

struct Button { Rect r; const char* label; int action; };

#endif
