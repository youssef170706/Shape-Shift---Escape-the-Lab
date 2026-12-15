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
    STATE_MENU, STATE_SETTINGS, STATE_HELP, STATE_INTRO, STATE_PLAYING,
    STATE_PUZZLE, STATE_PAUSED, STATE_GAMEOVER, STATE_WIN
};

// NOTE: not named SW_* because windows.h already defines SW_NORMAL, SW_HIDE...
enum SwitchType {
    SWITCH_PLATE     // any contact activates it
};

enum PuzzleType {
    PUZZLE_MATH,
    PUZZLE_SEQUENCE,
    PUZZLE_LOGIC,
    PUZZLE_PATTERN
};

enum ButtonAction {
    ACT_PLAY, ACT_SETTINGS, ACT_HELP, ACT_QUIT, ACT_RESUME,
    ACT_RESTART_ROOM, ACT_MENU, ACT_RETRY, ACT_BACK
};

/** The player character (Small Lab Robot - Bolt). */
struct Player {
    float x, y;        // centre position
    float health;      // 0..100 health bar
    int   keys;        // keys carried
    float invuln;      // seconds of invulnerability left after respawn
    int   facing;      // 0=down, 1=up, 2=left, 3=right
    bool  moving;      // true while moving (animates treads)
};

struct KeyItem { Vec2 pos; bool taken; };
struct KeyDoor { Rect r; bool open; };
struct Gate    { int id; Rect r; bool open; };
struct Switch  { SwitchType type; int target; Rect r; bool active; };
struct Laser   { Rect r; float period, onTime, phase; bool on; };

struct PatrolRobot {
    Vec2  a, b;        // patrol route endpoints
    Vec2  pos;         // current centre
    float speed;
    int   dir;         // 1 toward b, -1 toward a
    int   facing;      // 0=down, 1=up, 2=left, 3=right
    int   state;       // 0=patrol, 1=alert telegraph, 2=attack (laser)
    float stateTimer;  // windup or lost-sight grace timer
    float fireTimer;   // laser sound throttle
    Vec2  aimEnd;      // where the laser beam terminates
    bool  laserOn;
    bool  hitPlayer;
};

struct FinalGate {
    Rect       r;
    PuzzleType puzzleType;
    bool       unlocked;
};

struct Room {
    std::string name, hint, intro1, intro2;
    char  tiles[GRID_H][GRID_W];   // '#' wall, '.' floor, 'C' console, 'T' tube
    Vec2  spawn;
    Rect  exitRect;
    FinalGate finalGate;
    std::vector<KeyItem>     keys;
    std::vector<KeyDoor>     doors;
    std::vector<Gate>        gates;
    std::vector<Switch>      switches;
    std::vector<Laser>       lasers;
    std::vector<PatrolRobot> robots;
};

struct Button { Rect r; const char* label; int action; };

#endif
