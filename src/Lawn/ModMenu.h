// MY MOD: in-game mod menu
#pragma once

class Board;
class LawnApp;
namespace Sexy { class Graphics; }

void ModMenuUpdate(Board* theBoard);                  // runs every game tick
void ModMenuDraw(Board* theBoard, Sexy::Graphics* g); // draws HP numbers and the menu
bool ModMenuMouseDown(int x, int y);                  // true if the menu used the click
bool ModMenuMouseDrag(int x, int y);                  // true while dragging the menu
void ModMenuMouseUp();
void ModMenuBoardClosed(LawnApp* theApp);             // back to normal speed
