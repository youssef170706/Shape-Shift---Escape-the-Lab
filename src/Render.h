/** Render.h - drawing of the world (tiles, objects, player). No game logic here. */
#ifndef RENDER_H
#define RENDER_H
#include "Types.h"

void BuildRoomBackground(const Room& room);   // compiles the static tiles into a display list
void DrawQuad(float x, float y, float w, float h);
void DrawOverlay(float r, float g, float b, float alpha);   // full-screen tint
void DrawPlayer(const Player& p);             // uses glTranslatef/glRotatef/glScalef + shear matrix
void DrawWorld();                             // room + objects + player
void RenderFrame();                           // draws whatever the current GameState needs

#endif
