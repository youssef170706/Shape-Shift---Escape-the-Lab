/** Player.h - Small Lab Robot state and bounds (drawing is in Render.cpp / Sprites.cpp). */
#ifndef PLAYER_H
#define PLAYER_H
#include "Types.h"

void ResetPlayer(Player& p, const Room& room);      // spawn point + full health + no keys
Rect GetPlayerRect(const Player& p);                // axis-aligned collision box
void GetPlayerPolygon(const Player& p, Vec2 out[4]);

#endif
