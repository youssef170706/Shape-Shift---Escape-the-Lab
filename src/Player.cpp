#include <math.h>
#include "Player.h"

void ResetTransform(Player& p) {
    p.rot = 0.0f; p.scale = 1.0f; p.shear = 0.0f; p.flip = false;
}

void ResetPlayer(Player& p, const Room& room) {
    p.x = room.spawn.x; p.y = room.spawn.y;
    ResetTransform(p);
    p.keys = 0; p.invuln = 0.0f;
}

void GetPlayerPolygon(const Player& p, Vec2 out[4]) {
    static const float cx[4] = { -1,  1, 1, -1 };
    static const float cy[4] = { -1, -1, 1,  1 };
    float rad = p.rot * PI_F / 180.0f;
    float c = cosf(rad), s = sinf(rad);
    for (int i = 0; i < 4; i++) {
        float x = cx[i] * PLAYER_HALF_W * p.scale;      // scale
        float y = cy[i] * PLAYER_HALF_H * p.scale;
        x += p.shear * y;                                // shear (Lab 5 matrix)
        if (p.flip) x = -x;                              // reflection
        out[i].x = p.x + x * c - y * s;                  // rotation + translation
        out[i].y = p.y + x * s + y * c;
    }
}
