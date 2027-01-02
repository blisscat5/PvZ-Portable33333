// MY MOD: the Custom I, Zombie sandbox. PLANTS and ZOMBIES open a picker, then click the lawn
// to place as many as you like. Right click puts the held one away.
#include "Sandbox.h"
#include "ModDoomCob.h"

#include <algorithm>
#include <string>
#include <vector>

#include "Board.h"
#include "GridItem.h"
#include "ModMenu.h"
#include "Plant.h"
#include "SeedPacket.h"
#include "Zombie.h"
#include "System/ReanimationLawn.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "../GameConstants.h"
#include "../PvzpLib/PvzpStringFile.h"
#include "../SexyAppFramework/graphics/Graphics.h"
#include "../SexyAppFramework/widget/WidgetManager.h"

using namespace Sexy;

namespace
{
	enum class Held { NOTHING, PLANT, ZOMBIE, REMOVE };
	enum class Picker { CLOSED, PLANTS, ZOMBIES };

	Held gHeld = Held::NOTHING;
	Picker gPicker = Picker::CLOSED;
	SeedType gSeed = SeedType::SEED_PEASHOOTER;
	ZombieType gZombie = ZombieType::ZOMBIE_NORMAL;

	const Rect kPlantsButton(5, 4, 110, 36);
	const Rect kZombiesButton(118, 4, 120, 36);
	const Rect kRemoveButton(241, 4, 110, 36);
	const Rect kClearButton(354, 4, 100, 36);
	const Rect kAreaButton(457, 4, 128, 36);
	const Rect kChiliButton(588, 4, 80, 36);
	bool gChili = false;

	const BackgroundType kAreas[] = { BackgroundType::BACKGROUND_1_DAY, BackgroundType::BACKGROUND_2_NIGHT, BackgroundType::BACKGROUND_3_POOL,
		BackgroundType::BACKGROUND_4_FOG, BackgroundType::BACKGROUND_5_ROOF, BackgroundType::BACKGROUND_6_BOSS };
	const char* const kAreaNames[] = { "DAY", "NIGHT", "POOL", "NIGHT POOL", "ROOF", "NIGHT ROOF" };

	int AreaIndex(const Board* theBoard)
	{
		for (int i = 0; i < 6; i++)
			if (theBoard->mBackground == kAreas[i])
				return i;
		return 2;
	}
	const Rect kWindow(70, 45, 660, 550);

	const int kPlantColumns = 8, kZombieColumns = 8;
	Rect PlantCell(int i) { return Rect(kWindow.mX + 68 + (i % kPlantColumns) * 66, kWindow.mY + 88 + (i / kPlantColumns) * 72, 50, 70); }
	Rect ZombieCell(int i) { return Rect(kWindow.mX + 42 + (i % kZombieColumns) * 72, kWindow.mY + 88 + (i / kZombieColumns) * 78, 72, 74); }

