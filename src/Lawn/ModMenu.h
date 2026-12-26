// MY MOD: in-game mod menu
#pragma once

#include <string>
#include "../SexyAppFramework/misc/Rect.h"

class Board;
class LawnApp;
namespace Sexy { class Graphics; }

void ModMenuUpdate(Board* theBoard);                  // runs every game tick
void ModMenuDraw(Board* theBoard, Sexy::Graphics* g); // draws HP numbers and the menu
bool ModMenuMouseDown(Board* theBoard, int x, int y); // true if the menu used the click
bool ModMenuEnabled(LawnApp* theApp);                 // the checkbox on the Options screen
// the stone button and tombstone window, shared with the sandbox
void ModDrawButton(Sexy::Graphics* g, const Sexy::Rect& r, const std::string& theText, bool isDown);
void ModDrawWindow(Sexy::Graphics* g, const Sexy::Rect& r);
int ModDifficulty(LawnApp* theApp);                   // 1, 2 or 3
void ModMenuSetDifficulty(LawnApp* theApp, int theLevel); // slider on the Options screen
void ModMenuSetEnabled(LawnApp* theApp, bool isEnabled);
bool ModMenuMouseDrag(int x, int y);                  // true while dragging the menu
void ModMenuMouseUp();
void ModMenuBoardClosed(LawnApp* theApp);             // back to normal speed
