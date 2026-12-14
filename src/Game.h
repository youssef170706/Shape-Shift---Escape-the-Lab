/**
Game.h - game state, rules, puzzles and level progression.
This module contains NO OpenGL calls, so it can be tested without a window.
*/
#ifndef GAME_H
#define GAME_H
#include "Types.h"

struct Game {
    GameState state;
    int   roomIndex;
    Room  room;
    Player player;
    int   lives, deaths;
    float totalTime;     // seconds spent playing
    float roomTime;      // seconds in the current room (drives the lasers)
    float animTime;      // always running (menu animations)
    float stateTimer;    // intro countdown
    float msgTimer;      // how long the status message stays on screen
    float flashTimer;    // red flash after dying
    char  msg[64];
    int   menuSel;       // selected button
    int   score, roomScore, bestScore;   // roomScore = points earned in the current room (lost if the room resets)
    float tickTimer, bumpTimer;          // throttle for transform / wall-bump sounds
};
extern Game gGame;

void InitGame();
void StartNewGame();
void LoadLevel(int index);          // loads a room and shows its intro card
void RestartRoom();                 // rebuilds the current room (keys, gates, player)
void SetState(GameState s);
void ShowMessage(const char* text);
void UpdateGame(float dt);          // called ~60 times per second from OnTimer

// Event handlers called by Input.cpp
void HandleKeyPress(unsigned char lowerCaseKey);
void HandleMenuNav(int delta);
void HandleMouseMove(float wx, float wy);
void HandleMouseClick(float wx, float wy);
void HandlePopupMenu(int id);
void ActivateAction(int action);
int  BuildButtons(Button out[4]);   // buttons of the current screen

#endif
