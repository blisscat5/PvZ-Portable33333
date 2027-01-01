// MY MOD: in-game mod menu. Click the MODS button in the bottom left corner.
#include "ModMenu.h"

#include <algorithm>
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
	// What is switched on.
	bool gInfiniteSun = false;
	bool gNoCooldowns = false;
	bool gZombieHp = false;
	bool gPlantHp = false;
	bool gTimers = false;
	bool gWinNow = false;  // set by the "Complete level" button
	int gSpeed = 1;
	int gDifficulty = 1;
	bool gEnabled = true;
	bool gSettingLoaded = false;

	// A row with mValue is an ON/OFF toggle. A row without it is a one-time button.
	struct Row { int mTab; const char* mName; bool* mValue; };
	const Row kRows[] = {
		{ 0, "Infinite sun", &gInfiniteSun },
		{ 0, "No cooldowns", &gNoCooldowns },
		{ 0, "Complete level", nullptr },
		{ 1, "Zombie HP", &gZombieHp },
		{ 1, "Plant HP", &gPlantHp },
		{ 1, "Timers", &gTimers },
	};

	bool gOpen = false;
	int gTab = 0; // 0 = Cheats, 1 = Debug

	// Menu position (moves when dragged)
	int gX = 240, gY = 110;
	bool gDragging = false;
	int gGrabX = 0, gGrabY = 0;
	const int kWidth = 320, kHeight = 320;

	const Rect kSpeedButton(5, 560, 90, 34);
	const Rect kModsButton(5, 522, 90, 34);

	Rect PanelRect() { return Rect(gX, gY, kWidth, kHeight); }
	Rect TabRect(int theTab) { return Rect(gX + 35 + theTab * 128, gY + 82, 122, 36); }
	Rect RowRect(int theSlot) { return Rect(gX + 40, gY + 132 + theSlot * 46, kWidth - 80, 40); }
	// The stone button from the game's own menus, stretched to fit any size.
	void DrawButton(Graphics* g, const Rect& r, const std::string& theText, bool isDown)
	{
		Image* aLeft = isDown ? IMAGE_BUTTON_DOWN_LEFT : IMAGE_BUTTON_LEFT;
		Image* aMiddle = isDown ? IMAGE_BUTTON_DOWN_MIDDLE : IMAGE_BUTTON_MIDDLE;
		Image* aRight = isDown ? IMAGE_BUTTON_DOWN_RIGHT : IMAGE_BUTTON_RIGHT;
		int aLeftW = aLeft->mWidth * r.mHeight / aLeft->mHeight / 2;
		int aRightW = aRight->mWidth * r.mHeight / aRight->mHeight / 2;
		g->DrawImage(aLeft, r.mX, r.mY, aLeftW, r.mHeight);
		g->DrawImage(aMiddle, r.mX + aLeftW, r.mY, r.mWidth - aLeftW - aRightW, r.mHeight);
		g->DrawImage(aRight, r.mX + r.mWidth - aRightW, r.mY, aRightW, r.mHeight);

		g->SetFont(FONT_DWARVENTODCRAFT12);
		g->SetColor(isDown ? Color(120, 255, 90) : Color(80, 210, 60));
		g->DrawString(theText, r.mX + (r.mWidth - g->StringWidth(theText)) / 2, r.mY + r.mHeight / 2 + 5);
	}

	// The tombstone-style window from the game's dialogs.
	void DrawWindow(Graphics* g, const Rect& r)
	{
		const float kScale = 0.6f;
		Image* aPieces[3][3] = {
			{ IMAGE_DIALOG_TOPLEFT, IMAGE_DIALOG_TOPMIDDLE, IMAGE_DIALOG_TOPRIGHT },
			{ IMAGE_DIALOG_CENTERLEFT, IMAGE_DIALOG_CENTERMIDDLE, IMAGE_DIALOG_CENTERRIGHT },
			{ IMAGE_DIALOG_BOTTOMLEFT, IMAGE_DIALOG_BOTTOMMIDDLE, IMAGE_DIALOG_BOTTOMRIGHT },
		};
		int aLeftW = static_cast<int>(aPieces[0][0]->mWidth * kScale);
		int aRightW = static_cast<int>(aPieces[0][2]->mWidth * kScale);
		int aTopH = static_cast<int>(aPieces[0][0]->mHeight * kScale);
		int aBottomH = static_cast<int>(aPieces[2][0]->mHeight * kScale);
		int aTop = r.mY + 20; // leave room for the decoration on top

		int aColX[3] = { r.mX, r.mX + aLeftW, r.mX + r.mWidth - aRightW };
		int aColW[3] = { aLeftW, r.mWidth - aLeftW - aRightW, aRightW };
		int aRowY[3] = { aTop, aTop + aTopH, r.mY + r.mHeight - aBottomH };
		int aRowH[3] = { aTopH, r.mY + r.mHeight - aBottomH - aTop - aTopH, aBottomH };

		for (int aRow = 0; aRow < 3; aRow++)
			for (int aCol = 0; aCol < 3; aCol++)
				if (aColW[aCol] > 0 && aRowH[aRow] > 0)
					g->DrawImage(aPieces[aRow][aCol], aColX[aCol], aRowY[aRow], aColW[aCol], aRowH[aRow]);

		int aHeadW = static_cast<int>(IMAGE_DIALOG_HEADER->mWidth * kScale);
		int aHeadH = static_cast<int>(IMAGE_DIALOG_HEADER->mHeight * kScale);
		g->DrawImage(IMAGE_DIALOG_HEADER, r.mX + (r.mWidth - aHeadW) / 2, r.mY, aHeadW, aHeadH);
	}

	// Buttons only show while a level is being played.
	bool IsPlaying(Board* theBoard)
	{
		return theBoard->mApp->mGameScene == GameScenes::SCENE_PLAYING &&
			!theBoard->HasLevelAwardDropped();
	}

	void DrawHp(Graphics* g, int theHp, const Rect& theObject, const Color& theColor, int theLine = 0, const char* theLabel = "")
	{
		std::string aText = theLabel + std::to_string(theHp);
		int x = theObject.mX + theObject.mWidth / 2 - g->StringWidth(aText) / 2;
		int y = theObject.mY - 4 - theLine * 13;
		g->SetColor(Color(0, 0, 0));
		g->DrawString(aText, x + 1, y + 1); // shadow so it's readable
		g->SetColor(theColor);
		g->DrawString(aText, x, y);
	}

	// One countdown line above a zombie or plant, in seconds (the game runs 100 ticks a second)
	void DrawTimer(Graphics* g, const char* theName, int theTicks, const Rect& theObject, const Color& theColor, int& theLine)
	{
		if (theTicks <= 0)
			return;

		std::string aText = std::string(theName) + ": " + std::to_string(theTicks / 100) + "." + std::to_string(theTicks % 100 / 10) + "s";
		int x = theObject.mX + theObject.mWidth / 2 - g->StringWidth(aText) / 2;
		int y = theObject.mY - 4 - theLine * 13;
		g->SetColor(Color(0, 0, 0));
		g->DrawString(aText, x + 1, y + 1);
		g->SetColor(theColor);
		g->DrawString(aText, x, y);
		theLine++;
	}
}

