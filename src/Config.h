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

// Player body: a 20 x 10 rectangle (half sizes below), transformed every frame.
const float PLAYER_HALF_W = 10.0f;
const float PLAYER_HALF_H = 5.0f;

const float MOVE_SPEED  = 60.0f;   // units per second
const float ROT_SPEED   = 110.0f;  // degrees per second
const float SCALE_SPEED = 0.9f;    // scale units per second
const float SHEAR_SPEED = 1.2f;    // shear units per second

const float MIN_SCALE   = 0.5f;
const float MAX_SCALE   = 2.0f;
const float MAX_SHEAR   = 1.5f;
const float HEAVY_SCALE = 1.5f;    // scale needed to press a heavy plate

const int   START_LIVES = 3;
const int   ROOM_COUNT  = 6;
const float PI_F        = 3.14159265f;

#endif
