/** Input.h - keyboard / mouse callbacks (lab style: OnKeyPress, OnSpecialKeyPress, mouse). */
#ifndef INPUT_H
#define INPUT_H

// Callbacks registered in InitGraphics() (main.cpp)
void OnKeyPress(unsigned char key, int x, int y);
void OnKeyRelease(unsigned char key, int x, int y);
void OnSpecialKeyPress(int key, int x, int y);
void OnSpecialKeyRelease(int key, int x, int y);
void OnMouseButton(int button, int state, int x, int y);
void OnMouseMove(int x, int y);
void OnMouseDrag(int x, int y);
void OnMenu(int id);
void CreateGamePopupMenu();

// Polled by the game every frame (held keys)
bool InputHeld(char lowerCaseKey);
bool InputLeft();
bool InputRight();
bool InputUp();
bool InputDown();

// Set by OnReshape() so mouse pixels can be converted to world units
void SetViewportInfo(int winW, int winH, int vx, int vy, int vw, int vh);

#endif
