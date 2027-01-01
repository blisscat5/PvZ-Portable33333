// MY MOD: the Doom Cob
#include <memory>
#include <vector>

#include "Board.h"
#include "DoomCobArt.h"
#include "GridItem.h"
#include "ModDoomCob.h"
#include "Plant.h"
#include "Zombie.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "graphics/Graphics.h"
#include "graphics/MemoryImage.h"
#include "../PvzpLib/PvzpCommon.h"
#include "../PvzpLib/PvzpFoley.h"
#include "../PvzpLib/PvzpParticle.h"

namespace
{
	constexpr int FALL_TICKS = 200;
	constexpr int CHILL_TICKS = 6000; // 60 seconds
	constexpr int DOOM_CRATER_TICKS = 18000;

	Image* DoomCobImage()
	{
		static std::unique_ptr<MemoryImage> aImage;
		if (!aImage)
		{
			aImage = std::make_unique<MemoryImage>(gLawnApp);
			std::vector<uint32_t> aBits(gDoomCobPixels, gDoomCobPixels + DOOMCOB_ART_WIDTH * DOOMCOB_ART_HEIGHT);
			aImage->SetBits(aBits.data(), DOOMCOB_ART_WIDTH, DOOMCOB_ART_HEIGHT);
			aImage->mHasAlpha = true;
			aImage->mHasTrans = true;
		}
		return aImage.get();
	}

	void Strike(GridItem* theItem)
	{
		LawnApp* aApp = theItem->mApp;
		Board* aBoard = theItem->mBoard;
		int aCol = theItem->mGridX, aRow = theItem->mGridY;

		// a Jalapeno in every lane: melt the ice first, so that Zombonis leave nothing behind
		aApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
		aApp->PlayFoley(FoleyType::FOLEY_JUICY);
		for (int i = 0; i < MAX_GRID_SIZE_Y; i++)
		{
			aBoard->mIceTimer[i] = std::min(aBoard->mIceTimer[i], 20);
			if (aBoard->mPlantRow[i] != PlantRowType::PLANTROW_DIRT)
				aBoard->DoFwoosh(i);
		}
		for (GridItem* aOther : aBoard->mGridItems)
		{
			if (!aOther->mDead && aOther->mGridItemType == GridItemType::GRIDITEM_LADDER)
				aOther->GridItemDie();
		}

		// 10800 damage to everything, Screen Door zombies included
		std::vector<Zombie*> aTargets;
		for (Zombie* aZombie : aBoard->mZombies)
		{
			if (!aZombie->mDead && aZombie->EffectedByDamage(127))
				aTargets.push_back(aZombie);
		}
		for (Zombie* aZombie : aTargets)
		{
			if (aZombie->mDead)
				continue;
			aZombie->RemoveColdEffects();
			aZombie->ModNovaHit();
		}

		// the Doom-shroom part, on the chosen tile only
		for (Plant* aPlant : aBoard->mPlants)
		{
			if (!aPlant->mDead && aPlant->mRow == aRow && aPlant->mPlantCol == aCol)
				aPlant->Die();
		}
		for (GridItem* aOther : aBoard->mGridItems)
		{
			if (!aOther->mDead && aOther->mGridX == aCol && aOther->mGridY == aRow &&
				(aOther->mGridItemType == GridItemType::GRIDITEM_GRAVESTONE || aOther->mGridItemType == GridItemType::GRIDITEM_CRATER))
				aOther->GridItemDie();
		}
		aApp->AddPvzpParticle(theItem->mPosX + 40.0f, theItem->mPosY + 40.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_DOOM);
		aBoard->AddACrater(aCol, aRow)->mGridItemCounter = DOOM_CRATER_TICKS;
		aApp->PlaySample(SOUND_DOOMSHROOM);
		aBoard->ShakeBoard(3, -4);
	}
}

int ModSeedRank(int theSeedType)
{
	int aCoffee = static_cast<int>(SEED_DOOMCOB);
	int aMelon = static_cast<int>(SeedType::SEED_MELONPULT);
	if (theSeedType == aCoffee)
		return aMelon;
	if (theSeedType > aCoffee && theSeedType <= aMelon)
		return theSeedType - 1;
	return theSeedType;
}