	// every zombie except Dr. Zomboss, who only works in his own level
	std::vector<ZombieType> ZombieList()
	{
		std::vector<ZombieType> aList;
		for (int i = 0; i < static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES); i++)
			if (static_cast<ZombieType>(i) != ZombieType::ZOMBIE_BOSS)
				aList.push_back(static_cast<ZombieType>(i));
		aList.push_back(ZombieType::ZOMBIE_CACHED_HELMET);
		return aList;
	}

	int PlantCount() { return static_cast<int>(SeedType::SEED_IMITATER); }

	std::string ZombieLabel(ZombieType theType)
	{
		switch (theType)
		{
		case ZombieType::ZOMBIE_PEA_HEAD:            return "Peashooter Zombie";
		case ZombieType::ZOMBIE_WALLNUT_HEAD:        return "Wall-nut Zombie";
		case ZombieType::ZOMBIE_JALAPENO_HEAD:       return "Jalapeno Zombie";
		case ZombieType::ZOMBIE_GATLING_HEAD:        return "Gatling Pea Zombie";
		case ZombieType::ZOMBIE_SQUASH_HEAD:         return "Squash Zombie";
		case ZombieType::ZOMBIE_TALLNUT_HEAD:        return "Tall-nut Zombie";
		case ZombieType::ZOMBIE_SNOWPEA_HEAD:        return "Snow Pea Zombie";
		case ZombieType::ZOMBIE_ICESHROOM_HEAD:      return "Ice-shroom Zombie";
		case ZombieType::ZOMBIE_THREEPEATER_HEAD:    return "Threepeater Zombie";
		case ZombieType::ZOMBIE_FUMESHROOM_HEAD:     return "Fume-shroom Zombie";
		case ZombieType::ZOMBIE_UMBRELLA_HEAD:       return "Umbrella Leaf Zombie";
		case ZombieType::ZOMBIE_FORAYER:             return "Forayer Zombie";
		case ZombieType::ZOMBIE_TALLNUT_GARGANTUAR:  return "Tall-nut Gargantuar";
		case ZombieType::ZOMBIE_GIGA_FOOTBALL:       return "Giga Football Zombie";
		case ZombieType::ZOMBIE_SNORKEL_BOX:         return "Snorkel Box Zombie";
		case ZombieType::ZOMBIE_DANCING_MJ:          return "Dancing MJ Zombie";
		case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:   return "Red-eye Gargantuar";
		case ZombieType::ZOMBIE_CACHED_HELMET:       return "Helmet Zombie";
		default:
			return std::string(PvzpStringTranslate("[" + std::string(GetZombieDefinition(theType).mZombieName) + "]"));
		}
	}

	void DrawZombiePicture(LawnApp* theApp, Graphics* g, int x, int y, ZombieType theType)
	{
		Graphics aGraphics(*g);
		aGraphics.ClipRect(x, y, 72, 74);
		aGraphics.Translate(x, y - 6);
		aGraphics.mScaleX = 0.5f;
		aGraphics.mScaleY = 0.5f;
		ZombieType aPicture = theType;
		switch (theType)
		{
		case ZombieType::ZOMBIE_POLEVAULTER:  aPicture = ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE; break;
		case ZombieType::ZOMBIE_FLAG:         aGraphics.TranslateF(2, 10); break;
		case ZombieType::ZOMBIE_TRAFFIC_CONE: aGraphics.TranslateF(0, 12); break;
		case ZombieType::ZOMBIE_PAIL:         aGraphics.TranslateF(0, 9); break;
		case ZombieType::ZOMBIE_FOOTBALL:     aGraphics.TranslateF(-15, -1); break;
		case ZombieType::ZOMBIE_GARGANTUAR:
		case ZombieType::ZOMBIE_REDEYE_GARGANTUAR: aGraphics.TranslateF(15, 17); break;
		case ZombieType::ZOMBIE_IMP:          aGraphics.TranslateF(-8, -7); break;
		case ZombieType::ZOMBIE_DANCER:       aGraphics.TranslateF(0, 15); break;
		case ZombieType::ZOMBIE_CATAPULT:     aGraphics.TranslateF(-24, -1); break;
		case ZombieType::ZOMBIE_CACHED_HELMET: aGraphics.TranslateF(0, 9); break;
		default: break;
		}
		theApp->mReanimatorCache->DrawCachedZombie(&aGraphics, 0, 0, aPicture);
	}

	// 0 = lily pad or flower pot, 1 = ordinary plant, 2 = pumpkin, 3 = coffee bean
	int PlantLayer(SeedType theType)
	{
		if (theType == SeedType::SEED_LILYPAD || theType == SeedType::SEED_FLOWERPOT) return 0;
		if (theType == SeedType::SEED_PUMPKINSHELL) return 2;
		if (theType == SeedType::SEED_INSTANT_COFFEE) return 3;
		return 1;
	}

	bool Covers(const Plant* thePlant, int theCol, int theRow)
	{
		return !thePlant->mDead && thePlant->mRow == theRow && (thePlant->mPlantCol == theCol ||
			(thePlant->mSeedType == SeedType::SEED_COBCANNON && thePlant->mPlantCol == theCol - 1));
	}

	Plant* PlantAt(Board* theBoard, int theCol, int theRow, int theLayer)
	{
		for (Plant* aPlant : theBoard->mPlants)
			if (Covers(aPlant, theCol, theRow) && PlantLayer(aPlant->mSeedType) == theLayer)
				return aPlant;
		return nullptr;
	}

	void PlacePlant(Board* theBoard, int x, int y)
	{
		int aCol = theBoard->PixelToGridX(x, y);
		int aRow = theBoard->PixelToGridY(x, y);
		if (aCol < 0 || aRow < 0)
			return;

		if (gSeed == SEED_DOOMCOB) // it rains down instead of being placed
		{
			ModStartDoomCob(theBoard, aCol, aRow);
			return;
		}

		int aWidth = gSeed == SeedType::SEED_COBCANNON ? 2 : 1;
		aCol = std::min(aCol, MAX_GRID_SIZE_X - aWidth);
		Plant::PreloadPlantResources(gSeed);

		for (int i = 0; i < aWidth; i++)
		{
			// whatever was in that spot makes room
			if (Plant* aOld = PlantAt(theBoard, aCol + i, aRow, PlantLayer(gSeed)))
				aOld->Die();

			// land plants get a lily pad under them in the water
			if (PlantLayer(gSeed) != 0 && PlantLayer(gSeed) != 3 && !Plant::IsAquatic(gSeed) && !Plant::IsFlying(gSeed) &&
				theBoard->IsPoolSquare(aCol + i, aRow) && !PlantAt(theBoard, aCol + i, aRow, 0))
				theBoard->AddPlant(aCol + i, aRow, SeedType::SEED_LILYPAD);

			if (PlantLayer(gSeed) != 0 && PlantLayer(gSeed) != 3 && !Plant::IsFlying(gSeed) && theBoard->StageHasRoof() &&
				!PlantAt(theBoard, aCol + i, aRow, 0))
				theBoard->AddPlant(aCol + i, aRow, SeedType::SEED_FLOWERPOT);
		}

		theBoard->AddPlant(aCol, aRow, gSeed, gChili ? SeedType::SEED_MOD_SUPER : SeedType::SEED_NONE);
	}

	void PlaceZombie(Board* theBoard, int x, int y)
	{
		if (y < LAWN_YMIN - 40)
			return;
		int aRow = theBoard->PixelToGridY(std::clamp(x, 40, 750), y);
		if (aRow < 0)
			aRow = y < LAWN_YMIN + 100 ? 0 : theBoard->StageHas6Rows() ? 5 : 4;
		if (theBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_DIRT)
			aRow--;
		bool isPool = theBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_POOL;
		ZombieType aType = gZombie == ZombieType::ZOMBIE_CACHED_HELMET ? ZombieType::ZOMBIE_NORMAL : gZombie;
		Zombie::PreloadZombieResources(aType);

		// bobsleds need ice to slide on
		if (aType == ZombieType::ZOMBIE_BOBSLED)
		{
			theBoard->mIceMinX[aRow] = 40;
			theBoard->mIceTimer[aRow] = 3000;
		}

		Zombie* aZombie = theBoard->AddZombieInRow(aType, aRow, 0);
		if (aZombie == nullptr || aZombie->mDead)
			return;

		if (aType == ZombieType::ZOMBIE_BUNGEE)
		{
			int aCol = std::clamp(theBoard->PixelToGridX(x, std::max(y, LAWN_YMIN)), 0, MAX_GRID_SIZE_X - 1);
			aZombie->mTargetCol = aCol;
			aZombie->mPosX = theBoard->GridToPixelX(aCol, aRow);
			aZombie->mPosY = aZombie->GetPosYBasedOnRow(aRow);
		}
		else
		{
			// snorkels and dolphins only dive at the right-hand end, so stay left of it on grass
			aZombie->mPosX = static_cast<float>(std::clamp(x - 60, 0, 690));
			aZombie->mX = static_cast<int>(aZombie->mPosX);
			if (isPool && (aType == ZombieType::ZOMBIE_SNORKEL || aType == ZombieType::ZOMBIE_DOLPHIN_RIDER))
			{
				aZombie->mZombiePhase = aType == ZombieType::ZOMBIE_SNORKEL ?
					ZombiePhase::PHASE_SNORKEL_INTO_POOL : ZombiePhase::PHASE_DOLPHIN_INTO_POOL;
				if (aType == ZombieType::ZOMBIE_SNORKEL)
					aZombie->mVelX = 0.2f; // the Dolphin Rider keeps his own speed
				aZombie->PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
			}
		}

		if (gZombie == ZombieType::ZOMBIE_CACHED_HELMET)
			aZombie->ModConvertToHelmet();
	}

	void RemoveAt(Board* theBoard, int x, int y)
	{
		Zombie* aHit = nullptr;
		for (Zombie* aZombie : theBoard->mZombies)
			if (!aZombie->mDead && aZombie->GetZombieRect().Contains(x, y))
				aHit = aZombie;
		if (aHit)
		{
			aHit->DieNoLoot();
			return;
		}

		int aCol = theBoard->PixelToGridX(x, y);
		int aRow = theBoard->PixelToGridY(x, y);
		if (aCol < 0 || aRow < 0)
			return;
		for (int aLayer : { 3, 2, 1, 0 })
		{
			if (Plant* aPlant = PlantAt(theBoard, aCol, aRow, aLayer))
			{
				aPlant->Die();
				return;
			}
		}
	}

	void ClearAll(Board* theBoard)
	{
		for (Zombie* aZombie : theBoard->mZombies)
			if (!aZombie->mDead)
				aZombie->DieNoLoot();
		for (Plant* aPlant : theBoard->mPlants)
			if (!aPlant->mDead)
				aPlant->Die();
		for (GridItem* aItem : theBoard->mGridItems)
			if (!aItem->mDead)
				aItem->GridItemDie();
		for (int aRow = 0; aRow < MAX_GRID_SIZE_Y; aRow++)
			theBoard->mIceTimer[aRow] = std::min(theBoard->mIceTimer[aRow], 1);
	}

	bool IsActive(Board* theBoard)
	{
		return IsSandbox(theBoard->mApp) && theBoard->mApp->mGameScene == GameScenes::SCENE_PLAYING && !theBoard->mPaused;
	}
}

