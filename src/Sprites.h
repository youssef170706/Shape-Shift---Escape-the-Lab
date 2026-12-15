/**
Sprites.h - pixel art stored directly in the source code.
Every sprite is an 8 x 8 grid of characters; each character is a palette colour
('.' = transparent). Each "pixel" is drawn as a 1 x 1 world-unit GL_QUADS,
so no image files or external libraries are needed.
*/
#ifndef SPRITES_H
#define SPRITES_H

struct Sprite8 { const char* rows[8]; };

extern const Sprite8 SPR_KEY, SPR_DOOR, SPR_GATE, SPR_PLATE;
extern const Sprite8 SPR_EXIT1, SPR_EXIT2, SPR_CONSOLE, SPR_TUBE;
extern const Sprite8 SPR_HEART_FULL, SPR_HEART_EMPTY, SPR_ROBOT1, SPR_ROBOT2;

/** Draws a sprite with its bottom-left corner at (x,y). swapFrom/swapTo replace one palette colour. */
void DrawSprite8(const Sprite8& s, float x, float y, float alpha = 1.0f, char swapFrom = 0, char swapTo = 0);
/** Draws the Small Lab Robot ("Bolt") centred on (0,0) in simple pixel art. */
void DrawSmallLabRobot(int facing, bool moving, float animTime);

#endif