void ModDrawButton(Graphics* g, const Rect& r, const std::string& theText, bool isDown) { DrawButton(g, r, theText, isDown); }
void ModDrawWindow(Graphics* g, const Rect& r) { DrawWindow(g, r); }

void ModMenuUpdate(Board* theBoard)
{
	LawnApp* aApp = theBoard->mApp;
	if (!ModMenuEnabled(aApp) || aApp->mGameScene != GameScenes::SCENE_PLAYING || theBoard->mPaused)
	{
		gWinNow = false;
		return;
	}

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

	bool aWinNow = gWinNow;
	gWinNow = false;
	if (aWinNow && !theBoard->HasLevelAwardDropped() &&
		aApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_ZEN_GARDEN &&
		aApp->mGameMode != GameMode::GAMEMODE_TREE_OF_WISDOM &&
		aApp->mGameMode != GameMode::GAMEMODE_PUZZLE_SANDBOX)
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
	bool isEnabled = ModMenuEnabled(theBoard->mApp);

	// The debug HP numbers stay on between levels too.
	g->SetFont(Sexy::FONT_BRIANNETOD12);

	if (isEnabled && gZombieHp)
	{
		for (Zombie* aZombie : theBoard->mZombies)
		{
			if (aZombie->mDead || aZombie->IsDeadOrDying())
				continue;
			// bottom: health (red), above it T1 armor (yellow), above that T2 armor (blue)
			Rect aRect = aZombie->GetZombieRect();
			DrawHp(g, aZombie->mBodyHealth, aRect, Color(255, 90, 90), 0, "HP: ");
			int aLine = 1;
			int aArmor1 = aZombie->mHelmHealth + aZombie->mFlyingHealth;
			if (aArmor1 > 0)
				DrawHp(g, aArmor1, aRect, Color(255, 220, 60), aLine++, "T1: ");
			if (aZombie->mShieldHealth > 0)
				DrawHp(g, aZombie->mShieldHealth, aRect, Color(120, 200, 255), aLine, "T2: ");
		}
	}

	if (isEnabled && gPlantHp)
	{
		for (Plant* aPlant : theBoard->mPlants)
			if (!aPlant->mDead)
				DrawHp(g, aPlant->mPlantHealth, aPlant->GetPlantRect(), Color(120, 255, 120));
	}

	if (isEnabled && gTimers)
	{
		const Color aAbility(255, 255, 255), aChill(140, 190, 255), aFrozen(120, 240, 255), aButter(255, 230, 120);
		for (Zombie* aZombie : theBoard->mZombies)
		{
			if (aZombie->mDead || aZombie->IsDeadOrDying())
				continue;

			Rect aRect = aZombie->GetZombieRect();
			// start above the health numbers, if those are on
			int aLine = 0;
			if (gZombieHp)
				aLine = 1 + (aZombie->mHelmHealth + aZombie->mFlyingHealth > 0) + (aZombie->mShieldHealth > 0);
			DrawTimer(g, "Ability", aZombie->mPhaseCounter, aRect, aAbility, aLine);
			if (aZombie->mZombieType == ZombieType::ZOMBIE_DANCER || aZombie->mZombieType == ZombieType::ZOMBIE_CATAPULT)
				DrawTimer(g, "Summon/Throw", aZombie->mSummonCounter, aRect, aAbility, aLine);
			if (aZombie->mZombieType == ZombieType::ZOMBIE_SNORKEL && gDifficulty == 3 && aZombie->mTargetCol != 777)
				DrawTimer(g, "Ambush", 2000 - aZombie->mZombieAge, aRect, aAbility, aLine);
			DrawTimer(g, "Chill", aZombie->mChilledCounter, aRect, aChill, aLine);
			DrawTimer(g, "Frozen", aZombie->mIceTrapCounter, aRect, aFrozen, aLine);
			DrawTimer(g, "Butter", aZombie->mButteredCounter, aRect, aButter, aLine);
		}

		for (Plant* aPlant : theBoard->mPlants)
		{
			if (aPlant->mDead)
				continue;

			Rect aRect = aPlant->GetPlantRect();
			int aLine = gPlantHp ? 1 : 0;
			DrawTimer(g, "Ability", aPlant->mStateCountdown, aRect, aAbility, aLine);
			// red nuts and Planterns count up to their next heal instead
			if (aPlant->ModIsSuperDefender())
				DrawTimer(g, "Heal", 1000 - aPlant->mLaunchCounter, aRect, aAbility, aLine);
			else if (aPlant->ModIsRed() && aPlant->mSeedType == SeedType::SEED_PLANTERN)
				DrawTimer(g, "Heal", 400 - aPlant->mLaunchCounter, aRect, aAbility, aLine);
			else if (aPlant->mLaunchRate > 0)
				DrawTimer(g, "Reload", aPlant->mLaunchCounter, aRect, aAbility, aLine);
			DrawTimer(g, "Trigger", aPlant->mDoSpecialCountdown, aRect, aAbility, aLine);
			DrawTimer(g, "Chill", aPlant->mModChilledCounter, aRect, aChill, aLine);
			DrawTimer(g, "Frozen", aPlant->mModFrozenCounter, aRect, aFrozen, aLine);
		}
	}

	if (!IsPlaying(theBoard))
		return;

	DrawButton(g, kSpeedButton, "SPEED " + std::to_string(gSpeed) + "x", gSpeed > 1);
	if (!isEnabled)
		return;
	DrawButton(g, kModsButton, "MODS", gOpen);

	if (!gOpen)
		return;

	DrawWindow(g, PanelRect());
	g->SetFont(FONT_DWARVENTODCRAFT12);
	g->SetColor(Color(224, 187, 98));
	g->DrawString("MOD MENU", gX + (kWidth - g->StringWidth("MOD MENU")) / 2, gY + 72);

	DrawButton(g, TabRect(0), "Cheats", gTab == 0);
	DrawButton(g, TabRect(1), "Debug", gTab == 1);

	int aSlot = 0;
	for (const Row& aRow : kRows)
	{
		if (aRow.mTab != gTab)
			continue;
		std::string aText = aRow.mName;
		if (aRow.mValue)
			aText += *aRow.mValue ? ": ON" : ": OFF";
		DrawButton(g, RowRect(aSlot++), aText, aRow.mValue && *aRow.mValue);
	}
}