bool IsSandbox(LawnApp* theApp)
{
	return theApp->mGameMode == GameMode::GAMEMODE_PUZZLE_SANDBOX;
}

void SandboxReset()
{
	gHeld = Held::NOTHING;
	gPicker = Picker::CLOSED;
}

void SandboxDraw(Board* theBoard, Graphics* g)
{
	if (!IsSandbox(theBoard->mApp) || theBoard->mApp->mGameScene != GameScenes::SCENE_PLAYING)
		return;

	LawnApp* aApp = theBoard->mApp;
	int aMouseX = aApp->mWidgetManager->mLastMouseX - theBoard->mX;
	int aMouseY = aApp->mWidgetManager->mLastMouseY - theBoard->mY;

	// a faint picture of what you are holding
	if (gPicker == Picker::CLOSED && (gHeld == Held::PLANT || gHeld == Held::ZOMBIE))
	{
		Graphics aGhost(*g);
		aGhost.SetColorizeImages(true);
		aGhost.SetColor(Color(255, 255, 255, 150));
		if (gHeld == Held::PLANT && gSeed == SEED_DOOMCOB)
			ModDrawDoomCobHeld(&aGhost, static_cast<float>(aMouseX - 40), static_cast<float>(aMouseY - 40));
		else if (gHeld == Held::PLANT)
			aApp->mReanimatorCache->DrawCachedPlant(&aGhost, aMouseX - 40, aMouseY - 40, gSeed, DrawVariation::VARIATION_NORMAL);
		else
			DrawZombiePicture(aApp, &aGhost, aMouseX - 36, aMouseY - 50, gZombie);
	}

	ModDrawButton(g, kPlantsButton, "PLANTS", gPicker == Picker::PLANTS || gHeld == Held::PLANT);
	ModDrawButton(g, kZombiesButton, "ZOMBIES", gPicker == Picker::ZOMBIES || gHeld == Held::ZOMBIE);
	ModDrawButton(g, kRemoveButton, "REMOVE", gHeld == Held::REMOVE);
	ModDrawButton(g, kClearButton, "CLEAR", false);
	ModDrawButton(g, kAreaButton, kAreaNames[AreaIndex(theBoard)], false);
	ModDrawButton(g, kChiliButton, "CHILI", gChili);

	if (gPicker == Picker::CLOSED)
		return;

	ModDrawWindow(g, kWindow);
	std::string aTitle = gPicker == Picker::PLANTS ? "CHOOSE A PLANT" : "CHOOSE A ZOMBIE";
	std::string aName;
	if (gPicker == Picker::PLANTS)
	{
		for (int i = 0; i < PlantCount(); i++)
		{
			Rect aCell = PlantCell(i);
			DrawSeedPacket(g, aCell.mX, aCell.mY, static_cast<SeedType>(i), SeedType::SEED_NONE, 0.0f, 255, false, false);
			if (aCell.Contains(aMouseX, aMouseY))
				aName = Plant::GetNameString(static_cast<SeedType>(i));
		}
	}
	else
	{
		std::vector<ZombieType> aList = ZombieList();
		for (int i = 0; i < static_cast<int>(aList.size()); i++)
		{
			Rect aCell = ZombieCell(i);
			g->SetColor(aCell.Contains(aMouseX, aMouseY) ? Color(255, 255, 255, 70) : Color(0, 0, 0, 70));
			g->FillRect(aCell.mX + 2, aCell.mY + 2, aCell.mWidth - 4, aCell.mHeight - 4);
			DrawZombiePicture(aApp, g, aCell.mX, aCell.mY, aList[i]);
			if (aCell.Contains(aMouseX, aMouseY))
				aName = ZombieLabel(aList[i]);
		}
	}

	g->SetFont(FONT_DWARVENTODCRAFT12);
	g->SetColor(Color(224, 187, 98));
	const std::string& aText = aName.empty() ? aTitle : aName;
	g->DrawString(aText, kWindow.mX + (kWindow.mWidth - g->StringWidth(aText)) / 2, kWindow.mY + 74);
}

