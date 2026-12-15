/**
Config.h - global constants for Shape Shift: Escape the Lab.
Everything that a teammate may want to tweak (speeds, sizes, limits) lives here.
The logical world is 320 x 240 units (like the labs' gluOrtho2D idea),
split into a 40 x 30 grid of 8 x 8 "pixel art" tiles.
*/
#ifndef CONFIG_H
#define CONFIG_H

const float WORLD_W = 320.0f;
const float WORLD_H = 240.0f;
const float TILE    = 8.0f;
const int   GRID_W  = 40;
const int   GRID_H  = 30;

const int WINDOW_W  = 960;
const int WINDOW_H  = 720;
const int FRAME_MS  = 16;          // ~60 frames per second

// Player body: 10 x 10 collision box (half sizes below) for the Small Lab Robot.
const float PLAYER_HALF_W = 5.0f;
const float PLAYER_HALF_H = 5.0f;

const float MOVE_SPEED  = 60.0f;   // units per second

const int   START_LIVES          = 3;
const int   ROOM_COUNT           = 4;
const float MAX_HEALTH           = 100.0f;
const float LOW_HEALTH_THRESHOLD = 20.0f;
const float LASER_DAMAGE_RATE    = 20.0f;   // health lost per second under enemy laser
const float STATIC_LASER_DPS     = 45.0f;   // health lost per second in static blinking laser
const float ENEMY_DETECT_RANGE   = 76.0f;   // patrol robot detection radius
const float ENEMY_LASER_RANGE    = 88.0f;   // max patrol robot laser reach
const float PUZZLE_TIME_LIMIT    = 10.0f;   // initial solving time per puzzle (adjustable)
const float PI_F                 = 3.14159265f;

#endif
