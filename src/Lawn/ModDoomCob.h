// MY MOD: the Doom Cob. It takes the Coffee Bean's place, is never planted, and rains down like a cob shot.
#pragma once
#include "../ConstEnums.h"

class Board;
class GridItem;
namespace Sexy { class Graphics; }

constexpr SeedType SEED_DOOMCOB = SeedType::SEED_INSTANT_COFFEE;

// Where a plant sits in the unlock order and on the seed screens (the Doom Cob comes after the Melon-pult)
int ModSeedRank(int theSeedType);
// The plant that sits at a given place in that order
SeedType ModSeedAtRank(int theRank);

// theX, theY is the corner of the 80x80 box an ordinary plant would be drawn in
void ModDrawDoomCob(Sexy::Graphics* g, float theX, float theY, float theScaleX, float theScaleY);
// the twice-size picture shown while you are holding it; theX, theY is the tile corner
void ModDrawDoomCobHeld(Sexy::Graphics* g, float theX, float theY);
// a screen-wide chill that stays for theTicks, reaching zombies that arrive later
void ModStartLongChill(Board* theBoard, int theGridX, int theGridY, int theTicks);
void ModStartDoomCob(Board* theBoard, int theGridX, int theGridY);
void ModUpdateDoomCob(GridItem* theItem);
void ModDrawDoomCobItem(Sexy::Graphics* g, GridItem* theItem);