bool SandboxMouseDown(Board* theBoard, int x, int y, int theClickCount)
{
	if (!IsActive(theBoard))
		return false;

	if (theClickCount < 0) // right click puts things away
	{
		bool aUsed = gPicker != Picker::CLOSED || gHeld != Held::NOTHING;
		SandboxReset();
		return aUsed;
	}

	if (kPlantsButton.Contains(x, y) || kZombiesButton.Contains(x, y))
	{
		Picker aWanted = kPlantsButton.Contains(x, y) ? Picker::PLANTS : Picker::ZOMBIES;
		gPicker = gPicker == aWanted ? Picker::CLOSED : aWanted;
		gHeld = Held::NOTHING;
		return true;
	}
	if (kRemoveButton.Contains(x, y))
	{
		gPicker = Picker::CLOSED;
		gHeld = gHeld == Held::REMOVE ? Held::NOTHING : Held::REMOVE;
		return true;
	}
	if (kClearButton.Contains(x, y))
	{
		SandboxReset();
		ClearAll(theBoard);
		return true;
	}
	if (kChiliButton.Contains(x, y))
	{
		gChili = !gChili;
		return true;
	}
	if (kAreaButton.Contains(x, y)) // each click moves to the next area, with an empty lawn
	{
		SandboxReset();
		ClearAll(theBoard);
		theBoard->ModSetArea(kAreas[(AreaIndex(theBoard) + 1) % 6]);
		return true;
	}

	if (gPicker == Picker::PLANTS)
	{
		for (int i = 0; i < PlantCount(); i++)
		{
			if (PlantCell(i).Contains(x, y))
			{
				gSeed = static_cast<SeedType>(i);
				Plant::PreloadPlantResources(gSeed);
				gHeld = Held::PLANT;
				gPicker = Picker::CLOSED;
			}
		}
		if (!kWindow.Contains(x, y))
			gPicker = Picker::CLOSED;
		return true;
	}
	if (gPicker == Picker::ZOMBIES)
	{
		std::vector<ZombieType> aList = ZombieList();
		for (int i = 0; i < static_cast<int>(aList.size()); i++)
		{
			if (ZombieCell(i).Contains(x, y))
			{
				gZombie = aList[i];
				gHeld = Held::ZOMBIE;
				gPicker = Picker::CLOSED;
			}
		}
		if (!kWindow.Contains(x, y))
			gPicker = Picker::CLOSED;
		return true;
	}

	// the game's own Menu button stays usable
	if (gHeld == Held::NOTHING || (x > 670 && y < 45))
		return false;

	if (gHeld == Held::PLANT)
		PlacePlant(theBoard, x, y);
	else if (gHeld == Held::ZOMBIE)
		PlaceZombie(theBoard, x, y);
	else
		RemoveAt(theBoard, x, y);
	return true;
}
