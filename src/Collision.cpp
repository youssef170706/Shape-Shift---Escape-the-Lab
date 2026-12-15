#include <math.h>
#include "Collision.h"
#include "Player.h"

Rect TileRect(int col, int row) {
    Rect r;
    r.x = col * TILE;
    r.y = (GRID_H - 1 - row) * TILE;     // row 0 is the TOP row of the map
    r.w = TILE; r.h = TILE;
    return r;
}

bool IsSolidTile(char c) { return c == '#' || c == 'C' || c == 'T'; }

bool RectsOverlap(const Rect& a, const Rect& b) {
    return a.x < b.x + b.w && b.x < a.x + a.w &&
           a.y < b.y + b.h && b.y < a.y + a.h;
}

void PolyBounds(const Vec2 poly[4], Rect& out) {
    float minX = poly[0].x, maxX = poly[0].x, minY = poly[0].y, maxY = poly[0].y;
    for (int i = 1; i < 4; i++) {
        if (poly[i].x < minX) minX = poly[i].x;
        if (poly[i].x > maxX) maxX = poly[i].x;
        if (poly[i].y < minY) minY = poly[i].y;
        if (poly[i].y > maxY) maxY = poly[i].y;
    }
    out.x = minX; out.y = minY; out.w = maxX - minX; out.h = maxY - minY;
}

/*
Separating Axis Theorem (SAT): two convex shapes do NOT overlap if we can find an
axis on which their projections are separated. The player polygon is always a
parallelogram (an affine image of a rectangle), so the axes to test are the two
axes of the rectangle plus the two edge normals of the parallelogram.
This is an ADDITIONAL technique (not in the labs): it lets rotated / sheared shapes
collide exactly instead of using a loose bounding box.
*/
bool PolyRectOverlap(const Vec2 poly[4], const Rect& r) {
    const float EPS = 0.01f;          // touching is allowed, penetration is not
    Vec2 rc[4] = { {r.x, r.y}, {r.x + r.w, r.y}, {r.x + r.w, r.y + r.h}, {r.x, r.y + r.h} };
    Vec2 axes[4];
    axes[0].x = 1; axes[0].y = 0;
    axes[1].x = 0; axes[1].y = 1;
    for (int i = 0; i < 2; i++) {
        float ex = poly[i + 1].x - poly[i].x, ey = poly[i + 1].y - poly[i].y;
        float len = sqrtf(ex * ex + ey * ey);
        if (len < 0.0001f) len = 1.0f;
        axes[2 + i].x = -ey / len;
        axes[2 + i].y =  ex / len;
    }
    for (int a = 0; a < 4; a++) {
        float minP = 1e9f, maxP = -1e9f, minR = 1e9f, maxR = -1e9f;
        for (int i = 0; i < 4; i++) {
            float dp = poly[i].x * axes[a].x + poly[i].y * axes[a].y;
            float dr = rc[i].x * axes[a].x + rc[i].y * axes[a].y;
            if (dp < minP) minP = dp;
            if (dp > maxP) maxP = dp;
            if (dr < minR) minR = dr;
            if (dr > maxR) maxR = dr;
        }
        if (maxP < minR + EPS || maxR < minP + EPS) return false;   // gap found
    }
    return true;
}

bool PlayerOverlapsRect(const Player& p, const Rect& r) {
    Vec2 poly[4];
    GetPlayerPolygon(p, poly);
    return PolyRectOverlap(poly, r);
}

bool PlayerHitsSolid(const Player& p, const Room& room) {
    Vec2 poly[4];
    GetPlayerPolygon(p, poly);
    Rect b;
    PolyBounds(poly, b);
    if (b.x < 0 || b.y < 0 || b.x + b.w > WORLD_W || b.y + b.h > WORLD_H) return true;

    int c0 = (int)floorf(b.x / TILE), c1 = (int)floorf((b.x + b.w) / TILE);
    int rowTop = GRID_H - 1 - (int)floorf((b.y + b.h) / TILE);
    int rowBot = GRID_H - 1 - (int)floorf(b.y / TILE);
    if (c0 < 0) c0 = 0;
    if (c1 > GRID_W - 1) c1 = GRID_W - 1;
    if (rowTop < 0) rowTop = 0;
    if (rowBot > GRID_H - 1) rowBot = GRID_H - 1;

    for (int r = rowTop; r <= rowBot; r++)
        for (int c = c0; c <= c1; c++)
            if (IsSolidTile(room.tiles[r][c]) && PolyRectOverlap(poly, TileRect(c, r)))
                return true;

    for (size_t i = 0; i < room.gates.size(); i++)
        if (!room.gates[i].open && PolyRectOverlap(poly, room.gates[i].r)) return true;
    for (size_t i = 0; i < room.doors.size(); i++)
        if (!room.doors[i].open && PolyRectOverlap(poly, room.doors[i].r)) return true;
    if (!room.finalGate.unlocked && room.finalGate.r.w > 0 && PolyRectOverlap(poly, room.finalGate.r))
        return true;
    return false;
}

static bool PointInRect(Vec2 pt, const Rect& r) {
    return pt.x >= r.x && pt.x <= r.x + r.w && pt.y >= r.y && pt.y <= r.y + r.h;
}

bool PointHitsSolid(Vec2 pt, const Room& room) {
    if (pt.x < 0 || pt.y < 0 || pt.x >= WORLD_W || pt.y >= WORLD_H) return true;
    int c = (int)floorf(pt.x / TILE);
    int r = GRID_H - 1 - (int)floorf(pt.y / TILE);
    if (c < 0 || c >= GRID_W || r < 0 || r >= GRID_H) return true;
    if (IsSolidTile(room.tiles[r][c])) return true;
    for (size_t i = 0; i < room.gates.size(); i++)
        if (!room.gates[i].open && PointInRect(pt, room.gates[i].r)) return true;
    for (size_t i = 0; i < room.doors.size(); i++)
        if (!room.doors[i].open && PointInRect(pt, room.doors[i].r)) return true;
    if (!room.finalGate.unlocked && room.finalGate.r.w > 0 && PointInRect(pt, room.finalGate.r))
        return true;
    return false;
}

bool LineOfSightClear(Vec2 a, Vec2 b, const Room& room) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist < 1.0f) return true;
    int steps = (int)ceilf(dist / 2.0f);
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        Vec2 pt = { a.x + dx * t, a.y + dy * t };
        if (PointHitsSolid(pt, room)) return false;
    }
    return true;
}

Vec2 CastLaserRay(Vec2 origin, Vec2 dir, float maxDist, const Room& room, const Player& player, bool& hitPlayer) {
    hitPlayer = false;
    Rect pr = GetPlayerRect(player);
    float step = 1.5f;
    for (float d = 2.0f; d <= maxDist; d += step) {
        Vec2 pt = { origin.x + dir.x * d, origin.y + dir.y * d };
        if (PointHitsSolid(pt, room)) return pt;
        if (PointInRect(pt, pr)) {
            hitPlayer = true;
            return pt;
        }
    }
    Vec2 end = { origin.x + dir.x * maxDist, origin.y + dir.y * maxDist };
    return end;
}
