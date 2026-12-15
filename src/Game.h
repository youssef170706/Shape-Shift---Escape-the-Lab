/**
Game.h - game state, rules, puzzles and level progression.
This module contains NO OpenGL calls, so it can be tested without a window.
*/
#ifndef GAME_H
#define GAME_H
#include "Types.h"

struct MathPuzzleData { const char* question; const char* opts[4]; int correct; };
struct SeqPuzzleData  { const char* sequence; const char* opts[4]; int correct; };
struct LogicPuzzleData { const char* clues[3]; int order[3]; };
struct PatternPuzzleData { unsigned char steps[3][9]; unsigned char opts[4][9]; int correct; };

struct Game {
    GameState state;
    GameState settingsReturnState;
    int   roomIndex;
    Room  room;
    Player player;
    int   lives, deaths;
    float totalTime;     // seconds spent playing
    float roomTime;      // seconds in the current room (drives the lasers)
    float animTime;      // always running (menu animations)
    float stateTimer;    // intro countdown
    float msgTimer;      // how long the status message stays on screen
    float flashTimer;    // red flash after taking damage / losing heart
    char  msg[64];
    int   menuSel;       // selected button
    int   settingsSel;   // 0=master, 1=music, 2=back
    int   score, roomScore, bestScore;   // roomScore = points earned in the current room (lost if the room resets)
    float bumpTimer;          // throttle for wall-bump sound
    float damageSfxTimer;     // throttle for taking-damage sound
    float lowHealthWarnTimer; // periodic warning beep when health <= 20%
    bool  nearFinalGate;      // player is close enough to interact with the final gate

    // Final gate puzzle state
    PuzzleType puzzleType;
    float puzzleTimeLimit;    // adjustable initial solving time (default 10s)
    float puzzleTimer;
    int   puzzleIndex;
    int   puzzleSel;
    int   logicEntered[3];
    int   logicStep;
    float puzzleErrorTimer;
};
extern Game gGame;

void InitGame();
void StartNewGame();
void LoadLevel(int index);          // loads a room and shows its intro card
void RestartRoom();                 // rebuilds the current room (keys, gates, player)
void SetState(GameState s);
void ShowMessage(const char* text);
void UpdateGame(float dt);          // called ~60 times per second from OnTimer

// Puzzle data accessors (used by UI.cpp and Game.cpp)
const MathPuzzleData&    GetCurrentMathPuzzle();
const SeqPuzzleData&     GetCurrentSeqPuzzle();
const LogicPuzzleData&   GetCurrentLogicPuzzle();
const PatternPuzzleData& GetCurrentPatternPuzzle();
void SubmitPuzzleChoice(int choice);
void OpenFinalPuzzle();

// Event handlers called by Input.cpp
void HandleKeyPress(unsigned char lowerCaseKey);
void HandleMenuNav(int delta);
void HandleMenuHorizontal(int delta);
void HandleMouseMove(float wx, float wy);
void HandleMouseDrag(float wx, float wy);
void HandleMouseClick(float wx, float wy);
void HandlePopupMenu(int id);
void ActivateAction(int action);
int  BuildButtons(Button out[4]);   // buttons of the current screen

#endif
