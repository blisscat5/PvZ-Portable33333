// MY MOD: in-game mod menu
#pragma once

class Board;
namespace Sexy { class Graphics; }

void ModMenuUpdate(Board* theBoard);                  // runs every game tick
void ModMenuDraw(Board* theBoard, Sexy::Graphics* g); // draws HP numbers and the menu
bool ModMenuMouseDown(int x, int y);                  // true if the menu used the click
