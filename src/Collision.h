/** Collision.h - geometry helpers and collision tests. */
#ifndef COLLISION_H
#define COLLISION_H
#include "Types.h"

Rect TileRect(int col, int row);                       // world rectangle of a tile
bool IsSolidTile(char c);
bool RectsOverlap(const Rect& a, const Rect& b);
void PolyBounds(const Vec2 poly[4], Rect& out);        // axis-aligned bounds
/** Exact test between the transformed player polygon and a rectangle (SAT). */
bool PolyRectOverlap(const Vec2 poly[4], const Rect& r);
bool PlayerOverlapsRect(const Player& p, const Rect& r);
/** True if the player's shape touches a wall, closed gate/door or leaves the world. */
bool PlayerHitsSolid(const Player& p, const Room& room);

#endif
