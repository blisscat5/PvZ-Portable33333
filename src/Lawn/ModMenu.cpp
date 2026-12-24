// MY MOD: in-game mod menu. Click the MODS button in the bottom left corner.
#include "ModMenu.h"

#include <string>

#include "Board.h"
#include "Challenge.h"
#include "Plant.h"
#include "SeedPacket.h"
#include "Zombie.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "../SexyAppFramework/graphics/Graphics.h"

using namespace Sexy;

namespace
{
	// What is switched on. To add a toggle: add a bool here, a row in kRows,
	// and use it in ModMenuUpdate or ModMenuDraw.
	bool gInfiniteSun = false;
	bool gNoCooldowns = false;
	bool gAutoWin = false;
	bool gZombieHp = false;
	bool gPlantHp = false;

	struct Row { int mTab; const char* mName; bool* mValue; };
	const Row kRows[] = {
		{ 0, "Infinite sun", &gInfiniteSun },
		{ 0, "No cooldowns", &gNoCooldowns },
		{ 0, "Auto complete level", &gAutoWin },
		{ 1, "Show zombie HP", &gZombieHp },
		{ 1, "Show plant HP", &gPlantHp },
	};

	bool gOpen = false;
	int gTab = 0; // 0 = Cheats, 1 = Debug

	const Rect kButton(5, 570, 70, 25);
	const Rect kPanel(250, 150, 300, 220);
	const Rect kCheatsTab(260, 160, 135, 32);
	const Rect kDebugTab(405, 160, 135, 32);

	Rect RowRect(int theSlot)
	{
		return Rect(260, 205 + theSlot * 40, 280, 32);
	}

	void DrawBox(Graphics* g, const Rect& theRect, const Color& theColor, const char* theText)
	{
		g->SetColor(theColor);
		g->FillRect(theRect);
		g->SetColor(Color(255, 255, 255));
		g->DrawString(theText, theRect.mX + 8, theRect.mY + theRect.mHeight / 2 + 5);
	}

	void DrawHp(Graphics* g, int theHp, const Rect& theObject, const Color& theColor)
	{
		std::string aText = std::to_string(theHp);
		int x = theObject.mX + theObject.mWidth / 2 - g->StringWidth(aText) / 2;
		int y = theObject.mY - 4;
		g->SetColor(Color(0, 0, 0));
		g->DrawString(aText, x + 1, y + 1); // shadow so it's readable
		g->SetColor(theColor);
		g->DrawString(aText, x, y);
	}
}

void ModMenuUpdate(Board* theBoard)
{
	LawnApp* aApp = theBoard->mApp;
	if (aApp->mGameScene != GameScenes::SCENE_PLAYING || theBoard->mPaused)
		return;

	if (gInfiniteSun)
		theBoard->mSunMoney = 9990;

	if (gNoCooldowns)
	{
		for (int i = 0; i < theBoard->mSeedBank->mNumPackets; i++)
		{
			SeedPacket& aPacket = theBoard->mSeedBank->mSeedPackets[i];
			if (aPacket.mRefreshing)
			{
				aPacket.mRefreshing = false;
				aPacket.mRefreshCounter = 0;
				aPacket.Activate();
			}
		}
	}

	// Wait 2 seconds into the level, then win it.
	if (gAutoWin && theBoard->mMainCounter > 200 && !theBoard->HasLevelAwardDropped() &&
		aApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
		aApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM)
	{
		// Same steps as the game's own built-in "win level" cheat.
		aApp->mBoardResult = BoardResult::BOARDRESULT_CHEAT;
		if (theBoard->IsLastStandStageWithRepick() || aApp->IsSurvivalMode())
		{
			theBoard->mCurrentWave = theBoard->mNumWaves;
			theBoard->RemoveAllZombies();
			theBoard->FadeOutLevel();
		}
		else if ((aApp->IsScaryPotterLevel() && !theBoard->IsFinalScaryPotterStage()) || aApp->IsEndlessIZombie(aApp->mGameMode))
		{
			theBoard->RemoveAllZombies();
			theBoard->FadeOutLevel();
		}
		else
		{
			theBoard->RemoveAllZombies();
			theBoard->FadeOutLevel();
			theBoard->mBoardFadeOutCounter = 200;
		}
	}
}

void ModMenuDraw(Board* theBoard, Graphics* g)
{
	g->SetFont(Sexy::FONT_BRIANNETOD12);

	if (gZombieHp)
	{
		for (Zombie* aZombie : theBoard->mZombies)
		{
			if (aZombie->mDead || aZombie->IsDeadOrDying())
				continue;
			// body + hat + held shield + balloon
			int aHp = aZombie->mBodyHealth + aZombie->mHelmHealth + aZombie->mShieldHealth + aZombie->mFlyingHealth;
			DrawHp(g, aHp, aZombie->GetZombieRect(), Color(255, 90, 90));
		}
	}

	if (gPlantHp)
	{
		for (Plant* aPlant : theBoard->mPlants)
			if (!aPlant->mDead)
				DrawHp(g, aPlant->mPlantHealth, aPlant->GetPlantRect(), Color(120, 255, 120));
	}

	DrawBox(g, kButton, Color(40, 40, 40, 210), "MODS");

	if (!gOpen)
		return;

	g->SetColor(Color(20, 20, 20, 230));
	g->FillRect(kPanel);
	DrawBox(g, kCheatsTab, gTab == 0 ? Color(70, 110, 200) : Color(60, 60, 60), "Cheats");
	DrawBox(g, kDebugTab, gTab == 1 ? Color(70, 110, 200) : Color(60, 60, 60), "Debug");

	int aSlot = 0;
	for (const Row& aRow : kRows)
	{
		if (aRow.mTab != gTab)
			continue;
		std::string aText = std::string(aRow.mName) + (*aRow.mValue ? ":  ON" : ":  OFF");
		DrawBox(g, RowRect(aSlot++), *aRow.mValue ? Color(40, 140, 60) : Color(90, 50, 50), aText.c_str());
	}
}

bool ModMenuMouseDown(int x, int y)
{
	if (kButton.Contains(x, y))
	{
		gOpen = !gOpen;
		return true;
	}
	if (!gOpen || !kPanel.Contains(x, y))
		return false;

	if (kCheatsTab.Contains(x, y))
		gTab = 0;
	else if (kDebugTab.Contains(x, y))
		gTab = 1;

	int aSlot = 0;
	for (const Row& aRow : kRows)
	{
		if (aRow.mTab == gTab && RowRect(aSlot++).Contains(x, y))
			*aRow.mValue = !*aRow.mValue;
	}
	return true;
}
