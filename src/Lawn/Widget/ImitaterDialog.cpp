/*
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */
#include <memory>

#include "../Plant.h"
#include "GameButton.h"
#include "../SeedPacket.h"
#include "../../LawnApp.h"
#include "ImitaterDialog.h"
#include "../ModDoomCob.h"
#include "SeedChooserScreen.h"
#include "../ToolTipWidget.h"
#include "../../GameConstants.h"
#include "widget/WidgetManager.h"
#include "graphics/Graphics.h"

constexpr const int IMITATER_DIALOG_WIDTH = 500;
constexpr const int IMITATER_DIALOG_HEIGHT = 600;

ImitaterDialog::ImitaterDialog(bool theSuper) :
	LawnDialog(gLawnApp, Dialogs::DIALOG_IMITATER, true, theSuper ? "Power Up a Plant" : "[CHOOSE_SEED_TO_COPY]", "", "[DIALOG_BUTTON_OK]", Dialog::BUTTONS_YES_NO)
{
	mModSuper = theSuper;
	// upgrade plants need two more columns
	CalcSize((theSuper ? IMITATER_DIALOG_WIDTH + 120 : IMITATER_DIALOG_WIDTH) - mWidth, IMITATER_DIALOG_HEIGHT - mHeight);
	mToolTip = std::make_unique<ToolTipWidget>();
	mClip = false;
	mToolTipSeed = SeedType::SEED_NONE;
	mLawnYesButton->mBtnNoDraw = true;
	mLawnYesButton->mMouseVisible = false;
	mLawnNoButton->mBtnNoDraw = true;
	mLawnNoButton->mMouseVisible = false;
}

ImitaterDialog::~ImitaterDialog() = default;

SeedType ImitaterDialog::ModPickerEnd() const
{
	return mModSuper ? SeedType::SEED_IMITATER : SeedType::SEED_GATLINGPEA;
}

SeedType ImitaterDialog::SeedHitTest(int x, int y)
{
	for (SeedType aSeedType = (SeedType)0; aSeedType < ModPickerEnd(); aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->HasSeedType(aSeedType))
		{
			int aSeedX, aSeedY;
			GetSeedPosition(aSeedType, aSeedX, aSeedY);
			if (Rect(aSeedX, aSeedY, SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT).Contains(x, y))
			{
				return aSeedType;
			}
		}
	}
	return SeedType::SEED_NONE;
}

void ImitaterDialog::UpdateCursor()
{
	SeedType aSeedType = SeedHitTest(mApp->mWidgetManager->mLastMouseX - mX, mApp->mWidgetManager->mLastMouseY - mY);
	if (aSeedType != SeedType::SEED_NONE && !(aSeedType == SEED_DOOMCOB || mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType)))
	{
		mApp->SetCursor(CURSOR_HAND);
	}
	else
	{
		mApp->SetCursor(CURSOR_POINTER);
	}
}

void ImitaterDialog::Update()
{
	LawnDialog::Update();
	ShowToolTip();
	UpdateCursor();
}

void ImitaterDialog::GetSeedPosition(int theIndex, int& x, int& y)
{
	int aColumns = mModSuper ? 10 : 8;
	x = (theIndex % aColumns) * (SEED_PACKET_WIDTH + 1) + mWidth / 2 - (mModSuper ? 260 : 210);
	y = (theIndex / aColumns) * (SEED_PACKET_HEIGHT + 1) + 112;
}

void ImitaterDialog::Draw(Graphics* g)
{
	LawnDialog::Draw(g);
	g->SetLinearBlend(true);
	for (SeedType aSeedType = (SeedType)0; aSeedType < ModPickerEnd(); aSeedType = (SeedType)(aSeedType + 1))
	{
		if (mApp->HasSeedType(aSeedType))
		{
			int aSeedX, aSeedY;
			GetSeedPosition(aSeedType, aSeedX, aSeedY);
			bool aGrayed = (aSeedType == SEED_DOOMCOB || mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType)) || mApp->mSeedChooserScreen->SeedNotRecommendedToPick(aSeedType);
			DrawSeedPacket(g, aSeedX, aSeedY, mModSuper ? aSeedType : SeedType::SEED_IMITATER, mModSuper ? SeedType::SEED_MOD_SUPER : aSeedType, 0, aGrayed ? 115 : 255, true, false);
		}
	}
	mToolTip->Draw(g);
}

