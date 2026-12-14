/** Player.h - the transformable shape (logic only; drawing is in Render.cpp). */
#ifndef PLAYER_H
#define PLAYER_H
#include "Types.h"

void ResetTransform(Player& p);                     // rot 0, scale 1, shear 0, no flip
void ResetPlayer(Player& p, const Room& room);      // spawn point + default shape + no keys
/**
Computes the 4 corners of the player's rectangle after ALL transformations.
Order (same as the OpenGL calls used when drawing):
    Translate -> Rotate -> Flip(Scale(-1,1)) -> Shear -> Scale
*/
void GetPlayerPolygon(const Player& p, Vec2 out[4]);

#endif
