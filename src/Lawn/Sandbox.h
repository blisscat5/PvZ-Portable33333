// MY MOD: the Custom I, Zombie sandbox (Puzzle, page 2). A pool lawn where you place everything yourself.
#pragma once

class Board;
class LawnApp;
namespace Sexy { class Graphics; }

bool IsSandbox(LawnApp* theApp);
void SandboxDraw(Board* theBoard, Sexy::Graphics* g);
bool SandboxMouseDown(Board* theBoard, int x, int y, int theClickCount); // true if the sandbox used the click
void SandboxReset();