bool ModMenuEnabled(LawnApp* theApp)
{
	if (!gSettingLoaded)
	{
		theApp->RegistryReadBoolean("ModMenu", &gEnabled);
		theApp->RegistryReadBoolean("ModZombieHp", &gZombieHp);
		theApp->RegistryReadBoolean("ModPlantHp", &gPlantHp);
		theApp->RegistryReadBoolean("ModTimers", &gTimers);
		theApp->RegistryReadInteger("ModDifficulty", &gDifficulty);
		gDifficulty = std::clamp(gDifficulty, 1, 3);
		gSettingLoaded = true;
	}
	return gEnabled;
}

int ModDifficulty(LawnApp* theApp)
{
	ModMenuEnabled(theApp); // loads the saved settings the first time
	return gDifficulty;
}

void ModMenuSetEnabled(LawnApp* theApp, bool isEnabled)
{
	gEnabled = isEnabled;
	gSettingLoaded = true;
	theApp->RegistryWriteBoolean("ModMenu", isEnabled);
	gDragging = false;
	gWinNow = false;
}

void ModMenuSetDifficulty(LawnApp* theApp, int theLevel)
{
	ModMenuEnabled(theApp);
	gDifficulty = std::clamp(theLevel, 1, 3);
	theApp->RegistryWriteInteger("ModDifficulty", gDifficulty);
}

