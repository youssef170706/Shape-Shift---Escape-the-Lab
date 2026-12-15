#include "Player.h"

void ResetPlayer(Player& p, const Room& room) {
    p.x = room.spawn.x;
    p.y = room.spawn.y;
    p.health = MAX_HEALTH;
    p.keys = 0;
    p.invuln = 0.0f;
    p.facing = 0;
    p.moving = false;
}

Rect GetPlayerRect(const Player& p) {
    Rect r = { p.x - PLAYER_HALF_W, p.y - PLAYER_HALF_H,
               PLAYER_HALF_W * 2.0f, PLAYER_HALF_H * 2.0f };
    return r;
}

void GetPlayerPolygon(const Player& p, Vec2 out[4]) {
    Rect r = GetPlayerRect(p);
    out[0].x = r.x;        out[0].y = r.y;
    out[1].x = r.x + r.w;  out[1].y = r.y;
    out[2].x = r.x + r.w;  out[2].y = r.y + r.h;
    out[3].x = r.x;        out[3].y = r.y + r.h;
}