SeedType ModSeedAtRank(int theRank)
{
	int aCoffee = static_cast<int>(SEED_DOOMCOB);
	int aMelon = static_cast<int>(SeedType::SEED_MELONPULT);
	if (theRank == aMelon)
		return SEED_DOOMCOB;
	if (theRank >= aCoffee && theRank < aMelon)
		return static_cast<SeedType>(theRank + 1);
	return static_cast<SeedType>(theRank);
}

void ModDrawDoomCob(Graphics* g, float theX, float theY, float theScaleX, float theScaleY)
{
	float aHeight = 90.0f;
	float aScale = aHeight / DOOMCOB_ART_HEIGHT;
	float aWidth = DOOMCOB_ART_WIDTH * aScale;
	PvzpDrawImageScaledF(g, DoomCobImage(), theX + (40.0f - aWidth / 2) * theScaleX, theY - 6.0f * theScaleY,
		aScale * theScaleX, aScale * theScaleY);
}

void ModDrawDoomCobHeld(Graphics* g, float theX, float theY)
{
	ModDrawDoomCob(g, theX - 40.0f, theY - 58.0f, 2.0f, 2.0f);
}

void ModStartDoomCob(Board* theBoard, int theGridX, int theGridY)
{
	GridItem* aItem = theBoard->mGridItems.DataArrayAlloc();
	aItem->mGridItemType = GridItemType::GRIDITEM_DOOMCOB;
	aItem->mGridItemState = GridItemState::GRIDITEM_STATE_NORMAL;
	aItem->mGridX = theGridX;
	aItem->mGridY = theGridY;
	aItem->mPosX = static_cast<float>(theBoard->GridToPixelX(theGridX, theGridY));
	aItem->mPosY = static_cast<float>(theBoard->GridToPixelY(theGridX, theGridY));
	aItem->mGridItemCounter = FALL_TICKS;
	aItem->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0);
	theBoard->mApp->PlayFoley(FoleyType::FOLEY_COB_LAUNCH);
}

void ModStartLongChill(Board* theBoard, int theGridX, int theGridY, int theTicks)
{
	GridItem* aItem = theBoard->mGridItems.DataArrayAlloc();
	aItem->mGridItemType = GridItemType::GRIDITEM_DOOMCOB;
	aItem->mGridItemState = GridItemState::GRIDITEM_STATE_DOOMCOB_CHILL;
	aItem->mGridX = theGridX;
	aItem->mGridY = theGridY;
	aItem->mGridItemCounter = theTicks;
	aItem->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0);
	for (Zombie* aZombie : theBoard->mZombies)
	{
		if (!aZombie->mDead && aZombie->CanBeChilled() && aZombie->mChilledCounter < theTicks)
		{
			aZombie->mChilledCounter = theTicks;
			aZombie->UpdateAnimSpeed();
		}
	}
}

// The same item falls (state NORMAL), strikes, then stays on as the invisible lingering chill
void ModUpdateDoomCob(GridItem* theItem)
{
	bool aChilling = theItem->mGridItemState != GridItemState::GRIDITEM_STATE_NORMAL;
	if (theItem->mGridItemCounter > 0)
		theItem->mGridItemCounter--;

	if (!aChilling)
	{
		if (theItem->mGridItemCounter == 0)
		{
			Strike(theItem);
			theItem->mGridItemState = GridItemState::GRIDITEM_STATE_DOOMCOB_CHILL;
			theItem->mGridItemCounter = CHILL_TICKS;
		}
		return;
	}

	if (theItem->mGridItemCounter == 0)
	{
		theItem->GridItemDie();
		return;
	}
	for (Zombie* aZombie : theItem->mBoard->mZombies)
	{
		if (!aZombie->mDead && aZombie->mChilledCounter <= 1 && aZombie->CanBeChilled())
		{
			aZombie->mChilledCounter = theItem->mGridItemCounter;
			aZombie->UpdateAnimSpeed();
		}
	}
}

void ModDrawDoomCobItem(Graphics* g, GridItem* theItem)
{
	if (theItem->mGridItemState != GridItemState::GRIDITEM_STATE_NORMAL)
		return;

	float aHeight = theItem->mGridItemCounter * 5.0f; // drops from well above the screen
	ModDrawDoomCob(g, theItem->mPosX - 72.0f, theItem->mPosY - aHeight - 145.0f, 2.8f, 2.8f);
}
