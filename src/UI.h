/** UI.h - pixel font, HUD and the menu / pause / game-over / victory screens. */
#ifndef UI_H
#define UI_H
#include "Types.h"

void DrawPixelText(const char* s, float x, float y, float px);
void DrawTextShadow(const char* s, float x, float y, float px, float r, float g, float b);
void DrawTextCentered(const char* s, float cx, float y, float px, float r, float g, float b);
float PixelTextWidth(const char* s, float px);

void DrawHUD();
void DrawMenuScreen();
void DrawSettingsScreen();
void DrawHelpScreen();
void DrawIntroOverlay();
void DrawPuzzleOverlay();
void DrawPauseOverlay();
void DrawGameOverScreen();
void DrawWinScreen();

#endif