bool ModMenuMouseDown(Board* theBoard, int x, int y)
{
	if (!IsPlaying(theBoard))
		return false;

	if (kSpeedButton.Contains(x, y))
	{
		gSpeed = gSpeed % 3 + 1; // 1, 2, 3, then back to 1
		gSexyAppBase->mUpdateMultiplier = gSpeed;
		return true;
	}
	if (!ModMenuEnabled(theBoard->mApp))
		return false;
	if (kModsButton.Contains(x, y))
	{
		gOpen = !gOpen;
		gDragging = false;
		return true;
	}
	if (!gOpen || !PanelRect().Contains(x, y))
		return false;

	for (int aTab = 0; aTab < 2; aTab++)
	{
		if (TabRect(aTab).Contains(x, y))
		{
			gTab = aTab;
			return true;
		}
	}

	int aSlot = 0;
	for (const Row& aRow : kRows)
	{
		if (aRow.mTab == gTab && RowRect(aSlot++).Contains(x, y))
		{
			if (aRow.mValue)
			{
				*aRow.mValue = !*aRow.mValue;
				theBoard->mApp->RegistryWriteBoolean("ModZombieHp", gZombieHp);
				theBoard->mApp->RegistryWriteBoolean("ModPlantHp", gPlantHp);
				theBoard->mApp->RegistryWriteBoolean("ModTimers", gTimers);
			}
			else
				gWinNow = true;
			return true;
		}
	}

	// Anywhere else on the window: start dragging it
	gDragging = true;
	gGrabX = x - gX;
	gGrabY = y - gY;
	return true;
}

bool ModMenuMouseDrag(int x, int y)
{
	if (!gDragging)
		return false;
	gX = std::clamp(x - gGrabX, 0, 800 - kWidth);
	gY = std::clamp(y - gGrabY, 0, 600 - kHeight);
	return true;
}

void ModMenuMouseUp()
{
	gDragging = false;
}

void ModMenuBoardClosed(LawnApp* theApp)
{
	gSpeed = 1;
	theApp->mUpdateMultiplier = 1;
	gDragging = false;
	gWinNow = false;
}