void ImitaterDialog::ShowToolTip()
{
	if (!mApp->mWidgetManager->mMouseIn || !mApp->mActive)
	{
		RemoveToolTip();
		return;
	}

	SeedType aSeedType = SeedHitTest(mApp->mWidgetManager->mLastMouseX - mX, mApp->mWidgetManager->mLastMouseY - mY);
	if (aSeedType == SeedType::SEED_NONE)
	{
		RemoveToolTip();
	}
	else if (aSeedType != mToolTipSeed)
	{
		RemoveToolTip();
		uint32_t aRecFlags = mApp->mSeedChooserScreen->SeedNotRecommendedToPick(aSeedType);
		if ((aSeedType == SEED_DOOMCOB || mApp->mSeedChooserScreen->SeedNotAllowedToPick(aSeedType)))
		{
			mToolTip->SetWarningText("[NOT_ALLOWED_ON_THIS_LEVEL]");
		}
		else if (aRecFlags)
		{
			if (TestBit(aRecFlags, NotRecommend::NOT_RECOMMENDED_NOCTURNAL))
			{
				mToolTip->SetWarningText("[NOCTURNAL_WARNING]");
			}
			else
			{
				mToolTip->SetWarningText("[NOT_RECOMMENDED_FOR_LEVEL]");
			}
		}
		else
		{
			mToolTip->SetWarningText("");
		}
		mToolTip->SetTitle(mModSuper ? Plant::GetNameString(aSeedType) : Plant::GetNameString(SeedType::SEED_IMITATER, aSeedType));
		mToolTip->SetLabel(Plant::GetToolTip(aSeedType));

		int aSeedX, aSeedY;
		GetSeedPosition(aSeedType, aSeedX, aSeedY);
		mToolTip->mX = (SEED_PACKET_WIDTH - mToolTip->mWidth) / 2 + aSeedX;
		mToolTip->mY = SEED_PACKET_HEIGHT + aSeedY;
		mToolTip->mVisible = true;
		mToolTipSeed = aSeedType;
	}
}

void ImitaterDialog::RemoveToolTip()
{
	mToolTip->mVisible = false;
	mToolTipSeed = SeedType::SEED_NONE;
}

void ImitaterDialog::MouseDown(int x, int y, int theClickCount)
{
	SeedType aSeedType = SeedHitTest(x, y);
	if (aSeedType != SeedType::SEED_NONE)
	{
		SeedChooserScreen* aSeedChooser = mApp->mSeedChooserScreen.get();
		if (!(aSeedType == SEED_DOOMCOB || aSeedChooser->SeedNotAllowedToPick(aSeedType)))
		{
			int aSlot = mModSuper ? SUPER_SLOT : static_cast<int>(SeedType::SEED_IMITATER);
			ChosenSeed& aImitater = aSeedChooser->mChosenSeeds[aSlot];
			aImitater.mSeedState = ChosenSeedState::SEED_IN_CHOOSER;
			if (mModSuper)
				aImitater.mSeedType = aSeedType;
			aImitater.mImitaterType = mModSuper ? SeedType::SEED_MOD_SUPER : aSeedType;
			aSeedChooser->GetSeedPositionInChooser(aSlot, aImitater.mX, aImitater.mY);
			aSeedChooser->ClickedSeedInChooser(aImitater);
			aSeedChooser->UpdateImitaterButton();
			mApp->KillDialog(mId);
		}
	}
	else
	{
		Widget::MouseDown(x, y, theClickCount);
	}
}
