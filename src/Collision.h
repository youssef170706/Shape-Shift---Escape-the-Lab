/** Collision.h - geometry helpers and collision tests. */
#ifndef COLLISION_H
#define COLLISION_H
#include "Types.h"

Rect TileRect(int col, int row);                       // world rectangle of a tile
bool IsSolidTile(char c);
bool RectsOverlap(const Rect& a, const Rect& b);
void PolyBounds(const Vec2 poly[4], Rect& out);        // axis-aligned bounds
bool PolyRectOverlap(const Vec2 poly[4], const Rect& r);
bool PlayerOverlapsRect(const Player& p, const Rect& r);
/** True if the player's collision box touches a wall, closed gate/door or leaves the world. */
bool PlayerHitsSolid(const Player& p, const Room& room);
/** True if a world point is inside a solid tile or closed door/gate. */
bool PointHitsSolid(Vec2 pt, const Room& room);
/** True if segment from `a` to `b` is unobstructed by walls or closed doors/gates. */
bool LineOfSightClear(Vec2 a, Vec2 b, const Room& room);
/** Casts a ray from `origin` along `dir` up to `maxDist` and returns the hit point (or player hit). */
Vec2 CastLaserRay(Vec2 origin, Vec2 dir, float maxDist, const Room& room, const Player& player, bool& hitPlayer);

#endif
