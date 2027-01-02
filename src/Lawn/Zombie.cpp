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

#include <climits>
#include <format>

#include "Plant.h"
#include "Board.h"
#include "../ConstEnums.h"
#include "Zombie.h"
#include "Cutscene.h"
#include "GridItem.h"
#include "LawnMower.h"
#include "Challenge.h"
#include "../PvzpLib/ReanimAtlas.h"
#include "ModMenu.h"
#include "Projectile.h"
#include "../LawnApp.h"
#include "../Resources.h"
#include "System/PlayerInfo.h"
#include "System/Zombatar.h"
#include "System/Music.h"
#include "Widget/AlmanacDialog.h"
#include "../PvzpLib/PvzpFoley.h"
#include "../PvzpLib/PvzpDebug.h"
#include "../PvzpLib/PvzpLog.h"
#include "../PvzpLib/PvzpCommon.h"
#include "../PvzpLib/Reanimator.h"
#include "../PvzpLib/Attachment.h"
#include "../PvzpLib/PvzpParticle.h"
#include <algorithm>
#include <iterator>
#include "graphics/Graphics.h"

constexpr const int ZOMBIE_START_RANDOM_OFFSET = 40;
constexpr const int BUNGEE_ZOMBIE_HEIGHT = 3000;
constexpr const int RENDER_GROUP_SHIELD = 1;
constexpr const int RENDER_GROUP_ARMS = 2;
constexpr const int RENDER_GROUP_OVER_SHIELD = 3;
constexpr const int RENDER_GROUP_ZOMBATAR_HEAD = 3;
constexpr const int RENDER_GROUP_BOSS_BACK_LEG = 4;
constexpr const int RENDER_GROUP_BOSS_FRONT_LEG = 5;
constexpr const int RENDER_GROUP_BOSS_BACK_ARM = 6;
constexpr const int RENDER_GROUP_BOSS_FIREBALL_ADDITIVE = 7;
constexpr const int RENDER_GROUP_BOSS_FIREBALL_TOP = 8;
constexpr const int ZOMBIE_LIMP_SPEED_FACTOR = 2;
constexpr const int POGO_BOUNCE_TIME = 80;
constexpr const int DOLPHIN_JUMP_TIME = 120;
constexpr const int JACK_IN_THE_BOX_ZOMBIE_RADIUS = 115;
constexpr const int JACK_IN_THE_BOX_PLANT_RADIUS = 90;
constexpr const int BOBSLED_CRASH_TIME = 150;
constexpr const int ZOMBIE_BACKUP_DANCER_RISE_HEIGHT = -200;
constexpr const int BOSS_FLASH_HEALTH_FRACTION = 10;
constexpr const int TICKS_BETWEEN_EATS = 4;
constexpr const int DAMAGE_PER_EAT = TICKS_BETWEEN_EATS;
constexpr const float THOWN_ZOMBIE_GRAVITY = 0.05f;
constexpr const float CHILLED_SPEED_FACTOR = 0.4f;
constexpr const float CLIP_HEIGHT_LIMIT = -100.0f;
constexpr const float CLIP_HEIGHT_OFF = -200.0f;
constexpr Color ZOMBIE_MINDCONTROLLED_COLOR = Color(128, 64, 192, 255);

static std::string ZombatarTrackName(const char* thePrefix, int theIndex)
{
	return std::format("{}{:02d}", thePrefix, theIndex);
}

constinit const ZombieDefinition gZombieDefs[NUM_ZOMBIE_TYPES] = {
	{ .mZombieType = ZOMBIE_NORMAL, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 1, .mStartingLevel = 1, .mFirstAllowedWave = 1, .mPickWeight = 4000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_FLAG, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 1, .mStartingLevel = 1, .mFirstAllowedWave = 1, .mPickWeight = 0, .mZombieName = "FLAG_ZOMBIE" },
	{ .mZombieType = ZOMBIE_TRAFFIC_CONE, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 2, .mStartingLevel = 3, .mFirstAllowedWave = 1, .mPickWeight = 4000, .mZombieName = "CONEHEAD_ZOMBIE" },
	{ .mZombieType = ZOMBIE_POLEVAULTER, .mReanimationType = REANIM_POLEVAULTER, .mZombieValue = 2, .mStartingLevel = 6, .mFirstAllowedWave = 5, .mPickWeight = 2000, .mZombieName = "POLE_VAULTING_ZOMBIE" },
	{ .mZombieType = ZOMBIE_PAIL, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 8, .mFirstAllowedWave = 1, .mPickWeight = 3000, .mZombieName = "BUCKETHEAD_ZOMBIE" },
	{ .mZombieType = ZOMBIE_NEWSPAPER, .mReanimationType = REANIM_ZOMBIE_NEWSPAPER, .mZombieValue = 2, .mStartingLevel = 11, .mFirstAllowedWave = 1, .mPickWeight = 1000, .mZombieName = "NEWSPAPER_ZOMBIE" },
	{ .mZombieType = ZOMBIE_DOOR, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 13, .mFirstAllowedWave = 5, .mPickWeight = 3500, .mZombieName = "SCREEN_DOOR_ZOMBIE" },
	{ .mZombieType = ZOMBIE_FOOTBALL, .mReanimationType = REANIM_ZOMBIE_FOOTBALL, .mZombieValue = 7, .mStartingLevel = 16, .mFirstAllowedWave = 5, .mPickWeight = 2000, .mZombieName = "FOOTBALL_ZOMBIE" },
	{ .mZombieType = ZOMBIE_DANCER, .mReanimationType = REANIM_DANCER, .mZombieValue = 5, .mStartingLevel = 18, .mFirstAllowedWave = 5, .mPickWeight = 1000, .mZombieName = "DANCING_ZOMBIE" },
	{ .mZombieType = ZOMBIE_BACKUP_DANCER, .mReanimationType = REANIM_BACKUP_DANCER, .mZombieValue = 1, .mStartingLevel = 18, .mFirstAllowedWave = 1, .mPickWeight = 0, .mZombieName = "BACKUP_DANCER" },
	{ .mZombieType = ZOMBIE_DUCKY_TUBE, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 1, .mStartingLevel = 21, .mFirstAllowedWave = 5, .mPickWeight = 0, .mZombieName = "DUCKY_TUBE_ZOMBIE" },
	{ .mZombieType = ZOMBIE_SNORKEL, .mReanimationType = REANIM_SNORKEL, .mZombieValue = 3, .mStartingLevel = 23, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "SNORKEL_ZOMBIE" },
	{ .mZombieType = ZOMBIE_ZAMBONI, .mReanimationType = REANIM_ZOMBIE_ZAMBONI, .mZombieValue = 7, .mStartingLevel = 26, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "ZOMBONI" },
	{ .mZombieType = ZOMBIE_BOBSLED, .mReanimationType = REANIM_BOBSLED, .mZombieValue = 3, .mStartingLevel = 26, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "ZOMBIE_BOBSLED_TEAM" },
	{ .mZombieType = ZOMBIE_DOLPHIN_RIDER, .mReanimationType = REANIM_ZOMBIE_DOLPHINRIDER, .mZombieValue = 3, .mStartingLevel = 28, .mFirstAllowedWave = 10, .mPickWeight = 1500, .mZombieName = "DOLPHIN_RIDER_ZOMBIE" },
	{ .mZombieType = ZOMBIE_JACK_IN_THE_BOX, .mReanimationType = REANIM_JACKINTHEBOX, .mZombieValue = 3, .mStartingLevel = 31, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "JACK_IN_THE_BOX_ZOMBIE" },
	{ .mZombieType = ZOMBIE_BALLOON, .mReanimationType = REANIM_BALLOON, .mZombieValue = 2, .mStartingLevel = 33, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "BALLOON_ZOMBIE" },
	{ .mZombieType = ZOMBIE_DIGGER, .mReanimationType = REANIM_DIGGER, .mZombieValue = 4, .mStartingLevel = 36, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "DIGGER_ZOMBIE" },
	{ .mZombieType = ZOMBIE_POGO, .mReanimationType = REANIM_POGO, .mZombieValue = 4, .mStartingLevel = 38, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "POGO_ZOMBIE" },
	{ .mZombieType = ZOMBIE_YETI, .mReanimationType = REANIM_YETI, .mZombieValue = 4, .mStartingLevel = 40, .mFirstAllowedWave = 1, .mPickWeight = 1, .mZombieName = "ZOMBIE_YETI" },
	{ .mZombieType = ZOMBIE_BUNGEE, .mReanimationType = REANIM_BUNGEE, .mZombieValue = 3, .mStartingLevel = 41, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "BUNGEE_ZOMBIE" },
	{ .mZombieType = ZOMBIE_LADDER, .mReanimationType = REANIM_LADDER, .mZombieValue = 4, .mStartingLevel = 43, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "LADDER_ZOMBIE" },
	{ .mZombieType = ZOMBIE_CATAPULT, .mReanimationType = REANIM_CATAPULT, .mZombieValue = 5, .mStartingLevel = 46, .mFirstAllowedWave = 10, .mPickWeight = 1500, .mZombieName = "CATAPULT_ZOMBIE" },
	{ .mZombieType = ZOMBIE_GARGANTUAR, .mReanimationType = REANIM_GARGANTUAR, .mZombieValue = 10, .mStartingLevel = 48, .mFirstAllowedWave = 15, .mPickWeight = 1500, .mZombieName = "GARGANTUAR" },
	{ .mZombieType = ZOMBIE_IMP, .mReanimationType = REANIM_IMP, .mZombieValue = 10, .mStartingLevel = 48, .mFirstAllowedWave = 1, .mPickWeight = 0, .mZombieName = "IMP" },
	{ .mZombieType = ZOMBIE_BOSS, .mReanimationType = REANIM_BOSS, .mZombieValue = 10, .mStartingLevel = 50, .mFirstAllowedWave = 1, .mPickWeight = 0, .mZombieName = "BOSS" },
	{ .mZombieType = ZOMBIE_PEA_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 1, .mStartingLevel = 99, .mFirstAllowedWave = 1, .mPickWeight = 4000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_WALLNUT_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 99, .mFirstAllowedWave = 1, .mPickWeight = 3000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_JALAPENO_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 3, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_GATLING_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 3, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_SQUASH_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 3, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_TALLNUT_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_REDEYE_GARGANTUAR, .mReanimationType = REANIM_GARGANTUAR, .mZombieValue = 10, .mStartingLevel = 48, .mFirstAllowedWave = 15, .mPickWeight = 6000, .mZombieName = "REDEYED_GARGANTUAR" },
	{ .mZombieType = ZOMBIE_SNOWPEA_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 3, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 2000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_ICESHROOM_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 3, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_THREEPEATER_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_FUMESHROOM_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_UMBRELLA_HEAD, .mReanimationType = REANIM_ZOMBIE, .mZombieValue = 4, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_FORAYER, .mReanimationType = REANIM_LADDER, .mZombieValue = 7, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_TALLNUT_GARGANTUAR, .mReanimationType = REANIM_GARGANTUAR, .mZombieValue = 7, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_GIGA_FOOTBALL, .mReanimationType = REANIM_ZOMBIE_FOOTBALL, .mZombieValue = 7, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_SNORKEL_BOX, .mReanimationType = REANIM_SNORKEL, .mZombieValue = 7, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
	{ .mZombieType = ZOMBIE_DANCING_MJ, .mReanimationType = REANIM_DANCER, .mZombieValue = 7, .mStartingLevel = 99, .mFirstAllowedWave = 10, .mPickWeight = 1000, .mZombieName = "ZOMBIE" },
};

static ZombieType gBossZombieList[] = {
	ZombieType::ZOMBIE_TRAFFIC_CONE,
	ZombieType::ZOMBIE_PAIL,
	ZombieType::ZOMBIE_FOOTBALL,
	ZombieType::ZOMBIE_POLEVAULTER,
	ZombieType::ZOMBIE_JACK_IN_THE_BOX,
	ZombieType::ZOMBIE_LADDER,
	ZombieType::ZOMBIE_ZAMBONI,
	ZombieType::ZOMBIE_CATAPULT,
	ZombieType::ZOMBIE_POGO,
	ZombieType::ZOMBIE_NEWSPAPER,
	ZombieType::ZOMBIE_DOOR,
	ZombieType::ZOMBIE_GARGANTUAR
};

const ZombieDefinition& GetZombieDefinition(ZombieType theZombieType)
{
	PVZP_ASSERT(theZombieType >= 0 && theZombieType < NUM_ZOMBIE_TYPES);
	PVZP_ASSERT(gZombieDefs[theZombieType].mZombieType == theZombieType);

	return gZombieDefs[theZombieType];
}

Zombie::Zombie()
{
}

// MY MOD: where the helmet sits relative to the head, measured from the football zombie's own animation
static SexyVector2 ModHelmetOffset(LawnApp* theApp)
{
	static bool aKnown = false;
	static SexyVector2 aOffset(0.0f, -30.0f);
	if (!aKnown)
	{
		aKnown = true;
		Reanimation* aReference = theApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZOMBIE_FOOTBALL);
		if (aReference->TrackExists("anim_head1") && aReference->TrackExists("zombie_football_helmet"))
		{
			aReference->PlayReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
			SexyTransform2D aHead, aHelmet;
			aReference->GetTrackMatrix(aReference->FindTrackIndex("anim_head1"), aHead);
			aReference->GetTrackMatrix(aReference->FindTrackIndex("zombie_football_helmet"), aHelmet);
			aOffset = SexyVector2(aHelmet.m02 - aHead.m02, aHelmet.m12 - aHead.m12);
		}
		aReference->ReanimationDie();
	}
	return aOffset;
}

void Zombie::ZombieInitialize(int theRow, ZombieType theType, bool theVariant, Zombie* theParentZombie, int theFromWave)
{
	PVZP_ASSERT(theType >= 0 && theType <= ZombieType::NUM_ZOMBIE_TYPES);

	int aZombatarRecordIndex = -1;
	if (theType == ZombieType::ZOMBIE_FLAG && mBoard)
	{
		PlayerInfo* aPlayerInfo = mApp->mPlayerInfo;
		if (aPlayerInfo && !aPlayerInfo->mZombatarData.empty())
		{
			int aCount = static_cast<int>(aPlayerInfo->mZombatarData.size() / ZOMBATAR_RECORD_SIZE);
			if (aCount > 0)
				aZombatarRecordIndex = Rand(aCount);
		}
	}

	mFromWave = theFromWave;
	mRow = theRow;
	mPosX = 780 + Rand(ZOMBIE_START_RANDOM_OFFSET);
	mPosY = GetPosYBasedOnRow(theRow);
	mVelX = 0.0f;
	mVelZ = 0.0f;
	mWidth = 120;
	mHeight = 120;
	mFrame = 0;
	mPrevFrame = 0;
	mZombieType = theType;
	mVariant = theVariant;
	mIsEating = false;
	mJustGotShotCounter = 0;
	mShieldJustGotShotCounter = 0;
	mShieldRecoilCounter = 0;
	mChilledCounter = 0;
	mIceTrapCounter = 0;
	mButteredCounter = 0;
	mMindControlled = false;
	mBlowingAway = false;
	mHasHead = true;
	mHasArm = true;
	mHasObject = false;
	mInPool = false;
	mOnHighGround = false;
	mHelmType = HelmType::HELMTYPE_NONE;
	mShieldType = ShieldType::SHIELDTYPE_NONE;
	mYuckyFace = false;
	mYuckyFaceCounter = 0;
	mAnimCounter = 0;
	mGroanCounter = RandRangeInt(300, 400);
	mAnimTicksPerFrame = 12;
	mAnimFrames = 12;
	mZombieAge = 0;
	mTargetCol = -1;
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
	mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
	mPhaseCounter = 0;
	mHitUmbrella = false;
	mDroppedLoot = false;
	mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
	mZombieRect = Rect(36, 0, 42, 115);
	mZombieAttackRect = Rect(50, 0, 20, 115);
	mPlayingSong = false;
	mZombieFade = -1;
	mFlatTires = false;
	mScaleZombie = 1.0f;
	mUseLadderCol = -1;
	mShieldHealth = 0;
	mHelmHealth = 0;
	mAltitude = 0.0f;
	mFlyingHealth = 0;
	mOriginalAnimRate = 0.0f;
	mAttachmentID = AttachmentID::ATTACHMENTID_NULL;
	mSummonCounter = 0;
	mBossStompCounter = -1;
	mBossBungeeCounter = -1;
	mBossHeadCounter = -1;
	mBodyReanimID = ReanimationID::REANIMATIONID_NULL;
	mTargetPlantID = PlantID::PLANTID_NULL;
	mBossMode = 0;
	mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
	mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
	mTargetRow = -1;
	mFireballRow = -1;
	mIsFireBall = false;
	mMoweredReanimID = ReanimationID::REANIMATIONID_NULL;
	mZombatarHeadReanimID = ReanimationID::REANIMATIONID_NULL;
	mLastPortalX = -1;
	for (int i = 0; i < MAX_ZOMBIE_FOLLOWERS; i++)
	{
		mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
	}
	if (mBoard && mBoard->IsFlagWave(mFromWave))
	{
		mPosX += 40.0f;
	}
	PickRandomSpeed();
	mBodyHealth = 270;

	const ZombieDefinition& aZombieDef = GetZombieDefinition(mZombieType);
	RenderLayer aRenderLayer = RenderLayer::RENDER_LAYER_ZOMBIE;
	int aRenderOffset = 4;
	if (aZombieDef.mReanimationType != ReanimationType::REANIM_NONE)
	{
		LoadReanim(aZombieDef.mReanimationType);
	}

	switch (theType)
	{
	case ZombieType::ZOMBIE_NORMAL:
		LoadPlainZombieReanim();
		break;

	case ZombieType::ZOMBIE_DUCKY_TUBE:
		LoadPlainZombieReanim();
		break;

	case ZombieType::ZOMBIE_TRAFFIC_CONE:
		mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE; // MY MOD: set before walking starts
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_cone", RENDER_GROUP_NORMAL);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		mHelmHealth = 370;
		// MY MOD: the zombie started walking before it had its cone, so reset to normal speed
		PickRandomSpeed();
		UpdateAnimSpeed();
		break;

	case ZombieType::ZOMBIE_PAIL:
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_bucket", RENDER_GROUP_NORMAL);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		mHelmType = HelmType::HELMTYPE_PAIL;
		mHelmHealth = 1100;
		break;

	case ZombieType::ZOMBIE_DOOR:
		mShieldType = ShieldType::SHIELDTYPE_DOOR;
		mShieldHealth = 1100;
		LoadPlainZombieReanim();
		// MY MOD: difficulty 3 has a wall-nut head behind the door, lower difficulties a cone
		if (ModDifficulty(mApp) >= 3)
		{
			ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
			ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
			ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);

			Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
			ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
			Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_WALLNUT);
			aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
			mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
			AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
			aBodyReanim->mFrameBasePose = 0;
			PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 50.0f, 0.0f, 0.2f, -0.8f, 0.8f);

			mHelmType = HelmType::HELMTYPE_WALLNUT;
			mHelmHealth = 1100;
		}
		else
		{
			ReanimShowPrefix("anim_cone", RENDER_GROUP_NORMAL);
			ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
			mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
			mHelmHealth = 370;
		}
		AttachShield();
		break;

	case ZombieType::ZOMBIE_YETI:
		mBodyHealth = 1350;
		mPhaseCounter = RandRangeInt(1500, 2000);
		mHasObject = true;
		mZombieAttackRect = Rect(20, 0, 50, 115);
		break;

	case ZombieType::ZOMBIE_LADDER:
		mBodyHealth = 500;
		mShieldHealth = 500 * 20; // MY MOD: a far tougher ladder
		mShieldType = ShieldType::SHIELDTYPE_LADDER;
		mZombieAttackRect = Rect(10, 0, 50, 115);
		if (IsOnBoard())
		{
			mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
			StartWalkAnim(0);
		}
		AttachShield();
		break;

	case ZombieType::ZOMBIE_BUNGEE:
	{
		mBodyHealth = 450;
		mAnimFrames = 4;
		mAltitude = BUNGEE_ZOMBIE_HEIGHT + RandRangeInt(0, 150);
		mVelX = 0.0f;

		if (IsOnBoard())
		{
			PickBungeeZombieTarget(-1);

			if (mDead)
			{
				return;
			}

			mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING;
		}
		else
		{
			mZombiePhase = ZombiePhase::PHASE_BUNGEE_CUTSCENE;
			mPhaseCounter = RandRangeInt(0, 200);
		}

		PlayZombieReanim("anim_drop", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_lower2", RENDER_GROUP_ARMS);
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_rightarm_hand2", RENDER_GROUP_ARMS);
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_lower2", RENDER_GROUP_ARMS);
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_bungi_leftarm_hand2", RENDER_GROUP_ARMS);
		aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

		aRenderLayer = RenderLayer::RENDER_LAYER_GRAVE_STONE;
		aRenderOffset = 7;
		mZombieRect = Rect(-20, 22, 110, 94);
		mZombieAttackRect = Rect(0, 0, 0, 0);
		mVariant = false;
		break;
	}

	case ZombieType::ZOMBIE_FOOTBALL:
	case ZombieType::ZOMBIE_GIGA_FOOTBALL:
		mZombieRect = Rect(50, 0, 57, 115);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		mHelmType = HelmType::HELMTYPE_FOOTBALL;
		mHelmHealth = 1400;
		if (mZombieType == ZombieType::ZOMBIE_GIGA_FOOTBALL)
			ModInitSpecial();
		mAnimTicksPerFrame = 6;
		mVariant = false;
		break;

	case ZombieType::ZOMBIE_DIGGER:
	{
		mHelmType = HelmType::HELMTYPE_DIGGER;
		mHelmHealth = 100;
		mVariant = false;
		mHasObject = true;
		mZombieRect = Rect(50, 0, 28, 115);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

		if (!IsOnBoard())
		{
			mZombiePhase = ZombiePhase::PHASE_DIGGER_CUTSCENE;
		}
		else
		{
			mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING;
			AddAttachedParticle(60, 100, ParticleEffect::PARTICLE_DIGGER_TUNNEL);
			aRenderOffset = 7;
			PlayZombieReanim("anim_dig", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
			PickRandomSpeed();
		}

		break;
	}

	case ZombieType::ZOMBIE_POLEVAULTER:
		mBodyHealth = 500;
		mAnimTicksPerFrame = 6;
		mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT;
		mHasObject = true;
		mVariant = false;
		mPosX = WIDE_BOARD_WIDTH + 70 + Rand(10);
		if (IsOnBoard())
		{
			PlayZombieReanim("anim_run", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
			PickRandomSpeed();
		}
		if (mApp->IsWallnutBowlingLevel())
		{
			mZombieAttackRect = Rect(-229, 0, 270, 115);
		}
		else
		{
			mZombieAttackRect = Rect(-29, 0, 70, 115);
		}
		break;

	case ZombieType::ZOMBIE_DOLPHIN_RIDER:
		mBodyHealth = 500;
		mAnimTicksPerFrame = 6;
		mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;
		mVariant = false;
		if (IsOnBoard())
		{
			PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
			PickRandomSpeed();
		}
		SetupWaterTrack("zombie_dolphinrider_whitewater");
		SetupWaterTrack("zombie_dolphinrider_dolphininwater");
		break;

	case ZombieType::ZOMBIE_GARGANTUAR:
	case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
	case ZombieType::ZOMBIE_TALLNUT_GARGANTUAR:
	{
		mWidth = 180;
		mHeight = 180;
		mBodyHealth = 3000;
		mAnimFrames = 24;
		mAnimTicksPerFrame = 8;
		mPosX = WIDE_BOARD_WIDTH + 45 + Rand(10);
		mZombieRect = Rect(-17, -38, 125, 154);
		mZombieAttackRect = Rect(-30, -38, 89, 154);
		mVariant = false;
		aRenderOffset = 8;
		mHasObject = true;

		int aPoleHit = Rand(100);
		int aPoleVariant;
		if (!IsOnBoard() || mBoard->mLevel == 48)
		{
			aPoleVariant = 0;
		}
		else
		{
			aPoleVariant = aPoleHit < 10 ? 2 : aPoleHit < 35 ? 1 : 0;
		}

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aPoleVariant == 2)
		{
			aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_ZOMBIE);
		}
		else if (aPoleVariant == 1)
		{
			aBodyReanim->SetImageOverride("Zombie_gargantuar_telephonepole", IMAGE_REANIM_ZOMBIE_GARGANTUAR_DUCKXING);
		}

		if (mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
		{
			aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE);
			mBodyHealth = 6000;
		}
		if (mZombieType == ZombieType::ZOMBIE_TALLNUT_GARGANTUAR)
			ModInitSpecial();

		break;
	}

	case ZombieType::ZOMBIE_ZAMBONI:
		mBodyHealth = 1350;
		mAnimFrames = 2;
		mAnimTicksPerFrame = 8;
		mPosX = WIDE_BOARD_WIDTH + Rand(10);
		aRenderOffset = 8;
		PlayZombieReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
		mZombieRect = Rect(0, -13, 153, 140);
		mZombieAttackRect = Rect(10, -13, 133, 140);
		mVariant = false;
		break;

	case ZombieType::ZOMBIE_CATAPULT:
		mBodyHealth = 850;
		mPosX = WIDE_BOARD_WIDTH + 25 + Rand(10);
		mSummonCounter = 20;
		if (IsOnBoard())
		{
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 5.5f);
		}
		else
		{
			PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 8.0f);
		}
		mZombieRect = Rect(0, -13, 153, 140);
		mZombieAttackRect = Rect(10, -13, 133, 140);
		mVariant = false;
		break;

	case ZombieType::ZOMBIE_SNORKEL:
	case ZombieType::ZOMBIE_SNORKEL_BOX:
		if (mZombieType == ZombieType::ZOMBIE_SNORKEL && ModDifficulty(mApp) >= 2) // MY MOD
		{
			mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
			mHelmHealth = mHelmMaxHealth = 370;
		}
		mZombieRect = Rect(12, 0, 62, 115);
		mZombieAttackRect = Rect(-5, 0, 55, 115);
		SetupWaterTrack("Zombie_snorkle_whitewater");
		SetupWaterTrack("Zombie_snorkle_whitewater2");
		mVariant = false;
		if (mZombieType == ZombieType::ZOMBIE_SNORKEL_BOX)
			ModInitSpecial();
		mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
		break;

	case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
	{
		mBodyHealth = 500;
		mAnimTicksPerFrame = 6;

		int aDistance = 450 + Rand(300);
		if (Rand(20) == 0)  // chance of an early explosion
		{
			aDistance /= 3;
		}
		mPhaseCounter = static_cast<int>(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
		mZombieAttackRect = Rect(20, 0, 50, 115);

		if (mApp->IsScaryPotterLevel())
		{
			mPhaseCounter = 10;
		}
		if (IsOnBoard())
		{
			mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
		}

		break;
	}

	case ZombieType::ZOMBIE_BOBSLED:
	{
		aRenderOffset = 3;

		if (theParentZombie)
		{
			int aPosition = 0;
			while (aPosition < NUM_BOBSLED_FOLLOWERS && theParentZombie->mFollowerZombieID[aPosition] != ZombieID::ZOMBIEID_NULL)
			{
				aPosition++;
			}
			PVZP_ASSERT(aPosition < 3);
			theParentZombie->mFollowerZombieID[aPosition] = mBoard->ZombieGetID(this);
			mRelatedZombieID = mBoard->ZombieGetID(theParentZombie);

			mPosX = theParentZombie->mPosX + (aPosition + 1) * 50;
			if (aPosition == 0)
			{
				aRenderOffset = 1;
				mAltitude = 9.0f;
			}
			else if (aPosition == 1)
			{
				aRenderOffset = 2;
				mAltitude = -7.0f;
			}
			else
			{
				aRenderOffset = 0;
				mAltitude = 9.0f;
			}
		}
		else
		{
			mPosX = WIDE_BOARD_WIDTH + 80;
			mZombieRect = Rect(-50, 0, 275, 115);
			mHelmType = HelmType::HELMTYPE_BOBSLED;
			mHelmHealth = 300;
			mAltitude = -10.0f;
		}

		mVelX = 0.6f;
		mZombiePhase = ZombiePhase::PHASE_BOBSLED_SLIDING;
		mPhaseCounter = 500;
		mVariant = false;

		if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
		{
			PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
			mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
			mAltitude = 18.0f;
		}
		else if (IsOnBoard())
		{
			PlayZombieReanim("anim_push", ReanimLoopType::REANIM_LOOP, 0, 30.0f);
		}

		break;
	}

	case ZombieType::ZOMBIE_FLAG:
	{
		mHasObject = true;
		// MY MOD: bucket + screen door (set before walking starts)
		mHelmType = HelmType::HELMTYPE_PAIL;
		mHelmHealth = 1100;
		mShieldType = ShieldType::SHIELDTYPE_DOOR;
		mShieldHealth = 1100;
		LoadPlainZombieReanim();

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		Reanimation* aFlagReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_FLAG);
		aFlagReanim->PlayReanim("Zombie_flag", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aFlagReanim);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_flaghand");
		AttachReanim(aTrackInstance->mAttachmentID, aFlagReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		SetupZombatarFlagReanim(aZombatarRecordIndex);
		ReanimShowPrefix("anim_bucket", RENDER_GROUP_NORMAL);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		AttachShield();
		if (ModDifficulty(mApp) >= 2)
			ModAddFlagHead(ModDifficulty(mApp) == 3);

		mPosX = WIDE_BOARD_WIDTH;
		break;
	}

	case ZombieType::ZOMBIE_POGO:
		mVariant = false;
		mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;
		mPhaseCounter = Rand(POGO_BOUNCE_TIME) + 1;
		mHasObject = true;
		mBodyHealth = 500;
		mZombieAttackRect = Rect(10, 0, 30, 115);
		PlayZombieReanim("anim_pogo", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 40.0f);
		mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 1.0f;
		break;

	case ZombieType::ZOMBIE_NEWSPAPER:
		mZombieAttackRect = Rect(20, 0, 50, 115);
		mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_READING;
		mShieldType = ShieldType::SHIELDTYPE_NEWSPAPER;
		mShieldHealth = ModDifficulty(mApp) >= 3 ? 300 : 150; // MY MOD
		mVariant = false;
		AttachShield();
		mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE; // MY MOD
		mHelmHealth = 370;
		break;

	case ZombieType::ZOMBIE_BALLOON:
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		aBodyReanim->SetTruncateDisappearingFrames(nullptr, false);

		if (IsOnBoard())
		{
			mAltitude = 25.0f;
			mZombiePhase = ZombiePhase::PHASE_BALLOON_FLYING;
			PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aBodyReanim->mAnimRate);
		}
		else
		{
			float aAnimRate = RandRangeFloat(8.0f, 10.0f);
			SetAnimRate(aAnimRate);
		}

		Reanimation* aPropellerReanim = mApp->AddReanimation(0.0f, 0.0f, 0, aZombieDef.mReanimationType);
		aPropellerReanim->SetFramesForLayer("Propeller");
		aPropellerReanim->mLoopType = ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME;
		aPropellerReanim->AttachToAnotherReanimation(aBodyReanim, "hat");

		mFlyingHealth = 60; // MY MOD: three Cactus shots
		mZombieRect = Rect(36, 30, 42, 115);
		mZombieAttackRect = Rect(20, 30, 50, 115);
		mVariant = false;
		break;
	}

	case ZombieType::ZOMBIE_DANCER:
		mScaleZombie = 0.8f;
		aRenderOffset = 8;
		if (!IsOnBoard())
		{
			PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
		}
		else
		{
			mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_IN;
			mVelX = 0.5f;
			mPhaseCounter = 300 + Rand(12);
			PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
		}
		mBodyHealth = 500;
		mVariant = false;
		// MY MOD: cone on difficulty 2, bucket (or rarely a football helmet) on 3
		if (ModDifficulty(mApp) == 2)
		{
			mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
			mHelmHealth = mHelmMaxHealth = 370;
		}
		else if (ModDifficulty(mApp) == 3)
		{
			if (IsOnBoard() && !Rand(10))
				ModConvertToHelmet();
			else
			{
				mHelmType = HelmType::HELMTYPE_PAIL;
				mHelmHealth = mHelmMaxHealth = 1100;
			}
		}
		break;

	case ZombieType::ZOMBIE_BACKUP_DANCER:
		mScaleZombie = 0.8f;
		aRenderOffset = 8;
		if (!IsOnBoard())
		{
			PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
		}
		mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
		mVariant = false;
		break;

	case ZombieType::ZOMBIE_IMP:
		if (!IsOnBoard())
		{
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
		}
		if (mApp->IsIZombieLevel())
		{
			mBodyHealth = 70;
		}
		break;

	case ZombieType::ZOMBIE_BOSS:
		mPosX = 0.0f;
		mPosY = 0.0f;
		mZombieRect = Rect(700, 80, 90, 430);
		mZombieAttackRect = Rect(0, 0, 0, 0);
		aRenderLayer = RenderLayer::RENDER_LAYER_TOP;
		mBodyHealth = 50000 + 10000 * ModDifficulty(mApp); // MY MOD: 60000, 70000, 80000
		if (IsOnBoard())
		{
			PlayZombieReanim("anim_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
			mSummonCounter = 500;
			mBossHeadCounter = 5000;
			mZombiePhase = ZombiePhase::PHASE_BOSS_ENTER;
		}
		else
		{
			PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
		}
		BossSetupReanim();
		break;

	case ZombieType::ZOMBIE_PEA_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (IsOnBoard())
		{
			aBodyReanim->SetFramesForLayer("anim_walk2");
		}

		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
		aTrackInstance->mImageOverride = IMAGE_BLANK;
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_PEASHOOTER);
		aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

		mPhaseCounter = 150;
		mVariant = false;
		break;
	}

	case ZombieType::ZOMBIE_WALLNUT_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_WALLNUT);
		aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 50.0f, 0.0f, 0.2f, -0.8f, 0.8f);

		mHelmType = HelmType::HELMTYPE_WALLNUT;
		mHelmHealth = 1100;
		mVariant = false;
		break;
	}

	case ZombieType::ZOMBIE_TALLNUT_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TALLNUT);
		aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 37.0f, 0.0f, 0.2f, -0.8f, 0.8f);

		mHelmType = HelmType::HELMTYPE_TALLNUT;
		mHelmHealth = 2200;
		mVariant = false;
		mPosX += 30.0f;
		break;
	}

	case ZombieType::ZOMBIE_JALAPENO_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_JALAPENO);
		aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -5.0f, 0.2f, -1.0f, 1.0f);

		mVariant = false;
		mBodyHealth = 500;
		int aDistance = 275 + Rand(175);
		mPhaseCounter = static_cast<int>(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
		break;
	}

	case ZombieType::ZOMBIE_GATLING_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (IsOnBoard())
		{
			aBodyReanim->SetFramesForLayer("anim_walk2");
		}

		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
		aTrackInstance->mImageOverride = IMAGE_BLANK;
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_GATLINGPEA);
		aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

		mPhaseCounter = 150;
		mVariant = false;
		break;
	}

	case ZombieType::ZOMBIE_SQUASH_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (IsOnBoard())
		{
			aBodyReanim->SetFramesForLayer("anim_walk2");
		}

		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
		aTrackInstance->mImageOverride = IMAGE_BLANK;
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SQUASH);
		aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -15.0f, 0.2f, -0.75f, 0.75f);

		mZombiePhase = ZombiePhase::PHASE_SQUASH_PRE_LAUNCH;
		mVariant = false;
		break;
	}
	case ZombieType::ZOMBIE_SNOWPEA_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (IsOnBoard())
		{
			aBodyReanim->SetFramesForLayer("anim_walk2");
		}

		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
		aTrackInstance->mImageOverride = IMAGE_BLANK;
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SNOWPEA);
		aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);

		mPhaseCounter = 150;
		mVariant = false;
		break;
	}

	case ZombieType::ZOMBIE_THREEPEATER_HEAD:
	case ZombieType::ZOMBIE_FUMESHROOM_HEAD:
	case ZombieType::ZOMBIE_UMBRELLA_HEAD:
		ModInitNewHead();
		break;

	case ZombieType::ZOMBIE_FORAYER:
	case ZombieType::ZOMBIE_DANCING_MJ:
		ModInitSpecial();
		break;

	case ZombieType::ZOMBIE_ICESHROOM_HEAD:
	{
		LoadPlainZombieReanim();
		ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_tie", RENDER_GROUP_HIDDEN);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Zombie_body");
		Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ICESHROOM);
		aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		aBodyReanim->mFrameBasePose = 0;
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 49.0f, 1.0f, 0.2f, -0.75f, 0.75f);

		mVariant = false;
		mBodyHealth = 500;
		int aDistance = 275 + Rand(175);
		mPhaseCounter = static_cast<int>(aDistance / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
		break;
	}

	case ZombieType::ZOMBIE_CACHED_POLEVAULTER_WITH_POLE:
	case ZombieType::ZOMBIE_CACHED_HELMET:
	case ZombieType::ZOMBIE_CACHED_WATER_GARG:
	case ZombieType::ZOMBIE_CACHED_WATER_REDEYE:
	case ZombieType::NUM_ZOMBIE_TYPES:
	case ZombieType::NUM_CACHED_ZOMBIE_TYPES:
	case ZombieType::ZOMBIE_INVALID:
		break;
	}

	if (IsOnBoard() && mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM)
	{
		float aAnimRate = RandRangeFloat(8.0f, 10.0f);
		PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 0, aAnimRate);

		mZombieHeight = ZombieHeight::HEIGHT_ZOMBIQUARIUM;
		mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
		mPhaseCounter = 200;
		mBodyHealth = 200;
		mSummonCounter = RandRangeInt(200, 400);
	}

	if (mApp->IsLittleTroubleLevel() && (IsOnBoard() || theFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE))
	{
		mScaleZombie = 0.5f;
		mBodyHealth /= 4;
		mHelmHealth /= 4;
		mShieldHealth /= 4;
		mFlyingHealth /= 4;
	}

	UpdateAnimSpeed();
	if (mVariant)
	{
		ReanimShowPrefix("anim_tongue", RENDER_GROUP_NORMAL);
	}

	mBodyMaxHealth = mBodyHealth;
	mHelmMaxHealth = mHelmHealth;
	mModHelmetTimer = 0; // MY MOD
	mModAliveTimer = 0;
	mModImmune = false;
	mModWaterLook = false;
	mShieldMaxHealth = mShieldHealth;
	mFlyingMaxHealth = mFlyingHealth;
	mDead = false;
	mX = static_cast<int>(mPosX);
	mY = static_cast<int>(mPosY);
	mRenderOrder = Board::MakeRenderOrder(aRenderLayer, mRow, aRenderOffset);
	if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
	{
		mBodyMaxHealth = 300;
	}

	if (IsOnBoard())
	{
		PlayZombieAppearSound();
		StartZombieSound();
	}

	UpdateReanim();
}

void Zombie::SetupDoorArms(Reanimation* aReanim, bool theShow)
{
	int aArmGroup = RENDER_GROUP_NORMAL;
	int aDoorGroup = RENDER_GROUP_HIDDEN;
	if (theShow)
	{
		aArmGroup = RENDER_GROUP_HIDDEN;
		aDoorGroup = RENDER_GROUP_NORMAL;
	}

	aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_hand", aArmGroup);
	aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_lower", aArmGroup);
	aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_upper", aArmGroup);
	aReanim->AssignRenderGroupToPrefix("anim_innerarm", aArmGroup);
	aReanim->AssignRenderGroupToPrefix("Zombie_outerarm_screendoor", aDoorGroup);
	aReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor", aDoorGroup);
	aReanim->AssignRenderGroupToPrefix("Zombie_innerarm_screendoor_hand", aDoorGroup);
}

void Zombie::SetupReanimLayers(Reanimation* aReanim, ZombieType theZombieType)
{
	aReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_HIDDEN);
	aReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
	aReanim->AssignRenderGroupToPrefix("anim_screendoor", RENDER_GROUP_HIDDEN);
	aReanim->AssignRenderGroupToPrefix("Zombie_flaghand", RENDER_GROUP_HIDDEN);
	aReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_HIDDEN);
	aReanim->AssignRenderGroupToPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
	aReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
	SetupDoorArms(aReanim, false);

	if (theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
	{
		aReanim->AssignRenderGroupToPrefix("anim_cone", RENDER_GROUP_NORMAL);
		aReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	}
	else if (theZombieType == ZombieType::ZOMBIE_PAIL)
	{
		aReanim->AssignRenderGroupToPrefix("anim_bucket", RENDER_GROUP_NORMAL);
		aReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	}
	else if (theZombieType == ZombieType::ZOMBIE_DOOR)
	{
		SetupDoorArms(aReanim, true);
	}
	else if (theZombieType == ZombieType::ZOMBIE_NEWSPAPER)
	{
		aReanim->AssignRenderGroupToPrefix("Zombie_paper_paper", RENDER_GROUP_HIDDEN);
	}
	else if (theZombieType == ZombieType::ZOMBIE_FLAG)
	{
		aReanim->AssignRenderGroupToPrefix("anim_innerarm", RENDER_GROUP_HIDDEN);
		aReanim->AssignRenderGroupToTrack("Zombie_flaghand", RENDER_GROUP_NORMAL);
		aReanim->AssignRenderGroupToTrack("Zombie_innerarm_screendoor", RENDER_GROUP_NORMAL);
	}
	else if (theZombieType == ZombieType::ZOMBIE_DUCKY_TUBE)
	{
		aReanim->AssignRenderGroupToPrefix("Zombie_duckytube", RENDER_GROUP_NORMAL);
	}
}

void Zombie::ShowDoorArms(bool theShow)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim)
	{
		SetupDoorArms(aBodyReanim, theShow);
		if (mZombieType == ZombieType::ZOMBIE_FLAG && mHasObject) // MY MOD
		{
			ReanimShowPrefix("anim_innerarm", RENDER_GROUP_HIDDEN);
			ReanimShowTrack("Zombie_innerarm_screendoor", RENDER_GROUP_NORMAL);
		}
		if (!mHasArm)
		{
			ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
			ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
		}
	}
}

void Zombie::ReanimIgnoreClipRect(const char* theTrackName, bool theIgnoreClipRect)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	for (int i = 0; i < aBodyReanim->mDefinition->mTracks.count; i++)
	{
		if (Sexy::StrEqualsIgnoreCase(aBodyReanim->mDefinition->mTracks.tracks[i].mName, theTrackName))
		{
			aBodyReanim->mTrackInstances[i].mIgnoreClipRect = theIgnoreClipRect;
		}
	}
}

void Zombie::ReanimReenableClipping()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	for (int i = 0; i < aBodyReanim->mDefinition->mTracks.count; i++)
	{
		aBodyReanim->mTrackInstances[i].mIgnoreClipRect = false;
	}
}

void Zombie::LoadPlainZombieReanim()
{
	mZombieAttackRect = Rect(20, 0, 50, 115);
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	SetupReanimLayers(aBodyReanim, mZombieType);
	if (mBoard)
	{
		EnableMustache(mBoard->mMustacheMode);
		EnableFuture(mBoard->mFutureMode);
	}

	if ((mBoard && mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL && mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE) || mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE)
	{
		ReanimShowPrefix("zombie_duckytube", RENDER_GROUP_NORMAL);
		ReanimIgnoreClipRect("Zombie_duckytube", true);
		ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
		ReanimIgnoreClipRect("Zombie_innerarm3", true);
		SetupWaterTrack("Zombie_whitewater");
		SetupWaterTrack("Zombie_whitewater2");
	}
}

Reanimation* Zombie::LoadReanim(ReanimationType theReanimationType)
{
	Reanimation* aBodyReanim = mApp->AddReanimation(0.0f, 0.0f, 0, theReanimationType);
	mBodyReanimID = mApp->ReanimationGetID(aBodyReanim);
	aBodyReanim->mLoopType = ReanimLoopType::REANIM_LOOP;
	aBodyReanim->mIsAttachment = true;

	if (!IsOnBoard())
	{
		if (Rand(4) > 0 && aBodyReanim->TrackExists("anim_idle2"))
		{
			float aRanimRate = RandRangeFloat(12.0f, 24.0f);
			PlayZombieReanim("anim_idle2", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
		}
		else if (aBodyReanim->TrackExists("anim_idle"))
		{
			float aRanimRate = RandRangeFloat(12.0f, 18.0f);
			PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, aRanimRate);
		}

		aBodyReanim->mAnimTime = RandRangeFloat(0.0f, 0.99f);
	}
	else
	{
		StartWalkAnim(0);
	}

	return aBodyReanim;
}

int Zombie::CountBungeesTargetingSunFlowers()
{
	int aCount = 0;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (!aZombie->IsDeadOrDying() && aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie->mTargetCol != -1)
		{
			Plant* aPlant = mBoard->GetTopPlantAt(aZombie->mTargetCol, aZombie->mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
			if (aPlant && aPlant->MakesSun())
			{
				aCount++;
			}
		}
	}

	return aCount;
}

void Zombie::PickBungeeZombieTarget(int theColumn)
{
	bool aAllowSunFlowerTarget = true;
	if (CountBungeesTargetingSunFlowers() == mBoard->CountSunFlowers() - 1)
	{
		aAllowSunFlowerTarget = false;
	}

	PvzpWeightedGridArray aPicks[MAX_GRID_SIZE_X * MAX_GRID_SIZE_Y];
	int aPickCount = 0;

	for (int x = 0; x < MAX_GRID_SIZE_X; x++)
	{
		if (theColumn == -1 || theColumn == x)
		{
			for (int y = 0; y < MAX_GRID_SIZE_Y; y++)
			{
				int aWeight = 1;
				if (mBoard->GetGraveStoneAt(x, y) || mBoard->mGridSquareType[x][y] == GridSquareType::GRIDSQUARE_DIRT)
				{
					continue;
				}

				Plant* aPlant = mBoard->GetTopPlantAt(x, y, PlantPriority::TOPPLANT_BUNGEE_ORDER);
				if (aPlant)
				{
					if (!aAllowSunFlowerTarget && aPlant->MakesSun())
					{
						continue;
					}

					if (aPlant->mSeedType == SeedType::SEED_GRAVEBUSTER || aPlant->mSeedType == SeedType::SEED_COBCANNON)
					{
						continue;
					}

					aWeight = 10000;
				}

				if (!mBoard->BungeeIsTargetingCell(x, y))
				{
					aPicks[aPickCount].mX = x;
					aPicks[aPickCount].mY = y;
					aPicks[aPickCount].mWeight = aWeight;
					aPickCount++;
				}
			}
		}
	}

	if (aPickCount == 0)
	{
		DieNoLoot();
		return;
	}

	PvzpWeightedGridArray* aGrid = PvzpPickFromWeightedGridArray(aPicks, aPickCount);
	mTargetCol = aGrid->mX;
	SetRow(aGrid->mY);
	mPosX = mBoard->GridToPixelX(mTargetCol, mRow);
	mPosY = GetPosYBasedOnRow(mRow);
}

void Zombie::BungeeDropZombie(Zombie* theDroppedZombie, int theGridX, int theGridY)
{
	mTargetCol = theGridX;
	SetRow(theGridY);
	mPosX = mBoard->GridToPixelX(mTargetCol, mRow);
	mPosY = GetPosYBasedOnRow(mRow);
	PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
	mRelatedZombieID = mBoard->ZombieGetID(theDroppedZombie);

	theDroppedZombie->mPosX = mPosX - 15.0f;
	theDroppedZombie->SetRow(theGridY);
	theDroppedZombie->mPosY = GetPosYBasedOnRow(theGridY);
	theDroppedZombie->mZombieHeight = ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED;
	theDroppedZombie->PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
	theDroppedZombie->mRenderOrder = mRenderOrder + 1;
}

void Zombie::PickRandomSpeed()
{
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
	{
		mVelX = 0.3f;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
	{
		if (mApp->IsIZombieLevel())
		{
			mVelX = 0.23f;
		}
		else
		{
			mVelX = 0.12f;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_IMP && mApp->IsIZombieLevel())
	{
		mVelX = 0.9f;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_YETI_RUNNING)
	{
		mVelX = 0.8f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_YETI)
	{
		mVelX = 0.4f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
		mZombieType == ZombieType::ZOMBIE_POGO || mZombieType == ZombieType::ZOMBIE_FLAG)
	{
		mVelX = 0.45f;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT ||
		Zombie::IsFootballType(mZombieType) || Zombie::IsSnorkelType(mZombieType) || mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
	{
		mVelX = RandRangeFloat(0.66f, 0.68f);
	}
	else if ((mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING && !(mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && ModDifficulty(mApp) < 2)) ||
		(mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && ModDifficulty(mApp) == 3) || mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
	{
		mVelX = RandRangeFloat(0.79f, 0.81f);
	}
	else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN)
	{
		mVelX = RandRangeFloat(0.89f, 0.91f);
	}
	else
	{
		mVelX = RandRangeFloat(0.23f, 0.37f);
		if (mVelX < 0.3f)
		{
			mAnimTicksPerFrame = 12;
		}
		else
		{
			mAnimTicksPerFrame = 15;
		}
	}

	// MY MOD: faster Jack-in-the-Box; the Digger tunnels faster, and from difficulty 2 walks faster
	if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
		mVelX *= 1.2f;
	if (mZombieType == ZombieType::ZOMBIE_DIGGER && (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || ModDifficulty(mApp) >= 2))
		mVelX *= 1.5f;

	// MY MOD: from difficulty 2, carrying a ladder doubles the speed
	if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING && mZombieType == ZombieType::ZOMBIE_LADDER && ModDifficulty(mApp) >= 2)
		mVelX *= 2.0f;

	if (mZombieType == ZombieType::ZOMBIE_FORAYER) // normal pace, then an enraged Newspaper's
		mVelX = mTargetCol == 1 ? RandRangeFloat(0.89f, 0.91f) : RandRangeFloat(0.23f, 0.37f);
	else if (mZombieType == ZombieType::ZOMBIE_TALLNUT_GARGANTUAR)
		mVelX *= 0.5f;
	else if (mZombieType == ZombieType::ZOMBIE_DANCING_MJ)
		mVelX = RandRangeFloat(0.23f, 0.37f) * 2.0f;

	UpdateAnimSpeed();
}

void Zombie::BungeeStealTarget()
{
	PlayZombieReanim("anim_grab", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

	Plant* aPlant = mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_BUNGEE_ORDER);
	if (aPlant && !aPlant->NotOnGround())
	{
		PVZP_ASSERT(aPlant->mSeedType != SeedType::SEED_GRAVEBUSTER);

		if (aPlant->mSeedType != SeedType::SEED_COBCANNON && aPlant->mSeedType != SeedType::SEED_GRAVEBUSTER)
		{
			mTargetPlantID = (PlantID)mBoard->mPlants.DataArrayGetID(aPlant);
			aPlant->mOnBungeeState = PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE;
			mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
		}
	}
}

void Zombie::BungeeLiftTarget()
{
	PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);

	Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(static_cast<unsigned int>(mTargetPlantID));
	if (aPlant == nullptr)
		return;

#ifdef PVZP_DO_FIX_BUGS
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (aZombie->mZombieType == ZombieType::ZOMBIE_BUNGEE && aZombie != this && aZombie->mTargetPlantID == mTargetPlantID)
		{
			aZombie->mTargetPlantID = PlantID::PLANTID_NULL;  // fixes the IZ bungee sun-farming bug
		}
	}
#endif

	aPlant->mOnBungeeState = PlantOnBungeeState::RISING_WITH_BUNGEE;
	mApp->PlayFoley(FoleyType::FOLEY_FLOOP);

	// MY MOD: on difficulty 3 a successful theft calls in the next Bungee
	if (ModDifficulty(mApp) == 3 && !mApp->IsFinalBossLevel() && !mApp->IsIZombieLevel() && !mBoard->HasLevelAwardDropped())
		mBoard->AddZombie(ZombieType::ZOMBIE_BUNGEE, mFromWave);

	Reanimation* aPlantReanim = mApp->ReanimationTryToGet(aPlant->mBodyReanimID);
	if (aPlantReanim)
	{
		aPlantReanim->mAnimRate = 0.1f;
	}

	if (aPlant->mSeedType == SeedType::SEED_CATTAIL && mBoard->GetTopPlantAt(mTargetCol, mRow, PlantPriority::TOPPLANT_ONLY_PUMPKIN))
	{
		mBoard->NewPlant(mTargetCol, mRow, SeedType::SEED_LILYPAD, SeedType::SEED_NONE);
	}

	if (mApp->IsIZombieLevel())
	{
		mBoard->mChallenge->IZombiePlantDropRemainingSun(aPlant);
	}
}

void Zombie::BungeeLanding()
{
	if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING && mAltitude < 1500.0f && !mApp->IsFinalBossLevel())
	{
		mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
		mZombiePhase = ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING;
	}

	if (mAltitude > 40.0f)
		return;

	Plant* aPlant = mBoard->FindUmbrellaPlant(mTargetCol, mRow);
	if (aPlant)
	{
		mApp->PlaySample(SOUND_BOING);
		mApp->PlayFoley(FoleyType::FOLEY_UMBRELLA);

		aPlant->DoSpecial();

		mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
		mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 1);
		mHitUmbrella = true;

		return;
	}

	if (mAltitude > 0.0f)
		return;

	mAltitude = 0.0f;
	Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
	if (aZombie)  // carrying an airdropped zombie: release it
	{
		aZombie->mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
		aZombie->StartWalkAnim(0);

		mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
		mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
		PlayZombieReanim("anim_raise", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 36.0f);
	}
	else  // otherwise start stealing the plant
	{
		mZombiePhase = ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;
		mPhaseCounter = 300;
		PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 5, 24.0f);
		mApp->ReanimationGet(mBodyReanimID)->mAnimTime = 0.5f;
	}
}

void Zombie::UpdateZombieBungee()
{
	if (IsDeadOrDying() || IsImmobilizied())
		return;

	if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING)
	{
		float aOldAltitude = mAltitude;
		mAltitude -= 8.0f;
		if (mAltitude <= BUNGEE_ZOMBIE_HEIGHT - 404.0f && aOldAltitude > BUNGEE_ZOMBIE_HEIGHT - 404.0f && mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
		{
			mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);  // sound of the target marker hitting the ground
		}

		BungeeLanding();
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM)
	{
		if (mPhaseCounter <= 0)
		{
			BungeeStealTarget();
			mZombiePhase = ZombiePhase::PHASE_BUNGEE_GRABBING;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			BungeeLiftTarget();
			mZombiePhase = ZombiePhase::PHASE_BUNGEE_RISING;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY)
	{
		if (mPhaseCounter <= 0)
		{
			DieWithLoot();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
	{
		mAltitude += 8.0f;
		if (mAltitude >= 600.0f)
		{
			DieNoLoot();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_CUTSCENE)
	{
		mAltitude = PvzpAnimateCurve(200, 0, mPhaseCounter, 40, 0, PvzpCurves::CURVE_SIN_WAVE);
		if (mPhaseCounter <= 0)
		{
			mPhaseCounter = 200;
		}
	}

	mX = static_cast<int>(mPosX);
	mY = static_cast<int>(mPosY);
}

void Zombie::PogoBreak(unsigned int theDamageFlags)
{
	if (!mHasObject)
		return;

	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)))
	{
		//ZombieDrawPosition aDrawPos;
		//GetDrawPos(aDrawPos);

		float aPosX, aPosY;
		GetTrackPosition("Zombie_pogo_stick", aPosX, aPosY);
		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY + 30.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_POGO);
		OverrideParticleScale(aParticle);
	}

	PVZP_ASSERT(mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED && !mDead);

	mZombieHeight = ZombieHeight::HEIGHT_FALLING;
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
	StartWalkAnim(0);
	mZombieRect = Rect(36, 17, 42, 115);
	mZombieAttackRect = Rect(20, 17, 50, 115);
	mShieldHealth = 0;
	mShieldType = ShieldType::SHIELDTYPE_NONE;
	mHasObject = false;
}

bool Zombie::IsBouncingPogo()
{
	return mZombiePhase >= ZombiePhase::PHASE_POGO_BOUNCING && mZombiePhase <= ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7;
}

void Zombie::UpdateZombiePogo()
{
	if (IsDeadOrDying() || IsImmobilizied() || !IsBouncingPogo() || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY)
		return;

	float aHeight = 40.0f;
	if (mZombiePhase >= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1 && mZombiePhase <= ZombiePhase::PHASE_POGO_HIGH_BOUNCE_6)
	{
		aHeight = 50.0f + 20.0f * (mZombiePhase - ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1);
	}
	else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2)
	{
		aHeight = 90.0f;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7)
	{
		aHeight = 170.0f;
	}
	mAltitude = PvzpAnimateCurveFloat(POGO_BOUNCE_TIME, 0, mPhaseCounter, 9.0f, aHeight + 9.0f, PvzpCurves::CURVE_BOUNCE_SLOW_MIDDLE);
	mFrame = std::clamp(static_cast<int>(3 - mAltitude / 3), 0, 3);

	if (mPhaseCounter == 7)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		aBodyReanim->mAnimTime = 0.0f;
		aBodyReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
	}
	if (IsOnBoard() && mPhaseCounter == 5)
	{
		mApp->PlayFoley(FoleyType::FOLEY_POGO_ZOMBIE);
	}

	if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND)
	{
		mAltitude += HIGH_GROUND_HEIGHT;
		mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
	}
	else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
	{
		mOnHighGround = false;
		mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
	}
	else if (mOnHighGround)
	{
		mAltitude += HIGH_GROUND_HEIGHT;
	}

	if (mPhaseCounter != 0)
		return;

	Plant* aPlant = nullptr;
	if (IsOnBoard())
	{
		aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
	}
	if (aPlant == nullptr)
	{
		mZombiePhase = ZombiePhase::PHASE_POGO_BOUNCING;

		PickRandomSpeed();
		mPhaseCounter = POGO_BOUNCE_TIME;
		return;
	}

	// MY MOD: he clears Tall-nuts after stopping twice as long; from difficulty 2 other plants don't stop him
	int aDifficulty = ModDifficulty(mApp);
	bool aTall = aPlant->mSeedType == SeedType::SEED_TALLNUT;
	bool aJump;
	if (aTall)
		aJump = mZombiePhase == ZombiePhase::PHASE_POGO_HIGH_BOUNCE_2;
	else
		aJump = aDifficulty >= 2 || mZombiePhase == ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1;

	if (aJump)
	{
		mZombiePhase = aTall ? ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_7 : ZombiePhase::PHASE_POGO_FORWARD_BOUNCE_2;
		float aDistance = static_cast<float>(mX - aPlant->mX + 60);
		if (aDifficulty >= 3)
			aDistance += 80.0f; // two tiles at a time
		mVelX = aDistance / POGO_BOUNCE_TIME;
	}
	else
	{
		mZombiePhase = aTall && mZombiePhase == ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1 ?
			ZombiePhase::PHASE_POGO_HIGH_BOUNCE_2 : ZombiePhase::PHASE_POGO_HIGH_BOUNCE_1;
		mVelX = 0.0f;
	}
	mPhaseCounter = POGO_BOUNCE_TIME;
}

void Zombie::ZombieCatapultFire(Plant* thePlant, int theFlightTime)
{
	float aOriginX = mPosX + 113.0f;
	float aOriginY = mPosY - 44.0f;
	int aTargetX, aTargetY;
	if (thePlant)
	{
		aTargetX = thePlant->mX;
		aTargetY = thePlant->mY;
	}
	else
	{
		aTargetX = mPosX - 300.0f;
		aTargetY = 0.0f;
	}

	mApp->PlayFoley(FoleyType::FOLEY_BASKETBALL);

	Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_BASKETBALL);
	float aRangeX = aOriginX - aTargetX - 20.0f;
	float aRangeY = aTargetY - aOriginY;
	if (aRangeX < 40.0f)
	{
		aRangeX = 40.0f;
	}
	aProjectile->mMotionType = ProjectileMotion::MOTION_LOBBED;
	aProjectile->mVelX = -aRangeX / theFlightTime;
	aProjectile->mVelY = 0.0f;
	aProjectile->mVelZ = aRangeY / theFlightTime - 7.0f * theFlightTime / 120.0f;
	aProjectile->mAccZ = 0.115f;
}

Plant* Zombie::FindCatapultTarget()
{
	Plant* aTarget = nullptr;

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow == mRow && mX >= aPlant->mX + 100 && !aPlant->NotOnGround() && !aPlant->IsSpiky())
		{
			if (aTarget == nullptr || aPlant->mPlantCol < aTarget->mPlantCol)
			{
				aTarget = mBoard->GetTopPlantAt(aPlant->mPlantCol, aPlant->mRow, PlantPriority::TOPPLANT_CATAPULT_ORDER);
			}
		}
	}

	return aTarget;
}

void Zombie::UpdateZombieCatapult()
{
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL)
	{
		if (mPosX <= 650 && FindCatapultTarget() && mSummonCounter > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
			mPhaseCounter = 300;
			PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.545f))
		{
			Plant* aPlant = FindCatapultTarget();
			ZombieCatapultFire(aPlant);
			if (ModDifficulty(mApp) == 3)
				ZombieCatapultFire(aPlant, 140); // MY MOD: a second ball, landing a moment later
		}
		if (aBodyReanim->mLoopCount > 0)
		{
			mSummonCounter--;
			if (mSummonCounter == 4)
			{
				ReanimShowTrack("Zombie_catapult_basketball", RENDER_GROUP_HIDDEN);
			}
			else if (mSummonCounter == 3)
			{
				ReanimShowTrack("Zombie_catapult_basketball2", RENDER_GROUP_HIDDEN);
			}
			else if (mSummonCounter == 2)
			{
				ReanimShowTrack("Zombie_catapult_basketball3", RENDER_GROUP_HIDDEN);
			}
			else if (mSummonCounter == 1)
			{
				ReanimShowTrack("Zombie_catapult_basketball4", RENDER_GROUP_HIDDEN);
			}

			if (mSummonCounter == 0)
			{
				PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
				mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
			}
			else
			{
				PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
				mZombiePhase = ZombiePhase::PHASE_CATAPULT_RELOADING;
			}
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING && mPhaseCounter == 0)
	{
		Plant* aPlant = FindCatapultTarget();
		if (aPlant)
		{
			mZombiePhase = ZombiePhase::PHASE_CATAPULT_LAUNCHING;
			mPhaseCounter = 300;
			PlayZombieReanim("anim_shoot", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
		}
		else
		{
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 6.0f);
			mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
		}
	}
}

void Zombie::LandFlyer(unsigned int theDamageFlags)
{
	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) && mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING)
	{
		mApp->PlaySample(SOUND_BALLOON_POP);
		mZombiePhase = ZombiePhase::PHASE_BALLOON_POPPING;
		PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
		if (mHelmType == HelmType::HELMTYPE_NONE && ModDifficulty(mApp) >= 2) // MY MOD: lands wearing a cone
		{
			mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
			mHelmHealth = mHelmMaxHealth = 370;
		}
	}

	if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
	{
		DieWithLoot();
	}
	else
	{
		mZombieHeight = ZombieHeight::HEIGHT_FALLING;
	}
}

void Zombie::UpdateZombieFlyer()
{
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_HIGH_GRAVITY && mPosX < 720.0f)
	{
		mAltitude -= 0.1f;
		if (mAltitude < -35.0f)
		{
			LandFlyer(0U);
		}
	}

	if (mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_BALLOON_WALKING;
			StartWalkAnim(0);
		}
	}

	if (mApp->IsIZombieLevel() && mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING && mBoard->mChallenge->IZombieGetBrainTarget(this))
	{
		LandFlyer(0U);
	}
}

void Zombie::UpdateZombieNewspaper()
{
	if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MAD;
			if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead)
			{
				mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RARRGH);
			}

			StartWalkAnim(20);
			aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_PAPER_MADHEAD);
		}
	}
}

float Zombie::ModConeSpeed()
{
	int aDifficulty = ModDifficulty(mApp);
	return aDifficulty == 1 ? 1.5f : aDifficulty == 3 ? 3.0f : 2.0f;
}

void Zombie::UpdateZombiePolevaulter()
{
	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT && mHasHead && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
	{
		Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
		if (aPlant)
		{
			if (mBoard->GetLadderAt(aPlant->mPlantCol, aPlant->mRow))
			{
				float aPlantX = mBoard->GridToPixelX(aPlant->mPlantCol, aPlant->mRow) + 40;
				if (aPlantX > mPosX && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != aPlant->mPlantCol)
				{
					mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
					mUseLadderCol = aPlant->mPlantCol;
				}
				return;
			}

			mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_IN_VAULT;
			PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);

			Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
			float aAnimDuration = aBodyReanim->mFrameCount / aBodyReanim->mAnimRate * 100.0f;
			int aJumpDistance = mX - aPlant->mX - 80;
			if (ModDifficulty(mApp) == 1)
				aJumpDistance += 80; // MY MOD: one long vault over 2 tiles
			if (mApp->IsWallnutBowlingLevel())
			{
				aJumpDistance = 0;
			}
			mTargetCol = aPlant->mPlantCol; // MY MOD: remembered for crushing
			mVelX = aJumpDistance / aAnimDuration;
			mHasObject = false;
		}

		if (mApp->IsIZombieLevel() && mBoard->mChallenge->IZombieGetBrainTarget(this))
		{
			mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
			StartWalkAnim(0);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

		bool aJumpEnds = false;
		if (aBodyReanim->mAnimTime > 0.6f && aBodyReanim->mAnimTime <= 0.7f)
		{
			Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
			if (aPlant && aPlant->mSeedType == SeedType::SEED_TALLNUT)
			{
				mApp->PlayFoley(FoleyType::FOLEY_BONK);
				aJumpEnds = true;
				mApp->AddPvzpParticle(aPlant->mX + 60, aPlant->mY - 20, mRenderOrder + 1, ParticleEffect::PARTICLE_TALL_NUT_BLOCK);

				mZombieHeight = ZombieHeight::HEIGHT_FALLING;
				mPosX = aPlant->mX;
				mPosY -= 30.0f;
			}
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			aJumpEnds = true;
			mPosX -= 150.0f;
		}
		if (aBodyReanim->ShouldTriggerTimedEvent(0.2f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_GRASSSTEP);
		}
		if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_POLEVAULT);
		}

		if (aJumpEnds)
		{
			// MY MOD: on difficulty 3, a clean vault crushes the plant (a Tall-nut block doesn't)
			if (ModDifficulty(mApp) == 3 && aBodyReanim->mLoopCount > 0 && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL &&
				!mMindControlled && !mApp->IsWallnutBowlingLevel())
			{
				// everything on the tile goes: flower pot or lily pad, plant and pumpkin
				for (Plant* aPlant : mBoard->mPlants)
				{
					bool aCoversTile = aPlant->mPlantCol == mTargetCol ||
						(aPlant->mSeedType == SeedType::SEED_COBCANNON && aPlant->mPlantCol == mTargetCol - 1);
					if (!aPlant->mDead && !aPlant->mSquished && aPlant->mRow == mRow && aCoversTile)
						aPlant->Squish();
				}
			}

			mX = static_cast<int>(mPosX);
			mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
			mZombieAttackRect = Rect(50, 0, 20, 115);

			// MY MOD: after the first clean jump, get the pole back once
			// (not if a Tall-nut blocked it; mVariant remembers it was used)
			if (!mVariant && ModDifficulty(mApp) > 1 && !mApp->IsWallnutBowlingLevel() && aBodyReanim->mLoopCount > 0 && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
			{
				mVariant = true;
				mHasObject = true;
				mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT;
				mZombieAttackRect = Rect(-29, 0, 70, 115); // reach needed to start a vault
				PlayZombieReanim("anim_run", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
				PickRandomSpeed();
				UpdateAnimSpeed();
			}
			else
			{
				StartWalkAnim(0);
			}
		}
		else
		{
			float aOldPosX = mPosX;
			mPosX -= 150.0f * aBodyReanim->mAnimTime;
			mPosY = GetPosYBasedOnRow(mRow);
			mPosX = aOldPosX;
		}
	}
}

bool Zombie::IsTanglekelpTarget()
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mSeedType == SeedType::SEED_TANGLEKELP && aPlant->mTargetZombieID == mBoard->ZombieGetID(this))
		{
			return true;
		}
	}

	return false;
}

void Zombie::UpdateZombieDolphinRider()
{
	if (IsTangleKelpTarget())
		return;

	bool aBackwards = IsWalkingBackwards();
	if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && !aBackwards)
	{
		if (mX > 700 && mX <= 720)
		{
			mZombiePhase = ZombiePhase::PHASE_DOLPHIN_INTO_POOL;
			PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.56f))
		{
			Reanimation* aSplashReanim = mApp->AddReanimation(mX - 83, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
			aSplashReanim->OverrideScale(1.2f, 0.8f);
			mApp->AddPvzpParticle(mX - 46, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
			mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			mPosX -= 70.0f;
			mZombiePhase = ZombiePhase::PHASE_DOLPHIN_RIDING;
			mInPool = true;
			mZombieAttackRect = Rect(-29, 0, 70, 115);
			PlayZombieReanim("anim_ride", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
	{
		if (mX <= 10)
		{
			mAltitude = -40.0f;
			mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
			mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING;

			PoolSplash(false);
			PlayZombieReanim("anim_walkdolphin", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
			PickRandomSpeed();
			return;
		}

		if (mHasHead && !IsTanglekelpTarget())
		{
			Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_VAULT);
			if (aPlant)
			{
				mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_BEFORE_JUMPING);
				mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);

				// MY MOD: difficulty 3 jumps 2 tiles, but a Tall-nut holds it to 1
				mTargetCol = ModDifficulty(mApp) == 3 && aPlant->mSeedType != SeedType::SEED_TALLNUT ? 1 : 0;
				mVelX = 0.5f;
				mZombiePhase = ZombiePhase::PHASE_DOLPHIN_IN_JUMP;
				mPhaseCounter = DOLPHIN_JUMP_TIME;
				PlayZombieReanim("anim_dolphinjump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 10.0f);
			}
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		mAltitude = PvzpAnimateCurveFloat(DOLPHIN_JUMP_TIME, 0, mPhaseCounter, 0.0f, 10.0f, PvzpCurves::CURVE_LINEAR);

		bool aJumpEnds = false;
		// MY MOD: nothing blocks the jump any more. mTargetCol 1 means a 2 tile jump.
		if (mTargetCol == 1 && mPhaseCounter > 0)
			mPosX -= 80.0f / DOLPHIN_JUMP_TIME;

		if (aBodyReanim->ShouldTriggerTimedEvent(0.3f))
		{
		}
		else if (aBodyReanim->ShouldTriggerTimedEvent(0.49f))
		{
			Reanimation* aSplashReanim = mApp->AddReanimation(mX - 63, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
			aSplashReanim->OverrideScale(1.2f, 0.8f);
			mApp->AddPvzpParticle(mX - 26, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
			mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
			mVelX = 0.0f;
		}
		else if (aBodyReanim->mLoopCount > 0)
		{
			aJumpEnds = true;
			mPosX -= 94.0f;
			if (mTargetCol == 1)
				mPosX -= 80.0f * std::max(mPhaseCounter, 0) / DOLPHIN_JUMP_TIME; // the rest of the long jump
			mAltitude = 0.0f;
		}

		if (aJumpEnds)
		{
			mZombieAttackRect = Rect(30, 0, 30, 115);
			mZombieRect = Rect(20, 0, 42, 115);
			mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL;
			StartWalkAnim(0);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
	{
		if ((mX <= 10 && !aBackwards) || (mX > 680 && aBackwards))
		{
			mAltitude = -40.0f;
			mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
			mZombiePhase = ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN;

			PoolSplash(false);
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
			PickRandomSpeed();
		}
	}
}

void Zombie::UpdateZombieSnorkel()
{
	bool aBackwards = IsWalkingBackwards();
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING && !aBackwards)
	{
		if (mX > 700 && mX <= 720)
		{
			mVelX = 0.2f;
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_INTO_POOL;
			PlayZombieReanim("anim_jumpinpool", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		mAltitude = PvzpAnimateCurveFloat(0, 1000, aBodyReanim->mAnimTime * 1000, 0.0f, 10.0f, PvzpCurves::CURVE_LINEAR);

		if (aBodyReanim->ShouldTriggerTimedEvent(0.83f))
		{
			Reanimation* aSplashReanim = mApp->AddReanimation(mX - 47, mY + 73, mRenderOrder + 1, ReanimationType::REANIM_SPLASH);
			aSplashReanim->OverrideScale(1.2f, 0.8f);
			mApp->AddPvzpParticle(mX - 10, mY + 115, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);
			mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_ENTERING_WATER);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
			mInPool = true;
			PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 12.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
	{
		if (!mHasHead)
		{
			TakeDamage(1800, 9U);
		}
		else if (mX <= 25 && !aBackwards)
		{
			mAltitude = -90.0f;
			mPosX -= 15.0f;
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
			mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;

			PoolSplash(false);
			StartWalkAnim(0);
		}
		else if (mX > 640 && aBackwards)
		{
			mAltitude = -90.0f;
			mPosX += 15.0f;
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING;
			mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;

			PoolSplash(false);
			StartWalkAnim(0);
		}
		else if (mIsEating)
		{
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_UP_TO_EAT;
			PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (!mIsEating)
		{
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
			PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
		}
		else if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL;
			PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_EATING_IN_POOL)
	{
		if (!mIsEating)
		{
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT;
			PlayZombieReanim("anim_uptoeat", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, -24.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL;
			PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP_FULL_LAST_FRAME, 0, 0.0f);
			PickRandomSpeed();
		}
	}
}

void Zombie::UpdateZombieJackInTheBox()
{
	if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING)
	{
		if (mPhaseCounter <= 0 && mHasHead)
		{
			mPhaseCounter = 110;
			mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING;

			StopZombieSound();
			mApp->PlaySample(SOUND_BOING);
			PlayZombieReanim("anim_pop", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 28.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING)
	{
		if (mPhaseCounter == 80)
		{
			mApp->PlayFoley(FoleyType::FOLEY_JACK_SURPRISE);
		}

		if (mPhaseCounter <= 0)
		{
			mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);

			int aPosX = mX + mWidth / 2;
			int aPosY = mY + mHeight / 2;
			mModImmune = true; // he may live through his own blast
			if (mMindControlled)
			{
				mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JACK_IN_THE_BOX_ZOMBIE_RADIUS, 1, true, 127);
			}
			else
			{
				mBoard->KillAllZombiesInRadius(mRow, aPosX, aPosY, JACK_IN_THE_BOX_ZOMBIE_RADIUS, 1, true, 255);
				mBoard->KillAllPlantsInRadius(aPosX, aPosY, JACK_IN_THE_BOX_PLANT_RADIUS);
			}

			mApp->AddPvzpParticle(aPosX, aPosY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_JACKEXPLODE);
			mBoard->ShakeBoard(4, -6);
			mModImmune = false;
			if (ModDifficulty(mApp) >= 2 && !mApp->IsScaryPotterLevel()) // MY MOD
				ModJackSurvives();
			else
				DieNoLoot();

			if (mApp->IsScaryPotterLevel())
			{
				mBoard->mChallenge->ScaryPotterJackExplode(aPosX, aPosY);
			}
		}
	}
}

// MY MOD: the box, its handle and the clown (his arms and body tracks stay)
void Zombie::ModShowJackBox(bool theShow)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	for (int i = 0; i < aBodyReanim->mDefinition->mTracks.count; i++)
	{
		std::string aName = aBodyReanim->mDefinition->mTracks.tracks[i].mName;
		for (char& aChar : aName)
			aChar = static_cast<char>(std::tolower(static_cast<unsigned char>(aChar)));
		if (aName.starts_with("zombie_jackbox_"))
			aName = aName.substr(15);
		if (aName.find("box") != std::string::npos || aName.find("handle") != std::string::npos || aName.find("clown") != std::string::npos)
			aBodyReanim->mTrackInstances[i].mRenderGroup = theShow ? RENDER_GROUP_NORMAL : RENDER_GROUP_HIDDEN;
	}
}

// From difficulty 2 he survives going off. On 3 he gets his box back for one more go.
void Zombie::ModJackSurvives()
{
	mIsEating = false;
	if (ModDifficulty(mApp) >= 3 && mTargetCol != 1) // mTargetCol 1: second box already handed out
	{
		mTargetCol = 1;
		mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
		ModShowJackBox(true);
		StartWalkAnim(20);
		mPhaseCounter = static_cast<int>((225 + Rand(200)) / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
		StartZombieSound();
	}
	else
	{
		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
		mPhaseCounter = 0;
		ModShowJackBox(false);
		StartWalkAnim(20);
	}
}

void Zombie::UpdateZombieGargantuar()
{
	if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.64f))
		{
#ifdef PVZP_DO_FIX_BUGS
			if (mMindControlled)  // hypnotized gargantuars smash zombies
			{
				Zombie* aZombie = FindZombieTarget();
				if (aZombie)
				{
					int aDamage = mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR ? 1000 : 500;
					aZombie->TakeDamage(aDamage, 0U);
				}
			}
			else
#endif
			{
				Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
				if (aPlant)
				{
					if (aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
					{
						TakeDamage(20, 32U);
						aPlant->SpikeRockTakeDamage();
						if (aPlant->mPlantHealth <= 0)
						{
							SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
						}
					}
					else
					{
						SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, ZombieAttackType::ATTACKTYPE_CHEW);
					}

					// MY MOD: difficulty 2 and up leaves a crater where something was crushed
					if (ModDifficulty(mApp) >= 2 && aPlant->mSeedType != SeedType::SEED_SPIKEROCK &&
						mBoard->mPlantRow[aPlant->mRow] != PlantRowType::PLANTROW_POOL && !mBoard->GetCraterAt(aPlant->mPlantCol, aPlant->mRow))
					{
						mBoard->AddACrater(aPlant->mPlantCol, aPlant->mRow)->mGridItemCounter = 18000;
					}
				}

				if (mApp->IsScaryPotterLevel())
				{
					int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
					GridItem* aScaryPot = mBoard->GetScaryPotAt(aGridX, mRow);
					if (aScaryPot)
					{
						mBoard->mChallenge->ScaryPotterOpenPot(aScaryPot);
					}
				}

				if (mApp->IsIZombieLevel())
				{
					GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
					if (aBrain)
					{
						mBoard->mChallenge->IZombieSquishBrain(aBrain);
					}
				}
			}

			mApp->PlayFoley(FoleyType::FOLEY_THUMP);
			mBoard->ShakeBoard(0, 3);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
			StartWalkAnim(20);
		}

		return;
	}

	float aThrowingDistance = mPosX - 360.0f;
	if (mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.74f))
		{
			mHasObject = false;
			ReanimShowPrefix("Zombie_imp", RENDER_GROUP_HIDDEN);
			ReanimShowTrack("Zombie_gargantuar_whiterope", RENDER_GROUP_HIDDEN);
			mApp->PlayFoley(FoleyType::FOLEY_SWING);

			Zombie* aZombieImp = mBoard->AddZombie(mZombieType == ZombieType::ZOMBIE_TALLNUT_GARGANTUAR ?
				ZombieType::ZOMBIE_WALLNUT_HEAD : ZombieType::ZOMBIE_IMP, mFromWave);
			if (aZombieImp == nullptr)
				return;

			float aMinThrowDistance = 40.0f;
			if (mBoard->StageHasRoof())
			{
				aThrowingDistance -= 180.0f;
				aMinThrowDistance = -140.0f;
			}
			if (aThrowingDistance < aMinThrowDistance)
			{
				aThrowingDistance = aMinThrowDistance;
			}
			else if (aThrowingDistance > 140.0f)
			{
				aThrowingDistance -= RandRangeFloat(0.0f, 100.0f);
			}

			aZombieImp->mPosX = mPosX - 133.0f;
			aZombieImp->mPosY = GetPosYBasedOnRow(mRow);
			aZombieImp->SetRow(mRow);
			aZombieImp->mVariant = false;
			aZombieImp->mAltitude = 88.0f;
			aZombieImp->mRenderOrder = mRenderOrder + 1;
			aZombieImp->mZombiePhase = ZombiePhase::PHASE_IMP_GETTING_THROWN;
#ifdef PVZP_DO_FIX_BUGS
			aZombieImp->mScaleZombie = mScaleZombie;
			aZombieImp->mBodyHealth *= mScaleZombie * mScaleZombie;
			aZombieImp->mBodyMaxHealth *= mScaleZombie * mScaleZombie;

			if (mMindControlled)
			{
				aZombieImp->mPosX = mPosX + mWidth;
				aZombieImp->StartMindControlled();
				aZombieImp->mVelX = -3.0f;
			}
			else
			{
				aZombieImp->mVelX = 3.0f;
			}
#else
			aZombieImp->mVelX = 3.0f;
#endif
			aZombieImp->mChilledCounter = mChilledCounter;
			aZombieImp->mVelZ = 0.5f * (aThrowingDistance / aZombieImp->mVelX) * THOWN_ZOMBIE_GRAVITY;
			if (aZombieImp->mZombieType == ZombieType::ZOMBIE_IMP)
				aZombieImp->PlayZombieReanim("anim_thrown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 18.0f);
			aZombieImp->UpdateReanim();
			mApp->PlayFoley(FoleyType::FOLEY_IMP);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
			StartWalkAnim(20);
		}

		return;
	}

	if (IsImmobilizied() || !mHasHead)
		return;

	if (mHasObject && mBodyHealth < mBodyMaxHealth / 2 && aThrowingDistance > 40.0f)
	{
		mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_THROWING;
		PlayZombieReanim("anim_throw", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
		return;
	}

#ifdef PVZP_DO_FIX_BUGS
	bool doSmash = false;
	if (mMindControlled)
	{
		doSmash = FindZombieTarget() != nullptr;
	}
	else if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW))
	{
		doSmash = true;
	}
	else if (mApp->IsScaryPotterLevel())
	{
		int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
		if (mBoard->GetScaryPotAt(aGridX, mRow))
		{
			doSmash = true;
		}
	}
	else if (mApp->IsIZombieLevel())
	{
		if (mBoard->mChallenge->IZombieGetBrainTarget(this))
		{
			doSmash = true;
		}
	}
#else
	bool doSmash = false;
	if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW))
	{
		doSmash = true;
	}
	else if (mApp->IsScaryPotterLevel())
	{
		int aGridX = mBoard->PixelToGridX(mPosX, mPosY);
		if (mBoard->GetScaryPotAt(aGridX, mRow))
		{
			doSmash = true;
		}
	}
	else if (mApp->IsIZombieLevel())
	{
		if (mBoard->mChallenge->IZombieGetBrainTarget(this))
		{
			doSmash = true;
		}
	}
#endif

	if (doSmash)
	{
		mZombiePhase = ZombiePhase::PHASE_GARGANTUAR_SMASHING;
		mApp->PlayFoley(FoleyType::FOLEY_LOW_GROAN);
		PlayZombieReanim("anim_smash", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, mZombieType == ZombieType::ZOMBIE_TALLNUT_GARGANTUAR ? 16.0f : 32.0f); // MY MOD: 2x as fast
	}
}

void Zombie::UpdateZombieImp()
{
	if (mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN)
	{
		mVelZ -= THOWN_ZOMBIE_GRAVITY;
		mAltitude += mVelZ;
		mPosX -= mVelX;

		float aDiffY = GetPosYBasedOnRow(mRow) - mPosY;
		mPosY += aDiffY;
		mAltitude += aDiffY;
		if (mAltitude <= 0.0f)
		{
			mAltitude = 0.0f;
			mZombiePhase = ZombiePhase::PHASE_IMP_LANDING;
			// MY MOD: hurts what it lands on (25 on difficulty 1, 50 above)
			Plant* aLandedOn = mMindControlled ? nullptr : FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
			if (aLandedOn)
			{
				aLandedOn->mPlantHealth -= ModDifficulty(mApp) == 1 ? 25 : 50;
				aLandedOn->mEatenFlashCountdown = 25;
				if (aLandedOn->mPlantHealth <= 0)
					aLandedOn->Die();
			}
			if (mZombieType == ZombieType::ZOMBIE_IMP)
				PlayZombieReanim("anim_land", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);
			else // a thrown Wall-nut zombie just gets up and walks
			{
				mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
				StartWalkAnim(0);
			}
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_IMP_LANDING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
			StartWalkAnim(0);
		}
	}
}

// MY MOD: a Peashooter or Gatling Pea head on the flag zombie (his flag already uses mSpecialHeadReanimID)
void Zombie::ModAddFlagHead(bool theGatling)
{
	Zombie::PreloadZombieResources(theGatling ? ZombieType::ZOMBIE_GATLING_HEAD : ZombieType::ZOMBIE_PEA_HEAD);
	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
	aTrackInstance->mImageOverride = IMAGE_BLANK;
	Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, theGatling ? ReanimationType::REANIM_GATLINGPEA : ReanimationType::REANIM_PEASHOOTER);
	aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
	AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
	aBodyReanim->mFrameBasePose = 0;
	PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 65.0f, -5.0f, 0.2f, -1.0f, 1.0f);
	mPhaseCounter = 150;
}

// The plant head that does the shooting, or nullptr if there isn't one
Reanimation* Zombie::ModShooterHead()
{
	if (mZombieType != ZombieType::ZOMBIE_FLAG)
		return mApp->ReanimationTryToGet(mSpecialHeadReanimID);

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("anim_head1"))
		return nullptr;
	return FindReanimAttachment(aBodyReanim->GetTrackInstanceByName("anim_head1")->mAttachmentID);
}

// MY MOD: the track that gear and plant heads hang from, which isn't named the same everywhere
const char* Zombie::ModHeadTrack()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return nullptr;

	for (const char* aName : { "anim_head1", "anim_head", "anim_head2" })
	{
		if (aBodyReanim->TrackExists(aName))
			return aName;
	}
	return nullptr;
}

void Zombie::ModAddSnowPeaHead()
{
	const char* aTrack = ModHeadTrack();
	if (aTrack == nullptr)
		return;

	Zombie::PreloadZombieResources(ZombieType::ZOMBIE_SNOWPEA_HEAD);
	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName(aTrack);
	aTrackInstance->mImageOverride = IMAGE_BLANK;
	Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_SNOWPEA);
	aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
	mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
	AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
	aBodyReanim->mFrameBasePose = 0;
	PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 58.0f, 3.0f, 0.2f, -1.0f, 1.0f); // sits lower on the bobsledder
	mPhaseCounter = 150;
}

// Difficulty gear for a new bobsled team. mTargetCol marks the team, mTargetRow 2 the front rider.
void Zombie::ModBuffBobsled()
{
	int aTeam = static_cast<int>(mBoard->ZombieGetID(this));
	mTargetCol = aTeam;
	mTargetRow = 2;
	for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
	{
		Zombie* aFollower = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
		if (aFollower == nullptr)
			continue;

		aFollower->mTargetCol = aTeam;
		if (i == 0 && ModDifficulty(mApp) >= 2)
			aFollower->ModAddSnowPeaHead();
	}
}

Zombie* Zombie::ModFindBackup(Zombie* theLeader, int theSlot)
{
	ZombieID aLeaderId = mBoard->ZombieGetID(theLeader);
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (!aZombie->mDead && aZombie->mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER &&
			aZombie->mRelatedZombieID == aLeaderId && aZombie->mTargetRow == theSlot)
			return aZombie;
	}
	return nullptr;
}

// Gimmicks that happen when a zombie is gone for good
void Zombie::ModOnRemoved()
{
	if (mDead || mModNoRevive || !IsOnBoard() || mBoard->HasLevelAwardDropped() || mFromWave == Zombie::ZOMBIE_WAVE_WINNER ||
		mMindControlled || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
		return;

	int aDifficulty = ModDifficulty(mApp);
	// a Balloon zombie leaves a gravestone as far right in his lane as possible
	if (mZombieType == ZombieType::ZOMBIE_BALLOON && aDifficulty >= 3 && !mBoard->StageHasRoof())
	{
		if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
		{
			// no graves on water: a Newspaper zombie walks into a random ground lane instead
			std::vector<int> aRows;
			for (int i = 0; i < MAX_GRID_SIZE_Y; i++)
			{
				if (mBoard->mPlantRow[i] == PlantRowType::PLANTROW_NORMAL)
					aRows.push_back(i);
			}
			if (!aRows.empty())
				mBoard->AddZombieInRow(ZombieType::ZOMBIE_NEWSPAPER, aRows[Rand(static_cast<int>(aRows.size()))], mFromWave);
		}
		else
		{
			// the rightmost tile with no grave and no plant, or failing that no grave
			int aCol = -1;
			for (int x = MAX_GRID_SIZE_X - 1; x >= 0 && aCol < 0; x--)
			{
				if (mBoard->CanAddGraveStoneAt(x, mRow) && !mBoard->GetTopPlantAt(x, mRow, PlantPriority::TOPPLANT_ANY))
					aCol = x;
			}
			for (int x = MAX_GRID_SIZE_X - 1; x >= 0 && aCol < 0; x--)
			{
				if (mBoard->CanAddGraveStoneAt(x, mRow))
					aCol = x;
			}
			if (aCol >= 0)
			{
				mBoard->mEnableGraveStones = true;
				mBoard->AddAGraveStone(aCol, mRow);
				for (Plant* aPlant : mBoard->mPlants)
				{
					if (!aPlant->mDead && aPlant->mPlantCol == aCol && aPlant->mRow == mRow)
						aPlant->Die();
				}
				mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
			}
		}
	}
	if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER && mTargetCol != 777) // 777: already revived once
	{
		int aChance = aDifficulty == 1 ? 10 : aDifficulty == 2 ? 20 : 100;
		if (Rand(100) >= aChance)
			return;

		Zombie* aRiser = mBoard->AddZombieInRow(ZombieType::ZOMBIE_BACKUP_DANCER, mRow, mFromWave);
		if (aRiser == nullptr)
			return;

		aRiser->mPosX = mPosX;
		aRiser->mX = static_cast<int>(mPosX);
		aRiser->mAltitude = ZOMBIE_BACKUP_DANCER_RISE_HEIGHT;
		aRiser->mZombiePhase = ZombiePhase::PHASE_DANCER_RISING;
		aRiser->mPhaseCounter = 150;
		aRiser->mRelatedZombieID = mRelatedZombieID;
		aRiser->mTargetRow = mTargetRow;
		aRiser->mTargetCol = 777;
		aRiser->SetAnimRate(0.0f);
		mApp->AddPvzpParticle(aRiser->mX + 60, aRiser->mY + 110, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0), ParticleEffect::PARTICLE_DANCER_RISE);
		mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
	}
	else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		// a Jalapeno melts the trail before it kills, leaving only 20 on the timer
		if (aDifficulty >= 2 && mBoard->mIceTimer[mRow] > 20)
			mBoard->AddZombieInRow(ZombieType::ZOMBIE_BOBSLED, mRow, mFromWave);
		if (aDifficulty == 3)
			mBoard->AddZombieInRow(ZombieType::ZOMBIE_ICESHROOM_HEAD, mRow, mFromWave);
	}
	else if (mZombieType == ZombieType::ZOMBIE_BOBSLED && aDifficulty == 3 && mTargetRow != 1 && mTargetCol != -1)
	{
		// only the last one of a team rolls for a replacement
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (aZombie != this && !aZombie->mDead && aZombie->mZombieType == ZombieType::ZOMBIE_BOBSLED && aZombie->mTargetCol == mTargetCol)
				return;
		}
		if (mBoard->mIceTimer[mRow] <= 20 || Rand(5))
			return;

		// built here rather than with AddZombieInRow, so that it gets no difficulty gear
		Zombie* aLeader = mBoard->mZombies.DataArrayAlloc();
		aLeader->ZombieInitialize(mRow, ZombieType::ZOMBIE_BOBSLED, false, nullptr, mFromWave);
		aLeader->mTargetRow = 1;
		for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
		{
			Zombie* aFollower = mBoard->mZombies.DataArrayAlloc();
			aFollower->ZombieInitialize(mRow, ZombieType::ZOMBIE_BOBSLED, false, aLeader, mFromWave);
			aFollower->mTargetRow = 1;
		}
	}
}

void Zombie::ModInitNewHead()
{
	int aDifficulty = ModDifficulty(mApp);
	bool aLadder = mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD;
	ReanimationType aHeadType = mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD ? ReanimationType::REANIM_THREEPEATER :
		mZombieType == ZombieType::ZOMBIE_FUMESHROOM_HEAD ? ReanimationType::REANIM_FUMESHROOM : ReanimationType::REANIM_UMBRELLALEAF;
	Zombie::PreloadZombieResources(mZombieType);

	if (aLadder)
	{
		// the Ladder zombie's body, with its ladder
		mApp->RemoveReanimation(mBodyReanimID);
		LoadReanim(ReanimationType::REANIM_LADDER);
		mShieldType = ShieldType::SHIELDTYPE_LADDER;
		mShieldHealth = 500;
		mBodyHealth = 500;
		mZombieAttackRect = Rect(10, 0, 50, 115);
		if (IsOnBoard())
		{
			mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
			StartWalkAnim(0);
		}
		AttachShield();
	}
	else
	{
		LoadPlainZombieReanim();
	}

	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);
	const char* aTrack = ModHeadTrack();
	if (aTrack)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName(aTrack);
		aTrackInstance->mImageOverride = IMAGE_BLANK;
		bool aThree = mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD;
		if (aThree)
		{
			Reanimation* aStalk = mApp->AddReanimation(0.0f, 0.0f, 0, aHeadType);
			aStalk->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
			for (int i = 0; i < 3; i++)
			{
				const char* aAnim = i == 0 ? "anim_head_idle1" : i == 1 ? "anim_head_idle2" : "anim_head_idle3";
				const char* aNeck = i == 0 ? "anim_head1" : i == 1 ? "anim_head2" : "anim_head3";
				Reanimation* aHead = mApp->AddReanimation(0.0f, 0.0f, 0, aHeadType);
				aHead->PlayReanim(aAnim, ReanimLoopType::REANIM_LOOP, 0, 15.0f);
				aHead->AttachToAnotherReanimation(aStalk, aNeck);
			}
			AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aStalk, 0.0f, 0.0f);
			PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -6.0f, 0.2f, -0.75f, 0.75f);
			mSpecialHeadReanimID = mApp->ReanimationGetID(aStalk);
		}
		else
		{
			Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, aHeadType);
			aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
			AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
			PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 55.0f, -10.0f, 0.2f, -0.75f, 0.75f);
			mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		}
		aBodyReanim->mFrameBasePose = 0;
	}

	if (mZombieType == ZombieType::ZOMBIE_FUMESHROOM_HEAD)
	{
		mBodyHealth = 720;
		if (aDifficulty >= 2)
		{
			mShieldType = ShieldType::SHIELDTYPE_DOOR;
			mShieldHealth = aDifficulty == 3 ? 6600 : 1100;
			mPosX += 60.0f;
			AttachShield();
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && aDifficulty == 3)
	{
		// the ladder is swapped for a Torchwood, held the same way
		mTargetCol = 333;
		mShieldHealth = 1100;
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aHands = aBodyReanim->GetTrackInstanceByName("Zombie_ladder_1");
		aHands->mImageOverride = IMAGE_BLANK;
		if (aBodyReanim->TrackExists("Zombie_ladder_5"))
			aBodyReanim->GetTrackInstanceByName("Zombie_ladder_5")->mImageOverride = IMAGE_BLANK;
		Reanimation* aTorch = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TORCHWOOD);
		aTorch->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		AttachEffect* aAttachEffect = AttachReanim(aHands->mAttachmentID, aTorch, 0.0f, 0.0f);
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, -30.0f, -25.0f, 0.0f, 0.9f, 0.9f);
	}
	mShieldMaxHealth = mShieldHealth;
	mPhaseCounter = 150;
	mVariant = false;
}

// A Threepeater carrying a ladder is built on the Ladder zombie's body
ZombieType Zombie::ModBodyType()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && aBodyReanim && aBodyReanim->mReanimationType == ReanimationType::REANIM_LADDER)
		return ZombieType::ZOMBIE_LADDER;
	if (mZombieType == ZombieType::ZOMBIE_FORAYER)
		return ZombieType::ZOMBIE_LADDER;
	if (mZombieType == ZombieType::ZOMBIE_DANCING_MJ)
		return ZombieType::ZOMBIE_DANCER;
	return mZombieType;
}

bool Zombie::ModHasTorch() const
{
	return mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && mTargetCol == 333 && mShieldType == ShieldType::SHIELDTYPE_LADDER;
}

// Shooting and other actions for the three newer plant heads
void Zombie::UpdateModHead()
{
	// zombie peas are changed as they pass through the Torchwood
	if (ModHasTorch())
	{
		float aTorchX = mPosX + 35.0f;
		int aMark = 100 + static_cast<int>(mBoard->ZombieGetID(this) & 0xFFFF); // so a thawed pea isn't lit again
		for (Projectile* aProjectile : mBoard->mProjectiles)
		{
			if (!aProjectile->mDead && aProjectile->mRow == mRow && (aProjectile->mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_PEA ||
				aProjectile->mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA) &&
				aProjectile->mHitTorchwoodGridX != aMark && aProjectile->mPosX <= aTorchX && aProjectile->mPosX > aTorchX - 3.4f)
			{
				aProjectile->mHitTorchwoodGridX = aMark;
				if (aProjectile->mProjectileType == ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA)
					aProjectile->ModThawZombiePea();
				else
					aProjectile->ModIgniteZombiePea();
			}
		}
	}

	Reanimation* aHead = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
	if (!mHasHead || aHead == nullptr)
		return;

	if (mZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD)
	{
		if (aHead->IsAnimPlaying("anim_block") && aHead->mLoopCount > 0)
			aHead->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 10, 15.0f);
		return;
	}

	bool aRelease = mZombieType == ZombieType::ZOMBIE_FUMESHROOM_HEAD && mPhaseCounter == 115 && aHead->IsAnimPlaying("anim_shooting");
	// the Threepeater's heads wind up just before firing
	bool aWindUp = mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && mPhaseCounter == 35;
	if (mMindControlled || mX > 800 || IsImmobilizied() || (mPhaseCounter > 0 && !aRelease && !aWindUp))
		return;
	if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD)
	{
		static const char* aNecks[3] = { "anim_head1", "anim_head2", "anim_head3" };
		static const char* aIdle[3] = { "anim_head_idle1", "anim_head_idle2", "anim_head_idle3" };
		static const char* aShoot[3] = { "anim_shooting1", "anim_shooting2", "anim_shooting3" };
		for (int i = 0; i < 3; i++)
		{
			Reanimation* aThreeHead = FindReanimAttachment(aHead->GetTrackInstanceByName(aNecks[i])->mAttachmentID);
			if (aThreeHead == nullptr)
				continue;
			if (aWindUp)
				aThreeHead->PlayReanim(aShoot[i], ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
			else
				aThreeHead->PlayReanim(aIdle[i], ReanimLoopType::REANIM_LOOP, 20, 15.0f);
		}
		if (aWindUp)
			return;
	}
	if (!aRelease)
		mPhaseCounter = 150;

	if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD)
	{
		mApp->PlayFoley(FoleyType::FOLEY_THROW);
		for (int aRow = mRow - 1; aRow <= mRow + 1; aRow++)
		{
			if (aRow < 0 || aRow >= MAX_GRID_SIZE_Y || mBoard->mPlantRow[aRow] == PlantRowType::PLANTROW_DIRT)
				continue;

			float aX = mPosX + (ModHasTorch() ? 40.0f : 10.0f); // just behind the Torchwood, if any
			float aY = mBoard->GetPosYBasedOnRow(aX + 40.0f, aRow) + 25.0f - mAltitude;
			Projectile* aProjectile = mBoard->AddProjectile(static_cast<int>(aX), static_cast<int>(aY),
				Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, aRow, 0), aRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
			aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
		}
		return;
	}

	// Fume-shroom: hurts every plant up to 4 tiles ahead
	bool aSprayed = false;
	for (int aCol = 0; aCol < MAX_GRID_SIZE_X; aCol++)
	{
		int aDistance = mX + 40 - mBoard->GridToPixelX(aCol, mRow);
		if (aDistance < 0 || aDistance > 360)
			continue;

		Plant* aPlant = mBoard->GetTopPlantAt(aCol, mRow, PlantPriority::TOPPLANT_EATING_ORDER);
		if (aPlant == nullptr)
			continue;

		aSprayed = true;
		if (!aRelease)
			continue;
		aPlant->mPlantHealth -= 20;
		aPlant->mEatenFlashCountdown = 25;
		if (aPlant->mPlantHealth <= 0)
			aPlant->Die();
	}
	if (aRelease)
	{
		mApp->PlayFoley(FoleyType::FOLEY_FUME);
		PvzpParticleSystem* aCloud = mApp->AddPvzpParticle(mX + 25, mY + 30,
			Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mRow, 0), ParticleEffect::PARTICLE_FUMECLOUD);
		if (aCloud)
			aCloud->mModMirrorX = mX + 25.0f;
	}
	else if (aSprayed)
	{
		aHead->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
	}
	else if (aHead->IsAnimPlaying("anim_shooting"))
	{
		aHead->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 10, 15.0f);
	}
}

void Zombie::ModPlaceExtraLadders(int theCol)
{
	for (int aRow = mRow - 1; aRow <= mRow + 1; aRow += 2)
	{
		if (aRow < 0 || aRow >= MAX_GRID_SIZE_Y || mBoard->GetLadderAt(theCol, aRow))
			continue;

		for (Plant* aPlant : mBoard->mPlants)
		{
			if (!aPlant->mDead && aPlant->mPlantCol == theCol && aPlant->mRow == aRow && (aPlant->mSeedType == SeedType::SEED_WALLNUT ||
				aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL))
			{
				mBoard->AddALadder(theCol, aRow);
				break;
			}
		}
	}
}

void Zombie::ModUmbrellaBlock()
{
	Reanimation* aHead = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
	if (aHead && !aHead->IsAnimPlaying("anim_block"))
		aHead->PlayReanim("anim_block", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 5, 22.0f);
}

// Lobbed shots do half damage to an Umbrella zombie, and on difficulty 3 to everyone around one
int Zombie::ModLobbedDamage(int theDamage)
{
	int aReach = ModDifficulty(mApp) == 3 ? 1 : 0;
	for (Zombie* aUmbrella : mBoard->mZombies)
	{
		if (aUmbrella->mDead || aUmbrella->mZombieType != ZombieType::ZOMBIE_UMBRELLA_HEAD || !aUmbrella->mHasHead ||
			aUmbrella->IsDeadOrDying() || aUmbrella->mMindControlled != mMindControlled)
			continue;

		if (aUmbrella == this || (aReach && std::abs(aUmbrella->mRow - mRow) <= 1 && std::abs(aUmbrella->mPosX - mPosX) <= 120.0f))
		{
			aUmbrella->ModUmbrellaBlock();
			return theDamage / 2;
		}
	}
	return theDamage;
}

bool Zombie::ModUmbrellaPresent()
{
	if (!IsOnBoard() || mMindControlled || ModDifficulty(mApp) < 2)
		return false;

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (!aZombie->mDead && aZombie->mZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD && aZombie->mHasHead &&
			!aZombie->IsDeadOrDying() && !aZombie->mMindControlled)
			return true;
	}
	return false;
}

// Hides the body's own head so that another one can be put there
void Zombie::ModHideHead()
{
	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_head2", RENDER_GROUP_HIDDEN);
	if (const char* aTrack = ModHeadTrack())
		mApp->ReanimationGet(mBodyReanimID)->GetTrackInstanceByName(aTrack)->mImageOverride = IMAGE_BLANK;
}

void Zombie::ModInitSpecial()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (mZombieType == ZombieType::ZOMBIE_FORAYER)
	{
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_GARGANTUAR);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_NEWSPAPER);
		mBodyHealth = 2400;
		mShieldType = ShieldType::SHIELDTYPE_LADDER;
		mShieldHealth = mShieldMaxHealth = 300; // twice a newspaper
		mZombieAttackRect = Rect(10, 0, 50, 115);
		if (IsOnBoard())
		{
			mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
			StartWalkAnim(0);
		}
		AttachShield();
		aBodyReanim->GetTrackInstanceByName("Zombie_ladder_1")->mImageOverride = IMAGE_BLANK;
		if (aBodyReanim->TrackExists("Zombie_ladder_5"))
			aBodyReanim->GetTrackInstanceByName("Zombie_ladder_5")->mImageOverride = IMAGE_BLANK;
		ModHideHead();
	}
	else if (mZombieType == ZombieType::ZOMBIE_TALLNUT_GARGANTUAR)
	{
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_TALLNUT_HEAD);
		mBodyHealth = 12000;
		ModHideHead();
		if (const char* aTrack = ModHeadTrack())
		{
			Reanimation* aNut = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TALLNUT);
			aNut->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
			AttachEffect* aAttachEffect = AttachReanim(aBodyReanim->GetTrackInstanceByName(aTrack)->mAttachmentID, aNut, 0.0f, 0.0f);
			aBodyReanim->mFrameBasePose = 0;
			PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, -25.0f, -50.0f, 0.0f, 1.1f, 1.1f);
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_GIGA_FOOTBALL)
	{
		mHelmHealth = mHelmMaxHealth = 4200; // three times a Football helmet
		if (aBodyReanim->TrackExists("zombie_football_helmet"))
			aBodyReanim->GetTrackInstanceByName("zombie_football_helmet")->mTrackColor = Color(110, 60, 140);
	}
	else if (mZombieType == ZombieType::ZOMBIE_SNORKEL_BOX)
	{
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_JACK_IN_THE_BOX);
		ModHideHead();
	}
	else if (mZombieType == ZombieType::ZOMBIE_DANCING_MJ)
	{
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_TALLNUT_HEAD);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_DOOR);
		Zombie::PreloadZombieResources(ZombieType::ZOMBIE_FOOTBALL);
		mBodyHealth = 500;
		mHelmType = HelmType::HELMTYPE_FOOTBALL;
		mHelmHealth = mHelmMaxHealth = 1400;
		mShieldType = ShieldType::SHIELDTYPE_DOOR;
		mShieldHealth = mShieldMaxHealth = 1100;
		mVariant = false;
		mPhaseCounter = 200;
		ModHideHead();
		if (const char* aTrack = ModHeadTrack())
		{
			Reanimation* aNut = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_TALLNUT);
			aNut->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
			AttachEffect* aAttachEffect = AttachReanim(aBodyReanim->GetTrackInstanceByName(aTrack)->mAttachmentID, aNut, 0.0f, 0.0f);
			aBodyReanim->mFrameBasePose = 0;
			PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, 0.0f, -20.0f, 0.0f, 0.7f, 0.7f);
		}
		if (IsOnBoard())
			StartWalkAnim(0);
		else
			PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
	}
}

// Dancing MJ keeps four screen door zombies around him
void Zombie::ModUpdateSpecial()
{
	if (mZombieType != ZombieType::ZOMBIE_DANCING_MJ)
		return;

	if (mSummonCounter > 0)
	{
		if (--mSummonCounter == 0)
			StartWalkAnim(20);
		return;
	}
	if (mPhaseCounter > 0 || !mHasHead || mMindControlled || mIsEating || IsImmobilizied() || mX > 700)
		return;

	mPhaseCounter = 400;
	ZombieID aMyId = mBoard->ZombieGetID(this);
	int aCount = 0;
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (!aZombie->mDead && aZombie->mZombieType == ZombieType::ZOMBIE_DOOR && aZombie->mRelatedZombieID == aMyId)
			aCount++;
	}
	if (aCount >= 4)
		return;

	static const int aColOffset[4] = { 0, 0, -1, 1 };
	static const int aRowOffset[4] = { -1, 1, 0, 0 };
	int aMyCol = mBoard->PixelToGridXKeepOnBoard(mX + 40, mY + 60);
	for (int i = 0; i < 4 && aCount < 4; i++)
	{
		int aRow = mRow + aRowOffset[i];
		int aCol = std::clamp(aMyCol + aColOffset[i], 0, MAX_GRID_SIZE_X - 1);
		if (aRow < 0 || aRow >= MAX_GRID_SIZE_Y || mBoard->mPlantRow[aRow] != PlantRowType::PLANTROW_NORMAL)
			continue;

		Zombie* aDoor = mBoard->AddZombieInRow(ZombieType::ZOMBIE_DOOR, aRow, mFromWave);
		if (aDoor == nullptr)
			continue;
		aDoor->RiseFromGrave(aCol, aRow);
		aDoor->mRelatedZombieID = aMyId;
		aCount++;
	}
	mSummonCounter = 150;
	PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
}

// Heads and held items that are plain pictures
void Zombie::ModDrawSpecial(Graphics* g, const Color& theColor)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	auto aDrawAt = [&](Image* theImage, const char* theTrack, float theX, float theY, float theScale)
	{
		if (theImage == nullptr || theTrack == nullptr || !aBodyReanim->TrackExists(theTrack))
			return;
		SexyTransform2D aMatrix;
		aBodyReanim->GetTrackMatrix(aBodyReanim->FindTrackIndex(theTrack), aMatrix);
		int aWidth = static_cast<int>(theImage->mWidth * theScale);
		int aHeight = static_cast<int>(theImage->mHeight * theScale);
		g->SetColorizeImages(true);
		g->SetColor(theColor);
		g->DrawImage(theImage, static_cast<int>(aMatrix.m02 + theX) - aWidth / 2, static_cast<int>(aMatrix.m12 + theY) - aHeight / 2, aWidth, aHeight);
		g->SetColorizeImages(false);
	};

	if (mZombieType == ZombieType::ZOMBIE_FORAYER)
	{
		if (mHasHead)
			aDrawAt(mTargetCol == 1 ? IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD_REDEYE : IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2, ModHeadTrack(), -4.0f, -6.0f, 0.6f);
		if (mShieldType != ShieldType::SHIELDTYPE_NONE)
			aDrawAt(mShieldHealth > 150 ? IMAGE_REANIM_ZOMBIE_PAPER_PAPER2 : IMAGE_REANIM_ZOMBIE_PAPER_PAPER3, "Zombie_ladder_1", 0.0f, 0.0f, 1.0f);
	}
	else if (mZombieType == ZombieType::ZOMBIE_SNORKEL_BOX && mHasHead)
	{
		const char* aTrack = ModHeadTrack() ? ModHeadTrack() : "Zombie_snorkle_head";
		aDrawAt(IMAGE_REANIM_ZOMBIE_JACKBOX_BOX, aTrack, 0.0f, -8.0f, 1.0f);
	}
	else if (mZombieType == ZombieType::ZOMBIE_DANCING_MJ && mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		int aDamage = GetShieldDamageIndex();
		aDrawAt(aDamage == 0 ? IMAGE_REANIM_ZOMBIE_SCREENDOOR1 : aDamage == 1 ? IMAGE_REANIM_ZOMBIE_SCREENDOOR2 : IMAGE_REANIM_ZOMBIE_SCREENDOOR3,
			ModHeadTrack(), -30.0f, 55.0f, 1.0f);
	}
}

// The Jack-in-the-Box blast, for the Snorkel Box zombie
void Zombie::ModBoxExplode()
{
	int aPosX = mX + mWidth / 2;
	int aPosY = mY + mHeight / 2;
	mApp->PlayFoley(FoleyType::FOLEY_JACK_SURPRISE);
	mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
	mBoard->KillAllPlantsInRadius(aPosX, aPosY, JACK_IN_THE_BOX_PLANT_RADIUS);
	mApp->AddPvzpParticle(aPosX, aPosY, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_JACKEXPLODE);
	mBoard->ShakeBoard(4, -6);
	DieNoLoot();
}

void Zombie::UpdateZombiePeaHead()
{
	if (!mHasHead)
		return;

	bool aSnow = mZombieType == ZombieType::ZOMBIE_SNOWPEA_HEAD || mZombieType == ZombieType::ZOMBIE_BOBSLED;
	if (mPhaseCounter == 35)
	{
		Reanimation* aHeadReanim = ModShooterHead();
		aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 35.0f);
	}
	else if (mPhaseCounter == 0)
	{
		Reanimation* aHeadReanim = ModShooterHead();
		aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
		mApp->PlayFoley(FoleyType::FOLEY_THROW);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		int aTrackIndex = aBodyReanim->FindTrackIndex(ModHeadTrack());
		ReanimatorTransform aTransform;
		aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

		float aOriginX = mPosX + aTransform.mTransX - 9.0f;
		float aOriginY = mPosY + aTransform.mTransY + 6.0f - mAltitude;
#ifdef PVZP_DO_FIX_BUGS
		if (mMindControlled)  // hypnotized: fire a friendly pea instead
		{
			aOriginX += 90.0f * mScaleZombie;
			Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, aSnow ? ProjectileType::PROJECTILE_SNOWPEA : ProjectileType::PROJECTILE_PEA);
			aProjectile->mDamageRangeFlags = 1;
		}
		else
		{
			Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, aSnow ? ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA : ProjectileType::PROJECTILE_ZOMBIE_PEA);
			aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
		}
#else
		Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, aSnow ? ProjectileType::PROJECTILE_ZOMBIE_SNOWPEA : ProjectileType::PROJECTILE_ZOMBIE_PEA);
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
#endif

		// the Snow Pea plant fires every 136 to 150 ticks
		mPhaseCounter = aSnow ? 150 - Rand(15) : 150;
	}
}

void Zombie::BurnRow(int theRow)  // only used by the PVZP_DO_FIX_BUGS jalapeno zombie fix
{
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if ((aZombie->mZombieType == ZombieType::ZOMBIE_BOSS || aZombie->mRow == theRow) && aZombie->EffectedByDamage(127))
		{
			aZombie->RemoveColdEffects();
			aZombie->ApplyBurn();
		}
	}

	for (GridItem* aGridItem : mBoard->mGridItems)
	{
		if (aGridItem->mDead)
			continue;
		if (aGridItem->mGridY == theRow && aGridItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
		{
			aGridItem->GridItemDie();
		}
	}

	Zombie* aBossZombie = mBoard->GetBossZombie();
	if (aBossZombie && aBossZombie->mFireballRow == theRow)
	{
		aBossZombie->BossDestroyIceballInRow();
	}
}

void Zombie::UpdateZombieJalapenoHead()
{
	if (!mHasHead)
		return;

	if (mPhaseCounter == 0)
	{
		mApp->PlayFoley(FoleyType::FOLEY_JALAPENO_IGNITE);
		mApp->PlayFoley(FoleyType::FOLEY_JUICY);
		mBoard->DoFwoosh(mRow);
		mBoard->ShakeBoard(3, -4);

#ifdef PVZP_DO_FIX_BUGS
		if (mMindControlled)
		{
			BurnRow(mRow);
		}
		else
		{
			for (Plant* aPlant : mBoard->mPlants)
			{
				if (aPlant->mDead)
					continue;
				//Rect aPlantRect = aPlant->GetPlantRect();
				if (aPlant->mRow == mRow && !aPlant->NotOnGround())
				{
					mBoard->mPlantsEaten++;
					aPlant->Die();
				}
			}
		}
#else
		for (Plant* aPlant : mBoard->mPlants)
		{
			if (aPlant->mDead)
				continue;
			//Rect aPlantRect = aPlant->GetPlantRect();
			if (aPlant->mRow == mRow && !aPlant->NotOnGround())
			{
				mBoard->mPlantsEaten++;
				aPlant->Die();
			}
		}
#endif
		DieNoLoot();
	}
}

// MY MOD: goes off like the Jalapeno zombie, then freezes and chills every plant
void Zombie::UpdateZombieIceShroomHead()
{
	if (!mHasHead || mPhaseCounter != 0)
		return;

	mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
	mApp->AddPvzpParticle(400.0f, 300.0f, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_ICE_TRAP);

	if (mMindControlled) // hypnotized: freeze the zombies instead
	{
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (!aZombie->mDead && aZombie != this)
				aZombie->HitIceTrap();
		}
	}
	else
	{
		for (Plant* aPlant : mBoard->mPlants)
		{
			if (!aPlant->mDead)
				aPlant->ModFreeze(500, 1500); // 5 seconds frozen, then 10 more chilled
		}
	}
	DieNoLoot();
}

void Zombie::UpdateZombieGatlingHead()
{
	if (!mHasHead)
		return;

	if (mPhaseCounter == 100)
	{
		Reanimation* aHeadReanim = ModShooterHead();
		aHeadReanim->PlayReanim("anim_shooting", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 38.0f);
	}
	else if (mPhaseCounter == 18 || mPhaseCounter == 35 || mPhaseCounter == 51 || mPhaseCounter == 68)
	{
		mApp->PlayFoley(FoleyType::FOLEY_THROW);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		int aTrackIndex = aBodyReanim->FindTrackIndex(ModHeadTrack());
		ReanimatorTransform aTransform;
		aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);

		float aOriginX = mPosX + aTransform.mTransX - 9.0f;
		float aOriginY = mPosY + aTransform.mTransY + 6.0f;
#ifdef PVZP_DO_FIX_BUGS
		if (mMindControlled)  // hypnotized: fire a friendly pea instead
		{
			aOriginX += 90.0f * mScaleZombie;
			Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_PEA);
			aProjectile->mDamageRangeFlags = 1;
		}
		else
		{
			Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
			aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
		}
#else
		Projectile* aProjectile = mBoard->AddProjectile(aOriginX, aOriginY, mRenderOrder, mRow, ProjectileType::PROJECTILE_ZOMBIE_PEA);
		aProjectile->mMotionType = ProjectileMotion::MOTION_BACKWARDS;
#endif
	}
	else if (mPhaseCounter == 0)
	{
		Reanimation* aHeadReanim = ModShooterHead();
		aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 15.0f);
		mPhaseCounter = 150;
	}
}

void Zombie::UpdateZombieSquashHead()
{
	if (mHasHead && mIsEating && mZombiePhase == ZombiePhase::PHASE_SQUASH_PRE_LAUNCH)
	{
		StopEating();
		PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 12.0f);
		mHasHead = false;

		Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
		aHeadReanim->PlayReanim("anim_jumpup", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
		aHeadReanim->mRenderOrder = mRenderOrder + 1;
		aHeadReanim->SetPosition(mPosX + 6.0f, mPosY - 21.0f);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
		AttachmentDetach(aTrackInstance->mAttachmentID);
		aHeadReanim->OverrideScale(0.75f, 0.75f);
		aHeadReanim->mOverlayMatrix.m10 = 0.0f;

		mZombiePhase = ZombiePhase::PHASE_SQUASH_RISING;
		mPhaseCounter = 95;
	}

	if (mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING)
	{
		int aDestX = mBoard->GridToPixelX(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow);
#ifdef PVZP_DO_FIX_BUGS
		if (mMindControlled)
		{
			Zombie* aZombie = FindZombieTarget();
			if (aZombie)
			{
				aDestX = aZombie->ZombieTargetLeadX(0.0f);
			}
			else
			{
				aDestX += 90.0f * mScaleZombie;
			}
		}
#endif
		int aPosX = PvzpAnimateCurve(50, 20, mPhaseCounter, 0, aDestX - mPosX, PvzpCurves::CURVE_EASE_IN_OUT);
		int aPosY = PvzpAnimateCurve(50, 20, mPhaseCounter, 0, -20, PvzpCurves::CURVE_EASE_IN_OUT);

		Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
		aHeadReanim->SetPosition(mPosX + aPosX + 6.0f, mPosY + aPosY - 21.0f);

		if (mPhaseCounter == 0)
		{
			aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
			aHeadReanim->PlayReanim("anim_jumpdown", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 60.0f);
			mZombiePhase = ZombiePhase::PHASE_SQUASH_FALLING;
			mPhaseCounter = 10;
		}
	}

	if (mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING)
	{
		int aPosY = PvzpAnimateCurve(10, 0, mPhaseCounter, -20, 74, PvzpCurves::CURVE_LINEAR);
		int aDestX = mBoard->GridToPixelX(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow);
#ifdef PVZP_DO_FIX_BUGS
		if (mMindControlled)
		{
			Zombie* aZombie = FindZombieTarget();
			if (aZombie)
			{
				aDestX = aZombie->ZombieTargetLeadX(0.0f);
			}
			else
			{
				aDestX += 90.0f * mScaleZombie;
			}
		}
#endif

		Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
		aHeadReanim->SetPosition(mPosX + 6.0f + aDestX - mPosX, mPosY - 21.0f + aPosY);

		if (mPhaseCounter == 2)
		{
#ifdef PVZP_DO_FIX_BUGS
			if (mMindControlled)  // hypnotized: squash zombies instead
			{
				Rect aAttackRect(aDestX - 73, mPosY + 4, 65, 90);  // rect values not verified, TBD

				for (Zombie* aZombie : mBoard->mZombies)
				{
					if (aZombie->mDead)
						continue;
					if ((aZombie->mRow == mRow || aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) && aZombie->EffectedByDamage(13U))
					{
						Rect aZombieRect = aZombie->GetZombieRect();
						if (GetRectOverlap(aAttackRect, aZombieRect) > (Zombie::IsFootballType(aZombie->mZombieType) ? -20 : 0))
						{
							aZombie->TakeDamage(1800, 18U);
						}
					}
				}
			}
			else
			{
				SquishAllInSquare(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow, ZombieAttackType::ATTACKTYPE_CHEW);
			}
#else
			SquishAllInSquare(mBoard->PixelToGridXKeepOnBoard(mX, mY), mRow, ZombieAttackType::ATTACKTYPE_CHEW);
#endif
		}

		if (mPhaseCounter == 0)
		{
			mZombiePhase = ZombiePhase::PHASE_SQUASH_DONE_FALLING;
			mPhaseCounter = 100;

			mBoard->ShakeBoard(1, 4);
			mApp->PlayFoley(FoleyType::FOLEY_THUMP);
		}
	}

	if (mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING && mPhaseCounter == 0)
	{
		Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
		aHeadReanim->ReanimationDie();
		mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;

		TakeDamage(1800, 9U);
	}
}

void Zombie::BobsledCrash()
{
	mAltitude = 0.0f;
	mZombieRect = Rect(36, 0, 42, 115);
	mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
	mPhaseCounter = BOBSLED_CRASH_TIME;
	StartWalkAnim(0);

	Reanimation* aLeaderReanim = mApp->ReanimationGet(mBodyReanimID);
	for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
	{
		Zombie* aFollowerZombie = mBoard->ZombieGet(mFollowerZombieID[i]);
		aFollowerZombie->mZombiePhase = ZombiePhase::PHASE_BOBSLED_CRASHING;
		aFollowerZombie->mPhaseCounter = BOBSLED_CRASH_TIME;
		aFollowerZombie->mPosY = GetPosYBasedOnRow(mRow);
		aFollowerZombie->mAltitude = 0.0f;
		aFollowerZombie->StartWalkAnim(0);

		Reanimation* aFollowerReanim = mApp->ReanimationGet(aFollowerZombie->mBodyReanimID);
		if (aFollowerReanim)
		{
			aFollowerZombie->mVelX = mVelX;
			aFollowerReanim->mAnimTime = RandRangeFloat(0.0f, 1.0f);
			aFollowerReanim->mAnimRate = aLeaderReanim->mAnimRate;
		}
	}
}

void Zombie::UpdateZombieBobsled()
{
	if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
	{
		if (mPhaseCounter == 0)
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
			if (GetBobsledPosition() == 0)
			{
				if (mTargetRow == 2) // MY MOD
				{
					mHelmType = HelmType::HELMTYPE_TRAFFIC_CONE;
					mHelmHealth = mHelmMaxHealth = 370;
				}
				for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
				{
					Zombie* aZombie = mBoard->ZombieGet(mFollowerZombieID[i]);
					aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
					mFollowerZombieID[i] = ZombieID::ZOMBIEID_NULL;
					aZombie->PickRandomSpeed();
				}
				PickRandomSpeed();
			}
		}
		return;
	}

	if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING)
	{
		if (mPhaseCounter == 0)
		{
			mZombiePhase = ZombiePhase::PHASE_BOBSLED_BOARDING;
			PlayZombieReanim("anim_jump", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 20.0f);
		}
	}
	else
	{
		if (mZombiePhase != ZombiePhase::PHASE_BOBSLED_BOARDING)
			return;

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		int aCounter = aBodyReanim->mAnimTime * 50.0f;
		int aPosition = GetBobsledPosition();
		if (aPosition == 1 || aPosition == 3)
		{
			mAltitude = PvzpAnimateCurveFloat(0, 50, aCounter, 8.0f, 18.0f, PvzpCurves::CURVE_LINEAR);
		}
		else
		{
			mAltitude = PvzpAnimateCurveFloat(0, 50, aCounter, -9.0f, 18.0f, PvzpCurves::CURVE_LINEAR);
		}
	}

	mBoard->mIceTimer[mRow] = std::max(500, mBoard->mIceTimer[mRow]);
	if (mPosX + 10.0f < mBoard->mIceMinX[mRow] && GetBobsledPosition() == 0)
	{
		TakeDamage(6, 8U);
	}
}

void Zombie::DiggerLoseAxe()
{
	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
	{
		mZombiePhase = ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE;
		mPhaseCounter = 200;
		SetAnimRate(0.0f);
		UpdateAnimSpeed();
		AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, nullptr);
		StopZombieSound();
	}

	mHasObject = false;
	ReanimShowTrack("Zombie_digger_pickaxe", RENDER_GROUP_HIDDEN);
	ReanimShowTrack("Zombie_digger_dirt", RENDER_GROUP_HIDDEN);
}

void Zombie::UpdateZombieDigger()
{
	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
	{
		if (mPosX < 10.0f)
		{
			mAltitude = -120.0f;
			mZombiePhase = ZombiePhase::PHASE_DIGGER_RISING;
			mPhaseCounter = 130;
			PlayZombieReanim("anim_drill", ReanimLoopType::REANIM_LOOP, 0, 20.0f);

			mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
			mApp->PlayFoley(FoleyType::FOLEY_WAKEUP);
			AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_DIGGER_TUNNEL, nullptr);
			StopZombieSound();

			mApp->AddPvzpParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
			Reanimation* aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1, ReanimationType::REANIM_DIGGER_DIRT);
			aDirtReanim->mAnimRate = 24.0f;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING)
	{
		if (mPhaseCounter > 40)
		{
			mAltitude = PvzpAnimateCurve(130, 40, mPhaseCounter, -120, 20, PvzpCurves::CURVE_EASE_OUT);
		}
		else
		{
			mAltitude = PvzpAnimateCurve(30, 0, mPhaseCounter, 20, 0, PvzpCurves::CURVE_EASE_IN);
		}

		if (mPhaseCounter == 30)
		{
			PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
		}

		if (mPhaseCounter == 0)
		{
			mAltitude = 0.0f;
			mZombiePhase = ZombiePhase::PHASE_DIGGER_STUNNED;
			PlayZombieReanim("anim_dizzy", ReanimLoopType::REANIM_LOOP, 10, 12.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE)
	{
		if (mPhaseCounter == 150)
		{
			AddAttachedReanim(23, 93, ReanimationType::REANIM_ZOMBIE_SURPRISE);
		}

		if (mPhaseCounter == 0)
		{
			mAltitude = -120.f;
			mZombiePhase = ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE;
			mPhaseCounter = 130;
			PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 0.0f);

			mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
			mApp->AddPvzpParticle(mPosX + 60.0f, mPosY + 118.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_DIGGER_RISE);
			Reanimation* aDirtReanim = mApp->AddReanimation(mPosX + 13.0f, mPosY + 97.0f, mRenderOrder + 1, ReanimationType::REANIM_DIGGER_DIRT);
			aDirtReanim->mAnimRate = 24.0f;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE)
	{
		if (mPhaseCounter > 40)
		{
			mAltitude = PvzpAnimateCurve(130, 40, mPhaseCounter, -120, 20, PvzpCurves::CURVE_EASE_OUT);
		}
		else
		{
			mAltitude = PvzpAnimateCurve(30, 0, mPhaseCounter, 20, 0, PvzpCurves::CURVE_EASE_IN);
		}

		if (mPhaseCounter == 30)
		{
			PlayZombieReanim("anim_landing", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
		}

		if (mPhaseCounter == 0)
		{
			mAltitude = 0.0f;
			mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE;
			StartWalkAnim(20);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 1)
		{
			mZombiePhase = ZombiePhase::PHASE_DIGGER_WALKING;
			StartWalkAnim(20);
		}
	}
}

ZombieID Zombie::SummonBackupDancer(int theRow, int thePosX)
{
	if (theRow < 0 || theRow >= MAX_GRID_SIZE_Y || !mBoard->RowCanHaveZombieType(theRow, ZombieType::ZOMBIE_BACKUP_DANCER))
		return ZombieID::ZOMBIEID_NULL;

	Zombie* aZombie = mBoard->AddZombie(ZombieType::ZOMBIE_BACKUP_DANCER, mFromWave);
	if (aZombie == nullptr)
		return ZombieID::ZOMBIEID_NULL;

	aZombie->mPosX = thePosX;
	aZombie->mPosY = GetPosYBasedOnRow(theRow);
	aZombie->SetRow(theRow);
	aZombie->mX = static_cast<int>(aZombie->mPosX);
	aZombie->mY = static_cast<int>(aZombie->mPosY);

	aZombie->mAltitude = ZOMBIE_BACKUP_DANCER_RISE_HEIGHT;
	aZombie->mZombiePhase = ZombiePhase::PHASE_DANCER_RISING;
	aZombie->mPhaseCounter = 150;
	aZombie->mRelatedZombieID = mBoard->ZombieGetID(this);

	aZombie->SetAnimRate(0.0f);
	aZombie->mMindControlled = mMindControlled;

	int aParticleX = static_cast<int>(aZombie->mPosX) + 60;
	int aParticleY = static_cast<int>(aZombie->mPosY) + 110;
	if (aZombie->IsOnHighGround())
	{
		aParticleY -= HIGH_GROUND_HEIGHT;
	}
	int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
	mApp->AddPvzpParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_DANCER_RISE);
	mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);

	return mBoard->ZombieGetID(aZombie);
}

// MY MOD: up, down, left, right, then the four diagonals
static const int gBackupRow[NUM_BACKUP_DANCERS] = { -1, 1, 0, 0, -1, -1, 1, 1 };
static const int gBackupX[NUM_BACKUP_DANCERS] = { 0, 0, -100, 100, -100, 100, -100, 100 };

void Zombie::SummonBackupDancers()
{
	if (!mHasHead)
		return;

	for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
	{
		if (ModFindBackup(this, i) == nullptr)
		{
			Zombie* aDancer = mBoard->ZombieTryToGet(SummonBackupDancer(mRow + gBackupRow[i], mPosX + gBackupX[i]));
			if (aDancer)
				aDancer->mTargetRow = i;
		}
	}
}

bool Zombie::NeedsMoreBackupDancers()
{
	for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
	{
		int aRow = mRow + gBackupRow[i];
		if (aRow >= 0 && aRow < MAX_GRID_SIZE_Y && mBoard->RowCanHaveZombieType(aRow, ZombieType::ZOMBIE_BACKUP_DANCER) &&
			ModFindBackup(this, i) == nullptr)
			return true;
	}

	return false;
}

void Zombie::PlayZombieReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	aBodyReanim->PlayReanim(theTrackName, theLoopType, theBlendTime, theAnimRate);
	if (theAnimRate != 0.0f)
	{
		mOriginalAnimRate = theAnimRate;
	}
	UpdateAnimSpeed();
}

void Zombie::UpdateZombieBackupDancer()
{
	if (mIsEating)
		return;

	if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
	{
		mAltitude = PvzpAnimateCurve(150, 0, mPhaseCounter, ZOMBIE_BACKUP_DANCER_RISE_HEIGHT, 0, PvzpCurves::CURVE_LINEAR);

		if (mPhaseCounter != 0)
			return;

		if (IsOnHighGround())
		{
			mAltitude = HIGH_GROUND_HEIGHT;
		}
	}

	ZombiePhase aDancerPhase = GetDancerPhase();
	if (aDancerPhase != mZombiePhase)
	{
		switch (aDancerPhase)
		{
		case ZombiePhase::PHASE_DANCER_DANCING_LEFT:
			mZombiePhase = aDancerPhase;
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
			break;

		case ZombiePhase::PHASE_DANCER_WALK_TO_RAISE:
			mZombiePhase = aDancerPhase;
			PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
			mApp->ReanimationTryToGet(mBodyReanimID)->mAnimTime = 0.6f;
			break;

		case ZombiePhase::PHASE_DANCER_RAISE_LEFT_1:
		case ZombiePhase::PHASE_DANCER_RAISE_LEFT_2:
			mZombiePhase = aDancerPhase;
			PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
			break;
		default:
			break;
		}
	}
}

void Zombie::UpdateZombieDancer()
{
	if (mIsEating)
		return;

	if (mSummonCounter > 0)
	{
		mSummonCounter--;
		if (mSummonCounter == 0)
		{
			if (GetDancerFrame() == 12 && mHasHead && mPosX < 700.0f)
			{
				mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT;
				PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
			}
			else
			{
				mSummonCounter = 1;
			}
		}
	}

	if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
	{
		if (mHasHead && mPhaseCounter == 0)
		{
			mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS;
			PlayZombieReanim("anim_point", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 24.0f);
			PickRandomSpeed();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS || mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT)
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS && mBoard->CountZombiesOnScreen() <= 15)
			{
				mApp->PlayFoley(FoleyType::FOLEY_DANCER);
			}

			SummonBackupDancers();
			mZombiePhase = ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD;
			mPhaseCounter = 200;
		}
	}
	else
	{
		if (mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD)
		{
			if (mPhaseCounter != 0)
				return;

			mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_LEFT;
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
		}

		ZombiePhase aDancerPhase = GetDancerPhase();
		if (aDancerPhase != mZombiePhase)
		{
			switch (aDancerPhase)
			{
			case ZombiePhase::PHASE_DANCER_DANCING_LEFT:
				mZombiePhase = aDancerPhase;
				PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, 10, 0.0f);
				break;

			case ZombiePhase::PHASE_DANCER_WALK_TO_RAISE:
				mZombiePhase = aDancerPhase;
				PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
				mApp->ReanimationTryToGet(mBodyReanimID)->mAnimTime = 0.6f;
				break;

			case ZombiePhase::PHASE_DANCER_RAISE_LEFT_1:
			case ZombiePhase::PHASE_DANCER_RAISE_LEFT_2:
				mZombiePhase = aDancerPhase;
				PlayZombieReanim("anim_armraise", ReanimLoopType::REANIM_LOOP, 10, 18.0f);
				break;
			default:
				break;
			}
		}

		if (mHasHead && mSummonCounter == 0 && NeedsMoreBackupDancers())
		{
			mSummonCounter = 100;
		}
	}
}

void Zombie::UpdateZombieRiseFromGrave()
{
	if (mInPool)
	{
		mAltitude = PvzpAnimateCurve(50, 0, mPhaseCounter, -150, -40, PvzpCurves::CURVE_LINEAR) * mScaleZombie;
	}
	else
	{
		mAltitude = PvzpAnimateCurve(50, 0, mPhaseCounter, -200, 0, PvzpCurves::CURVE_LINEAR);
	}

	if (mPhaseCounter == 0)
	{
		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;

		if (IsOnHighGround())
		{
			mAltitude = HIGH_GROUND_HEIGHT;
		}

		if (mInPool)
		{
			ReanimIgnoreClipRect("Zombie_duckytube", true);
			ReanimIgnoreClipRect("Zombie_whitewater", true);
			ReanimIgnoreClipRect("Zombie_outerarm_hand", true);
			ReanimIgnoreClipRect("Zombie_innerarm3", true);
		}
		else if (!mApp->IsWhackAZombieLevel())
		{
			// MY MOD: rising from a grave wipes special moves and timers, so set them up again
			switch (mZombieType)
			{
			case ZombieType::ZOMBIE_POLEVAULTER:
				mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT;
				PlayZombieReanim("anim_run", ReanimLoopType::REANIM_LOOP, 0, 0.0f);
				PickRandomSpeed();
				UpdateAnimSpeed();
				break;
			case ZombieType::ZOMBIE_NEWSPAPER:
				if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
					mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_READING;
				break;
			case ZombieType::ZOMBIE_LADDER:
				if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
				{
					mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
					StartWalkAnim(0);
				}
				break;
			case ZombieType::ZOMBIE_DANCER:
				mZombiePhase = ZombiePhase::PHASE_DANCER_DANCING_IN;
				mVelX = 0.5f;
				mPhaseCounter = 100 + Rand(12);
				PlayZombieReanim("anim_moonwalk", ReanimLoopType::REANIM_LOOP, 0, 24.0f);
				break;
			case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
				mZombiePhase = ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING;
				mPhaseCounter = static_cast<int>((450 + Rand(300)) / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
				break;
			case ZombieType::ZOMBIE_ICESHROOM_HEAD:
			case ZombieType::ZOMBIE_JALAPENO_HEAD:
				mPhaseCounter = static_cast<int>((275 + Rand(175)) / mVelX) * ZOMBIE_LIMP_SPEED_FACTOR;
				break;
			case ZombieType::ZOMBIE_SQUASH_HEAD:
				mZombiePhase = ZombiePhase::PHASE_SQUASH_PRE_LAUNCH;
				break;
			case ZombieType::ZOMBIE_SNOWPEA_HEAD:
			case ZombieType::ZOMBIE_PEA_HEAD:
			case ZombieType::ZOMBIE_GATLING_HEAD:
				mPhaseCounter = 150;
				break;
			default:
				break;
			}
		}
	}
}

void Zombie::DragUnder()
{
	mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
	StopEating();
	ReanimReenableClipping();
}

bool Zombie::ZombiquariumFindClosestBrain()
{
	if (mBoard->HasLevelAwardDropped() || mBodyHealth > 150)
		return false;

	GridItem* aBrainClosest = nullptr;
	float aDistanceClosest = 0.0f;
	for (GridItem* aGridItem : mBoard->mGridItems)
	{
		if (aGridItem->mDead)
			continue;
		if (aGridItem->mGridItemType == GridItemType::GRIDITEM_BRAIN && aGridItem->mGridItemCounter >= 15)
		{
			float aDistance = Distance2D(aGridItem->mPosX + 15.0f, aGridItem->mPosY + 15.0f, mPosX + 50.0f, mPosY + 40.0f);
			if (aBrainClosest == nullptr || aDistance < aDistanceClosest)
			{
				aDistanceClosest = aDistance;
				aBrainClosest = aGridItem;
			}
		}
	}

	if (aBrainClosest)
	{
		if (aDistanceClosest < 50.0f)
		{
			aBrainClosest->GridItemDie();
			mApp->PlayFoley(FoleyType::FOLEY_SLURP);

			mBodyHealth += 200;
			mBodyHealth = std::min(mBodyHealth, mBodyMaxHealth);

			PlayZombieReanim("anim_aquarium_bite", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
			mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BITE;
			mPhaseCounter = 200;
			return false;
		}

		float aRangeY = aBrainClosest->mPosY + 15.0f - (mPosY + 40.0f);
		float aRangeX = aBrainClosest->mPosX + 15.0f - (mPosX + 50.0f);
		mVelZ = atan2(aRangeY, aRangeX);
		if (mVelZ < 0.0f)
		{
			mVelZ += PI * 2;
		}

		mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
		return true;
	}

	return false;
}

void Zombie::UpdateZombiquarium()
{
	if (IsDeadOrDying())
		return;

	//float& num2 = mVelX; // unused
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			float aAnimRate = RandRangeFloat(8.0f, 10.0f);
			PlayZombieReanim("anim_aquarium_swim", ReanimLoopType::REANIM_LOOP, 20, aAnimRate);

			mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
			mPhaseCounter = 100;
		}
	}
	else if (!ZombiquariumFindClosestBrain() && mPhaseCounter == 0)
	{
		int aPhaseHit = Rand(7);
		if (aPhaseHit <= 4)
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL;
			mVelZ = RandRangeFloat(0.0f, PI * 2);
			mPhaseCounter = RandRangeInt(300, 1000);
			aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
		}
		//else if (aPhaseHit == 4)
		//{
		//    mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT;
		//    mVelZ = PI * 1.5f;
		//    mPhaseCounter = RandRangeInt(300, 1000);
		//    aBodyReanim->mAnimRate = RandRangeFloat(8.0f, 10.0f);
		//}
		else if (aPhaseHit == 5)
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
			mVelZ = 0.0f;
			mPhaseCounter = RandRangeInt(300, 1000);
			aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
		}
		else
		{
			mZombiePhase = ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH;
			mVelZ = PI;
			mPhaseCounter = RandRangeInt(300, 1000);
			aBodyReanim->mAnimRate = RandRangeFloat(15.0f, 20.0f);
		}
	}

	float aVelX = cos(mVelZ);
	float aVelY = sin(mVelZ);
	bool aIsOutOfBounds = false;
	if (mPosX < 0.0f && aVelX < 0.0f)
	{
		aIsOutOfBounds = true;
	}
	else if (mPosX > 680.0f && aVelX > 0.0f)
	{
		aIsOutOfBounds = true;
	}
	else if (mPosY < 100.0f && aVelY < 0.0f)
	{
		aIsOutOfBounds = true;
	}
	else if (mPosY > 400.0f && aVelY > 0.0f)
	{
		aIsOutOfBounds = true;
	}

	float aMaxSpeed = 0.5f;
	if (aIsOutOfBounds)
	{
		aMaxSpeed = mVelX * 0.3f;
		mPhaseCounter = std::min(100, mPhaseCounter);
	}
	else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_ACCEL)
	{
		aMaxSpeed = 0.5f;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BACK_AND_FORTH)
	{
		if (mPosX < 200.0f && aVelX < 0.0f)
		{
			mVelZ = 0.0f;
		}

		if (mPosX > 550.0f && aVelX > 0.0f)
		{
			mVelZ = PI;
		}

		aMaxSpeed = 0.3f;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_DRIFT || mZombiePhase == ZombiePhase::PHASE_ZOMBIQUARIUM_BITE)
	{
		aMaxSpeed = 0.05f;
	}

	mVelX = std::min(aMaxSpeed, mVelX + 0.01f);
	aVelX *= mVelX;
	aVelY *= mVelX;
	mPosX += aVelX;
	mPosY += aVelY;

	if (!mBoard->HasLevelAwardDropped())
	{
		if (mSummonCounter > 0)
		{
			mSummonCounter--;
			if (mSummonCounter == 0)
			{
				mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
				mBoard->AddCoin(mX + 50, mY + 40, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
				mSummonCounter = RandRangeInt(1000, 1500);
			}
		}

		if (mZombieAge % 100 == 0)
		{
			TakeDamage(10, 8U);
			if (IsDeadOrDying())
			{
				mApp->PlaySample(SOUND_ZOMBAQUARIUM_DIE);
			}
		}
	}
}

void Zombie::UpdateZombiePool()
{
	if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
	{
		mAltitude++;
		if (Zombie::IsSnorkelType(mZombieType))
		{
			mAltitude++;
		}

		if (mAltitude >= 0.0f)
		{
			mAltitude = 0.0f;
			mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
			mInPool = false;
		}
	}
	else if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL)
	{
		mAltitude--;
		int aDepth = -40 * mScaleZombie;
		if (Zombie::IsGargType(mZombieType)) // MY MOD
			aDepth = -55;
		else if (mZombieType == ZombieType::ZOMBIE_IMP)
			aDepth = -25;
		if (mAltitude <= aDepth)
		{
			mAltitude = aDepth;
			mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
			StartWalkAnim(0);
		}
	}
	else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
	{
		mAltitude--;
	}
}

void Zombie::UpdateZombieHighGround()
{
	if (mZombieType == ZombieType::ZOMBIE_POGO)
		return;

	if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND)
	{
		mAltitude++;
		if (mAltitude >= HIGH_GROUND_HEIGHT)
		{
			mAltitude = HIGH_GROUND_HEIGHT;
			mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
		}
	}
	else if (mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
	{
		mAltitude--;
		if (mAltitude <= 0.0f)
		{
			mAltitude = 0.0f;
			mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
			mOnHighGround = false;
		}
	}
}

void Zombie::UpdateZombieFalling()
{
	mAltitude--;
	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
	{
		mAltitude--;
	}

	int aGroundHeight = 0;
	if (IsOnHighGround())
	{
		aGroundHeight = HIGH_GROUND_HEIGHT;
	}
	if (mAltitude <= aGroundHeight)
	{
		mAltitude = aGroundHeight;
		mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;
	}
}

void Zombie::OverrideParticleScale(PvzpParticleSystem* aParticle)
{
	if (aParticle)
	{
		aParticle->OverrideScale(nullptr, mScaleZombie);
	}
}

void Zombie::OverrideParticleColor(PvzpParticleSystem* aParticle)
{
	if (aParticle)
	{
		if (mMindControlled)
		{
			aParticle->OverrideColor(nullptr, ZOMBIE_MINDCONTROLLED_COLOR);
			aParticle->OverrideExtraAdditiveDraw(nullptr, true);
		}
		else if (mChilledCounter > 0 || mIceTrapCounter > 0)
		{
			aParticle->OverrideColor(nullptr, Color(35, 45, 180, 255));
			aParticle->OverrideExtraAdditiveDraw(nullptr, true);
		}
	}
}

void Zombie::DropFlag()
{
	if (mZombieType != ZombieType::ZOMBIE_FLAG || !mHasObject)
		return;

	mApp->RemoveReanimation(mSpecialHeadReanimID);
	ReanimShowPrefix("anim_innerarm", RENDER_GROUP_NORMAL);
	ReanimShowTrack("Zombie_flaghand", RENDER_GROUP_HIDDEN);
	ReanimShowTrack("Zombie_innerarm_screendoor", RENDER_GROUP_HIDDEN);
	mHasObject = false;

	float aFlagPosX, aFlagPosY;
	GetTrackPosition("Zombie_flaghand", aFlagPosX, aFlagPosY);
	PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aFlagPosX + 6.0f, aFlagPosY - 45.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_FLAG);
	OverrideParticleColor(aParticle);
	OverrideParticleScale(aParticle);
}

void Zombie::ApplyZombatarHead(const uint8_t* theRecord)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (!aBodyReanim)
		return;

	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("anim_head1");
	aTrackInstance->mImageOverride = IMAGE_BLANK;
	aBodyReanim->AssignRenderGroupToTrack("anim_head1", RENDER_GROUP_ZOMBATAR_HEAD);
	aBodyReanim->AssignRenderGroupToPrefix("anim_head2", RENDER_GROUP_HIDDEN);
	aBodyReanim->AssignRenderGroupToPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	aBodyReanim->mFrameBasePose = 0;

	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mZombatarHeadReanimID);
	if (!aHeadReanim)
	{
		aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_ZOMBATAR_HEAD);
		aHeadReanim->PlayReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		mZombatarHeadReanimID = mApp->ReanimationGetID(aHeadReanim);
		AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 0.0f, 0.0f);
		PvzpScaleRotateTransformMatrix(aAttachEffect->mOffset, -20.0f, -1.0f, 0.2f, 1.0f, 1.0f);
	}

	aHeadReanim->AssignRenderGroupToTrack("anim_hair", RENDER_GROUP_HIDDEN);
	aHeadReanim->AssignRenderGroupToPrefix("hats_", RENDER_GROUP_HIDDEN);
	aHeadReanim->AssignRenderGroupToPrefix("hair_", RENDER_GROUP_HIDDEN);
	aHeadReanim->AssignRenderGroupToPrefix("facialHair_", RENDER_GROUP_HIDDEN);
	aHeadReanim->AssignRenderGroupToPrefix("accessories_", RENDER_GROUP_HIDDEN);
	aHeadReanim->AssignRenderGroupToPrefix("eyeWear_", RENDER_GROUP_HIDDEN);
	aHeadReanim->AssignRenderGroupToPrefix("tidBits_", RENDER_GROUP_HIDDEN);

	struct RuntimePart
	{
		int mPartSlot;
		int mColorSlot;
		int mMaxCount;
		const char* mPrefix;
		ZombatarPage mPage;
		bool mRemapAccessory;
		bool mCompactTrackRange;
	};

	static constexpr RuntimePart aRuntimeParts[] =
	{
		{ ZOMBATAR_SLOT_HATS, ZOMBATAR_SLOT_HATS_COLOR, 14, "hats_", ZOMBATAR_PAGE_HATS, false, false },
		{ ZOMBATAR_SLOT_HAIR, ZOMBATAR_SLOT_HAIR_COLOR, 16, "hair_", ZOMBATAR_PAGE_HAIR, false, false },
		{ ZOMBATAR_SLOT_TIDBITS, ZOMBATAR_SLOT_TIDBITS_COLOR, 14, "tidBits_", ZOMBATAR_PAGE_TIDBITS, false, false },
		{ ZOMBATAR_SLOT_EYEWEAR, ZOMBATAR_SLOT_EYEWEAR_COLOR, 16, "eyeWear_", ZOMBATAR_PAGE_EYEWEAR, false, false },
		{ ZOMBATAR_SLOT_ACCESSORY, ZOMBATAR_SLOT_ACCESSORY_COLOR, 15, "accessories_", ZOMBATAR_PAGE_ACCESSORY, true, false },
		{ ZOMBATAR_SLOT_FACIAL_HAIR, ZOMBATAR_SLOT_FACIAL_HAIR_COLOR, 25, "facialHair_", ZOMBATAR_PAGE_FACIAL_HAIR, false, true }
	};

	for (const RuntimePart& aPart : aRuntimeParts)
	{
		int aPartIndex = ZombatarReadSignedRecordSlot(theRecord, aPart.mPartSlot);
		if (aPartIndex < 0 || aPartIndex >= aPart.mMaxCount)
			continue;
		int aTrackIndex = aPartIndex;
		if (aPart.mCompactTrackRange && aTrackIndex > 16)
			aTrackIndex -= aTrackIndex / 17;
		if (aPart.mRemapAccessory)
			aTrackIndex = ZombatarRemapAccessoryForRuntime(aTrackIndex);
		std::string aTrackName = ZombatarTrackName(aPart.mPrefix, aTrackIndex);

		const ZombatarPartLayout* aLayout = GetPartLayout(aPart.mPage, aPartIndex);
		const int aDrawOrder = aLayout ? aLayout->mDrawOrder : 0;
		if (aHeadReanim->TrackExists(aTrackName.c_str()))
		{
			aHeadReanim->AssignRenderGroupToTrack(aTrackName.c_str(), aDrawOrder);
			aHeadReanim->GetTrackInstanceByName(aTrackName.c_str())->mTrackColor =
				ZombatarGetColor(ZombatarReadSignedRecordSlot(theRecord, aPart.mColorSlot));
		}

		// some parts exist only as a "_line" detail track without a base track
		std::string aLineTrackName = aTrackName + "_line";
		if (aHeadReanim->TrackExists(aLineTrackName.c_str()))
			aHeadReanim->AssignRenderGroupToTrack(aLineTrackName.c_str(), aDrawOrder + 1);
	}
}

void Zombie::SetupZombatarFlagReanim(int theRecordIndex)
{
	if (theRecordIndex < 0)
		return;

	PlayerInfo* aPlayerInfo = mApp->mPlayerInfo;
	if (!aPlayerInfo || aPlayerInfo->mZombatarData.empty())
		return;

	const uint8_t* aRecord = aPlayerInfo->mZombatarData.data() + static_cast<size_t>(theRecordIndex) * ZOMBATAR_RECORD_SIZE;
	ApplyZombatarHead(aRecord);
}

void Zombie::DropPole()
{
	if (mZombieType != ZombieType::ZOMBIE_POLEVAULTER)
		return;

	ReanimShowPrefix("Zombie_polevaulter_innerarm", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("Zombie_polevaulter_innerhand", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("Zombie_polevaulter_pole", RENDER_GROUP_HIDDEN);
}

bool Zombie::CanLoseBodyParts()
{
	return
		mZombieType != ZombieType::ZOMBIE_ZAMBONI &&
		mZombieType != ZombieType::ZOMBIE_BUNGEE &&
		mZombieType != ZombieType::ZOMBIE_CATAPULT &&
		!Zombie::IsGargType(mZombieType) &&
		mZombieType != ZombieType::ZOMBIE_BOSS &&
		mZombieHeight != ZombieHeight::HEIGHT_ZOMBIQUARIUM &&
		!IsFlying() &&
		!IsBobsledTeamWithSled();
}

void Zombie::SetupReanimForLostHead()
{
	ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}

void Zombie::DropHead(unsigned int theDamageFlags)
{
	if (!CanLoseBodyParts() || !mHasHead)
		return;

	if (mButteredCounter > 0)
	{
		mButteredCounter = 0;
		UpdateAnimSpeed();
	}

	mHasHead = false;
	SetupReanimForLostHead();
	if (TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
	{
		return;
	}

	if (mZombieType == ZombieType::ZOMBIE_FLAG) // MY MOD: a plant head just disappears
	{
		if (Reanimation* aHead = ModShooterHead())
		{
			aHead->ReanimationDie();
			return;
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD)
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim && ModHeadTrack())
			AttachmentDie(aBodyReanim->GetTrackInstanceByName(ModHeadTrack())->mAttachmentID);
		return;
	}

	if (Zombie::IsZombotany(mZombieType) || HasNutHead())
	{
		mApp->ReanimationGet(mSpecialHeadReanimID)->ReanimationDie();
		mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
		return;
	}

	int aRenderOrder = mRenderOrder + 1;
	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 11.0f;
	float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 21.0f;
	if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		GetTrackPosition("anim_head1", aPosX, aPosY);
	}

	ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEAD;
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
	{
		aEffect = ParticleEffect::PARTICLE_MOWERED_ZOMBIE_HEAD;
	}
	else if (mInPool)
	{
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEAD_POOL;
	}
	if (mZombieType == ZombieType::ZOMBIE_DANCER)
	{
		aRenderOrder = mRenderOrder - 1;
	}
	if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
	{
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER_HEAD;
	}
	else if (mZombieType == ZombieType::ZOMBIE_POGO)
	{
		PogoBreak(theDamageFlags);
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_POGO_HEAD;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		ReanimShowPrefix("anim_hat", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("hat", RENDER_GROUP_HIDDEN);
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_BALLOON_HEAD;
	}
	else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
	{
		DropPole();
	}
	else if (mZombieType == ZombieType::ZOMBIE_FLAG)
	{
		DropFlag();
	}

	PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY, aRenderOrder, aEffect);
	OverrideParticleColor(aParticle);
	OverrideParticleScale(aParticle);
	if (aParticle)
	{
		if (mZombieType == ZombieType::ZOMBIE_DANCER)
		{
			ReanimShowPrefix("Zombie_disco_chops", RENDER_GROUP_HIDDEN);
			ReanimShowPrefix("Zombie_disco_glasses", RENDER_GROUP_HIDDEN);
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDANCERHEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
		{
			ReanimShowPrefix("Zombie_disco_chops", RENDER_GROUP_HIDDEN);
			ReanimShowPrefix("Zombie_backup_stash", RENDER_GROUP_HIDDEN);
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEBACKUPDANCERHEAD);
			aParticle->OverrideScale(nullptr, 1.05f);
		}
		else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEBOBSLEDHEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_LADDER)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIELADDERHEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_IMP)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEIMPHEAD);
		}
		else if (Zombie::IsFootballType(mZombieType))
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEFOOTBALLHEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEPOLEVAULTERHEAD);
		}
		else if (Zombie::IsSnorkelType(mZombieType))
		{
			aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_SNORKLE_HEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDIGGERHEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDOLPHINRIDERHEAD);
		}
		else if (mZombieType == ZombieType::ZOMBIE_YETI)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEYETIHEAD);
		}
	}

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (mBoard->mMustacheMode && aBodyReanim->TrackExists("Zombie_mustache"))
	{
		ReanimShowPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);

		PvzpParticleSystem* aMustacheParticle = mApp->AddPvzpParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_MUSTACHE);
		OverrideParticleColor(aMustacheParticle);
		OverrideParticleScale(aMustacheParticle);

		Image* aMustacheImage = aBodyReanim->GetImageOverride("Zombie_mustache");
		if (aMustacheParticle && aMustacheImage)
		{
			aMustacheParticle->OverrideImage(nullptr, aMustacheImage);
		}
	}
	if (mBoard->mFutureMode)
	{
		Image* aHeadImage = aBodyReanim->GetImageOverride("anim_head1");
		int aFrame = -1;
		if (aHeadImage)
		{
			if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1)
			{
				aFrame = 0;
			}
			else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2)
			{
				aFrame = 1;
			}
			else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3)
			{
				aFrame = 2;
			}
			else if (aHeadImage == IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4)
			{
				aFrame = 3;
			}
		}

		if (aFrame != -1)
		{
			PvzpParticleSystem* aSunglassParticle = mApp->AddPvzpParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_SUNGLASS);
			OverrideParticleColor(aSunglassParticle);
			OverrideParticleScale(aSunglassParticle);
			if (aSunglassParticle)
			{
				aSunglassParticle->OverrideFrame(nullptr, aFrame);
			}
		}
	}
	if (mBoard->mPinataMode && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_MOWERED)
	{
		mApp->AddPvzpParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_PINATA);
		OverrideParticleScale(aParticle); // Weird, TODO: test the Pinata Mode
	}

	mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

void Zombie::SetupReanimForLostArm(unsigned int theDamageFlags)
{
	switch (ModBodyType()) // MY MOD
	{
	case ZombieType::ZOMBIE_FOOTBALL:
	case ZombieType::ZOMBIE_GIGA_FOOTBALL:
		ReanimShowPrefix("Zombie_football_leftarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_football_leftarm_hand", RENDER_GROUP_HIDDEN);
		break;
	case ZombieType::ZOMBIE_NEWSPAPER:
		ReanimShowTrack("Zombie_paper_hands", RENDER_GROUP_HIDDEN);
		ReanimShowTrack("Zombie_paper_leftarm_lower", RENDER_GROUP_HIDDEN);
		break;
	case ZombieType::ZOMBIE_POLEVAULTER:
		ReanimShowTrack("Zombie_polevaulter_outerarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowTrack("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
		break;
	case ZombieType::ZOMBIE_DANCER:
		ReanimShowTrack("Zombie_disco_outerarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowTrack("Zombie_disco_outerhand_point", RENDER_GROUP_HIDDEN);
		ReanimShowTrack("Zombie_disco_outerhand", RENDER_GROUP_HIDDEN);
		break;
	case ZombieType::ZOMBIE_BACKUP_DANCER:
		ReanimShowTrack("Zombie_disco_outerarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowTrack("Zombie_disco_outerhand", RENDER_GROUP_HIDDEN);
		break;
	default:
		ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
		break;
	}

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	float aPosX = mPosX + aDrawPos.mImageOffsetX + 45.0f;
	float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mBodyY + 78.0f;
	if (IsWalkingBackwards())
	{
		aPosX += 36.0f;
	}

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		switch (ModBodyType()) // MY MOD
		{
		case ZombieType::ZOMBIE_FOOTBALL:
		case ZombieType::ZOMBIE_GIGA_FOOTBALL:
			GetTrackPosition("Zombie_football_leftarm_hand", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_football_leftarm_upper", IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_NEWSPAPER:
			GetTrackPosition("Zombie_paper_leftarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_paper_leftarm_upper", IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_POLEVAULTER:
			GetTrackPosition("Zombie_polevaulter_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_polevaulter_outerarm_upper", IMAGE_REANIM_ZOMBIE_POLEVAULTER_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_BALLOON:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_BALLOON_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_IMP:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_imp_outerarm_upper", IMAGE_REANIM_ZOMBIE_IMP_ARM1_BONE);
			break;
		case ZombieType::ZOMBIE_DIGGER:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_digger_outerarm_upper", IMAGE_REANIM_ZOMBIE_DIGGER_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_BOBSLED:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
			GetTrackPosition("Zombie_jackbox_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_jackbox_outerarm_lower", IMAGE_REANIM_ZOMBIE_JACKBOX_OUTERARM_LOWER2);
			break;
		case ZombieType::ZOMBIE_SNORKEL:
		case ZombieType::ZOMBIE_SNORKEL_BOX:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_snorkle_outerarm_upper", IMAGE_REANIM_ZOMBIE_SNORKLE_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_DOLPHIN_RIDER:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_DOLPHINRIDER_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_POGO:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_POGO_OUTERARM_UPPER2);
			aBodyReanim->SetImageOverride("Zombie_pogo_stickhands", IMAGE_REANIM_ZOMBIE_POGO_STICKHANDS2);
			aBodyReanim->SetImageOverride("Zombie_pogo_stick", IMAGE_REANIM_ZOMBIE_POGO_STICKDAMAGE2);
			aBodyReanim->SetImageOverride("Zombie_pogo_stick2", IMAGE_REANIM_ZOMBIE_POGO_STICK2DAMAGE2);
			break;
		case ZombieType::ZOMBIE_FLAG:
		{
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2);

			Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
			if (aHeadReanim)
			{
				aHeadReanim->SetImageOverride("Zombie_flag", IMAGE_REANIM_ZOMBIE_FLAG3);
			}
			break;
		}
		case ZombieType::ZOMBIE_DANCER:
			GetTrackPosition("Zombie_disco_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_disco_outerarm_upper", IMAGE_REANIM_ZOMBIE_DISCO_OUTERARM_UPPER2); // GOTY assets use a different name
			break;
		case ZombieType::ZOMBIE_BACKUP_DANCER:
			GetTrackPosition("Zombie_disco_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_disco_outerarm_upper", IMAGE_REANIM_ZOMBIE_BACKUP_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_LADDER:
			GetTrackPosition("Zombie_outerarm_hand", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_ladder_outerarm_upper", IMAGE_REANIM_ZOMBIE_LADDER_OUTERARM_UPPER2);
			break;
		case ZombieType::ZOMBIE_YETI:
			GetTrackPosition("Zombie_outerarm_hand", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_yeti_outerarm_upper", IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_UPPER2);
			break;
		default:
			GetTrackPosition("Zombie_outerarm_lower", aPosX, aPosY);
			aBodyReanim->SetImageOverride("Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2);
			break;
		}
	}

	if (!mInPool && !TestBit(theDamageFlags, DamageFlags::DAMAGE_DOESNT_LEAVE_BODY))
	{
		ParticleEffect aEffect = ParticleEffect::PARTICLE_ZOMBIE_ARM;
		if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
		{
			aEffect = ParticleEffect::PARTICLE_MOWERED_ZOMBIE_ARM;
		}

		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
		OverrideParticleColor(aParticle);
		OverrideParticleScale(aParticle);

		if (aParticle)
		{
			switch (mZombieType)
			{
			case ZombieType::ZOMBIE_FOOTBALL:
			case ZombieType::ZOMBIE_GIGA_FOOTBALL:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_HAND);
				break;
			case ZombieType::ZOMBIE_NEWSPAPER:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_LOWER);
				break;
			case ZombieType::ZOMBIE_DANCER:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_DISCO_OUTERARM_HAND);
				break;
			case ZombieType::ZOMBIE_BACKUP_DANCER:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BACKUP_INNERARM_HAND);
				break;
			case ZombieType::ZOMBIE_BOBSLED:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_HAND);
				break;
			case ZombieType::ZOMBIE_IMP:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_IMP_ARM2);
				break;
			case ZombieType::ZOMBIE_YETI:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_HAND);
				break;
			case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
				aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEJACKBOXARM);
				break;
			case ZombieType::ZOMBIE_DIGGER:
				aParticle->OverrideImage(nullptr, IMAGE_ZOMBIEDIGGERARM);
				break;
			case ZombieType::ZOMBIE_POLEVAULTER:
			case ZombieType::ZOMBIE_BALLOON:
			case ZombieType::ZOMBIE_DOLPHIN_RIDER:
			case ZombieType::ZOMBIE_POGO:
			case ZombieType::ZOMBIE_LADDER:
				aParticle->OverrideImage(nullptr, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND);
				break;
			default:
				break;
			}
		}
	}
}

void Zombie::DropArm(unsigned int theDamageFlags)
{
	if (!CanLoseBodyParts())
	{
		return;
	}
	if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
	{
		return;
	}
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP || mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_READING)
	{
		return;
	}
	if (!mHasArm)
	{
		return;
	}

	mHasArm = false;
	SetupReanimForLostArm(theDamageFlags);
	mApp->PlayFoley(FoleyType::FOLEY_LIMBS_POP);
}

void Zombie::UpdateDamageStates(unsigned int theDamageFlags)
{
	if (!CanLoseBodyParts())
		return;

	if (mHasArm && mBodyHealth < 2 * mBodyMaxHealth / 3 && mBodyHealth > 0)
	{
		DropArm(theDamageFlags);
	}

	if (mHasHead && mBodyHealth < mBodyMaxHealth / 3)
	{
		DropHead(theDamageFlags);
		DropLoot();
		StopZombieSound();

		if (mBoard->HasLevelAwardDropped())
		{
			PlayDeathAnim(theDamageFlags);
		}

		if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
		{
			DieNoLoot();
		}
	}
}

float Zombie::ZombieTargetLeadX(float theTime)
{
	float aSpeed = mVelX;
	if (mChilledCounter > 0)
	{
		aSpeed *= CHILLED_SPEED_FACTOR;
	}
	if (IsWalkingBackwards())
	{
		aSpeed = -aSpeed;
	}
	if (ZombieNotWalking())
	{
		aSpeed = 0.0f;
	}

	Rect aZombieRect = GetZombieRect();
	float aCurrentPosX = aZombieRect.mX + aZombieRect.mWidth / 2;
	float aDisplacementX = aSpeed * theTime;
	return aCurrentPosX - aDisplacementX;
}

bool Zombie::ZombieNotWalking()
{
	if (mZombieType == ZombieType::ZOMBIE_DANCING_MJ && mSummonCounter > 0) // MY MOD: stops to summon
		return true;

	if (mIsEating || IsImmobilizied())
	{
		return true;
	}

	if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
		mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
		mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING ||
		mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING ||
		mZombiePhase == ZombiePhase::PHASE_CATAPULT_LAUNCHING ||
		mZombiePhase == ZombiePhase::PHASE_CATAPULT_RELOADING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
		mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
		mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING ||
		mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
		mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED ||
		mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM ||
		mZombieType == ZombieType::ZOMBIE_BUNGEE ||
		mZombieType == ZombieType::ZOMBIE_BOSS ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_WALK_TO_RAISE ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RAISE_LEFT_2)
	{
		return true;
	}

	if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		Zombie* aLeader = nullptr;
		if (mZombieType == ZombieType::ZOMBIE_DANCER)
		{
			aLeader = this;
		}
		else
		{
			aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
		}

		if (aLeader)
		{
			if (aLeader->IsImmobilizied() || aLeader->mIsEating)
			{
				return true;
			}

			for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
			{
				Zombie* aDancer = ModFindBackup(aLeader, i);
				if (aDancer && (aDancer->IsImmobilizied() || aDancer->mIsEating))
				{
					return true;
				}
			}
		}
	}

	return false;
}

// MY MOD: instead of turning the eater, a red Hypno-shroom calls in 4 hypnotized Zombonis
void Zombie::ModRedHypno(Plant* thePlant)
{
	int aRow = thePlant->mRow;
	float aX = static_cast<float>(std::max(thePlant->mX - 100, 0));
	Board* aBoard = mBoard;
	mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
	thePlant->Die();

	// one per ground lane, nearest first
	std::vector<int> aRows;
	for (int aDist = 0; aDist < MAX_GRID_SIZE_Y; aDist++)
	{
		for (int y : { aRow - aDist, aRow + aDist })
		{
			if (y >= 0 && y < MAX_GRID_SIZE_Y && aBoard->mPlantRow[y] == PlantRowType::PLANTROW_NORMAL && (aDist > 0 || aRows.empty()))
				aRows.push_back(y);
		}
	}
	for (int i = 0; i < 4 && !aRows.empty(); i++)
	{
		int aCount = static_cast<int>(aRows.size());
		Zombie* aZamboni = aBoard->AddZombieInRow(ZombieType::ZOMBIE_ZAMBONI, aRows[i % aCount], ZOMBIE_WAVE_DEBUG);
		if (aZamboni == nullptr)
			break;
		aZamboni->mPosX = aX - 60.0f * (i / aCount);
		aZamboni->mX = static_cast<int>(aZamboni->mPosX);
		aZamboni->StartMindControlled();
	}
}

void Zombie::UpdateZamboni()
{
	// MY MOD: a hypnotized one drives right, leaves no ice and grinds down the zombies it runs into
	if (mMindControlled)
	{
		if (!mFlatTires)
			mVelX = 0.4f;
		Rect aAttackRect = GetZombieRect();
		for (Zombie* aZombie : mBoard->mZombies)
		{
			if (!aZombie->mDead && !aZombie->mMindControlled && !aZombie->IsDeadOrDying() && aZombie->mRow == mRow &&
				GetRectOverlap(aAttackRect, aZombie->GetZombieRect()) > 0)
			{
				aZombie->TakeDamage(18, 0U);
			}
		}
		return;
	}

	if (mPosX > 400.0f && !mFlatTires)
	{
		mVelX = PvzpAnimateCurveFloat(700, 300, mPosX, 0.25f, 0.05f, PvzpCurves::CURVE_LINEAR) * 1.2f; // MY MOD
	}
	else if (mFlatTires && mVelX > 0.0005f)
	{
		mVelX -= 0.0005f;
	}

	int anIceX = mPosX + 118;
	if (mBoard->StageHasRoof())
	{
		anIceX = std::max(anIceX, 500);
	}
	else
	{
		anIceX = std::max(anIceX, 25);
	}
	mBoard->mIceMinX[mRow] = std::min(mBoard->mIceMinX[mRow], anIceX);
	if (anIceX < 800)
	{
		mBoard->mIceTimer[mRow] = 3000;
		if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_BOBSLED_BONANZA)
		{
			mBoard->mIceTimer[mRow] = INT_MAX;
		}
	}
}

void Zombie::UpdateYeti()
{
	if (mMindControlled || !mHasHead || IsDeadOrDying())
		return;

	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL && mPhaseCounter == 0)
	{
		mZombiePhase = ZombiePhase::PHASE_YETI_RUNNING;
		mHasObject = false;
		PickRandomSpeed();
	}
}

void Zombie::UpdateLadder()
{
	if (mMindControlled || !mHasHead || IsDeadOrDying())
		return;

	if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING && mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
	{
		if (FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER))
		{
			StopEating();
			mZombiePhase = ZombiePhase::PHASE_LADDER_PLACING;
			PlayZombieReanim("anim_placeladder", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 24.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim->mLoopCount > 0)
		{
			Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_LADDER);
			if (aPlant)
			{
				mBoard->AddALadder(aPlant->mPlantCol, aPlant->mRow);
				mApp->PlaySample(SOUND_LADDER_ZOMBIE);
				mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
				mUseLadderCol = aPlant->mPlantCol;
				DetachShield();
				if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD)
					ModPlaceExtraLadders(aPlant->mPlantCol);
			}
			else
			{
				mZombiePhase = ZombiePhase::PHASE_LADDER_CARRYING;
				StartWalkAnim(0);
			}
		}
	}
}

void Zombie::UpdateZombieWalking()
{
	if (ZombieNotWalking())
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		float aSpeed;
		if (IsBouncingPogo() || mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
			mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL || mZombieType == ZombieType::ZOMBIE_CATAPULT)
		{
			aSpeed = mVelX;
			if (IsMovingAtChilledSpeed())
			{
				aSpeed *= CHILLED_SPEED_FACTOR;
			}
		}
		else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
			IsBobsledTeamWithSled() || mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
		{
			aSpeed = mVelX;
		}
		else if (aBodyReanim->TrackExists("_ground"))
		{
			aSpeed = aBodyReanim->GetTrackVelocity("_ground") * mScaleZombie;
		}
		else
		{
			aSpeed = mVelX;
			if (IsMovingAtChilledSpeed())
			{
				aSpeed *= CHILLED_SPEED_FACTOR;
			}
		}

		if (IsWalkingBackwards() || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
		{
			mPosX += aSpeed;
		}
		else
		{
			mPosX -= aSpeed;
		}

		if (Zombie::IsFootballType(mZombieType) && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
		{
			if (aBodyReanim->ShouldTriggerTimedEvent(0.03f))
			{
				mApp->AddPvzpParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
			}
			if (aBodyReanim->ShouldTriggerTimedEvent(0.61f))
			{
				mApp->AddPvzpParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
			}
		}
		if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
		{
			if (aBodyReanim->ShouldTriggerTimedEvent(0.16f))
			{
				mApp->AddPvzpParticle(mX + 81, mY + 106, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
			}
			if (aBodyReanim->ShouldTriggerTimedEvent(0.67f))
			{
				mApp->AddPvzpParticle(mX + 87, mY + 110, mRenderOrder - 1, ParticleEffect::PARTICLE_DUST_FOOT);
			}
		}
	}
	else
	{
		bool doWalk = false;
		if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
			mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
			mZombieType == ZombieType::ZOMBIE_DANCER ||
			mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
			mZombieType == ZombieType::ZOMBIE_BOBSLED ||
			mZombieType == ZombieType::ZOMBIE_POGO ||
			mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER ||
			mZombieType == ZombieType::ZOMBIE_BALLOON)
		{
			doWalk = true;
		}
		else if (Zombie::IsSnorkelType(mZombieType) && mInPool)
		{
			doWalk = true;
		}
		else if (mFrame >= 0 && mFrame <= 2)
		{
			doWalk = true;
		}
		else if (mFrame >= 6 && mFrame <= 8)
		{
			doWalk = true;
		}

		if (doWalk)
		{
			float aSpeed = mVelX;
			if (IsMovingAtChilledSpeed())
			{
				aSpeed *= CHILLED_SPEED_FACTOR;
			}

			if (IsWalkingBackwards())
			{
				mPosX += aSpeed;
			}
			else
			{
				mPosX -= aSpeed;
			}
		}
	}
}

Plant* Zombie::IsStandingOnSpikeweed()
{
	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
		return nullptr;

	Rect aZombieRect = GetZombieRect();

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow == mRow && aPlant->IsSpiky() && !aPlant->NotOnGround() && (!mOnHighGround || aPlant->IsOnHighGround()))
		{
			Rect aPlantAttackRect = aPlant->GetPlantAttackRect(PlantWeapon::WEAPON_PRIMARY);
			if (GetRectOverlap(aPlantAttackRect, aZombieRect) > 0)
			{
				return aPlant;
			}
		}
	}

	return nullptr;
}

void Zombie::CheckForZombieStep()
{
	if ((mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT) && !mFlatTires && !mMindControlled)
	{
		CheckSquish(ZombieAttackType::ATTACKTYPE_DRIVE_OVER);
	}
}

void Zombie::UpdateZombiePosition()
{
	if (mZombieType == ZombieType::ZOMBIE_BUNGEE || mZombieType == ZombieType::ZOMBIE_BOSS ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE || mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
		return;

	UpdateZombieWalking();
	CheckForZombieStep();

	if (mBlowingAway)
	{
		mPosX += 10.0f;
		if (mX > 850)
		{
			DieWithLoot();
			return;
		}
	}

	if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL)
	{
		float aDesiredY = GetPosYBasedOnRow(mRow);
		if (mPosY < aDesiredY)
		{
			mPosY += std::min(aDesiredY - mPosY, 1.0f);
		}
		else if (mPosY > aDesiredY)
		{
			mPosY -= std::min(mPosY - aDesiredY, 1.0f);
		}
	}
}

bool Zombie::IsOnBoard()
{
	if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE || mFromWave == Zombie::ZOMBIE_WAVE_UI)
	{
		return false;
	}

	PVZP_ASSERT(mBoard);
	return true;
}

void Zombie::UpdateBurn()
{
	mPhaseCounter--;
	if (mPhaseCounter == 0)
	{
		DieWithLoot();
	}
}

void Zombie::Update()
{
	PVZP_ASSERT(!mDead);

	mZombieAge++;
	bool doUpdate = false;
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO && mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		doUpdate = true;
	}
	else if (IsOnBoard() && mBoard->mCutScene->ShouldRunUpsellBoard())
	{
		doUpdate = true;
	}
	else if (mApp->mGameScene == GameScenes::SCENE_PLAYING || !IsOnBoard() || mFromWave == Zombie::ZOMBIE_WAVE_WINNER)
	{
		doUpdate = true;
	}

	if (doUpdate)
	{
		if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
		{
			UpdateBurn();
		}
		else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
		{
			UpdateMowered();
		}
		else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
		{
			UpdateDeath();
			UpdateZombieWalking();
		}
		else
		{
			if (mPhaseCounter > 0 && !IsImmobilizied())
			{
				mPhaseCounter--;
			}

			if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON)
			{
				if (mBoard->mCutScene->ShowZombieWalking())
				{
					UpdateZombieChimney();
					UpdateZombieWalking();

				}
			}
			else if (IsOnBoard())
			{
				UpdatePlaying();
			}

			if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
			{
				UpdateZombieBungee();
			}
			if (mZombieType == ZombieType::ZOMBIE_POGO)
			{
				UpdateZombiePogo();
			}

			Animate();
		}

		mJustGotShotCounter--;
		if (mShieldJustGotShotCounter > 0)
		{
			mShieldJustGotShotCounter--;
		}
		if (mShieldRecoilCounter > 0)
		{
			mShieldRecoilCounter--;
		}
		if (mZombieFade > 0)
		{
			mZombieFade--;
			if (mZombieFade == 0)
			{
				DieWithLoot(); // MY MOD: shot zombies end here, so the newspaper grave works for them too
			}
		}

		mX = static_cast<int>(mPosX);
		mY = static_cast<int>(mPosY);

		AttachmentUpdateAndMove(mAttachmentID, mPosX, mPosY);
		UpdateReanim();
	}
}

void Zombie::UpdateClimbingLadder()
{
	float aDistOffGround = mAltitude;
	if (mOnHighGround)
	{
		aDistOffGround -= HIGH_GROUND_HEIGHT;
	}
	int aLadderOriginX = mBoard->PixelToGridXKeepOnBoard(mX + 5 + aDistOffGround * 0.5f, mY);
	if (mBoard->GetLadderAt(aLadderOriginX, mRow) == nullptr)
	{
		mZombieHeight = ZombieHeight::HEIGHT_FALLING;
		return;
	}

	float aClimbBoost = ModDifficulty(mApp) == 3 ? 4.0f : 1.0f; // MY MOD
	mAltitude += 0.8f * aClimbBoost;
	if (mVelX < 0.5f)
	{
		mPosX -= 0.5f * aClimbBoost;
	}

	float aTargetHeight = 90.0f;
	if (mOnHighGround)
	{
		aTargetHeight += HIGH_GROUND_HEIGHT;
	}
	if (mAltitude >= aTargetHeight)
	{
		mZombieHeight = ZombieHeight::HEIGHT_FALLING;
	}
}

void Zombie::UpdateActions()
{
	if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER)
	{
		UpdateClimbingLadder();
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
	{
		UpdateZombiquarium();
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL || mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mInPool)
	{
		UpdateZombiePool();
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND || mZombieHeight == ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND)
	{
		UpdateZombieHighGround();
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_FALLING)
	{
		UpdateZombieFalling();
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY)
	{
		UpdateZombieChimney();
	}

	if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
	{
		UpdateZombiePolevaulter();
	}
	if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		UpdateZombieCatapult();
	}
	if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
	{
		UpdateZombieDolphinRider();
	}
	if (Zombie::IsSnorkelType(mZombieType))
	{
		UpdateZombieSnorkel();
	}
	if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		UpdateZombieFlyer();
	}
	if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
	{
		UpdateZombieNewspaper();
	}
	if (mZombieType == ZombieType::ZOMBIE_DIGGER)
	{
		UpdateZombieDigger();
	}
	if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
	{
		UpdateZombieJackInTheBox();
	}
	if (Zombie::IsGargType(mZombieType))
	{
		UpdateZombieGargantuar();
	}
	if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
	{
		UpdateZombieBobsled();
	}
	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		UpdateZamboni();
	}
	if (mZombieType == ZombieType::ZOMBIE_LADDER || (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD && !ModHasTorch())) // MY MOD
	{
		UpdateLadder();
	}
	if (mZombieType == ZombieType::ZOMBIE_YETI)
	{
		UpdateYeti();
	}
	if (mZombieType == ZombieType::ZOMBIE_DANCER)
	{
		UpdateZombieDancer();
	}
	if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		UpdateZombieBackupDancer();
	}
	if (mZombieType == ZombieType::ZOMBIE_IMP || mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
		mZombiePhase == ZombiePhase::PHASE_IMP_LANDING)
	{
		UpdateZombieImp();
	}
	if (mZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD || mZombieType == ZombieType::ZOMBIE_FUMESHROOM_HEAD ||
		mZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD)
	{
		UpdateModHead();
	}
	ModUpdateSpecial(); // MY MOD
	if (mZombieType == ZombieType::ZOMBIE_ICESHROOM_HEAD)
	{
		UpdateZombieIceShroomHead();
	}
	if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_SNOWPEA_HEAD)
	{
		UpdateZombiePeaHead();
	}
	if (mZombieType == ZombieType::ZOMBIE_BOBSLED && mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL && ModShooterHead())
	{
		UpdateZombiePeaHead();
	}
	// MY MOD: on difficulty 3, a Snorkel zombie alive for 20 seconds calls a pool ambush, once
	if (mZombieType == ZombieType::ZOMBIE_SNORKEL && mTargetCol != 777 && mZombieAge >= 2000 && ModDifficulty(mApp) == 3 &&
		mHasHead && !mMindControlled && !IsDeadOrDying() && mFromWave != Zombie::ZOMBIE_WAVE_WINNER &&
		mBoard->StageHasPool() && mBoard->mIceTrapCounter == 0)
	{
		mTargetCol = 777;
		mBoard->SpawnZombiesFromPool();
	}
	if (mZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD)
	{
		UpdateZombieJalapenoHead();
	}
	if (mZombieType == ZombieType::ZOMBIE_GATLING_HEAD)
	{
		UpdateZombieGatlingHead();
	}
	if (mZombieType == ZombieType::ZOMBIE_FLAG)
	{
		Reanimation* aHead = ModShooterHead();
		if (aHead && aHead->mReanimationType == ReanimationType::REANIM_GATLINGPEA)
			UpdateZombieGatlingHead();
		else if (aHead)
			UpdateZombiePeaHead();
	}
	if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD)
	{
		UpdateZombieSquashHead();
	}
}

void Zombie::CheckForBoardEdge()
{
	if (IsWalkingBackwards() && mPosX > 850.0f)
	{
		DieNoLoot();
		return;
	}

	int aEdgeX = BOARD_EDGE;
	if (Zombie::IsGargType(mZombieType) || mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
	{
		aEdgeX = -150;
	}
	else if (mZombieType == ZombieType::ZOMBIE_CATAPULT || Zombie::IsFootballType(mZombieType) || mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		aEdgeX = -175;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER || mZombieType == ZombieType::ZOMBIE_DANCER || Zombie::IsSnorkelType(mZombieType))
	{
		aEdgeX = -130;
	}

	if (mX <= aEdgeX && mHasHead)
	{
		if (mApp->IsIZombieLevel() || mApp->mGameMode == GameMode::GAMEMODE_PUZZLE_SANDBOX) // MY MOD: nothing is lost in the sandbox
		{
			DieNoLoot();
		}
		else
		{
			mBoard->ZombiesWon(this);
		}
	}
	if (mX <= aEdgeX + 70 && !mHasHead)
	{
		TakeDamage(1800, 9U);
	}
}

void Zombie::UpdatePlaying()
{
	PVZP_ASSERT(mBodyHealth > 0 || mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING);

	mGroanCounter--;
	int aZombiesCount = mBoard->mZombies.mSize;
	if (mGroanCounter == 0 && Rand(aZombiesCount) == 0 && mHasHead && mZombieType != ZombieType::ZOMBIE_BOSS && !mBoard->HasLevelAwardDropped())
	{
		float aPitch = 0.0f;
		if (mApp->IsLittleTroubleLevel())
		{
			aPitch = RandRangeFloat(40.0f, 50.0f);
		}

		if (mZombieType == ZombieType::ZOMBIE_GARGANTUAR)
		{
			mApp->PlayFoley(FoleyType::FOLEY_LOW_GROAN);
		}
		else if (mVariant)
		{
			mApp->PlayFoleyPitch(FoleyType::FOLEY_BRAINS, aPitch);
		}
		else if (mApp->mSukhbirMode)
		{
			mApp->PlayFoleyPitch(FoleyType::FOLEY_SUKHBIR, aPitch);
		}
		else
		{
			mApp->PlayFoleyPitch(FoleyType::FOLEY_GROAN, aPitch);
		}

		mGroanCounter = Rand(1000) + 500;
	}

	if (mIceTrapCounter > 0)
	{
		mIceTrapCounter--;
		if (mIceTrapCounter == 0)
		{
			RemoveIceTrap();
			AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
		}
	}
	if (mChilledCounter > 0)
	{
		mChilledCounter--;
		if (mChilledCounter == 0)
		{
			UpdateAnimSpeed();
		}
	}
	if (mButteredCounter > 0)
	{
		mButteredCounter--;
		if (mButteredCounter == 0)
		{
			RemoveButter();
		}
	}

	if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
	{
		UpdateZombieRiseFromGrave();
		return;
	}

	// MY MOD: the football zombie hands out a helmet every 10 seconds he is on the lawn
	if (Zombie::IsFootballType(mZombieType) && mHasHead && !mMindControlled && !IsDeadOrDying() &&
		!IsImmobilizied() && mPosX <= 780.0f && mFromWave != Zombie::ZOMBIE_WAVE_WINNER && !mApp->IsIZombieLevel())
	{
		int aDifficulty = ModDifficulty(mApp);
		if (++mModHelmetTimer >= (aDifficulty == 1 ? 1500 : 1000))
		{
			mModHelmetTimer = 0;
			ModCallHelmet();
		}
		// difficulty 3: after 25 seconds he brings on a team mate, once
		if (aDifficulty >= 3 && ++mModAliveTimer == 2500)
			mBoard->AddZombie(ZombieType::ZOMBIE_FOOTBALL, mFromWave);
	}
	if (!Zombie::IsFootballType(mZombieType) && mHelmType == HelmType::HELMTYPE_FOOTBALL)
		ModHelmetOffset(mApp); // loads the helmet art (needed after loading a saved game)

	if (!IsImmobilizied())
	{
		UpdateActions();
		UpdateZombiePosition();
		CheckIfPreyCaught();
		CheckForPool();
		CheckForHighGround();
		CheckForBoardEdge();
	}

	if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		UpdateBoss();
	}

	if (!IsDeadOrDying() && mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
	{
		bool isDying = !mHasHead;
		if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
		{
			if (mBodyHealth < 200)
			{
				isDying = true;
			}
		}

		if (isDying)
		{
			int aDamage = 1;
			if (mZombieType == ZombieType::ZOMBIE_YETI)
			{
				aDamage = 10;
			}
			if (mBodyMaxHealth >= 500)
			{
				aDamage = 3;
			}

			if (Rand(5) == 0)
			{
				TakeDamage(aDamage, 9U);
			}
		}
	}
}

bool Zombie::HasYuckyFaceImage()
{
	if (mBoard->mFutureMode)
		return false;

	return
		mZombieType == ZombieType::ZOMBIE_NORMAL ||
		mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE ||
		mZombieType == ZombieType::ZOMBIE_PAIL ||
		mZombieType == ZombieType::ZOMBIE_FLAG ||
		mZombieType == ZombieType::ZOMBIE_DOOR ||
		mZombieType == ZombieType::ZOMBIE_DUCKY_TUBE ||
		mZombieType == ZombieType::ZOMBIE_DANCER ||
		mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER ||
		mZombieType == ZombieType::ZOMBIE_NEWSPAPER ||
		mZombieType == ZombieType::ZOMBIE_POLEVAULTER;
}

void Zombie::ShowYuckyFace(bool theShow)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	if (HasYuckyFaceImage())
	{
		if (theShow)
		{
			aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_HEAD_GROSSOUT);
			aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_HIDDEN);
			aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_HIDDEN);
			aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_HIDDEN);
		}
		else if (mHasHead)
		{
			aBodyReanim->SetImageOverride("anim_head1", nullptr);
			aBodyReanim->AssignRenderGroupToTrack("anim_head2", RENDER_GROUP_NORMAL);
			aBodyReanim->AssignRenderGroupToTrack("anim_head_jaw", RENDER_GROUP_NORMAL);
			if (mVariant)
			{
				aBodyReanim->AssignRenderGroupToTrack("anim_tongue", RENDER_GROUP_NORMAL);
			}
		}
	}
}

void Zombie::UpdateYuckyFace()
{
	mYuckyFaceCounter++;
	if (mYuckyFaceCounter > 20 && mYuckyFaceCounter < 170 && !HasYuckyFaceImage())
	{
		StopEating();
		mYuckyFaceCounter = 170;
		if (mBoard->CountZombiesOnScreen() <= 5 && mHasHead)
		{
			mApp->PlayFoley(FoleyType::FOLEY_YUCK);
		}
		else if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead && Rand(2) == 0)
		{
			mApp->PlayFoley(FoleyType::FOLEY_YUCK);
		}
	}

	if (mYuckyFaceCounter > 270)
	{
		ShowYuckyFace(false);
		mYuckyFace = false;
		mYuckyFaceCounter = 0;
		return;
	}

	if (mYuckyFaceCounter == 70)
	{
		StopEating();
		ShowYuckyFace(true);
		if (mBoard->CountZombiesOnScreen() <= 5 && mHasHead)
		{
			mApp->PlayFoley(FoleyType::FOLEY_YUCK);
		}
		else if (mBoard->CountZombiesOnScreen() <= 10 && mHasHead && Rand(2) == 0)
		{
			mApp->PlayFoley(FoleyType::FOLEY_YUCK);
		}
	}
	if (mYuckyFaceCounter == 170)
	{
		StartWalkAnim(20);

		bool aCanGoUp = true;
		bool aCanGoDown = true;
		bool aIsPool = mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL;
		if (!mBoard->RowCanHaveZombies(mRow - 1))
		{
			aCanGoUp = false;
		}
		else if (mBoard->mPlantRow[mRow - 1] == PlantRowType::PLANTROW_POOL && !aIsPool)
		{
			aCanGoUp = false;
		}
		else if (mBoard->mPlantRow[mRow - 1] != PlantRowType::PLANTROW_POOL && aIsPool)
		{
			aCanGoUp = false;
		}
		if (!mBoard->RowCanHaveZombies(mRow + 1))
		{
			aCanGoDown = false;
		}
		else if (mBoard->mPlantRow[mRow + 1] == PlantRowType::PLANTROW_POOL && !aIsPool)
		{
			aCanGoDown = false;
		}
		else if (mBoard->mPlantRow[mRow + 1] != PlantRowType::PLANTROW_POOL && aIsPool)
		{
			aCanGoDown = false;
		}

		if (aCanGoDown && !aCanGoUp)
		{
			SetRow(mRow + 1);
		}
		else if (!aCanGoDown && aCanGoUp)
		{
			SetRow(mRow - 1);
		}
		else if (aCanGoDown && aCanGoUp)
		{
			SetRow((Rand(2) == 0) ? (mRow + 1) : (mRow - 1));
		}
		else
		{
			PVZP_ASSERT(false);
		}
	}
}

void Zombie::AnimateChewSound()
{
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
		return;

	Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
	if (aPlant)
	{
		if (aPlant->mSeedType == SeedType::SEED_HYPNOSHROOM && !aPlant->mIsAsleep && aPlant->ModIsRed()) // MY MOD
		{
			ModRedHypno(aPlant);
		}
		else if (aPlant->mSeedType == SeedType::SEED_HYPNOSHROOM && !aPlant->mIsAsleep)
		{
			mApp->PlayFoley(FoleyType::FOLEY_FLOOP);
			aPlant->Die();

			StartMindControlled();
			mApp->AddPvzpParticle(mPosX + 60.0f, mPosY + 40.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MIND_CONTROL);
			TrySpawnLevelAward();

			mVelX = 0.17f;
			mAnimTicksPerFrame = 18;
			UpdateAnimSpeed();
		}
		else if (aPlant->mSeedType == SeedType::SEED_GARLIC)
		{
			if (!mYuckyFace)
			{
				mYuckyFace = true;
				mYuckyFaceCounter = 0;
				UpdateAnimSpeed();
				mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
			}
		}
		else
		{
			if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT || aPlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
			{
				mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
			}
			else
			{
				mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
			}
		}
	}
	else
	{
		if (mMindControlled)
		{
			mApp->PlayFoley(FoleyType::FOLEY_CHOMP_SOFT);
		}
		else
		{
			mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
		}
	}
}

void Zombie::AnimateChewEffect()
{
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT)
		return;

	if (mApp->IsIZombieLevel())
	{
		GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
		if (aBrain)
		{
			aBrain->mTransparentCounter = std::max(aBrain->mTransparentCounter, 25);
			return;
		}
	}

	Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
	if (aPlant)
	{
		if (aPlant->mSeedType == SeedType::SEED_WALLNUT || aPlant->mSeedType == SeedType::SEED_TALLNUT)
		{
			int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PROJECTILE, mRow, 0);
			ZombieDrawPosition aDrawPos;
			GetDrawPos(aDrawPos);

			float aPosX = mPosX + 37.0f;
			float aPosY = mPosY + 40.0f + aDrawPos.mBodyY;
			if (Zombie::IsSnorkelType(mZombieType) || mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
			{
				aPosX -= 7.0f;
				aPosY += 70.0f;
			}
			else if (IsWalkingBackwards())
			{
				aPosX += 47.0f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
			{
				aPosY += 47.0f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_IMP)
			{
				aPosX += 24.0f;
				aPosY += 40.0f;
			}

			mApp->AddPvzpParticle(aPosX, aPosY, aRenderOrder, ParticleEffect::PARTICLE_WALLNUT_EAT_SMALL);
		}

		aPlant->mEatenFlashCountdown = std::max(aPlant->mEatenFlashCountdown, 25);
	}
}

void Zombie::Animate()
{
	mPrevFrame = mFrame;
	if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
		mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
		IsImmobilizied())
		return;

	mAnimCounter++;
	if (mYuckyFace)
	{
		UpdateYuckyFace();
	}

	if (mIsEating && mHasHead)
	{
		int aFrameLength = 6;
		if (mChilledCounter > 0)
		{
			aFrameLength = 12;
		}
		if (mAnimCounter >= mAnimFrames * aFrameLength)
		{
			mAnimCounter = aFrameLength;
		}
		mFrame = mAnimCounter / aFrameLength;

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim)
		{
			float aLeftHandTime = 0.14f;
			float aRightHandTime = 0.68f;
			if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
			{
				aLeftHandTime = 0.38f;
				aRightHandTime = 0.8f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER || mZombieType == ZombieType::ZOMBIE_LADDER)
			{
				aLeftHandTime = 0.42f;
				aRightHandTime = 0.42f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
			{
				aLeftHandTime = 0.53f;
				aRightHandTime = 0.53f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
			{
				aLeftHandTime = 0.33f;
				aRightHandTime = 0.83f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_IMP)
			{
				aLeftHandTime = 0.33f;
				aRightHandTime = 0.79f;
			}

			if (aBodyReanim->ShouldTriggerTimedEvent(aLeftHandTime) || aBodyReanim->ShouldTriggerTimedEvent(aRightHandTime))
			{
				AnimateChewSound();
				AnimateChewEffect();
			}
		}
		else
		{
			if (mAnimCounter == 4 * aFrameLength)
			{
				AnimateChewSound();
			}
			if (mAnimCounter == 7 * aFrameLength && !mMindControlled)
			{
				AnimateChewEffect();
			}
		}
	}
	else
	{
		if (mAnimCounter >= mAnimFrames * mAnimTicksPerFrame)
		{
			mAnimCounter = 0;
		}
		mFrame = mAnimCounter / mAnimTicksPerFrame;
	}
}

/*
void Zombie::DrawZombie(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
    switch (mZombieType)
    {
    case ZombieType::ZOMBIE_NORMAL:
    case ZombieType::ZOMBIE_FLAG:
    case ZombieType::ZOMBIE_TRAFFIC_CONE:
    case ZombieType::ZOMBIE_PAIL:
    case ZombieType::ZOMBIE_NEWSPAPER:
    case ZombieType::ZOMBIE_DOOR:
    case ZombieType::ZOMBIE_FOOTBALL:
    case ZombieType::ZOMBIE_GIGA_FOOTBALL:
    case ZombieType::ZOMBIE_DOLPHIN_RIDER:
    case ZombieType::ZOMBIE_LADDER:
    //case ZombieType::ZOMBIE_DOG_WALKER:
    //  DrawZombieWithParts(g, theDrawPos);
    //  break;

    //case ZombieType::ZOMBIE_DOG:
    //    DrawZombiePart(g, IMAGE_ZOMBIEDOG, mIsEating ? ZombieParts::PART_HEAD : ZombieParts::PARTS_BODY, mFrame, theDrawPos);
    //    break;

    //case ZombieType::ZOMBIE_PROPELLER:
    //    DrawZombiePart(g, IMAGE_PROPELLERZOMBIE, ZombieParts::PARTS_BODY, mFrame, theDrawPos);
    //    break;

    //case ZombieType::ZOMBIE_POLEVAULTER:
    //case ZombieType::ZOMBIE_DANCER:
    //case ZombieType::ZOMBIE_BACKUP_DANCER:
    //case ZombieType::ZOMBIE_DUCKY_TUBE:
    //case ZombieType::ZOMBIE_SNORKEL:
    //case ZombieType::ZOMBIE_ZAMBONI:
    //case ZombieType::ZOMBIE_BOBSLED:
    //case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
    //case ZombieType::ZOMBIE_BALLOON:
    //case ZombieType::ZOMBIE_DIGGER:
    //case ZombieType::ZOMBIE_POGO:
    //case ZombieType::ZOMBIE_YETI:
    //case ZombieType::ZOMBIE_BUNGEE:
    //case ZombieType::ZOMBIE_CATAPULT:
    //case ZombieType::ZOMBIE_GARGANTUAR:
    //case ZombieType::ZOMBIE_IMP:
    //case ZombieType::ZOMBIE_BOSS:
    //    PVZP_ASSERT(false);
    //    break;

    default:
        PVZP_ASSERT(false);
        break;
    }
}
*/

bool Zombie::IsWalkingBackwards()
{
	if (mMindControlled)
		return true;

	if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
	{
		if (mVelZ < 1.5707964f || mVelZ > 4.712389f)
		{
			return true;
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_DIGGER)
	{
		if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED || mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING)
		{
			return true;
		}
		else if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
		{
			return mHasObject;
		}

		return false;
	}

	return mZombieType == ZombieType::ZOMBIE_YETI && !mHasObject;
}

void Zombie::DrawZombiePart(Graphics* g, Image* theImage, int theFrame, int theRow, const ZombieDrawPosition& theDrawPos)
{
	// normally never called

	int aCelWidth = theImage->GetCelWidth();
	int aCelHeight = theImage->GetCelHeight();
	float anOffsetX = theDrawPos.mImageOffsetX;
	float anOffsetY = theDrawPos.mImageOffsetY + theDrawPos.mBodyY;
	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT)
	{
		anOffsetX -= 120.0f;
		anOffsetY -= 120.0f;
	}
	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
	{
		anOffsetY += 50.0f;
	}
	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		anOffsetY -= 19.0f;
	}

	float aDrawHeight = aCelHeight;
	if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
	{
		aDrawHeight = std::clamp(aCelHeight - theDrawPos.mClipHeight, 0.0f, static_cast<float>(aCelHeight));
	}

	int anAlpha = 255;
	if (mZombieFade >= 0)
	{
		anAlpha = std::clamp(255 * mZombieFade / 10, 0, 255);
		g->SetColorizeImages(true);
		g->SetColor(Color(255, 255, 255, anAlpha));
	}

	bool aMirror = false;
	if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN || mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_LEFT)
	{
		int aFrame = GetDancerFrame();
		if (!mIsEating && (aFrame == 12 || aFrame == 13 || aFrame == 14 || aFrame == 18 || aFrame == 19 || aFrame == 20))
		{
			aMirror = true;
			anOffsetX -= 30.0f;
		}
	}
	if (aMirror)
	{
		anOffsetX = -anOffsetX;
	}

	Rect aSrcRect(theFrame * aCelWidth, theRow * aCelHeight, aCelWidth, aDrawHeight);
	Rect aDestRect(anOffsetX, anOffsetY, aCelWidth, aDrawHeight);
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
	{
		if (mMindControlled)
		{
			aMirror = true;
		}

		g->SetColorizeImages(true);
		g->SetColor(Color::Black);
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
	}
	else if (mMindControlled)
	{
		aMirror = true;
		g->SetColorizeImages(true);
		Color aMincontrolledColor = ZOMBIE_MINDCONTROLLED_COLOR;
		aMincontrolledColor.mAlpha = anAlpha;
		g->SetColor(aMincontrolledColor);
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);

		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}
	else if (mChilledCounter > 0 || mIceTrapCounter > 0)
	{
		g->SetColorizeImages(true);
		g->SetColor(Color(35, 45, 180, anAlpha));
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);

		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}
	else
	{
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
	}

	if (mJustGotShotCounter > 0)
	{
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->SetColorizeImages(true);
		int aGrayness = mJustGotShotCounter * 10;
		g->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));
		g->DrawImageMirror(theImage, aDestRect, aSrcRect, aMirror);
		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}

	g->SetColorizeImages(false);
}


/*
void Zombie::DrawZombieHead(Graphics* g, const ZombieDrawPosition& theDrawPos, int theFrame)
{

    if (mYuckyFace)
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD_YUCKY, theDrawPos);
        return;
    }

    if (mIsEating)
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD_EATING, theDrawPos);

        if (mHelmHealth == 0)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, 5, ZombieParts::PART_HAIR, theDrawPos);
        }
    }
    else
    {
        DrawZombiePart(g, IMAGE_ZOMBIE, mFrame, ZombieParts::PART_HEAD, theDrawPos);

        if (mVariant)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, theFrame, ZombieParts::PART_TONGUE, theDrawPos);
        }

        if (mHelmHealth == 0)
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, theFrame, ZombieParts::PART_HAIR, theDrawPos);
        }
    }

}
*/

/*
void Zombie::DrawZombieWithParts(Graphics* g, const ZombieDrawPosition& theDrawPos)
{

    int aFrame = mIsEating ? 0 : mFrame;
    DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PARTS_BODY, theDrawPos);

    if (mHasArm && mBodyReanimID == ReanimationID::REANIMATIONID_NULL)
    {
        if (mZombiePhase == ZombiePhase::PHASE_WALKING_DOG && mHasHead)
        {
            ZombieDrawPosition theDrawPosLeash = theDrawPos;
            theDrawPosLeash.mImageOffsetX -= 14.0f;
            theDrawPosLeash.mImageOffsetY += 10.0f;
            DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_ARM_LEASH, theDrawPosLeash);
        }
        else
        {
            DrawZombiePart(g, IMAGE_ZOMBIE, aFrame, ZombieParts::PART_ARM, theDrawPos);
        }
    }

    if (mHasHead && mBodyReanimID == ReanimationID::REANIMATIONID_NULL)
    {
        DrawZombieHead(g, theDrawPos, aFrame);
    }

}
*/

void Zombie::UpdateReanim()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr || aBodyReanim->mDead)
		return;

	if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		if (GetBodyDamageIndex() == 2 || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
		{
			Reanimation* aReanim = mApp->ReanimationGet(mBodyReanimID);
			if (mSummonCounter != 0)  // Non-zero means the catapult still carries balls.
			{
				aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE_WITHBALL);
			}
			else
			{
				aReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE_DAMAGE);
			}
		}
		else if (mSummonCounter == 0)
		{
			aBodyReanim->SetImageOverride("Zombie_catapult_pole", IMAGE_REANIM_ZOMBIE_CATAPULT_POLE);
		}
	}

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	float anOffsetX = aDrawPos.mImageOffsetX + 15.0f;
	float anOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY - 28.0f + 20.0f;
	if ((mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT) && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED)
	{
		if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
		{
			float aShakeRange = PvzpAnimateCurveFloatTime(0.7f, 1.0f, aBodyReanim->mAnimTime, 0.0f, 1.0f, PvzpCurves::CURVE_EASE_OUT);
			anOffsetX += RandRangeFloat(-aShakeRange, aShakeRange);
			anOffsetY += RandRangeFloat(-aShakeRange, aShakeRange);
		}
		else if (mBodyHealth < 200)
		{
			anOffsetX += RandRangeFloat(-1.0f, 1.0f);
			anOffsetY += RandRangeFloat(-1.0f, 1.0f);
		}
	}
	if (Zombie::IsFootballType(mZombieType) && mScaleZombie < 1.0f)
	{
		anOffsetY += 20.0f - mScaleZombie * 20.0f;
	}

	bool anOpposite = false;
	if (IsWalkingBackwards())
	{
		anOpposite = true;
	}
	if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		anOpposite = false;

		if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
		{
			if (!mIsEating)
			{
				anOpposite = true;
			}
		}

		if (mMindControlled)
		{
			anOpposite = !anOpposite;
		}
	}
	if (anOpposite)
	{
		anOffsetX += 90.0f * mScaleZombie;
	}

	aBodyReanim->mOverlayMatrix.m10 = 0.0f;
	aBodyReanim->mOverlayMatrix.m20 = 0.0f;
	aBodyReanim->mOverlayMatrix.m11 = 0.0f;
	aBodyReanim->mOverlayMatrix.m21 = 0.0f;
	aBodyReanim->OverrideScale(mScaleZombie, mScaleZombie);
	aBodyReanim->SetPosition(anOffsetX + 30.0f - mScaleZombie * 30.0f, anOffsetY + 120.0f - mScaleZombie * 120.0f);
	if (anOpposite)
	{
		aBodyReanim->mOverlayMatrix.m00 = -mScaleZombie;
	}

	Reanimation* aMoweredReanim = mApp->ReanimationTryToGet(mMoweredReanimID);
	if (aMoweredReanim)
	{
		aMoweredReanim->Update();

		SexyTransform2D aOverlayMatrix;
		aMoweredReanim->GetAttachmentOverlayMatrix(0, aOverlayMatrix);
		aOverlayMatrix.m00 *= aBodyReanim->mOverlayMatrix.m00;
		aOverlayMatrix.m10 *= aBodyReanim->mOverlayMatrix.m00;
		aOverlayMatrix.m01 *= aBodyReanim->mOverlayMatrix.m11;
		aOverlayMatrix.m11 *= aBodyReanim->mOverlayMatrix.m11;
		aOverlayMatrix.m02 *= aBodyReanim->mOverlayMatrix.m00;
		aOverlayMatrix.m12 *= aBodyReanim->mOverlayMatrix.m11;
		aOverlayMatrix.m02 += aBodyReanim->mOverlayMatrix.m11;
		aOverlayMatrix.m12 += aBodyReanim->mOverlayMatrix.m12;
		aBodyReanim->mOverlayMatrix = aOverlayMatrix;
	}

	aBodyReanim->Update();
	aBodyReanim->PropogateColorToAttachments();
}

void Zombie::DrawBobsledReanim(Graphics* g, const ZombieDrawPosition& theDrawPos, bool theBeforeZombie)
{
	int aPosition = GetBobsledPosition();
	bool aDrawFront = false;
	bool aDrawBack = false;
	Zombie* aZombieLeader;
	if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
	{
		aZombieLeader = this;
	}
	else
	{
		if (aPosition == -1)
		{
			return;
		}
		if (aPosition == 0)
		{
			aZombieLeader = this;
		}
		else
		{
			aZombieLeader = mBoard->ZombieGet(mRelatedZombieID);
		}
	}

	if (mFromWave == Zombie::ZOMBIE_WAVE_CUTSCENE)
	{
		if (theBeforeZombie)  // seed-picker cutscene: draw sled back, zombie, then sled front
		{
			aDrawBack = true;
		}
		else
		{
			aDrawFront = true;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
	{
		if (aPosition == 0 && !theBeforeZombie)  // crashed: draw sled back and front after the leader zombie
		{
			aDrawFront = true;
			aDrawBack = true;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
	{
		if (aPosition == 2 && theBeforeZombie)  // sliding or burned: draw sled back and front before the 2nd zombie
		{
			aDrawFront = true;
			aDrawBack = true;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aBodyReanim->mAnimTime < 0.5f)  // while airborne: draw sled back and front before the 2nd zombie
		{
			if (aPosition == 2 && theBeforeZombie)
			{
				aDrawFront = true;
				aDrawBack = true;
			}
		}
		else if (aPosition == 0 && !theBeforeZombie)  // once boarded: draw sled front after the leader zombie
		{
			aDrawFront = true;
		}
		else if (aPosition == 3 && theBeforeZombie)  // once boarded: draw sled back before the last zombie
		{
			aDrawBack = true;
		}
	}

	float aOffsetX = aZombieLeader->mPosX + theDrawPos.mImageOffsetX - mPosX - 76.0f;
	float aOffsetY = 15.0f;
	int aBobsledDamageStatus;
	if (mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING)
	{
		aBobsledDamageStatus = 3;
		int aAlpha = PvzpAnimateCurve(30, 0, mPhaseCounter, 255, 0, PvzpCurves::CURVE_LINEAR);
		aOffsetX += (BOBSLED_CRASH_TIME - mPhaseCounter) * mVelX / ZOMBIE_LIMP_SPEED_FACTOR;  // rewind to the position where the crash started
		aOffsetX -= PvzpAnimateCurveFloat(BOBSLED_CRASH_TIME, 0, mPhaseCounter, 0.0f, 50.0f, PvzpCurves::CURVE_EASE_OUT);  // horizontal slide from the sled's momentum
		aOffsetY += PvzpAnimateCurveFloat(BOBSLED_CRASH_TIME, 75, mPhaseCounter, 5.0f, 10.0f, PvzpCurves::CURVE_LINEAR);
		if (aAlpha != 255)
		{
			g->SetColorizeImages(true);
			g->SetColor(Color(255, 255, 255, aAlpha));
		}
	}
	else
	{
		aBobsledDamageStatus = aZombieLeader->GetHelmDamageIndex();
	}

	Image* aImage;
	if (aBobsledDamageStatus == 0)
	{
		aImage = IMAGE_ZOMBIE_BOBSLED1;
	}
	else if (aBobsledDamageStatus == 1)
	{
		aImage = IMAGE_ZOMBIE_BOBSLED2;
	}
	else if (aBobsledDamageStatus == 2)
	{
		aImage = IMAGE_ZOMBIE_BOBSLED3;
	}
	else
	{
		aImage = IMAGE_ZOMBIE_BOBSLED4;
	}

	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
	{
		g->SetColorizeImages(true);
		g->SetColor(Color::Black);
	}

	if (aDrawBack && aBobsledDamageStatus != 3)
	{
		g->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, aOffsetX, aOffsetY);
	}
	if (aDrawFront)
	{
		g->DrawImageF(aImage, aOffsetX, aOffsetY);
	}

	if (aZombieLeader->mJustGotShotCounter > 0)
	{
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->SetColorizeImages(true);
		int aGrayness = aZombieLeader->mJustGotShotCounter * 10;
		g->SetColor(Color(aGrayness, aGrayness, aGrayness, 255));

		if (aDrawBack && aBobsledDamageStatus != 3)
		{
			g->DrawImageF(IMAGE_ZOMBIE_BOBSLED_INSIDE, aOffsetX, aOffsetY);
		}
		if (aDrawFront)
		{
			g->DrawImageF(aImage, aOffsetX, aOffsetY);
		}

		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
	}

	g->SetColorizeImages(false);
}

void Zombie::DrawBungeeReanim(Graphics* g)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	// float anOffsetY = theDrawPos.mBodyY + theDrawPos.mImageOffsetY + 14.0f;
	DrawBungeeCord(g, -22);
	aBodyReanim->Draw(g);

	Zombie* aDroppedZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
	if (aDroppedZombie)
	{
		Graphics aDropGraphics(*g);
		aDropGraphics.mTransY -= mAltitude;
		aDropGraphics.mTransX += aDroppedZombie->mPosX - mPosX;
		//aDropGraphics.Translate(aDroppedZombie->mPosX - mPosX, -mAltitude);

		ZombieDrawPosition aDroppedDrawPos;
		aDroppedZombie->GetDrawPos(aDroppedDrawPos);
		aDroppedZombie->DrawReanim(&aDropGraphics, aDroppedDrawPos, RENDER_GROUP_NORMAL);
	}
	else
	{
		Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(static_cast<unsigned int>(mTargetPlantID));
		if (aPlant)
		{
			Graphics aPlantGraphics(*g);
			aPlantGraphics.mTransY += 30.0f - mAltitude;
			if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
			{
				if (aPlant->mSeedType == SeedType::SEED_SPIKEWEED || aPlant->mSeedType == SeedType::SEED_SPIKEROCK)
				{
					aPlantGraphics.mTransY -= 34.0f;
				}
			}
			if (aPlant->mPlantCol <= 4 && mBoard->StageHasRoof())
			{
				aPlantGraphics.mTransY += 10;
			}

			aPlant->Draw(&aPlantGraphics);
		}
	}

	aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_ARMS);
}

void Zombie::DrawBungeeTarget(Graphics* g)
{
	if (!IsOnBoard() || mApp->IsFinalBossLevel())
		return;

	if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_HIT_OUCHY || mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
		return;

	if (mRelatedZombieID != ZombieID::ZOMBIEID_NULL)
		return;

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	float aTargetX = mX + 10.0f;
	float aTargetY = mY + 60.0f + aDrawPos.mBodyY + aDrawPos.mImageOffsetY;
	if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING || mZombiePhase == ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING)
	{
		aTargetX += PvzpAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, static_cast<int>(mAltitude), 30.0f, 0.0f, PvzpCurves::CURVE_LINEAR);
		aTargetY += PvzpAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT, BUNGEE_ZOMBIE_HEIGHT - 400, static_cast<int>(mAltitude), -600.0f, 0.0f, PvzpCurves::CURVE_LINEAR);
	}

	g->DrawImageF(IMAGE_BUNGEETARGET, aTargetX, aTargetY + mAltitude);
}

void Zombie::DrawDancerReanim(Graphics* g)
{
	Color aSpotLightColor;
	bool aDrawSpotLight = false;
	if (mZombiePhase != ZombiePhase::PHASE_DANCER_DANCING_IN && mZombiePhase != ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS &&
		mZombiePhase != ZombiePhase::PHASE_ZOMBIE_NORMAL && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mApp->mGameScene != GameScenes::SCENE_ZOMBIES_WON)
	{
		aDrawSpotLight = true;

		switch (mZombieAge >= 700 ? mZombieAge / 100 * 7 % 5 : 0)
		{
		case 0:
			aSpotLightColor = Color(250, 250, 160);
			break;
		case 1:
			aSpotLightColor = Color(114, 234, 170);
			break;
		case 2:
			aSpotLightColor = Color(216, 126, 202);
			break;
		case 3:
			aSpotLightColor = Color(90, 110, 140);
			break;
		case 4:
			aSpotLightColor = Color(240, 90, 130);
			break;
		}

		g->SetColorizeImages(true);
		g->SetColor(aSpotLightColor);
		PvzpDrawImageScaledF(g, IMAGE_SPOTLIGHT2, -30.0f, 60.0f, 4.0f, 4.0f);
		g->SetColorizeImages(false);
	}

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	aBodyReanim->Draw(g);

	if (aDrawSpotLight)
	{
		g->SetColorizeImages(true);
		g->SetColor(aSpotLightColor);
		PvzpDrawImageScaledF(g, IMAGE_SPOTLIGHT, -30.0f, -480.0f, 4.0f, 4.0f);
		g->SetColorizeImages(false);
	}
}

void Zombie::DrawReanim(Graphics* g, const ZombieDrawPosition& theDrawPos, int theBaseRenderGroup)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
	{
#ifdef PVZP_DEBUG
		PvzpLogLn("Missing zombie reanimation");
#endif
		return;
	}

	// MY MOD: the Gargantuar's telephone pole stays on top of the water instead of being cut off
	if (Zombie::IsGargType(mZombieType))
		ReanimIgnoreClipRect("Zombie_gargantuar_telephonepole", IsWaterThrower());

	if (theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
	{
		float aDrawHeight = 120.0f - theDrawPos.mClipHeight + 71.0f;
		if (IsWaterThrower()) // MY MOD: only cut off what is below the water
			g->SetClipRect(theDrawPos.mImageOffsetX - 300.0f, theDrawPos.mImageOffsetY - 580.0f, 800, 700);
		else
			g->SetClipRect(theDrawPos.mImageOffsetX - 200.0f, theDrawPos.mImageOffsetY + theDrawPos.mBodyY - 78.0f, 520, aDrawHeight);
	}

	int aFadeAlpha = 255;
	if (mZombieFade >= 0)
	{
		aFadeAlpha = std::clamp(255 * mZombieFade / 10, 0, 255);
	}

	Color aColorOverride(255, 255, 255, aFadeAlpha);
	Color aExtraAdditiveColor = Color::Black;
	bool aEnableExtraAdditiveDraw = false;
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
	{
		aColorOverride = Color(0, 0, 0, aFadeAlpha);
		aExtraAdditiveColor = Color::Black;
		aEnableExtraAdditiveDraw = false;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BOSS && mZombiePhase != ZombiePhase::PHASE_ZOMBIE_DYING && mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
	{
		int aGrayness = PvzpAnimateCurve(0, 39, mBoard->mMainCounter % 40, 155, 255, PvzpCurves::CURVE_BOUNCE);
		if (mChilledCounter > 0 || mIceTrapCounter > 0)
		{
			int aColdColor = PvzpAnimateCurve(0, 39, mBoard->mMainCounter % 40, 65, 75, PvzpCurves::CURVE_BOUNCE);
			aColorOverride = Color(aColdColor, aColdColor, aGrayness, aFadeAlpha);
		}
		else
		{
			aColorOverride = Color(aGrayness, aGrayness, aGrayness, aFadeAlpha);
		}

		aExtraAdditiveColor = Color::Black;
		aEnableExtraAdditiveDraw = false;
	}
	else if (mMindControlled)
	{
		aColorOverride = ZOMBIE_MINDCONTROLLED_COLOR;
		aColorOverride.mAlpha = aFadeAlpha;
		aExtraAdditiveColor = aColorOverride;
		aEnableExtraAdditiveDraw = true;
	}
	else if (mChilledCounter > 0 || mIceTrapCounter > 0)
	{
		aColorOverride = Color(35, 45, 180, aFadeAlpha);
		aExtraAdditiveColor = aColorOverride;
		aEnableExtraAdditiveDraw = true;
	}
	else if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM && mBodyHealth < 100)
	{
		aColorOverride = Color(100, 150, 25, aFadeAlpha);
		aExtraAdditiveColor = aColorOverride;
		aEnableExtraAdditiveDraw = true;
	}
	if (mJustGotShotCounter > 0 && !IsBobsledTeamWithSled())
	{
		int aGrayness = mJustGotShotCounter * 10;
		Color aHighlightColor(aGrayness, aGrayness, aGrayness, 255);
		aExtraAdditiveColor = ColorAdd(aHighlightColor, aExtraAdditiveColor);
		aEnableExtraAdditiveDraw = true;
	}
	aBodyReanim->mColorOverride = aColorOverride;
	aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
	aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;

	if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
	{
		DrawBobsledReanim(g, theDrawPos, true);
		aBodyReanim->DrawRenderGroup(g, theBaseRenderGroup);
		DrawBobsledReanim(g, theDrawPos, false);
	}
	else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		DrawBungeeReanim(g);
	}
	else if (mZombieType == ZombieType::ZOMBIE_DANCER)
	{
		DrawDancerReanim(g);
	}
	else
	{
		aBodyReanim->DrawRenderGroup(g, theBaseRenderGroup);
	}

	if (mShieldType != ShieldType::SHIELDTYPE_NONE)
	{
		if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
		{
			aBodyReanim->mColorOverride = Color(0, 0, 0, aFadeAlpha);
			aBodyReanim->mExtraAdditiveColor = Color::Black;
			aBodyReanim->mEnableExtraAdditiveDraw = false;
		}
		else if (mShieldJustGotShotCounter > 0)
		{
			int aGrayness = mShieldJustGotShotCounter * 10;
			aBodyReanim->mColorOverride = Color(aGrayness, aGrayness, aGrayness, aFadeAlpha);
			aBodyReanim->mExtraAdditiveColor = Color::White;
			aBodyReanim->mEnableExtraAdditiveDraw = true;
		}
		else
		{
			aBodyReanim->mColorOverride = Color(255, 255, 255, aFadeAlpha);
			aBodyReanim->mExtraAdditiveColor = Color::Black;
			aBodyReanim->mEnableExtraAdditiveDraw = false;
		}

		float aShieldHitOffset = 0.0f;
		if (mShieldRecoilCounter > 0)
		{
			aShieldHitOffset = PvzpAnimateCurveFloat(12, 0, mShieldRecoilCounter, 3.0f, 0.0f, PvzpCurves::CURVE_LINEAR);
		}

		g->mTransX += aShieldHitOffset;
		aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_SHIELD);
		g->mTransX -= aShieldHitOffset;
	}

	if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER || mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER)
	{
		aBodyReanim->mColorOverride = aColorOverride;
		aBodyReanim->mExtraAdditiveColor = aExtraAdditiveColor;
		aBodyReanim->mEnableExtraAdditiveDraw = aEnableExtraAdditiveDraw;
		aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_OVER_SHIELD);
	}

	if (mZombatarHeadReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		aBodyReanim->DrawRenderGroup(g, RENDER_GROUP_ZOMBATAR_HEAD);
	}

	// MY MOD: the Umbrella Leaf's canopy goes over the body. The big parts (the leaves) are
	// drawn a second time, and the small ones (the stem) stay underneath.
	if (mZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD && mHasHead)
	{
		Reanimation* aLeaf = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
		if (aLeaf)
		{
			int aTrackCount = aLeaf->mDefinition->mTracks.count;
			std::vector<int> aAreas(aTrackCount, 0);
			std::vector<int> aGroups(aTrackCount);
			int aBiggest = 0;
			for (int i = 0; i < aTrackCount; i++)
			{
				ReanimatorTransform aTransform;
				aLeaf->GetCurrentTransform(i, &aTransform);
				// the image is usually a small atlas handle rather than a real pointer
				ReanimAtlas* aAtlas = aLeaf->mDefinition->mReanimAtlas;
				ReanimAtlasImage* aPacked = aAtlas && aTransform.mImage ? aAtlas->GetEncodedReanimAtlas(aTransform.mImage) : nullptr;
				if (aPacked)
					aAreas[i] = aPacked->mWidth * aPacked->mHeight;
				else if (reinterpret_cast<uintptr_t>(aTransform.mImage) > 1000)
					aAreas[i] = aTransform.mImage->mWidth * aTransform.mImage->mHeight;
				aBiggest = std::max(aBiggest, aAreas[i]);
			}
			for (int i = 0; i < aTrackCount; i++)
			{
				aGroups[i] = aLeaf->mTrackInstances[i].mRenderGroup;
				if (aAreas[i] * 5 < aBiggest * 2) // under 40% of the biggest leaf
					aLeaf->mTrackInstances[i].mRenderGroup = RENDER_GROUP_HIDDEN;
			}
			bool aInWater = theDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT;
			Graphics aCanopy(*g);
			if (aInWater) // no top edge, but the water still hides what is below it
			{
				float aWaterLine = theDrawPos.mImageOffsetY + theDrawPos.mBodyY - 78.0f + 120.0f - theDrawPos.mClipHeight + 71.0f;
				aCanopy.SetClipRect(theDrawPos.mImageOffsetX - 300.0f, aWaterLine - 600.0f, 800, 600);
			}
			aLeaf->Draw(&aCanopy);
			for (int i = 0; i < aTrackCount; i++)
				aLeaf->mTrackInstances[i].mRenderGroup = aGroups[i];

			if (aInWater && aBodyReanim->TrackExists("Zombie_duckytube"))
			{
				constexpr int TUBE_ONLY_GROUP = 99;
				int aTube = aBodyReanim->FindTrackIndex("Zombie_duckytube");
				int aOldGroup = aBodyReanim->mTrackInstances[aTube].mRenderGroup;
				if (aOldGroup != RENDER_GROUP_HIDDEN)
				{
					aBodyReanim->mTrackInstances[aTube].mRenderGroup = TUBE_ONLY_GROUP;
					aBodyReanim->DrawRenderGroup(g, TUBE_ONLY_GROUP);
					aBodyReanim->mTrackInstances[aTube].mRenderGroup = aOldGroup;
				}
			}
		}
	}

	// MY MOD: cone or bucket on zombies whose animation doesn't come with one
	bool aCone = mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE &&
		(mZombieType == ZombieType::ZOMBIE_NEWSPAPER || !aBodyReanim->TrackExists("anim_cone"));
	bool aBucket = mHelmType == HelmType::HELMTYPE_PAIL && !aBodyReanim->TrackExists("anim_bucket");
	// the front bobsledder wears his cone on the sled too, before it becomes his armor
	bool aSledCone = mZombieType == ZombieType::ZOMBIE_BOBSLED && mTargetRow == 2 && mHelmType != HelmType::HELMTYPE_TRAFFIC_CONE &&
		(mZombiePhase == ZombiePhase::PHASE_BOBSLED_SLIDING || mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING ||
		 mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING);
	const char* aGearTrack = ModHeadTrack();
	if ((aCone || aBucket || aSledCone) && mHasHead && aGearTrack)
	{
		// During the gasp after losing his paper, a different head part is shown
		if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING && aBodyReanim->TrackExists("anim_head_look"))
			aGearTrack = "anim_head_look";

		int aDamage = aSledCone ? 0 : GetHelmDamageIndex();
		Image* aGear = aBucket ?
			(aDamage == 0 ? IMAGE_REANIM_ZOMBIE_BUCKET1 : aDamage == 1 ? IMAGE_REANIM_ZOMBIE_BUCKET2 : IMAGE_REANIM_ZOMBIE_BUCKET3) :
			(aDamage == 0 ? IMAGE_REANIM_ZOMBIE_CONE1 : aDamage == 1 ? IMAGE_REANIM_ZOMBIE_CONE2 : IMAGE_REANIM_ZOMBIE_CONE3);
		SexyTransform2D aMatrix;
		aBodyReanim->GetTrackMatrix(aBodyReanim->FindTrackIndex(aGearTrack), aMatrix);
		if (aGear)
		{
			g->SetColorizeImages(true);
			g->SetColor(aColorOverride);
			g->DrawImage(aGear, static_cast<int>(aMatrix.m02) + 6 - aGear->mWidth / 2,
				static_cast<int>(aMatrix.m12) - aGear->mHeight + (aBucket ? 8 : 2));
			g->SetColorizeImages(false);
		}
	}

	ModDrawSpecial(g, aColorOverride); // MY MOD

	// MY MOD: football helmet on a Helmet zombie
	if (!Zombie::IsFootballType(mZombieType) && mHelmType == HelmType::HELMTYPE_FOOTBALL && mHasHead &&
		ModHeadTrack())
	{
		int aDamage = GetHelmDamageIndex();
		Image* aHelmet = aDamage == 0 ? IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET :
			aDamage == 1 ? IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2 : IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3;
		if (aHelmet)
		{
			SexyVector2 aOffset = ModHelmetOffset(mApp);
			SexyTransform2D aMatrix;
			aBodyReanim->GetTrackMatrix(aBodyReanim->FindTrackIndex(ModHeadTrack()), aMatrix);
			g->SetColorizeImages(true);
			g->SetColor(aColorOverride); // fades and turns blue with the zombie
			g->DrawImage(aHelmet, static_cast<int>(aMatrix.m02 + aOffset.x) - aHelmet->mWidth / 2,
				static_cast<int>(aMatrix.m12 + aOffset.y) - aHelmet->mHeight / 2);
			g->SetColorizeImages(false);
		}
	}

	g->ClearClipRect();

	// MY MOD: the basic zombie's ducky tube, sized up for the Gargantuar
	if ((Zombie::IsGargType(mZombieType)) && (mModWaterLook || IsWaterThrower()) && !IsDeadOrDying() &&
		mZombiePhase != ZombiePhase::PHASE_ZOMBIE_BURNED && aBodyReanim->TrackExists("Zombie_gargantua_body1"))
	{
		SexyTransform2D aBodyMatrix;
		aBodyReanim->GetTrackMatrix(aBodyReanim->FindTrackIndex("Zombie_gargantua_body1"), aBodyMatrix);

		Reanimation aTube;
		aTube.ReanimationInitializeType(0.0f, 0.0f, ReanimationType::REANIM_ZOMBIE);
		aTube.SetFramesForLayer("anim_swim");
		aTube.AssignRenderGroupToPrefix("", RENDER_GROUP_HIDDEN);
		aTube.AssignRenderGroupToTrack("Zombie_duckytube", RENDER_GROUP_NORMAL);
		aTube.OverrideScale(2.0f, 1.8f);
		SexyTransform2D aMatrix;
		aTube.GetTrackMatrix(aTube.FindTrackIndex("Zombie_duckytube"), aMatrix);
		// keep the tube around his waist, moving with his body on land and in water
		aTube.SetPosition(aBodyMatrix.m02 - aMatrix.m02, aBodyMatrix.m12 + 72.0f - aMatrix.m12);
		aTube.mColorOverride = aColorOverride;
		aTube.DrawRenderGroup(g, RENDER_GROUP_NORMAL);
	}
}

int Zombie::GetHelmDamageIndex()
{
	if (mHelmHealth < mHelmMaxHealth / 3)
	{
		return 2;
	}

	if (mHelmHealth < mHelmMaxHealth * 2 / 3)
	{
		return 1;
	}

	return 0;
}

int Zombie::GetBodyDamageIndex()
{
	if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		if (mBodyHealth < mBodyMaxHealth / 2)
		{
			return 2;
		}

		if (mBodyHealth < mBodyMaxHealth * 4 / 5)
		{
			return 1;
		}

		return 0;
	}
	else
	{
		if (mBodyHealth < mBodyMaxHealth / 3)
		{
			return 2;
		}

		if (mBodyHealth < mBodyMaxHealth * 2 / 3)
		{
			return 1;
		}

		return 0;
	}
}

int Zombie::GetShieldDamageIndex()
{
	if (mShieldHealth < mShieldMaxHealth / 3)
	{
		return 2;
	}

	if (mShieldHealth < mShieldMaxHealth * 2 / 3)
	{
		return 1;
	}

	return 0;
}

void Zombie::DrawBungeeCord(Graphics* g, int theOffsetX)
{
	int aCordCelHeight = IMAGE_BUNGEECORD->GetCelHeight() * mScaleZombie;
	float aPosX, aPosY;
	GetTrackPosition("Zombie_bungi_body", aPosX, aPosY);

	bool aSetClip = false;
	if (IsOnBoard() && mApp->IsFinalBossLevel())
	{
		Zombie* aBoss = mBoard->GetBossZombie();

		int aClipAmount = 55;
		if (aBoss->mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE)
		{
			Reanimation* aBossReanim = mApp->ReanimationGet(aBoss->mBodyReanimID);
			aClipAmount = PvzpAnimateCurveFloatTime(0.0f, 0.2f, aBossReanim->mAnimTime, 55.0f, 0.0f, PvzpCurves::CURVE_LINEAR);
		}

		if (mTargetCol > aBoss->mTargetCol)
		{
			g->SetClipRect(Rect(-g->mTransX, aClipAmount - g->mTransY, BOARD_WIDTH, BOARD_HEIGHT));
			aSetClip = true;
		}
	}

	for (float y = aPosY - aCordCelHeight; y > -aCordCelHeight; y -= aCordCelHeight)
	{
		PvzpDrawImageScaledF(g, IMAGE_BUNGEECORD, theOffsetX + 61.0f - 4.0f / mScaleZombie, y - mPosY, mScaleZombie, mScaleZombie);
	}

	if (aSetClip)
	{
		g->ClearClipRect();
	}
}

void Zombie::GetDrawPos(ZombieDrawPosition& theDrawPos)
{
	theDrawPos.mImageOffsetX = mPosX - mX;
	theDrawPos.mImageOffsetY = mPosY - mY;

	if (mIsEating)
	{
		theDrawPos.mHeadX = 47;
		theDrawPos.mHeadY = 4;
	}
	else
	{
		switch (mFrame)
		{
		case 0:
			theDrawPos.mHeadX = 50;
			theDrawPos.mHeadY = 2;
			break;
		case 1:
			theDrawPos.mHeadX = 49;
			theDrawPos.mHeadY = 1;
			break;
		case 2:
			theDrawPos.mHeadX = 49;
			theDrawPos.mHeadY = 2;
			break;
		case 3:
			theDrawPos.mHeadX = 48;
			theDrawPos.mHeadY = 4;
			break;
		case 4:
			theDrawPos.mHeadX = 48;
			theDrawPos.mHeadY = 5;
			break;
		case 5:
			theDrawPos.mHeadX = 48;
			theDrawPos.mHeadY = 4;
			break;
		case 6:
			theDrawPos.mHeadX = 48;
			theDrawPos.mHeadY = 2;
			break;
		case 7:
			theDrawPos.mHeadX = 49;
			theDrawPos.mHeadY = 1;
			break;
		case 8:
			theDrawPos.mHeadX = 49;
			theDrawPos.mHeadY = 2;
			break;
		case 9:
			theDrawPos.mHeadX = 50;
			theDrawPos.mHeadY = 4;
			break;
		case 10:
			theDrawPos.mHeadX = 50;
			theDrawPos.mHeadY = 5;
			break;
		default:
			theDrawPos.mHeadX = 50;
			theDrawPos.mHeadY = 4;
			break;
		}
	}

	theDrawPos.mArmY = theDrawPos.mHeadY / 2;

	switch (mZombieType)
	{
	case ZombieType::ZOMBIE_FOOTBALL:
	case ZombieType::ZOMBIE_GIGA_FOOTBALL:
		theDrawPos.mImageOffsetY -= 16.0f;
		break;
	case ZombieType::ZOMBIE_YETI:
		theDrawPos.mImageOffsetY -= 20.0f;
		break;
	case ZombieType::ZOMBIE_CATAPULT:
		theDrawPos.mImageOffsetX -= 25.0f;
		theDrawPos.mImageOffsetY -= 18.0f;
		break;
	case ZombieType::ZOMBIE_POGO:
		theDrawPos.mImageOffsetY += 16.0f;
		break;
	case ZombieType::ZOMBIE_BALLOON:
		theDrawPos.mImageOffsetY += 17.0f;
		break;
	case ZombieType::ZOMBIE_POLEVAULTER:
		theDrawPos.mImageOffsetX -= 6.0f;
		theDrawPos.mImageOffsetY -= 11.0f;
		break;
	case ZombieType::ZOMBIE_ZAMBONI:
		theDrawPos.mImageOffsetX += 68.0f;
		theDrawPos.mImageOffsetY -= 23.0f;
		break;
	case ZombieType::ZOMBIE_GARGANTUAR:
	case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
	case ZombieType::ZOMBIE_TALLNUT_GARGANTUAR:
		theDrawPos.mImageOffsetY -= 8.0f;
		break;
	case ZombieType::ZOMBIE_BOBSLED:
		theDrawPos.mImageOffsetY -= 12.0f;
		break;
	default:
		break;
	}

	if (mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE)
	{
		theDrawPos.mBodyY = -mAltitude;

		if (mInPool)
		{
			theDrawPos.mClipHeight = theDrawPos.mBodyY;
		}
		else
		{
			float aHeightLimit = std::min(mPhaseCounter, 40);
			theDrawPos.mClipHeight = theDrawPos.mBodyY + aHeightLimit;
		}

		if (IsOnHighGround())
		{
			theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
		}

		return;
	}

	if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
	{
		theDrawPos.mBodyY = -mAltitude;
		theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

		if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL)
		{
			Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);

			if (aBodyReanim->mAnimTime >= 0.56f && aBodyReanim->mAnimTime <= 0.65f)  // jumping onto the dolphin: takeoff
			{
				theDrawPos.mClipHeight = 0.0f;
			}
			else if (aBodyReanim->mAnimTime >= 0.75f)  // jumping onto the dolphin: falling
			{
				theDrawPos.mClipHeight = -mAltitude - 10.0f;
			}
		}
		else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING)
		{
			theDrawPos.mImageOffsetX += 70.0f;  // compensates the mPosX -= 70.0f applied when mounting the dolphin

			if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
			{
				theDrawPos.mClipHeight = -mAltitude - 15.0f;
			}
			else
			{
				theDrawPos.mClipHeight = -mAltitude - 10.0f;
			}
		}
		else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
		{
			theDrawPos.mImageOffsetX += 70.0f + mAltitude;

			Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
			if (aBodyReanim->mAnimTime <= 0.06f)  // before jumping out of the water
			{
				theDrawPos.mClipHeight = -mAltitude - 10.0f;
			}
			else if (aBodyReanim->mAnimTime >= 0.5f && aBodyReanim->mAnimTime <= 0.76f) // mid-jump (after leaving the water, before re-entering)
			{
				theDrawPos.mClipHeight = -13.0f;
			}
		}
		else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
		{
			theDrawPos.mImageOffsetY += 50.0f;  // compensates for the distance advanced during the jump

			if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING)
			{
				theDrawPos.mClipHeight = -mAltitude + 44.0f;
			}
			else if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
			{
				theDrawPos.mClipHeight = -mAltitude + 36.0f;
			}
		}
		else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING && mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
		{
			theDrawPos.mClipHeight = -mAltitude;
		}
		else if (mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN && mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
		{
			theDrawPos.mClipHeight = -mAltitude;
		}
	}
	else if (Zombie::IsSnorkelType(mZombieType))
	{
		theDrawPos.mBodyY = -mAltitude;
		theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;

		if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
		{
			Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
			if (aBodyReanim->mAnimTime >= 0.8f)  // after entering the water
			{
				theDrawPos.mClipHeight = -10.0f;
			}
		}
		else if (mInPool)
		{
			theDrawPos.mClipHeight = -mAltitude - 5.0f;
			theDrawPos.mClipHeight += 20.0f - 20.0f * mScaleZombie;
		}
	}
	else if (mInPool)
	{
		theDrawPos.mBodyY = -mAltitude;
		theDrawPos.mClipHeight = -mAltitude - 7.0f;
		theDrawPos.mClipHeight += 10.0f - 10.0f * mScaleZombie;

		if (mIsEating)
		{
			theDrawPos.mClipHeight += 7.0f;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
	{
		theDrawPos.mBodyY = -mAltitude;
		theDrawPos.mClipHeight = -mAltitude;

		if (IsOnHighGround())
		{
			theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING || mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE)
	{
		theDrawPos.mBodyY = -mAltitude;

		if (mPhaseCounter > 20)
		{
			theDrawPos.mClipHeight = -mAltitude;
		}
		else
		{
			theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		theDrawPos.mBodyY = -mAltitude;
		theDrawPos.mImageOffsetX -= 18.0f;

		if (IsOnHighGround())
		{
			theDrawPos.mBodyY -= HIGH_GROUND_HEIGHT;
		}

		theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
	}
	else
	{
		theDrawPos.mBodyY = -mAltitude;
		theDrawPos.mClipHeight = CLIP_HEIGHT_OFF;
	}
}

int Zombie::GetDancerFrame()
{
	if (mFromWave == Zombie::ZOMBIE_WAVE_UI || IsImmobilizied())
		return 0;

	int aFrameLength = 20;
	int aFramesCount = 23;
	if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
	{
		aFramesCount = 11;
		aFrameLength = 10;
	}

#ifdef PVZP_DO_FIX_BUGS
	if (mBoard)
	{
		return (mBoard->mMainCounter % (aFrameLength * aFramesCount)) / aFrameLength;  // fixes the "maid" cheat
	}
	else
	{
		return (mApp->mAppCounter % (aFrameLength * aFramesCount)) / aFrameLength;
	}
#else
	return (mApp->mAppCounter % (aFrameLength * aFramesCount)) / aFrameLength;
#endif
}

ZombiePhase Zombie::GetDancerPhase()
{
	int aFrame = GetDancerFrame();

	return
		aFrame <= 11 ? ZombiePhase::PHASE_DANCER_DANCING_LEFT :
		aFrame <= 12 ? ZombiePhase::PHASE_DANCER_WALK_TO_RAISE :
		aFrame <= 18 ? ZombiePhase::PHASE_DANCER_RAISE_LEFT_1 :
					   ZombiePhase::PHASE_DANCER_RAISE_LEFT_2;
}

void Zombie::DrawIceTrap(Graphics* g, const ZombieDrawPosition& theDrawPos, bool theFront)
{
	if (mInPool || mZombieType == ZombieType::ZOMBIE_BOSS)
		return;

	float aOffsetX = 46.0f;
	float aOffsetY = theDrawPos.mBodyY + 92.0f;
	float aScale = 1.0f;
	switch (mZombieType)
	{
	case ZombieType::ZOMBIE_POGO:
		aOffsetX -= 10.0f;
		aOffsetY += 20.0f;
		break;
	case ZombieType::ZOMBIE_GARGANTUAR:
	case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
	case ZombieType::ZOMBIE_TALLNUT_GARGANTUAR:
		aOffsetX -= 20.0f;
		aOffsetY -= 7.0f;
		aScale = 1.6f;
		break;
	case ZombieType::ZOMBIE_BUNGEE:
		aOffsetX -= 45.0f;
		aOffsetY -= 23.0f;
		aScale = 1.2f;
		break;
	case ZombieType::ZOMBIE_DIGGER:
		aOffsetX -= 27.0f;
		break;
	case ZombieType::ZOMBIE_CATAPULT:
		aOffsetX += 32.0f;
		break;
	case ZombieType::ZOMBIE_BALLOON:
		aOffsetX -= 9.0f;
		aOffsetY += 27.0f;
		break;
	default:
		break;
	}

	PvzpDrawImageScaledF(g, theFront ? IMAGE_ICETRAP : IMAGE_ICETRAP2, aOffsetX, aOffsetY, aScale, aScale);
}

void Zombie::DrawButter(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
	float aOffsetX = mPosX + theDrawPos.mImageOffsetX + theDrawPos.mHeadX + 11.0f;
	float aOffsetY = mPosY + theDrawPos.mImageOffsetY + theDrawPos.mHeadY + theDrawPos.mBodyY + 21.0f;
	float aScale = 1.0f;
	if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING)
	{
		GetTrackPosition("anim_head_look", aOffsetX, aOffsetY);
	}
	else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		GetTrackPosition("Zombie_catapult_driver_head", aOffsetX, aOffsetY);
	}
	else if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
	{
		GetTrackPosition("anim_head1", aOffsetX, aOffsetY);
	}
	aOffsetX -= mPosX + 29.0f;
	aOffsetY -= mPosY + 36.0f;

	switch (mZombieType)
	{
	case ZombieType::ZOMBIE_POGO:
		aOffsetY -= 5.0f;
		break;
	case ZombieType::ZOMBIE_GARGANTUAR:
	case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
	case ZombieType::ZOMBIE_TALLNUT_GARGANTUAR:
		aOffsetX -= 5.0f;
		aOffsetY -= 15.0f;
		aScale = 1.2f;
		break;
	case ZombieType::ZOMBIE_SQUASH_HEAD:
		aOffsetX += 6.0f;
		aOffsetY -= 9.0f;
		break;
	case ZombieType::ZOMBIE_WALLNUT_HEAD:
		aOffsetX -= 6.0f;
		aOffsetY -= 1.0f;
		break;
	case ZombieType::ZOMBIE_TALLNUT_HEAD:
		aOffsetX -= 24.0f;
		aOffsetY -= 39.0f;
		break;
	default:
		break;
	}

	PvzpDrawImageScaledF(g, IMAGE_REANIM_CORNPULT_BUTTER_SPLAT, aOffsetX, aOffsetY, aScale, aScale);
}

void Zombie::Draw(Graphics* g)
{
	if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
		return;

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);

	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(g))
		return;

	if (mIceTrapCounter > 0)
	{
		DrawIceTrap(g, aDrawPos, false);
	}
	if (mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || mFromWave == Zombie::ZOMBIE_WAVE_UI)
	{
		if (mBodyReanimID != ReanimationID::REANIMATIONID_NULL)
		{
			DrawReanim(g, aDrawPos, RENDER_GROUP_NORMAL);
		}
		else
		{
			//DrawZombie(g, aDrawPos);
		}
	}
	if (mIceTrapCounter > 0)
	{
		DrawIceTrap(g, aDrawPos, true);
	}
	if (mButteredCounter > 0)
	{
		DrawButter(g, aDrawPos);
	}

	if (mAttachmentID != AttachmentID::ATTACHMENTID_NULL)
	{
		Graphics theParticleGraphics(*g);
		MakeParentGraphicsFrame(&theParticleGraphics);
		theParticleGraphics.mTransY += aDrawPos.mBodyY;

		if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
		{
			float aDrawHeight = 120.0f - aDrawPos.mClipHeight + 21.0f;
			theParticleGraphics.ClipRect(mX + aDrawPos.mImageOffsetX - 400.0f, mY + aDrawPos.mImageOffsetY - 28.0f, 920, aDrawHeight);
		}

		AttachmentDraw(mAttachmentID, &theParticleGraphics, false);
	}

	g->ClearClipRect();
}

bool Zombie::CanTargetPlant(Plant* thePlant, ZombieAttackType theAttackType)
{
	if (mApp->IsWallnutBowlingLevel() && theAttackType != ZombieAttackType::ATTACKTYPE_VAULT)
		return false;

	if (thePlant->NotOnGround() || thePlant->mSeedType == SeedType::SEED_TANGLEKELP)
		return false;

	if (!mInPool && mBoard->IsPoolSquare(thePlant->mPlantCol, thePlant->mRow))
		return false;

	// MY MOD: from difficulty 2 the Dolphin Rider swims straight over an empty Lily Pad
	if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER && thePlant->mSeedType == SeedType::SEED_LILYPAD && ModDifficulty(mApp) >= 2)
	{
		bool aOccupied = false;
		for (Plant* aOther : mBoard->mPlants)
		{
			if (aOther != thePlant && !aOther->mDead && aOther->mRow == thePlant->mRow && aOther->mPlantCol == thePlant->mPlantCol)
				aOccupied = true;
		}
		if (!aOccupied)
			return false;
	}

	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
	{
		return thePlant->mSeedType == SeedType::SEED_POTATOMINE && thePlant->mState == PlantState::STATE_NOTREADY;
	}

	if (thePlant->IsSpiky())
	{
		return
			Zombie::IsGargType(mZombieType) ||
			mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
			mBoard->IsPoolSquare(thePlant->mPlantCol, thePlant->mRow) ||
			mBoard->GetFlowerPotAt(thePlant->mPlantCol, thePlant->mRow);  // this lets ladder zombies ladder spikeweed/spikerock planted in flower pots
	}

	if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER)
	{
		if (thePlant->mSeedType == SeedType::SEED_CHERRYBOMB || thePlant->mSeedType == SeedType::SEED_JALAPENO ||
			thePlant->mSeedType == SeedType::SEED_BLOVER || thePlant->mSeedType == SeedType::SEED_SQUASH)
		{
			return false;
		}
		if (thePlant->mSeedType == SeedType::SEED_DOOMSHROOM || thePlant->mSeedType == SeedType::SEED_ICESHROOM)
		{
			return thePlant->mIsAsleep;
		}
	}

	if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING || mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING)
	{
		bool aPlaceLadder = false;
		if (thePlant->mSeedType == SeedType::SEED_WALLNUT || thePlant->mSeedType == SeedType::SEED_TALLNUT || thePlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			aPlaceLadder = true;
		}

		if (mBoard->GetLadderAt(thePlant->mPlantCol, thePlant->mRow))
		{
			aPlaceLadder = false;
		}

		if ((theAttackType == ZombieAttackType::ATTACKTYPE_CHEW && aPlaceLadder) || (theAttackType == ZombieAttackType::ATTACKTYPE_LADDER && !aPlaceLadder))
		{
			return false;
		}
	}

	if (theAttackType == ZombieAttackType::ATTACKTYPE_CHEW)
	{
		Plant* aTopPlant = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_EATING_ORDER);
		if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType))
		{
			return false;
		}
	}

	if (theAttackType == ZombieAttackType::ATTACKTYPE_VAULT)
	{
		Plant* aTopPlant = mBoard->GetTopPlantAt(thePlant->mPlantCol, thePlant->mRow, PlantPriority::TOPPLANT_ONLY_NORMAL_POSITION);
		if (aTopPlant != thePlant && aTopPlant && CanTargetPlant(aTopPlant, theAttackType))
		{
			return false;
		}
	}

	return true;
}

Plant* Zombie::FindPlantTarget(ZombieAttackType theAttackType)
{
	Rect aAttackRect = GetZombieAttackRect();

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow == mRow)
		{
			Rect aPlantRect = aPlant->GetPlantRect();
			if (GetRectOverlap(aAttackRect, aPlantRect) >= 20 && CanTargetPlant(aPlant, theAttackType))
			{
				return aPlant;
			}
		}
	}

	return nullptr;
}

Zombie* Zombie::FindZombieTarget()
{
	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
		return nullptr;

	Rect aAttackRect = GetZombieAttackRect();

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (mMindControlled != aZombie->mMindControlled &&
			!aZombie->IsFlying() &&
			aZombie->mZombiePhase != ZombiePhase::PHASE_DIGGER_TUNNELING &&
			aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_DIVING &&
			aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_DIVING_SCREAMING &&
			aZombie->mZombiePhase != ZombiePhase::PHASE_BUNGEE_RISING &&
			aZombie->mZombieHeight != ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED &&
			!aZombie->IsDeadOrDying() &&
			aZombie->mRow == mRow)
		{
			Rect aZombieRect = aZombie->GetZombieRect();
			int aOverlap = GetRectOverlap(aAttackRect, aZombieRect);
			if (aOverlap >= 20 || (aOverlap >= 0 && aZombie->mIsEating))
			{
				return aZombie;
			}
		}
	}

	return nullptr;
}

void Zombie::SquishAllInSquare(int theX, int theY, ZombieAttackType theAttackType)
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow == theY && aPlant->mPlantCol == theX)
		{
			if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER && aPlant->IsSpiky())
			{
				continue;
			}

			if (aPlant->mSeedType != SeedType::SEED_SPIKEROCK)
			{
				mBoard->mPlantsEaten++;
				aPlant->Squish();
			}
		}
	}
}

void Zombie::ZamboniDeath(unsigned int theDamageFlags)
{
	if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE))
	{
		mFlatTires = true;
		mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
		mApp->AddPvzpParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
		mVelX = 0.0f;

		if (Rand(4) == 0 && mPosX < 600.0f)
		{
			PlayZombieReanim("anim_wheelie2", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 10.0f);
			mPhaseCounter = 280;
		}
		else
		{
			Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
			PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
			if (aParticle)
			{
				aBodyReanim->AttachParticleToTrack("zombie_zamboni_1", aParticle, 35.0f, 85.0f);
			}

			mPhaseCounter = 280;
			PlayZombieReanim("anim_wheelie1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
		}
	}
	else
	{
		mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
		DieWithLoot();
		mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
	}
}

void Zombie::CatapultDeath(unsigned int theDamageFlags)
{
	if (TestBit(theDamageFlags, DamageFlags::DAMAGE_SPIKE))
	{
		mApp->PlayFoley(FoleyType::FOLEY_TIRE_POP);
		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
		mApp->AddPvzpParticle(mPosX + 29.0f, mPosY + 114.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_TIRE);
		mVelX = 0.0f;

		AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
		mPhaseCounter = 280;
		PlayZombieReanim("anim_bounce", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 12.0f);
	}
	else
	{
		mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
		DieWithLoot();
		mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
	}
}

void Zombie::CheckSquish(ZombieAttackType theAttackType)
{
	Rect aAttackRect = GetZombieAttackRect();

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow == mRow)
		{
			Rect aPlantRect = aPlant->GetPlantRect();
			if (GetRectOverlap(aAttackRect, aPlantRect) >= 20 && CanTargetPlant(aPlant, theAttackType) && !aPlant->IsSpiky())
			{
				SquishAllInSquare(aPlant->mPlantCol, aPlant->mRow, theAttackType);
				break;
			}
		}
	}

	if (mApp->IsIZombieLevel())
	{
		GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
		if (aBrain)
		{
			mBoard->mChallenge->IZombieSquishBrain(aBrain);
		}
	}
}

bool Zombie::IsImmobilizied()
{
	return mIceTrapCounter > 0 || mButteredCounter > 0;
}

bool Zombie::IsMovingAtChilledSpeed()
{
	if (mChilledCounter > 0)
		return true;

	if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		Zombie* aLeader;
		if (mZombieType == ZombieType::ZOMBIE_DANCER)
		{
			aLeader = this;
		}
		else
		{
			aLeader = mBoard->ZombieTryToGet(mRelatedZombieID);
		}

		if (aLeader)
		{
			if (aLeader->mChilledCounter > 0)
			{
				return true;
			}

			for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
			{
				Zombie* aDancer = ModFindBackup(aLeader, i);
				if (aDancer && aDancer->mChilledCounter > 0)
				{
					return true;
				}
			}
		}
	}

	return false;
}

void Zombie::SetAnimRate(float theAnimRate)
{
	mOriginalAnimRate = theAnimRate;
	ApplyAnimRate(theAnimRate);
}

void Zombie::ApplyAnimRate(float theAnimRate)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		aBodyReanim->mAnimRate = IsMovingAtChilledSpeed() ? theAnimRate * 0.5f : theAnimRate;
	}
}

void Zombie::UpdateAnimSpeed()
{
	if (!IsOnBoard())
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	if (IsImmobilizied() || (mYuckyFace && mYuckyFaceCounter < 170))
	{
		ApplyAnimRate(0.0f);
		return;
	}

	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_UP_TO_EAT || mZombiePhase == ZombiePhase::PHASE_SNORKEL_DOWN_FROM_EAT || IsDeadOrDying())
	{
		ApplyAnimRate(mOriginalAnimRate);
		return;
	}

	if (mIsEating)
	{
		if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER || mZombieType == ZombieType::ZOMBIE_BALLOON || mZombieType == ZombieType::ZOMBIE_IMP ||
			mZombieType == ZombieType::ZOMBIE_DIGGER || mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX || Zombie::IsSnorkelType(mZombieType) ||
			mZombieType == ZombieType::ZOMBIE_YETI)
		{
			ApplyAnimRate(20.0f);
		}
		else
		{
			ApplyAnimRate(36.0f);
		}
	}
	else
	{
		if (ZombieNotWalking() || IsBobsledTeamWithSled() || mZombieType == ZombieType::ZOMBIE_CATAPULT ||
			mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING || mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
		{
			ApplyAnimRate(mOriginalAnimRate);
		}
		else if (aBodyReanim->TrackExists("_ground"))
		{
			ReanimatorTrack* aTrack = &aBodyReanim->mDefinition->mTracks.tracks[aBodyReanim->FindTrackIndex("_ground")];
			float aDistance = aTrack->mTransforms.mTransforms[aBodyReanim->mFrameStart + aBodyReanim->mFrameCount - 1].mTransX - aTrack->mTransforms.mTransforms[aBodyReanim->mFrameStart].mTransX;
			if (aDistance >= 1e-6f)
			{
				float aOneOverSpeed = aBodyReanim->mFrameCount / aDistance;
				float aAnimRate = mVelX * aOneOverSpeed * 47.0f / mScaleZombie;
				ApplyAnimRate(aAnimRate);
			}
		}
	}
}

void Zombie::ConvertToNormalZombie()
{
	StopZombieSound();
	mPosY = GetPosYBasedOnRow(mRow);
	mX = static_cast<int>(mPosX);
	mY = static_cast<int>(mPosY);

	mZombieType = ZombieType::ZOMBIE_NORMAL;
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
	mZombieAttackRect = Rect(50, 0, 20, 115);

	mAnimFrames = 12;
	mAnimTicksPerFrame = 12;
	mPhaseCounter = 0;

	PickRandomSpeed();
}

void Zombie::StartEating()
{
	if (mIsEating)
		return;

	mIsEating = true;

	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
		return;

	if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING)
	{
		PlayZombieReanim("anim_laddereat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
	}
	else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD)
	{
		PlayZombieReanim("anim_eat_nopaper", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
	}
	else
	{
		if (!Zombie::IsSnorkelType(mZombieType))
		{
			PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
		}

		if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
		{
			ShowDoorArms(false);
		}
	}
}

void Zombie::StartWalkAnim(int theBlendTime)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
		return;

	PickRandomSpeed();
	// MY MOD: coneheads speed up only after losing the cone
	if (mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE && mHelmType == HelmType::HELMTYPE_NONE)
	{
		mVelX *= ModConeSpeed();
	}
	// MY MOD: the flag zombie is always 2x speed
	if (mZombieType == ZombieType::ZOMBIE_FLAG)
	{
		mVelX *= 2.0f;
	}
	if (mZombiePhase == ZombiePhase::PHASE_LADDER_CARRYING)
	{
		PlayZombieReanim("anim_ladderwalk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
	}
	else if (mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MAD)
	{
		PlayZombieReanim("anim_walk_nopaper", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
	}
	else if (mInPool && mZombieHeight != ZombieHeight::HEIGHT_IN_TO_POOL && mZombieHeight != ZombieHeight::HEIGHT_OUT_OF_POOL && aBodyReanim->TrackExists("anim_swim"))
	{
		PlayZombieReanim("anim_swim", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
	}
	else if ((mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL) && mBoard->mDanceMode)
	{
		PlayZombieReanim("anim_dance", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
	}
	else
	{
		int aWalkAnimVariant = Rand(2);
		if (mZombieType == ZombieType::ZOMBIE_PEA_HEAD)
		{
			aWalkAnimVariant = 0;
		}
		if (mZombieType == ZombieType::ZOMBIE_FLAG)
		{
			aWalkAnimVariant = 0;
		}

		if (aWalkAnimVariant == 0 && aBodyReanim->TrackExists("anim_walk2"))
		{
			PlayZombieReanim("anim_walk2", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
		}
		else if (aBodyReanim->TrackExists("anim_walk"))
		{
			PlayZombieReanim("anim_walk", ReanimLoopType::REANIM_LOOP, theBlendTime, 0.0f);
		}
	}
}

void Zombie::StopEating()
{
	if (!mIsEating)
		return;

	mIsEating = false;
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);

	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
		return;

	if (aBodyReanim && !Zombie::IsSnorkelType(mZombieType))
	{
		StartWalkAnim(20);
	}

	if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		ShowDoorArms(true);
	}

	UpdateAnimSpeed();
}

void Zombie::CheckIfPreyCaught()
{
	if (mZombieType == ZombieType::ZOMBIE_BUNGEE ||
		Zombie::IsGargType(mZombieType) ||
		mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
		mZombieType == ZombieType::ZOMBIE_CATAPULT ||
		mZombieType == ZombieType::ZOMBIE_BOSS ||
		IsBouncingPogo() ||
		IsBobsledTeamWithSled() ||
		mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_NEWSPAPER_MADDENING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_STUNNED ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
		mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_WITH_LIGHT ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_SNAPPING_FINGERS_HOLD ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_WALKING_WITHOUT_DOLPHIN ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING ||
		mZombiePhase == ZombiePhase::PHASE_LADDER_PLACING ||
		mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED ||
		mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER ||
		mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL ||
		mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL ||
		IsTangleKelpTarget() ||
		mZombieHeight == ZombieHeight::HEIGHT_FALLING ||
		!mHasHead ||
		IsFlying())
		return;

	int aTicksBetweenEats = TICKS_BETWEEN_EATS;
	if (mChilledCounter > 0)
	{
		aTicksBetweenEats *= 2;
	}
	if (mZombieType == ZombieType::ZOMBIE_SNORKEL)
	{
		aTicksBetweenEats /= 2; // MY MOD: chews twice as fast
	}
	if (mZombieType == ZombieType::ZOMBIE_IMP && ModDifficulty(mApp) == 3)
	{
		aTicksBetweenEats /= 2; // MY MOD
	}
	if (mZombieAge % aTicksBetweenEats != 0)
	{
		return;
	}

	Zombie* aZombie = FindZombieTarget();
	if (aZombie)
	{
		EatZombie(aZombie);
		return;
	}

	if (!mMindControlled)
	{
		Plant* aPlant = FindPlantTarget(ZombieAttackType::ATTACKTYPE_CHEW);
		if (aPlant)
		{
			EatPlant(aPlant);
			return;
		}
	}

	if (mApp->IsIZombieLevel() && mBoard->mChallenge->IZombieEatBrain(this))
	{
		return;
	}

	if (mIsEating)
	{
		StopEating();
	}
}

void Zombie::PoolSplash(bool theInToPoolSound)
{
	float aOffsetX = 23.0f;
	float aOffsetY = 78.0f;
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING_IN_POOL)
	{
		aOffsetX -= 37.0f;
		aOffsetY -= -8.0f;
	}

	mApp->AddReanimation(mX + aOffsetX, mY + aOffsetY, mRenderOrder + 1, ReanimationType::REANIM_SPLASH)->OverrideScale(0.8f, 0.8f);
	mApp->AddPvzpParticle(mX + aOffsetX + 37.0f, mY + aOffsetY + 42.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_PLANTING_POOL);

	if (theInToPoolSound)
	{
		mApp->PlayFoley(FoleyType::FOLEY_ZOMBIESPLASH);
	}
	else
	{
		mApp->PlayFoley(FoleyType::FOLEY_PLANT_WATER);
	}
}

void Zombie::CheckForPool()
{
	// MY MOD: the Gargantuar and Imp swim too (but not while the Imp is still in the air)
	bool aThrower = IsWaterThrower();
	if (aThrower && (mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
		mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_THROWING || mZombiePhase == ZombiePhase::PHASE_GARGANTUAR_SMASHING))
	{
		return;
	}
	if ((!Zombie::ZombieTypeCanGoInPool(mZombieType) && !aThrower) || IsFlying())
	{
		return;
	}
	if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER || Zombie::IsSnorkelType(mZombieType))
	{
		return;
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_IN_TO_POOL || mZombieHeight == ZombieHeight::HEIGHT_OUT_OF_POOL)
	{
		return;
	}

	bool aIsPoolSquare =
		mBoard->IsPoolSquare(mBoard->PixelToGridX(mX + 75, mY), mRow) &&
		mBoard->IsPoolSquare(mBoard->PixelToGridX(mX + 45, mY), mRow) &&
		mX < 680;

	if (!mInPool && aIsPoolSquare)
	{
		if (mBoard->mIceTrapCounter > 0)
		{
			mIceTrapCounter = mBoard->mIceTrapCounter;
			ApplyChill(true);
		}
		else
		{
			mZombieHeight = ZombieHeight::HEIGHT_IN_TO_POOL;
			mInPool = true;
			PoolSplash(true);
		}
	}
	else if (mInPool && !aIsPoolSquare)
	{
		mZombieHeight = ZombieHeight::HEIGHT_OUT_OF_POOL;
		StartWalkAnim(0);
		PoolSplash(false);
	}
}

bool Zombie::IsOnHighGround()
{
	return IsOnBoard() && mBoard->mGridSquareType[mBoard->PixelToGridXKeepOnBoard(mX + 75, mY)][mRow] == GridSquareType::GRIDSQUARE_HIGH_GROUND;
}

void Zombie::CheckForHighGround()
{
	if (mZombieHeight != ZombieHeight::HEIGHT_ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_BUNGEE)
		return;

	bool aIsHighGround = IsOnHighGround();
	if (!mOnHighGround && aIsHighGround)
	{
		mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
		mOnHighGround = true;
	}
	else if (mOnHighGround && !aIsHighGround)
	{
		mZombieHeight = ZombieHeight::HEIGHT_DOWN_OFF_HIGH_GROUND;
	}
}

void Zombie::StartMindControlled()
{
	mApp->PlaySample(SOUND_MINDCONTROLLED);
	mMindControlled = true;
	mLastPortalX = -1;

	if (mZombieType == ZombieType::ZOMBIE_DANCER)
	{
		for (int i = 0; i < NUM_BACKUP_DANCERS; i++)
		{
			if (Zombie* aDancer = ModFindBackup(this, i))
				aDancer->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
	}
	else
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
		if (aZombie)
		{
			aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
			mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
		}
	}
}

void Zombie::EatPlant(Plant* thePlant)
{
	if (mZombiePhase == ZombiePhase::PHASE_DANCER_DANCING_IN)
	{
		mPhaseCounter = 1;
		return;
	}

	if (mYuckyFace)
		return;

	// MY MOD
	if (mZombieType == ZombieType::ZOMBIE_SNORKEL_BOX && !mMindControlled && mHasHead)
	{
		ModBoxExplode();
		return;
	}
	if (mZombieType == ZombieType::ZOMBIE_FORAYER && mTargetCol == 1 && !mMindControlled)
	{
		thePlant->Squish(); // enraged, he flattens plants instead of eating them
		return;
	}

	if (mBoard->GetLadderAt(thePlant->mPlantCol, thePlant->mRow) && mZombieType != ZombieType::ZOMBIE_DIGGER)  // digger zombies ignore ladders
	{
		StopEating();

		if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIE_NORMAL && mUseLadderCol != thePlant->mPlantCol)
		{
			mZombieHeight = ZombieHeight::HEIGHT_UP_LADDER;
			mUseLadderCol = thePlant->mPlantCol;
		}

		return;
	}

	StartEating();
	if (thePlant->mSeedType == SeedType::SEED_JALAPENO ||
		thePlant->mSeedType == SeedType::SEED_CHERRYBOMB ||
		thePlant->mSeedType == SeedType::SEED_DOOMSHROOM ||
		thePlant->mSeedType == SeedType::SEED_ICESHROOM ||
		thePlant->mSeedType == SeedType::SEED_HYPNOSHROOM ||
		thePlant->mState == PlantState::STATE_FLOWERPOT_INVULNERABLE ||
		thePlant->mState == PlantState::STATE_LILYPAD_INVULNERABLE ||
		thePlant->mState == PlantState::STATE_SQUASH_LOOK ||
		thePlant->mState == PlantState::STATE_SQUASH_PRE_LAUNCH)
	{
		if (!thePlant->mIsAsleep)
		{
			return;
		}
	}
	if (thePlant->mSeedType == SeedType::SEED_POTATOMINE && thePlant->mState != PlantState::STATE_NOTREADY)
	{
		return;
	}

	bool triggered = false;
	if (thePlant->mSeedType == SeedType::SEED_BLOVER && !thePlant->ModIsRed()) // MY MOD
	{
		triggered = true;
	}
	if (thePlant->mSeedType == SeedType::SEED_ICESHROOM  && !thePlant->mIsAsleep)
	{
		triggered = true;
	}
	if (triggered)
	{
		thePlant->DoSpecial();
		return;
	}

	if (mChilledCounter > 0 && mZombieAge % 2 == 1)
		return;

	if (mApp->IsIZombieLevel() && thePlant->mSeedType == SeedType::SEED_SUNFLOWER)
	{
		int aStageBeforeChew = thePlant->mPlantHealth / 40;
		int aStageAfterChew = (thePlant->mPlantHealth - DAMAGE_PER_EAT) / 40;
		if (aStageAfterChew < aStageBeforeChew || thePlant->mPlantHealth - DAMAGE_PER_EAT <= 0)  // if this chew lowers the plant's health by at least one stage
		{
			mBoard->AddCoin(thePlant->mX, thePlant->mY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_FROM_PLANT);
		}
	}

	thePlant->mPlantHealth -= DAMAGE_PER_EAT;
	if (mZombieType == ZombieType::ZOMBIE_DIGGER && ModDifficulty(mApp) >= 3) // MY MOD: eats 10x faster
		thePlant->mPlantHealth -= DAMAGE_PER_EAT * 9;
	if (mZombieType == ZombieType::ZOMBIE_FLAG && mShieldType == ShieldType::SHIELDTYPE_NONE) // MY MOD
		thePlant->mPlantHealth -= DAMAGE_PER_EAT;
	thePlant->mRecentlyEatenCountdown = 50;
	if (mApp->IsIZombieLevel() && mJustGotShotCounter < -500)
	{
		if (thePlant->mSeedType == SeedType::SEED_WALLNUT || thePlant->mSeedType == SeedType::SEED_TALLNUT || thePlant->mSeedType == SeedType::SEED_PUMPKINSHELL)
		{
			thePlant->mPlantHealth -= DAMAGE_PER_EAT;
		}
	}

	if (thePlant->mPlantHealth <= 0)
	{
		mApp->PlaySample(SOUND_GULP);

		mBoard->mPlantsEaten++;
		thePlant->Die();
		mBoard->mChallenge->ZombieAtePlant(thePlant);

		if (mBoard->mLevel >= 2 && mBoard->mLevel <= 4 && mApp->IsFirstTimeAdventureMode())
		{
			if (thePlant->mPlantCol > 4 && mBoard->mPlants.mSize < 15 && thePlant->mSeedType == SeedType::SEED_PEASHOOTER)
			{
				mBoard->DisplayAdvice("[ADVICE_PEASHOOTER_DIED]", MessageStyle::MESSAGE_STYLE_HINT_TALL_FAST, AdviceType::ADVICE_PEASHOOTER_DIED);
			}
		}
	}
}

void Zombie::EatZombie(Zombie* theZombie)
{
	theZombie->TakeDamage(DAMAGE_PER_EAT, 9U);
	StartEating();
	if (theZombie->mBodyHealth <= 0)
	{
		mApp->PlaySample(SOUND_GULP);
	}
}

bool Zombie::TrySpawnLevelAward()
{
	if (!IsOnBoard() || mBoard->HasLevelAwardDropped() || mBoard->mLevelComplete || mDroppedLoot)
	{
		return false;
	}

	if (mApp->IsFinalBossLevel())
	{
		if (mZombieType != ZombieType::ZOMBIE_BOSS)
		{
			return false;
		}
	}
	else if (mApp->IsScaryPotterLevel())
	{
		if (!mBoard->mChallenge->ScaryPotterIsCompleted())
		{
			return false;
		}
	}
	else if (mApp->IsContinuousChallenge() || mBoard->mCurrentWave < mBoard->mNumWaves || mBoard->AreEnemyZombiesOnScreen())
	{
		return false;
	}

	if (mApp->IsWhackAZombieLevel() && mBoard->mZombieCountDown > 0)
	{
		return false;
	}

	mBoard->mLevelAwardSpawned = true;
	mApp->mBoardResult = BoardResult::BOARDRESULT_WON;

	Rect aZombieRect = GetZombieRect();
	int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
	int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 2;

	if (!mBoard->IsSurvivalStageWithRepick())
	{
		mBoard->RemoveAllZombies();
	}

	CoinType aCoinType;
	if (mApp->IsScaryPotterLevel() && !mBoard->IsFinalScaryPotterStage())
	{
		aCoinType = CoinType::COIN_NONE;
		mBoard->mChallenge->PuzzlePhaseComplete(mBoard->PixelToGridXKeepOnBoard(mPosX + 75, mPosY), mRow);
	}
	else if (mApp->IsAdventureMode() && mBoard->mLevel <= MOD_FINAL_LEVEL)
	{
		if (mBoard->mLevel == 9 || mBoard->mLevel == 19 || mBoard->mLevel == 29 || mBoard->mLevel == 39 || mBoard->mLevel == 49)
		{
			aCoinType = CoinType::COIN_NOTE;
		}
		else if (mBoard->mLevel == 50)
		{
			aCoinType = mApp->HasFinishedAdventure() ? CoinType::COIN_AWARD_MONEY_BAG : CoinType::COIN_AWARD_SILVER_SUNFLOWER;
		}
		else if (mApp->HasFinishedAdventure())
		{
			aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
		}
		else if (mBoard->mLevel == 4)
		{
			aCoinType = CoinType::COIN_SHOVEL;
		}
		else if (mBoard->mLevel == 14)
		{
			aCoinType = CoinType::COIN_ALMANAC;
		}
		else if (mBoard->mLevel == 24)
		{
			aCoinType = CoinType::COIN_CARKEYS;
		}
		else if (mBoard->mLevel == 34)
		{
			aCoinType = CoinType::COIN_TACO;
		}
		else if (mBoard->mLevel == 44)
		{
			aCoinType = CoinType::COIN_WATERING_CAN;
		}
		else
		{
			aCoinType = CoinType::COIN_FINAL_SEED_PACKET;
		}
	}
	else if (mBoard->IsSurvivalStageWithRepick())
	{
		aCoinType = CoinType::COIN_NONE;
		mBoard->FadeOutLevel();
	}
	else if (mBoard->IsLastStandStageWithRepick())
	{
		aCoinType = CoinType::COIN_NONE;

		mBoard->FadeOutLevel();
		mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
		for (int i = 0; i < 10; i++)
		{
			mBoard->AddCoin(aCenterX + i * 5, aCenterY, CoinType::COIN_SUN, CoinMotion::COIN_MOTION_COIN);
		}
	}
	else if (!mApp->IsAdventureMode())
	{
		if (mApp->HasBeatenChallenge(mApp->mGameMode))
		{
			aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
		}
		else if (mApp->TrophiesNeedForGoldSunflower() == 1)
		{
			aCoinType = CoinType::COIN_AWARD_GOLD_SUNFLOWER;
		}
		else
		{
			aCoinType = CoinType::COIN_TROPHY;
		}
	}
	else
	{
		aCoinType = CoinType::COIN_AWARD_MONEY_BAG;
	}

	CoinMotion aCoinMotion = CoinMotion::COIN_MOTION_COIN;
	if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		aCoinMotion = CoinMotion::COIN_MOTION_FROM_BOSS;
	}

	if (aCoinType != CoinType::COIN_NONE)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
		mBoard->AddCoin(aCenterX, aCenterY, aCoinType, aCoinMotion);
	}

	mDroppedLoot = true;
	return true;
}

void Zombie::DropLoot()
{
	if (!IsOnBoard())
		return;

	AlmanacPlayerDefeatedZombie(mZombieType);
	if (mZombieType == ZombieType::ZOMBIE_YETI)
	{
		mBoard->mKilledYeti = true;
	}

	TrySpawnLevelAward();
	if (mDroppedLoot || mBoard->HasLevelAwardDropped() || !mBoard->CanDropLoot())
		return;

	mDroppedLoot = true;
	int aZombieValue = GetZombieDefinition(mZombieType).mZombieValue;
	if (mApp->IsLittleTroubleLevel() && Rand(4) != 0)
	{
		return;
	}
	if (mApp->mGameMode == GameMode::GAMEMODE_CHALLENGE_ZOMBIQUARIUM || mApp->IsIZombieLevel())
	{
		return;
	}

	Rect aZombieRect = GetZombieRect();
	int aCenterX = aZombieRect.mX + aZombieRect.mWidth / 2;
	int aCenterY = aZombieRect.mY + aZombieRect.mHeight / 4;
	if (mZombieType == ZombieType::ZOMBIE_YETI)
	{
		mApp->PlayFoley(FoleyType::FOLEY_SPAWN_SUN);
		mBoard->AddCoin(aCenterX - 20, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
		mBoard->AddCoin(aCenterX - 30, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
		mBoard->AddCoin(aCenterX - 40, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
		mBoard->AddCoin(aCenterX - 50, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
		// MY MOD: bonus diamonds
		int aDifficulty = ModDifficulty(mApp);
		int aExtra = aDifficulty == 1 ? 2 : aDifficulty == 2 ? 3 : 5;
		for (int i = 0; i < aExtra; i++)
			mBoard->AddCoin(aCenterX - 10 + 10 * i, aCenterY, CoinType::COIN_DIAMOND, CoinMotion::COIN_MOTION_COIN);
	}
	else
	{
		mBoard->DropLootPiece(aCenterX, aCenterY, aZombieValue);
	}
}

void Zombie::DieWithLoot()
{
	// MY MOD: the newspaper zombie leaves a gravestone behind
	if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER && ModDifficulty(mApp) >= 2 && !mDead && IsOnBoard() && !mMindControlled &&
		!mBoard->StageHasPool() && !mBoard->StageHasRoof() && mFromWave >= 0)
	{
		int aCol = std::clamp(static_cast<int>((mPosX - 15.0f) / 80.0f + 0.5f), 0, 8);
		if (mBoard->GetGraveStoneAt(aCol, mRow))
		{
			Zombie* aRiser = mBoard->AddZombieInRow(ZombieType::ZOMBIE_PAIL, mRow, mBoard->mCurrentWave);
			if (aRiser)
				aRiser->RiseFromGrave(aCol, mRow);
		}
		else if (mBoard->CanAddGraveStoneAt(aCol, mRow))
		{
			mBoard->mEnableGraveStones = true; // or the grave never rises into view
			mBoard->AddAGraveStone(aCol, mRow);
			// The grave crushes whatever was planted there
			for (Plant* aPlant : mBoard->mPlants)
			{
				if (!aPlant->mDead && aPlant->mPlantCol == aCol && aPlant->mRow == mRow)
					aPlant->Die();
			}
			mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
		}
	}

	DieNoLoot();
	DropLoot();
}

void Zombie::BobsledDie()
{
	if (!IsBobsledTeamWithSled() || !IsOnBoard())
		return;

	Zombie* aLeaderZombie;
	if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
	{
		aLeaderZombie = this;
	}
	else
	{
		aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
	}

	if (!aLeaderZombie->mDead)
	{
		aLeaderZombie->DieNoLoot();
	}
	for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
	{
		Zombie* aZombie = mBoard->ZombieGet(aLeaderZombie->mFollowerZombieID[i]);
		if (!aZombie->mDead)
		{
			aZombie->DieNoLoot();
		}
	}
}

void Zombie::BobsledBurn()
{
	if (!IsBobsledTeamWithSled())
		return;

	Zombie* aLeaderZombie;
	if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
	{
		aLeaderZombie = this;
	}
	else
	{
		aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
	}

	aLeaderZombie->ApplyBurn();
	for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
	{
		mBoard->ZombieGet(aLeaderZombie->mFollowerZombieID[i])->ApplyBurn();
	}
}

void Zombie::BungeeDropPlant()
{
	if (mZombiePhase == ZombiePhase::PHASE_BUNGEE_GRABBING)
	{
		Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(mTargetPlantID);
		if (aPlant)
		{
			if (aPlant->mOnBungeeState == PlantOnBungeeState::GETTING_GRABBED_BY_BUNGEE)
			{
				aPlant->mOnBungeeState = PlantOnBungeeState::NOT_ON_BUNGEE;
			}
			else if (aPlant->mOnBungeeState == PlantOnBungeeState::RISING_WITH_BUNGEE)
			{
				aPlant->Die();
			}

			mTargetPlantID = PlantID::PLANTID_NULL;
		}
	}
}

void Zombie::BungeeDie()
{
	if (!mBoard)
		return;

	BungeeDropPlant();

	Plant* aPlant = mBoard->mPlants.DataArrayTryToGet(static_cast<unsigned int>(mTargetPlantID));
	if (aPlant)
	{
		mBoard->mPlantsEaten++;
		aPlant->Die();
	}

	Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
	if (aZombie && !aZombie->mDead)
	{
		aZombie->DieNoLoot();
	}
}

void Zombie::DieNoLoot()
{
	ModOnRemoved(); // MY MOD

	StopZombieSound();
	AttachmentDie(mAttachmentID);
	mApp->RemoveReanimation(mBodyReanimID);
	mApp->RemoveReanimation(mMoweredReanimID);
	mApp->RemoveReanimation(mSpecialHeadReanimID);
	mApp->RemoveReanimation(mZombatarHeadReanimID);

	mDead = true;
	TrySpawnLevelAward();
	if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
	{
		BobsledDie();
	}
	if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		BungeeDie();
	}
	if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		BossDie();
	}
}

void Zombie::PlayZombieAppearSound()
{
	if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
	{
		mApp->PlayFoley(FoleyType::FOLEY_DOLPHIN_APPEARS);
	}
	else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		mApp->PlayFoley(FoleyType::FOLEY_BALLOONINFLATE);
	}
	else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		mApp->PlayFoley(FoleyType::FOLEY_ZAMBONI);
	}
}

void Zombie::StartZombieSound()
{
	if (mPlayingSong)
		return;

	if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_RUNNING && mHasHead)
	{
		mApp->PlayFoley(FoleyType::FOLEY_JACKINTHEBOX);
		mPlayingSong = true;
	}
	else if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING)
	{
		mApp->PlayFoley(FoleyType::FOLEY_DIGGER);
		mPlayingSong = true;
	}
}

void Zombie::StopZombieSound()
{
	if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		bool aStopSound = true;

		if (mBoard)
		{
			for (Zombie* aZombie : mBoard->mZombies)
			{
				if (aZombie->mDead)
					continue;
				if (aZombie->mHasHead && !aZombie->IsDeadOrDying() && aZombie->IsOnBoard() &&
					(aZombie->mZombieType == ZombieType::ZOMBIE_DANCER || aZombie->mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER))
				{
					aStopSound = false;
					break;
				}
			}
		}

		if (aStopSound)
		{
			mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DANCER);
		}
	}

	if (mPlayingSong)
	{
		mPlayingSong = false;

		if (mZombieType == ZombieType::ZOMBIE_JACK_IN_THE_BOX)
		{
			mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_JACKINTHEBOX);
		}
		else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
		{
			mApp->mSoundSystem->StopFoley(FoleyType::FOLEY_DIGGER);
		}
	}
}

void Zombie::ApplyChill(bool theIsIceTrap)
{
	if (!CanBeChilled())
		return;

	if (mChilledCounter == 0)
	{
		mApp->PlayFoley(FoleyType::FOLEY_FROZEN);
	}

	int aChillTime = 1000;
	if (theIsIceTrap)
	{
		aChillTime = 2000;
	}
	if (ModUmbrellaPresent()) // MY MOD
		aChillTime /= 2;
	mChilledCounter = std::max(aChillTime, mChilledCounter);

	UpdateAnimSpeed();
}

void Zombie::DropShield(unsigned int theDamageFlags)
{
	if (mShieldType == ShieldType::SHIELDTYPE_NONE)
		return;

	//ZombieDrawPosition aDrawPos;
	//GetDrawPos(aDrawPos);
	if (mZombieType == ZombieType::ZOMBIE_FORAYER) // MY MOD: losing the paper enrages him
	{
		StopEating();
		DetachShield();
		mShieldType = ShieldType::SHIELDTYPE_NONE;
		mShieldHealth = 0;
		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
		mTargetCol = 1;
		StartWalkAnim(20);
		mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RARRGH);
		return;
	}
	if (mZombieType == ZombieType::ZOMBIE_DANCING_MJ)
	{
		mShieldType = ShieldType::SHIELDTYPE_NONE;
		mShieldHealth = 0;
		return;
	}
	if (ModHasTorch()) // MY MOD: the Torchwood just goes out
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim)
			AttachmentDie(aBodyReanim->GetTrackInstanceByName("Zombie_ladder_1")->mAttachmentID);
		DetachShield();
		return;
	}

	if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
	{
		DetachShield();
		if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)))
		{
			float aPosX, aPosY;
			GetTrackPosition("anim_screendoor", aPosX, aPosY);
			PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_DOOR);
			OverrideParticleScale(aParticle);
		}
	}
	else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
	{
		StopEating();
		if (mYuckyFace)
		{
			ShowYuckyFace(false);
			mYuckyFace = false;
			mYuckyFaceCounter = 0;
		}

		mZombiePhase = ZombiePhase::PHASE_NEWSPAPER_MADDENING;
		PlayZombieReanim("anim_gasp", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 10, 8.0f);
		DetachShield();

		if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)))
		{
			float aPosX, aPosY;
			GetTrackPosition("Zombie_paper_paper", aPosX, aPosY);
			PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_NEWSPAPER);
			OverrideParticleScale(aParticle);
		}

		if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) && !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD)))
		{
			mApp->PlayFoley(FoleyType::FOLEY_NEWSPAPER_RIP);
			AddAttachedReanim(-11, 0, ReanimationType::REANIM_ZOMBIE_SURPRISE);
		}
	}
	else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
	{
		DetachShield();
		if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)))
		{
			float aPosX = mPosX + 31.0f;
			float aPosY = mPosY + 80.0f;
			PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 1, ParticleEffect::PARTICLE_ZOMBIE_LADDER);
			OverrideParticleScale(aParticle);
		}
	}

	mShieldType = ShieldType::SHIELDTYPE_NONE;
}

int Zombie::TakeShieldDamage(int theDamage, unsigned int theDamageFlags)
{
	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
	{
		mShieldJustGotShotCounter = 25;
		mJustGotShotCounter = std::max(mJustGotShotCounter, 0);
	}

	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)) && !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY)))
	{
		mShieldRecoilCounter = 12;
		if (mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER)
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
		}
	}

	int aDamageIndexBeforeDamage = GetShieldDamageIndex();
	int aDamageActual = std::min(mShieldHealth, theDamage);
	int aDamageRemaining = theDamage - aDamageActual;
	mShieldHealth -= aDamageActual;
	if (mShieldHealth == 0)
	{
		bool aFlagDoor = mZombieType == ZombieType::ZOMBIE_FLAG && mShieldType == ShieldType::SHIELDTYPE_DOOR;
		DropShield(theDamageFlags);
		// MY MOD: the flag zombie speeds up the moment the door breaks
		if (aFlagDoor && !mIsEating && mHasHead && !IsDeadOrDying())
			StartWalkAnim(20);
		return aDamageRemaining;
	}

	int aDamageIndexAfterDamage = GetShieldDamageIndex();
	if (aDamageIndexAfterDamage != aDamageIndexBeforeDamage && !ModHasDrawnShield()) // MY MOD: no cracked door art
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 1)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR2);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_DOOR && aDamageIndexAfterDamage == 2)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("anim_screendoor", IMAGE_REANIM_ZOMBIE_SCREENDOOR3);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 1)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER2);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER && aDamageIndexAfterDamage == 2)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("Zombie_paper_paper", IMAGE_REANIM_ZOMBIE_PAPER_PAPER3);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 1)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE1);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_LADDER && aDamageIndexAfterDamage == 2)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("Zombie_ladder_1", IMAGE_REANIM_ZOMBIE_LADDER_1_DAMAGE2);
		}
	}

	return aDamageRemaining;
}

void Zombie::DropHelm(unsigned int theDamageFlags)
{
	if (mHelmType == HelmType::HELMTYPE_NONE)
		return;

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	float aPosX = mPosX + aDrawPos.mImageOffsetX + aDrawPos.mHeadX + 14.0f;
	float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mHeadY + aDrawPos.mBodyY + 18.0f;
	ParticleEffect aEffect = ParticleEffect::PARTICLE_NONE;
	if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE)
	{
		// MY MOD: the newspaper zombie has no cone track
		Reanimation* aReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		const char* aTrack = mZombieType != ZombieType::ZOMBIE_NEWSPAPER && aReanim && aReanim->TrackExists("anim_cone") ? "anim_cone" : ModHeadTrack();
		if (aTrack)
			GetTrackPosition(aTrack, aPosX, aPosY);
		ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_TRAFFIC_CONE;
	}
	else if (mHelmType == HelmType::HELMTYPE_PAIL)
	{
		Reanimation* aReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		const char* aTrack = aReanim && aReanim->TrackExists("anim_bucket") ? "anim_bucket" : ModHeadTrack();
		if (aTrack)
			GetTrackPosition(aTrack, aPosX, aPosY);
		ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_PAIL;
	}
	else if (mHelmType == HelmType::HELMTYPE_FOOTBALL)
	{
		const char* aTrack = Zombie::IsFootballType(mZombieType) ? "zombie_football_helmet" : ModHeadTrack(); // MY MOD
		if (aTrack)
			GetTrackPosition(aTrack, aPosX, aPosY);
		ReanimShowPrefix("zombie_football_helmet", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("anim_hair", RENDER_GROUP_NORMAL);
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_HELMET;
	}
	else if (mHelmType == HelmType::HELMTYPE_DIGGER)
	{
		GetTrackPosition("Zombie_digger_hardhat", aPosX, aPosY);
		ReanimShowTrack("Zombie_digger_hardhat", RENDER_GROUP_HIDDEN);
		aEffect = ParticleEffect::PARTICLE_ZOMBIE_HEADLIGHT;
	}
	else if (mHelmType == HelmType::HELMTYPE_BOBSLED && !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)))
	{
		BobsledCrash();
	}

	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)) && aEffect != ParticleEffect::PARTICLE_NONE)
	{
		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aPosX, aPosY, mRenderOrder + 1, aEffect);
		OverrideParticleScale(aParticle);
	}

	// MY MOD: coneheads that lose their cone move faster
	if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE)
	{
		mVelX *= ModConeSpeed();
		UpdateAnimSpeed();
	}

	mHelmType = HelmType::HELMTYPE_NONE;
}

int Zombie::TakeHelmDamage(int theDamage, unsigned int theDamageFlags)
{
	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
	{
		mJustGotShotCounter = 25;
	}

	int aDamageIndexBeforeDamage = GetHelmDamageIndex();
	int aDamageActual = std::min(mHelmHealth, theDamage);
	int aDamageRemaining = theDamage - aDamageActual;
	mHelmHealth -= aDamageActual;
	if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_FREEZE)))
	{
		ApplyChill(false);
	}
	if (mHelmHealth == 0)
	{
		bool aLostBucket = mHelmType == HelmType::HELMTYPE_PAIL && mZombieType == ZombieType::ZOMBIE_PAIL;
		DropHelm(theDamageFlags);

		// MY MOD: bucketheads lunge at the closest plant in front (damage depends on difficulty)
		if (aLostBucket && IsOnBoard() && mHasHead && !mMindControlled && !IsDeadOrDying())
		{
			Plant* aTarget = nullptr;
			for (Plant* aPlant : mBoard->mPlants)
			{
				if (!aPlant->mDead && aPlant->mRow == mRow && aPlant->mX <= mX + 20 &&
					CanTargetPlant(aPlant, ZombieAttackType::ATTACKTYPE_CHEW) &&
					(aTarget == nullptr || aPlant->mX > aTarget->mX))
				{
					aTarget = aPlant;
				}
			}
			if (aTarget)
			{
				mPosX = std::min(mPosX, aTarget->mX - 5.0f);
				mX = static_cast<int>(mPosX);
				// difficulty 1: no damage, 2: 300 damage, 3: 8000 damage
				int aDifficulty = ModDifficulty(mApp);
				if (aDifficulty > 1)
				{
					aTarget->mPlantHealth -= aDifficulty == 3 ? 8000 : 300;
					aTarget->mEatenFlashCountdown = 25;
					if (aTarget->mPlantHealth <= 0)
						aTarget->Die();
				}
				mApp->PlayFoley(FoleyType::FOLEY_CHOMP);
			}
		}
		return aDamageRemaining;
	}

	int aDamageIndexAfterDamage = GetHelmDamageIndex();
	if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
	{
		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 1 && aBodyReanim && aBodyReanim->TrackExists("anim_cone"))
		{
			aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE2);
		}
		else if (mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE && aDamageIndexAfterDamage == 2 && aBodyReanim && aBodyReanim->TrackExists("anim_cone"))
		{
			aBodyReanim->SetImageOverride("anim_cone", IMAGE_REANIM_ZOMBIE_CONE3);
		}
		else if (mHelmType == HelmType::HELMTYPE_PAIL && aDamageIndexAfterDamage == 1 && aBodyReanim && aBodyReanim->TrackExists("anim_bucket"))
		{
			aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET2);
		}
		else if (mHelmType == HelmType::HELMTYPE_PAIL && aDamageIndexAfterDamage == 2 && aBodyReanim && aBodyReanim->TrackExists("anim_bucket"))
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("anim_bucket", IMAGE_REANIM_ZOMBIE_BUCKET3);
		}
		else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 1)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT2);
		}
		else if (mHelmType == HelmType::HELMTYPE_DIGGER && aDamageIndexAfterDamage == 2)
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("Zombie_digger_hardhat", IMAGE_REANIM_ZOMBIE_DIGGER_HARDHAT3);
		}
		else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 1 && aBodyReanim && aBodyReanim->TrackExists("zombie_football_helmet"))
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET2);
		}
		else if (mHelmType == HelmType::HELMTYPE_FOOTBALL && aDamageIndexAfterDamage == 2 && aBodyReanim && aBodyReanim->TrackExists("zombie_football_helmet"))
		{
			PVZP_ASSERT(aBodyReanim);
			aBodyReanim->SetImageOverride("zombie_football_helmet", IMAGE_REANIM_ZOMBIE_FOOTBALL_HELMET3);
		}
		else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 1)
		{
			Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
			aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED1);
		}
		else if (mHelmType == HelmType::HELMTYPE_WALLNUT && aDamageIndexAfterDamage == 2)
		{
			Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
			aHeadReanim->SetImageOverride("anim_face", IMAGE_REANIM_WALLNUT_CRACKED2);
		}
		else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 1)
		{
			Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
			aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED1);
		}
		else if (mHelmType == HelmType::HELMTYPE_TALLNUT && aDamageIndexAfterDamage == 2)
		{
			Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
			aHeadReanim->SetImageOverride("anim_idle", IMAGE_REANIM_TALLNUT_CRACKED2);
		}
	}
	return aDamageRemaining;
}

int Zombie::TakeFlyingDamage(int theDamage, unsigned int theDamageFlags)
{
	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
	{
		mJustGotShotCounter = 25;
	}

	int aDamageActual = std::min(mFlyingHealth, theDamage);
	int aDamageRemaining = theDamage - aDamageActual;
	mFlyingHealth -= aDamageActual;
	if (mFlyingHealth == 0)
	{
		LandFlyer(theDamageFlags);
	}

	return aDamageRemaining;
}

void Zombie::TakeBodyDamage(int theDamage, unsigned int theDamageFlags)
{
	if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
	{
		mJustGotShotCounter = 25;
	}

	if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_FREEZE)))
	{
		ApplyChill(false);
	}

	int aBodyHealthOrigin = mBodyHealth;
	int aDamageIndexBeforeDamage = GetBodyDamageIndex();
	mBodyHealth -= theDamage;
	int aDamageIndexAfterDamage = GetBodyDamageIndex();
	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
		}

		if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_SPIKE)))
		{
			aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
			aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
			ZamboniDeath(theDamageFlags);
		}
		else if (mBodyHealth <= 0)
		{
			ZamboniDeath(theDamageFlags);
		}
		else if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
		{
			if (aDamageIndexAfterDamage == 1)
			{
				aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE1);
				aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE1);
			}
			else if (aDamageIndexAfterDamage == 2)
			{
				aBodyReanim->SetImageOverride("Zombie_zamboni_1", IMAGE_REANIM_ZOMBIE_ZAMBONI_1_DAMAGE2);
				aBodyReanim->SetImageOverride("Zombie_zamboni_2", IMAGE_REANIM_ZOMBIE_ZAMBONI_2_DAMAGE2);
				AddAttachedParticle(27, 72, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
			}
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_SPIKE)) || mBodyHealth <= 0)
		{
			aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
			CatapultDeath(theDamageFlags);
		}
		else if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
		{
			if (aDamageIndexAfterDamage == 1)
			{
				aBodyReanim->SetImageOverride("Zombie_catapult_siding", IMAGE_REANIM_ZOMBIE_CATAPULT_SIDING_DAMAGE);
			}
			else if (aDamageIndexAfterDamage == 2)
			{
				AddAttachedParticle(47, 77, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
			}
		}
	}
	else if (Zombie::IsGargType(mZombieType))
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
		{
			if (aDamageIndexAfterDamage == 1)
			{
				aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_2);
				aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
			}
			else if (aDamageIndexAfterDamage == 2)
			{
				aBodyReanim->SetImageOverride("Zombie_gargantua_body1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_BODY1_3);
				aBodyReanim->SetImageOverride("Zombie_gargantuar_outerleg_foot", IMAGE_REANIM_ZOMBIE_GARGANTUAR_FOOT2);
				aBodyReanim->SetImageOverride("Zombie_gargantuar_outerarm_lower", IMAGE_REANIM_ZOMBIE_GARGANTUAR_OUTERARM_LOWER2);
				if (mZombieType == ZombieType::ZOMBIE_REDEYE_GARGANTUAR)
				{
					aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2_REDEYE);
				}
				else
				{
					aBodyReanim->SetImageOverride("anim_head1", IMAGE_REANIM_ZOMBIE_GARGANTUAR_HEAD2);
				}
			}
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		if (!TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
		{
			mApp->PlayFoley(FoleyType::FOLEY_SHIELD_HIT);
		}

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (aDamageIndexBeforeDamage != aDamageIndexAfterDamage)
		{
			if (aDamageIndexAfterDamage == 1)
			{
				aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE1);
				aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE1);
				aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE1);
				aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE1);
				aBodyReanim->SetImageOverride("Boss_innerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE1);
			}
			else if (aDamageIndexAfterDamage == 2)
			{
				aBodyReanim->SetImageOverride("Boss_head", IMAGE_REANIM_ZOMBIE_BOSS_HEAD_DAMAGE2);
				aBodyReanim->SetImageOverride("Boss_jaw", IMAGE_REANIM_ZOMBIE_BOSS_JAW_DAMAGE2);
				aBodyReanim->SetImageOverride("Boss_outerarm_hand", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_HAND_DAMAGE2);
				aBodyReanim->SetImageOverride("Boss_outerarm_thumb2", IMAGE_REANIM_ZOMBIE_BOSS_OUTERARM_THUMB_DAMAGE2);
				aBodyReanim->SetImageOverride("Boss_outerleg_foot", IMAGE_REANIM_ZOMBIE_BOSS_FOOT_DAMAGE2);
				ApplyBossSmokeParticles(true);
			}
		}

		if (aBodyHealthOrigin >= mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION && mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
		{
			mApp->AddPvzpParticle(770.0f, 260.0f, Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_TOP, 0, 0), ParticleEffect::PARTICLE_BOSS_EXPLOSION);
			mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
			ApplyBossSmokeParticles(true);
		}

		if (mBodyHealth <= 0)
		{
			mBodyHealth = 1;
		}
	}
	else
	{
		UpdateDamageStates(theDamageFlags);
	}

	if (mBodyHealth <= 0)
	{
		mBodyHealth = 0;
		PlayDeathAnim(theDamageFlags);
		DropLoot();
	}
}

void Zombie::TakeDamage(int theDamage, unsigned int theDamageFlags)
{
	if (mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING || IsDeadOrDying())
		return;

	int aDamageRemaining = theDamage;

	if (IsFlying())
	{
		aDamageRemaining = TakeFlyingDamage(aDamageRemaining, theDamageFlags);
	}
	if (aDamageRemaining > 0 && mShieldType != ShieldType::SHIELDTYPE_NONE && !TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_BYPASSES_SHIELD)))
	{
		aDamageRemaining = TakeShieldDamage(aDamageRemaining, theDamageFlags);
		if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_HITS_SHIELD_AND_BODY)))
		{
			aDamageRemaining = theDamage;
		}
	}
	if (aDamageRemaining > 0 && mHelmType != HelmType::HELMTYPE_NONE)
	{
		aDamageRemaining = TakeHelmDamage(aDamageRemaining, theDamageFlags);
	}
	if (aDamageRemaining > 0)
	{
		TakeBodyDamage(aDamageRemaining, theDamageFlags);
	}
}

float Zombie::GetPosYBasedOnRow(int theRow)
{
	if (!IsOnBoard())
		return 0.0f;

	if (IsOnHighGround())
	{
		if (mAltitude < HIGH_GROUND_HEIGHT)
		{
			mZombieHeight = ZombieHeight::HEIGHT_UP_TO_HIGH_GROUND;
		}
		mOnHighGround = true;
	}

	float aPosY = mBoard->GetPosYBasedOnRow(mPosX + 40.0f, theRow) - 30.0f;
	if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		aPosY -= 30.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_POGO)
	{
		aPosY -= 16.0f;
	}

	return aPosY;
}

Zombie::~Zombie()
{
	AttachmentDie(mAttachmentID);
	StopZombieSound();
}

bool Zombie::CanBeChilled()
{
	if (mZombieType == ZombieType::ZOMBIE_TALLNUT_GARGANTUAR) // MY MOD: immune to slow and freeze
		return false;

	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || IsBobsledTeamWithSled())
		return false;

	if (IsDeadOrDying())
		return false;

	if (mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
		return false;

	if (mMindControlled)
		return false;

	return
		mZombieType != ZombieType::ZOMBIE_BOSS ||
		mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT ||
		mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT ||
		mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT;
}

bool Zombie::CanBeFrozen()
{
	if (!CanBeChilled())
		return false;

	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
		IsFlying() ||
		mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
		mZombiePhase == ZombiePhase::PHASE_IMP_LANDING ||
		mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING ||
		mZombiePhase == ZombiePhase::PHASE_JACK_IN_THE_BOX_POPPING ||
		mZombiePhase == ZombiePhase::PHASE_SQUASH_RISING ||
		mZombiePhase == ZombiePhase::PHASE_SQUASH_FALLING ||
		mZombiePhase == ZombiePhase::PHASE_SQUASH_DONE_FALLING ||
		IsBouncingPogo())
		return false;

	return mZombieType != ZombieType::ZOMBIE_BUNGEE || mZombiePhase == ZombiePhase::PHASE_BUNGEE_AT_BOTTOM;
}

bool Zombie::EffectedByDamage(unsigned int theDamageRangeFlags)
{
	if (!TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_DYING)) && IsDeadOrDying())
	{
		return false;
	}

	if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_ONLY_MINDCONTROLLED)))
	{
		if (!mMindControlled)
		{
			return false;
		}
	}
	else if (mMindControlled)
	{
		return false;
	}

	if (mZombieType == ZombieType::ZOMBIE_BUNGEE && mZombiePhase != ZombiePhase::PHASE_BUNGEE_AT_BOTTOM && mZombiePhase != ZombiePhase::PHASE_BUNGEE_GRABBING)
	{
		return false;  // bungee zombies can only be hit while staying at the bottom
	}

	if (mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
	{
		return false;  // cannot be hit while being airdropped
	}

	if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER && aBodyReanim->mAnimTime < 0.5f)
		{
			return false;
		}
		if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE && aBodyReanim->mAnimTime > 0.5f)
		{
			return false;
		}

		if (mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT &&
			mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT &&
			mZombiePhase != ZombiePhase::PHASE_BOSS_HEAD_SPIT)
		{
			return false;  // the boss can only be hit while its head is down
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_BOBSLED && GetBobsledPosition() > 0)
	{
		return false;  // while the bobsled exists, only the lead zombie can be hit
	}

	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		mZombiePhase == ZombiePhase::PHASE_BOBSLED_CRASHING ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING)
	{
		return TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_OFF_GROUND));
	}

	if (mZombieType != ZombieType::ZOMBIE_BOBSLED && GetZombieRect().mX > WIDE_BOARD_WIDTH)
	{
		return false;  // off-board zombies cannot be hit, except the bobsled team
	}

	bool submerged = Zombie::IsSnorkelType(mZombieType) && mInPool && !mIsEating;
	if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_SUBMERGED)) && submerged)
	{
		return true;
	}

	bool underground = mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING;
	if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_UNDERGROUND)) && underground)
	{
		return true;
	}

	if (TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_FLYING)) && IsFlying())
	{
		return true;
	}

	return TestBit(theDamageRangeFlags, static_cast<int>(DamageRangeFlags::DAMAGES_GROUND)) && !IsFlying() && !submerged && !underground;
}

void Zombie::SetRow(int theRow)
{
	PVZP_ASSERT(theRow >= 0 && theRow <= MAX_GRID_SIZE_Y);

	mRow = theRow;
	mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, mRow, 4);
}

void Zombie::RiseFromGrave(int theCol, int theRow)
{
	PVZP_ASSERT(mZombiePhase == ZombiePhase::PHASE_ZOMBIE_NORMAL);

	mPosX = mBoard->GridToPixelX(theCol, mRow) - 25;
	mPosY = GetPosYBasedOnRow(theRow);
	SetRow(theRow);
	mX = static_cast<int>(mPosX);
	mY = static_cast<int>(mPosY);
	mAltitude = CLIP_HEIGHT_OFF;
	mZombiePhase = ZombiePhase::PHASE_RISING_FROM_GRAVE;
	mPhaseCounter = 150;

	if (mBoard->StageHasPool())
	{
		mAltitude = -150.0f;
		mInPool = true;
		mPhaseCounter = 50;
		mZombieHeight = ZombieHeight::HEIGHT_ZOMBIE_NORMAL;

		StartWalkAnim(0);
		ReanimIgnoreClipRect("Zombie_duckytube", false);
		ReanimIgnoreClipRect("Zombie_whitewater", false);
		ReanimIgnoreClipRect("Zombie_outerarm_hand", false);
		ReanimIgnoreClipRect("Zombie_innerarm3", false);

		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
		OverrideParticleScale(aParticle);

		if (mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE && aParticle)
		{
			aBodyReanim->AttachParticleToTrack("anim_cone", aParticle, 37.0f, 20.0f);
		}
		else if (mZombieType == ZombieType::ZOMBIE_PAIL && aParticle)
		{
			aBodyReanim->AttachParticleToTrack("anim_bucket", aParticle, 37.0f, 20.0f);
		}
		else if (aParticle)
		{
			aBodyReanim->AttachParticleToTrack("anim_head1", aParticle, 30.0f, 20.0f);
		}

		PvzpParticleSystem* aParticle2 = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
		if (aParticle2)
		{
			OverrideParticleScale(aParticle2);
			aBodyReanim->AttachParticleToTrack("Zombie_outerarm_upper", aParticle2, 5.0f, 5.0f);
		}

		PvzpParticleSystem* aParticle3 = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZOMBIE_SEAWEED);
		if (aParticle3)
		{
			OverrideParticleScale(aParticle3);
			aBodyReanim->AttachParticleToTrack("Zombie_duckytube", aParticle3, 77.0f, 20.0f);
		}

		PoolSplash(false);
	}
	else
	{
		int aParticleX = mPosX + 60;
		int aParticleY = mPosY + 110;
		if (IsOnHighGround())
		{
			aParticleY -= HIGH_GROUND_HEIGHT;
		}

		int aRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, theRow, 0);
		if (mApp->IsWhackAZombieLevel())
		{
			mApp->PlayFoley(FoleyType::FOLEY_DIRT_RISE);
			mApp->AddPvzpParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_WHACK_A_ZOMBIE_RISE);
		}
		else
		{
			mApp->PlayFoley(FoleyType::FOLEY_GRAVESTONE_RUMBLE);
			mApp->AddPvzpParticle(aParticleX, aParticleY, aRenderOrder, ParticleEffect::PARTICLE_ZOMBIE_RISE);
		}
	}
}

bool Zombie::IsZombotany(ZombieType theZombieType)
{
	return
		theZombieType == ZombieType::ZOMBIE_PEA_HEAD ||
		theZombieType == ZombieType::ZOMBIE_SNOWPEA_HEAD ||
		theZombieType == ZombieType::ZOMBIE_ICESHROOM_HEAD ||
		theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD ||
		theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
		theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD ||
		theZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
		theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD ||
		theZombieType == ZombieType::ZOMBIE_THREEPEATER_HEAD ||
		theZombieType == ZombieType::ZOMBIE_FUMESHROOM_HEAD ||
		theZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD;
}

bool Zombie::ZombieTypeCanGoInPool(ZombieType theZombieType)
{
	return
		theZombieType == ZombieType::ZOMBIE_NORMAL ||
		theZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE ||
		theZombieType == ZombieType::ZOMBIE_PAIL ||
		theZombieType == ZombieType::ZOMBIE_FLAG ||
		Zombie::IsSnorkelType(theZombieType) ||
		theZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER ||
		theZombieType == ZombieType::ZOMBIE_PEA_HEAD ||
		theZombieType == ZombieType::ZOMBIE_SNOWPEA_HEAD ||
		theZombieType == ZombieType::ZOMBIE_ICESHROOM_HEAD ||
		theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD ||
		theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD ||
		theZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
		theZombieType == ZombieType::ZOMBIE_FUMESHROOM_HEAD ||
		theZombieType == ZombieType::ZOMBIE_UMBRELLA_HEAD ||
		theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD;
}

bool Zombie::ZombieTypeCanGoOnHighGround(ZombieType theZombieType)
{
	return theZombieType != ZombieType::ZOMBIE_ZAMBONI && theZombieType != ZombieType::ZOMBIE_BOBSLED;
}

Rect Zombie::GetZombieRect()
{
	Rect aZombieRect = mZombieRect;
	if (IsWalkingBackwards())
	{
		aZombieRect.mX = mWidth - aZombieRect.mX - aZombieRect.mWidth;
	}

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	aZombieRect.Offset(mX, mY + aDrawPos.mBodyY);
	if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
	{
		aZombieRect.mHeight -= aDrawPos.mClipHeight;
		aZombieRect.mHeight = std::max(aZombieRect.mHeight, 0);
	}

	return aZombieRect;
}

Rect Zombie::GetZombieAttackRect()
{
	Rect aAttackRect = mZombieAttackRect;
	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT || mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP)
	{
		aAttackRect = Rect(-40, 0, 100, 115);
	}

	if (IsWalkingBackwards())
	{
		aAttackRect.mX = mWidth - aAttackRect.mX - aAttackRect.mWidth;
	}

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	aAttackRect.Offset(mX, mY + aDrawPos.mBodyY);
	if (aDrawPos.mClipHeight > CLIP_HEIGHT_LIMIT)
	{
		aAttackRect.mHeight -= aDrawPos.mClipHeight;
	}

	return aAttackRect;
}

PvzpParticleSystem* Zombie::AddAttachedParticle(int thePosX, int thePosY, ParticleEffect theEffect)
{
	if (mDead)
		return nullptr;

	if (IsFullOfAttachments(mAttachmentID))
		return nullptr;

	PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(mX + thePosX, mY + thePosY, 0, theEffect);
	if (aParticle)
	{
		AttachParticle(mAttachmentID, aParticle, thePosX, thePosY);
	}

	return aParticle;
}

Reanimation* Zombie::AddAttachedReanim(int thePosX, int thePosY, ReanimationType theReanimType)
{
	if (mDead)
		return nullptr;

	Reanimation* aReanim = mApp->AddReanimation(mX + thePosX, mY + thePosY, 0, theReanimType);
	if (aReanim)
	{
		AttachReanim(mAttachmentID, aReanim, thePosX, thePosY);
	}

	return aReanim;
}

void Zombie::RemoveIceTrap()
{
	mIceTrapCounter = 0;
	if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		BalloonPropellerHatSpin(true);
	}

	UpdateAnimSpeed();
	StartZombieSound();
}

void Zombie::HitIceTrap()
{
	bool cold = false;
	if (mChilledCounter > 0 || mIceTrapCounter != 0)
	{
		cold = true;
	}

	ApplyChill(true);
	// MY MOD: the screen door zombie gets chilled and hurt, but never frozen
	if (mZombieType == ZombieType::ZOMBIE_DOOR && ModDifficulty(mApp) >= 2)
	{
		TakeDamage(20, 1U);
		return;
	}
	if (!CanBeFrozen())
		return;

	if (mInPool)
	{
		mIceTrapCounter = 300;
	}
	else if (cold)
	{
		mIceTrapCounter = RandRangeInt(300, 400);
	}
	else
	{
		mIceTrapCounter = RandRangeInt(400, 600);
	}
	if (ModUmbrellaPresent()) // MY MOD
		mIceTrapCounter /= 2;

	StopZombieSound();
	if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		BalloonPropellerHatSpin(false);
	}
	if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
	{
		mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
	}

	TakeDamage(20, 1U);
	UpdateAnimSpeed();
}

bool Zombie::IsTangleKelpTarget()
{
	if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER)
		return true;

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mSeedType == SeedType::SEED_TANGLEKELP && aPlant->mTargetZombieID == mBoard->ZombieGetID(this))
		{
			return true;
		}
	}

	return false;
}

bool Zombie::IsSquashTarget(Plant* theExcept)
{
	ZombieID anId = mBoard->ZombieGetID(this);

	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant != theExcept && aPlant->mSeedType == SeedType::SEED_SQUASH && aPlant->mTargetZombieID == anId)
		{
			return true;
		}
	}

	return false;
}

bool Zombie::IsFireResistant()
{
	return
		mZombieType == ZombieType::ZOMBIE_CATAPULT ||
		mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
		mShieldType == ShieldType::SHIELDTYPE_DOOR ||
		mShieldType == ShieldType::SHIELDTYPE_LADDER;
}

void Zombie::BalloonPropellerHatSpin(bool theSpinning)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	ReanimatorTrackInstance* aHatTrackInstance = aBodyReanim->GetTrackInstanceByName("hat");
	Reanimation* aPropellerReanim = FindReanimAttachment(aHatTrackInstance->mAttachmentID);
	if (aPropellerReanim)
	{
		if (theSpinning)
		{
			aPropellerReanim->mAnimRate = aPropellerReanim->mDefinition->mFPS;
		}
		else
		{
			aPropellerReanim->mAnimRate = 0.0f;
		}
	}
}

void Zombie::RemoveButter()
{
	if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		BalloonPropellerHatSpin(true);
	}

	if (Zombie::IsZombotany(mZombieType) || HasNutHead())
	{
		Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
		if (aHeadReanim)
		{
			if ((mZombieType == ZombieType::ZOMBIE_PEA_HEAD || mZombieType == ZombieType::ZOMBIE_SNOWPEA_HEAD) && aHeadReanim->IsAnimPlaying("anim_shooting"))
			{
				aHeadReanim->mAnimRate = 35.0f;
			}
			else if (mZombieType == ZombieType::ZOMBIE_GATLING_HEAD && aHeadReanim->IsAnimPlaying("anim_shooting"))
			{
				aHeadReanim->mAnimRate = 38.0f;
			}
			else
			{
				aHeadReanim->mAnimRate = 15.0f;
			}
		}
	}

	UpdateAnimSpeed();
	StartZombieSound();
}

void Zombie::ApplyButter()
{
	if (!mHasHead || !CanBeFrozen())
		return;

	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_BOSS || IsTangleKelpTarget() || IsBobsledTeamWithSled() || IsFlying())
		return;

	mButteredCounter = 400;
	Zombie* aZombie = mBoard->ZombieTryToGet(mRelatedZombieID);
	if (aZombie)
	{
		aZombie->mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
		mRelatedZombieID = ZombieID::ZOMBIEID_NULL;
	}

	if (mZombieType == ZombieType::ZOMBIE_POGO)
	{
		mAltitude = 0.0f;
		if (mOnHighGround)
		{
			mAltitude += HIGH_GROUND_HEIGHT;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		BalloonPropellerHatSpin(false);
	}
	else if (Zombie::IsZombotany(mZombieType) || HasNutHead())
	{
		Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
		if (aHeadReanim)
		{
			aHeadReanim->mAnimRate = 0.0f;
		}
	}

	UpdateAnimSpeed();
	StopZombieSound();
}

void Zombie::MowDown()
{
	if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED || mZombieType == ZombieType::ZOMBIE_BOSS)
		return;

	if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
		mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
		DieWithLoot();
		return;
	}

	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
		mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
		DieWithLoot();
		return;
	}

	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
		mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED ||
		Zombie::IsGargType(mZombieType) ||
		mZombieType == ZombieType::ZOMBIE_BUNGEE ||
		mZombieType == ZombieType::ZOMBIE_DIGGER ||
		mZombieType == ZombieType::ZOMBIE_IMP ||
		mZombieType == ZombieType::ZOMBIE_YETI ||
		mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER ||
		IsBobsledTeamWithSled() ||
		IsFlying() ||
		mInPool)
	{
		Reanimation* aPuffReanim = mApp->AddReanimation(mPosX - 73.0f, mPosY - 56.0f, mRenderOrder + 2, ReanimationType::REANIM_PUFF);
		aPuffReanim->SetFramesForLayer("anim_puff");
		mApp->AddPvzpParticle(mPosX + 110.0f, mPosY + 0.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_MOWER_CLOUD);

		if (mBoard->mPlantRow[mRow] != PlantRowType::PLANTROW_POOL)
		{
			DropHead(0U);
			DropArm(0U);
			DropHelm(0U);
			DropShield(0U);
		}

		DieWithLoot();
		return;
	}

	if (mIceTrapCounter > 0)
	{
		RemoveIceTrap();
	}
	mButteredCounter = std::min(mButteredCounter, 0);

	DropShield(0U);
	DropHelm(0U);
	if (mZombieType == ZombieType::ZOMBIE_FLAG)
	{
		DropFlag();
	}
	else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
	{
		DropPole();
	}
	else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER || mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		DropHead(0U);
	}
	else if (mZombieType == ZombieType::ZOMBIE_POGO)
	{
		DropHead(0U);
		mAltitude = 0.0f;
	}

	Reanimation* aMoweredReanim = mApp->AddReanimation(0.0f, 0.0f, mRenderOrder, ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE);
	aMoweredReanim->mAnimRate = 8.0f;
	aMoweredReanim->mIsAttachment = false;
	aMoweredReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD;
	mMoweredReanimID = mApp->ReanimationGetID(aMoweredReanim);
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_MOWERED;
	DropLoot();
}

void Zombie::RemoveColdEffects()
{
	if (mIceTrapCounter > 0)
	{
		RemoveIceTrap();
	}

	if (mChilledCounter > 0)
	{
		mChilledCounter = 0;
		UpdateAnimSpeed();
	}
}

void Zombie::ApplyBurn()
{
	if (mDead || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED)
		return;

	if (ResistInstaKill()) // MY MOD
		return;

	if (ModSurvivesInstaKill() || mZombieType == ZombieType::ZOMBIE_BOSS) // MY MOD
	{
		TakeDamage(gModInstaDamage, 0U); // shield, then helmet, then body
		return;
	}

	if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD && !mHasHead)
	{
		mApp->RemoveReanimation(mSpecialHeadReanimID);
		mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
	}

	if (mIceTrapCounter > 0)
	{
		RemoveIceTrap();
	}
	mButteredCounter = std::min(mButteredCounter, 0);

	AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);
	BungeeDropPlant();

	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
		mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_IN_JUMP ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_RIDING ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED ||
		mInPool)
	{
		DieWithLoot();
	}
	else if (mZombieType == ZOMBIE_BUNGEE || mZombieType == ZOMBIE_YETI || Zombie::IsZombotany(mZombieType) || IsBobsledTeamWithSled() || IsFlying() || !mHasHead)
	{
		SetAnimRate(0.0f);
		Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
		if (aHeadReanim)
		{
			aHeadReanim->mAnimRate = 0.0f;
		}

		mZombiePhase = ZombiePhase::PHASE_ZOMBIE_BURNED;
		mPhaseCounter = 300;
		mJustGotShotCounter = 0;
		DropLoot();

		if (mZombieType == ZombieType::ZOMBIE_BALLOON)
		{
			BalloonPropellerHatSpin(false);
		}
	}
	else
	{
		ReanimationType aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED;
		float aCharredPosX = mPosX + 22.0f;
		float aCharredPosY = mPosY - 10.0f;
		if (mZombieType == ZombieType::ZOMBIE_BALLOON)
		{
			aCharredPosY += 31.0f;
		}
		if (mZombieType == ZombieType::ZOMBIE_IMP)
		{
			aCharredPosX -= 6.0f;
			aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_IMP;
		}
		if (mZombieType == ZombieType::ZOMBIE_DIGGER)
		{
			if (IsWalkingBackwards())
			{
				aCharredPosX += 14.0f;
			}
			aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER;
		}
		if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
		{
			aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI;
			aCharredPosX += 61.0f;
			aCharredPosY -= 16.0f;
		}
		if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
		{
			aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT;
			aCharredPosX -= 36.0f;
			aCharredPosY -= 20.0f;
		}
		if (Zombie::IsGargType(mZombieType))
		{
			aReanimType = ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR;
			aCharredPosX -= 15.0f;
			aCharredPosY -= 10.0f;
		}

		Reanimation* aCharredReanim = mApp->AddReanimation(aCharredPosX, aCharredPosY, mRenderOrder, aReanimType);
		aCharredReanim->mAnimRate *= RandRangeFloat(0.9f, 1.1f);
		if (mZombiePhase == ZombiePhase::PHASE_DIGGER_WALKING_WITHOUT_AXE)
		{
			aCharredReanim->SetFramesForLayer("anim_crumble_noaxe");
		}
		else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
		{
			aCharredReanim->SetFramesForLayer("anim_crumble");
		}
		else if ((Zombie::IsGargType(mZombieType)) && !mHasObject)
		{
			aCharredReanim->SetImageOverride("impblink", IMAGE_BLANK);
			aCharredReanim->SetImageOverride("imphead", IMAGE_BLANK);
		}

		float aCharredScale = mScaleZombie;
		if (mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
		{
			aCharredScale = 1.0f;
		}

		if (aCharredScale != 1.0f)
		{
			aCharredReanim->mOverlayMatrix.m00 = aCharredScale;
			aCharredReanim->mOverlayMatrix.m11 = aCharredScale;
			aCharredReanim->mOverlayMatrix.m02 += 20.0f - aCharredScale * 20.0f;
			aCharredReanim->mOverlayMatrix.m12 += 120.0f - aCharredScale * 120.0f;
			aCharredReanim->OverrideScale(aCharredScale, aCharredScale);
		}

		if (IsWalkingBackwards())
		{
			aCharredReanim->OverrideScale(-aCharredScale, aCharredScale);
			aCharredReanim->mOverlayMatrix.m02 += 60.0f * aCharredScale;
		}

		DieWithLoot();
	}

	if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
	{
		BobsledBurn();
	}
}

void Zombie::AttachShield()
{
	const char* aTrackName = nullptr;
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	switch (mShieldType)
	{
	case ShieldType::SHIELDTYPE_DOOR:
		ShowDoorArms(true);
		ReanimShowPrefix("Zombie_outerarm_screendoor", RENDER_GROUP_OVER_SHIELD);
		aTrackName = "anim_screendoor";
		break;
	case ShieldType::SHIELDTYPE_NEWSPAPER:
		ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_OVER_SHIELD);
		aTrackName = "Zombie_paper_paper";
		break;
	case ShieldType::SHIELDTYPE_LADDER:
		ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_OVER_SHIELD);
		aTrackName = "Zombie_ladder_1";
		break;
	case ShieldType::SHIELDTYPE_NONE:
	default:
		PVZP_ASSERT(false);
		return;
	}

	aBodyReanim->AssignRenderGroupToTrack(aTrackName, RENDER_GROUP_SHIELD);
}

// MY MOD: the Doom Cob does 10800 damage, which nothing is immune to
void Zombie::ModNovaHit()
{
	if (IsDeadOrDying())
		return;

	if (mZombieType == ZombieType::ZOMBIE_BOSS || mBodyHealth + mHelmHealth + mShieldHealth + mFlyingHealth > 10800)
	{
		TakeDamage(10800, 0U);
		return;
	}

	mModNova = true;
	ApplyBurn();
}

// MY MOD: an instakill only knocks the screen door off a screen door zombie
bool Zombie::ResistInstaKill()
{
	if (mZombieType != ZombieType::ZOMBIE_DOOR || mModNova || ModDifficulty(mApp) < 2)
		return false;

	if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
		DropShield(0U);
	return true;
}

// MY MOD
void Zombie::ModConvertToHelmet()
{
	ReanimShowPrefix("anim_cone", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_bucket", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	mHelmType = HelmType::HELMTYPE_FOOTBALL;
	mHelmHealth = 1400;
	mHelmMaxHealth = 1400;
	ModHelmetOffset(mApp);
}

// MY MOD: basics first, then coneheads, then bucketheads
void Zombie::ModCallHelmet()
{
	std::vector<Zombie*> aChoices[3];
	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead || !aZombie->mHasHead || aZombie->IsDeadOrDying() || aZombie->mMindControlled || !aZombie->IsOnBoard() ||
			aZombie->mFromWave == Zombie::ZOMBIE_WAVE_WINNER || aZombie->mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED ||
			aZombie->mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
			continue;

		ZombieType aType = aZombie->mZombieType;
		if ((aType == ZombieType::ZOMBIE_NORMAL || aType == ZombieType::ZOMBIE_DUCKY_TUBE) && aZombie->mHelmType == HelmType::HELMTYPE_NONE)
			aChoices[0].push_back(aZombie);
		else if (aType == ZombieType::ZOMBIE_TRAFFIC_CONE && aZombie->mHelmType == HelmType::HELMTYPE_TRAFFIC_CONE)
			aChoices[1].push_back(aZombie);
		else if (aType == ZombieType::ZOMBIE_PAIL && aZombie->mHelmType == HelmType::HELMTYPE_PAIL)
			aChoices[2].push_back(aZombie);
	}

	mApp->PlayFoley(FoleyType::FOLEY_PLASTIC_HIT);
	for (std::vector<Zombie*>& aList : aChoices)
	{
		if (!aList.empty())
		{
			aList[Rand(static_cast<int>(aList.size()))]->ModConvertToHelmet();
			return;
		}
	}

	// Nobody to upgrade: a new Helmet zombie appears on the football zombie
	Zombie* aZombie = mBoard->AddZombieInRow(ZombieType::ZOMBIE_NORMAL, mRow, mFromWave);
	if (aZombie)
	{
		aZombie->mPosX = mPosX + 20.0f;
		aZombie->mX = static_cast<int>(aZombie->mPosX);
		aZombie->ModConvertToHelmet();
	}
}

// MY MOD: a Gargantuar or Imp in a water lane
bool Zombie::IsWaterThrower() const
{
	return (Zombie::IsGargType(mZombieType) ||
		mZombieType == ZombieType::ZOMBIE_IMP) && mBoard &&
		mFromWave != Zombie::ZOMBIE_WAVE_CUTSCENE && mBoard->StageHasPool() && mRow >= 0 && mRow < MAX_GRID_SIZE_Y &&
		mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL;
}

void Zombie::DetachShield()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		if (mShieldType == ShieldType::SHIELDTYPE_DOOR)
		{
			ShowDoorArms(false);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_NEWSPAPER)
		{
			ReanimShowPrefix("Zombie_paper_hands", RENDER_GROUP_NORMAL);
		}
		else if (mShieldType == ShieldType::SHIELDTYPE_LADDER)
		{
#ifdef PVZP_DO_FIX_BUGS
			if (mHasArm)  // fixes lost arms regrowing after a ladder zombie places its ladder
			{
				ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_NORMAL);
			}
#else
			ReanimShowPrefix("Zombie_outerarm", RENDER_GROUP_NORMAL);
#endif
			mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
			if (mIsEating)
			{
				PlayZombieReanim("anim_eat", ReanimLoopType::REANIM_LOOP, 20, 0.0f);
			}
			else
			{
				StartWalkAnim(0);
			}
		}
		else
		{
			PVZP_ASSERT(false);
		}
	}

	mShieldType = ShieldType::SHIELDTYPE_NONE;
	mShieldHealth = 0;
}

void Zombie::ReanimShowPrefix(const char* theTrackPrefix, int theRenderGroup)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		aBodyReanim->AssignRenderGroupToPrefix(theTrackPrefix, theRenderGroup);
	}
}

void Zombie::ReanimShowTrack(const char* theTrackName, int theRenderGroup)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim)
	{
		aBodyReanim->AssignRenderGroupToTrack(theTrackName, theRenderGroup);
	}
}

void Zombie::PlayDeathAnim(unsigned int theDamageFlags)
{
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED || mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED)
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("anim_death"))
	{
		DieNoLoot();
		return;
	}
	if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER && mZombiePhase != ZombiePhase::PHASE_DOLPHIN_WALKING_IN_POOL)
	{
		DieNoLoot();
		return;
	}
	if (mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL || mZombiePhase == ZombiePhase::PHASE_SNORKEL_WALKING)
	{
		DieNoLoot();
		return;
	}

	if (mIceTrapCounter > 0)
	{
		AddAttachedParticle(75, 106, ParticleEffect::PARTICLE_ICE_TRAP_RELEASE);
		mIceTrapCounter = 0;
	}
	mButteredCounter = std::min(mButteredCounter, 0);
	if (mYuckyFace)
	{
		ShowYuckyFace(false);
		mYuckyFace = false;
		mYuckyFaceCounter = 0;
	}

	if (TestBit(theDamageFlags, static_cast<int>(DamageFlags::DAMAGE_DOESNT_LEAVE_BODY)))
	{
		if (mZombieType != ZombieType::ZOMBIE_BOSS && !Zombie::IsGargType(mZombieType))
		{
			DieNoLoot();
			return;
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_POGO)
	{
		mAltitude = 0.0f;
	}

	AttachmentReanimTypeDie(mAttachmentID, ReanimationType::REANIM_ZOMBIE_SURPRISE);
	StopEating();

	if (mShieldType != ShieldType::SHIELDTYPE_NONE)
	{
		DropShield(1U);
	}
	if (mZombieType == ZombieType::ZOMBIE_SQUASH_HEAD && !mHasHead)
	{
		mApp->RemoveReanimation(mSpecialHeadReanimID);
		mSpecialHeadReanimID = ReanimationID::REANIMATIONID_NULL;
	}

	mVelX = 0.0f;
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_DYING;
	if (mZombieHeight == ZombieHeight::HEIGHT_ZOMBIQUARIUM)
	{
		PlayZombieReanim("anim_aquarium_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 14.0f);
		return;
	}
	if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER)
	{
		mZombieHeight = ZombieHeight::HEIGHT_FALLING;
	}

	float aDeathAnimRate;
	if (Zombie::IsFootballType(mZombieType))
	{
		aDeathAnimRate = 24.0f;
	}
	else if (Zombie::IsGargType(mZombieType))
	{
		aDeathAnimRate = 14.0f;
		mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);
	}
	else if (Zombie::IsSnorkelType(mZombieType))
	{
		aDeathAnimRate = 14.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
	{
		aDeathAnimRate = 18.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_YETI)
	{
		aDeathAnimRate = 14.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		aDeathAnimRate = 18.0f;

		BossDie();
		Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
		aHeadReanim->PlayReanim("anim_death", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aDeathAnimRate);
	}
	else
	{
		aDeathAnimRate = RandRangeFloat(24.0f, 30.0f);
	}

	const char* aDeathTrackName = "anim_death";
	int aDeathAnimHit = Rand(100);
	bool aCanDoSuperLongDeath = mApp->HasFinishedAdventure() || mBoard->mLevel > 5;
	if (mInPool && aBodyReanim->TrackExists("anim_waterdeath"))
	{
		aDeathTrackName = "anim_waterdeath";
		ReanimIgnoreClipRect("Zombie_duckytube", false);
	}
	else if (aDeathAnimHit == 99 && aBodyReanim->TrackExists("anim_superlongdeath") && aCanDoSuperLongDeath && mChilledCounter == 0 && mBoard->CountZombiesOnScreen() <= 5)
	{
		aDeathAnimRate = 14.0f;
		aDeathTrackName = "anim_superlongdeath";
	}
	else if (aDeathAnimHit > 50 && aBodyReanim->TrackExists("anim_death2"))
	{
		aDeathTrackName = "anim_death2";
	}

	PlayZombieReanim(aDeathTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, aDeathAnimRate);
	ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}

void Zombie::DoDaisies()
{
	if (IsWalkingBackwards())
		return;

	if (mBoard->mPlantRow[mRow] == PlantRowType::PLANTROW_POOL)
		return;

	if (mZombieType == ZombieType::ZOMBIE_BOBSLED || mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
		return;

	if (mBoard->StageHasRoof())
		return;

	float aOffsetX = 20.0f;
	float aOffsetY = 100.0f;
	if (Zombie::IsFootballType(mZombieType) || mZombieType == ZombieType::ZOMBIE_DANCER || mZombieType == ZombieType::ZOMBIE_BACKUP_DANCER)
	{
		aOffsetX += 160.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_POGO)
	{
		aOffsetY += 120.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		aOffsetY += 30.0f;
		aOffsetX += 110.0f;
	}
	if (mBoard->StageHasGraveStones())
	{
		aOffsetY += 15.0f;
	}

	int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mRow, 5);
	mApp->AddPvzpParticle(mX + aOffsetX, mY + aOffsetY, aRenderPosition, ParticleEffect::PARTICLE_ZOMBIE_DAISIES);
}

void Zombie::UpdateDeath()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
	{
		DieNoLoot();
		return;
	}

	if (mZombieHeight == ZombieHeight::HEIGHT_FALLING)
	{
		UpdateZombieFalling();
	}
	if (Zombie::IsGargType(mZombieType))
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.89f))
		{
			mBoard->ShakeBoard(0, 3);
		}
		else if (aBodyReanim->ShouldTriggerTimedEvent(0.98f))
		{
			mBoard->ShakeBoard(0, 1);
		}
	}

	if (!mInPool)
	{
		float aFallTime;
		switch (ModBodyType()) // MY MOD
		{
		case ZombieType::ZOMBIE_SNORKEL:
		case ZombieType::ZOMBIE_SNORKEL_BOX:
		case ZombieType::ZOMBIE_ZAMBONI:
		case ZombieType::ZOMBIE_DOLPHIN_RIDER:
		case ZombieType::ZOMBIE_BUNGEE:
		case ZombieType::ZOMBIE_CATAPULT:
		case ZombieType::ZOMBIE_IMP:
		case ZombieType::ZOMBIE_BOSS:
			aFallTime = -1.0f;
			break;

		case ZombieType::ZOMBIE_NORMAL:
		case ZombieType::ZOMBIE_FLAG:
		case ZombieType::ZOMBIE_TRAFFIC_CONE:
		case ZombieType::ZOMBIE_PAIL:
		case ZombieType::ZOMBIE_DOOR:
		case ZombieType::ZOMBIE_PEA_HEAD:
		case ZombieType::ZOMBIE_SNOWPEA_HEAD:
		case ZombieType::ZOMBIE_ICESHROOM_HEAD:
		case ZombieType::ZOMBIE_WALLNUT_HEAD:
		case ZombieType::ZOMBIE_THREEPEATER_HEAD:
		case ZombieType::ZOMBIE_FUMESHROOM_HEAD:
		case ZombieType::ZOMBIE_UMBRELLA_HEAD:
		case ZombieType::ZOMBIE_TALLNUT_HEAD:
		case ZombieType::ZOMBIE_JALAPENO_HEAD:
		case ZombieType::ZOMBIE_GATLING_HEAD:
		case ZombieType::ZOMBIE_SQUASH_HEAD:
		case ZombieType::ZOMBIE_DUCKY_TUBE:
			if (aBodyReanim->IsAnimPlaying("anim_superlongdeath"))
			{
				aFallTime = 0.788f;
			}
			else if (aBodyReanim->IsAnimPlaying("anim_death2"))
			{
				aFallTime = 0.71f;
			}
			else
			{
				aFallTime = 0.77f;
			}
			break;

		case ZombieType::ZOMBIE_POLEVAULTER:
			aFallTime = 0.68f;
			break;

		case ZombieType::ZOMBIE_FOOTBALL:
		case ZombieType::ZOMBIE_GIGA_FOOTBALL:
			aFallTime = 0.52f;
			break;

		case ZombieType::ZOMBIE_NEWSPAPER:
			aFallTime = 0.63f;
			break;

		case ZombieType::ZOMBIE_DANCER:
		case ZombieType::ZOMBIE_BACKUP_DANCER:
			aFallTime = 0.83f;
			break;

		case ZombieType::ZOMBIE_BOBSLED:
			aFallTime = 0.81f;
			break;

		case ZombieType::ZOMBIE_JACK_IN_THE_BOX:
			aFallTime = 0.64f;
			break;

		case ZombieType::ZOMBIE_BALLOON:
			aFallTime = 0.68f;
			break;

		case ZombieType::ZOMBIE_DIGGER:
			aFallTime = 0.85f;
			break;

		case ZombieType::ZOMBIE_POGO:
			aFallTime = 0.84f;
			break;

		case ZombieType::ZOMBIE_YETI:
			aFallTime = 0.68f;
			break;

		case ZombieType::ZOMBIE_LADDER:
			aFallTime = 0.62f;
			break;

		case ZombieType::ZOMBIE_GARGANTUAR:
		case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
		case ZombieType::ZOMBIE_TALLNUT_GARGANTUAR:
			aFallTime = 0.86f;
			break;

		default:
			aFallTime = -1.0f;
			break;
		}

		if (aFallTime > 0 && aBodyReanim->ShouldTriggerTimedEvent(aFallTime))
		{
			mApp->PlayFoley(FoleyType::FOLEY_ZOMBIE_FALLING);
			if (Zombie::IsGargType(mZombieType))
			{
				mApp->PlayFoley(FoleyType::FOLEY_THUMP);
			}

			if (mBoard->mDaisyMode)
			{
				DoDaisies();
			}
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_BOSS)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.1f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.12f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.15f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.19f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.2f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.26f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.3f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.4f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.42f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.5f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.58f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.61f) ||
			aBodyReanim->ShouldTriggerTimedEvent(0.71f))
		{
			float aExplosionPosX = RandRangeFloat(600.0f, 750.0f);
			float aExplosionPosY = RandRangeFloat(50.0f, 300.0f);
			mApp->AddPvzpParticle(aExplosionPosX, aExplosionPosY, static_cast<int>(RenderLayer::RENDER_LAYER_TOP), ParticleEffect::PARTICLE_BOSS_EXPLOSION);
			mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
		}

		Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
		if (aBodyReanim->ShouldTriggerTimedEvent(0.93f))
		{
			mBoard->ShakeBoard(1, 2);
			mApp->PlayFoley(FoleyType::FOLEY_BOSS_EXPLOSION_SMALL);
			mApp->PlayFoley(FoleyType::FOLEY_THUMP);
		}

		if (aBodyReanim->ShouldTriggerTimedEvent(0.99f))
		{
			aHeadReanim->PlayReanim("anim_flag", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 30.0f);
		}

		if (aHeadReanim->IsAnimPlaying("anim_flag") && aHeadReanim->mLoopCount > 0)
		{
			aHeadReanim->PlayReanim("anim_flag_loop", ReanimLoopType::REANIM_LOOP, 20, 17.0f);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			DropLoot();
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI && mPhaseCounter > 0)
	{
		mPhaseCounter--;
		if (mPhaseCounter == 0)
		{
			aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
			if (aBodyReanim->IsTrackShowing("anim_wheelie2"))
			{
				mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION2);
			}
			else
			{
				mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_ZAMBONI_EXPLOSION);
			}

			DieWithLoot();
			mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		mPhaseCounter--;
		if (mPhaseCounter == 0)
		{
			mApp->AddPvzpParticle(mPosX + 80.0f, mPosY + 60.0f, mRenderOrder + 1, ParticleEffect::PARTICLE_CATAPULT_EXPLOSION);
			DieWithLoot();
			mApp->PlayFoley(FoleyType::FOLEY_EXPLOSION);
		}
	}
	else if (mZombieFade == -1 && aBodyReanim->mLoopCount > 0 && mZombieType != ZombieType::ZOMBIE_BOSS)
	{
		mZombieFade = mInPool ? 10 : 100;
	}
}

void Zombie::UpdateMowered()
{
	Reanimation* aMoweredReanim = mApp->ReanimationTryToGet(mMoweredReanimID);
	if (aMoweredReanim == nullptr || aMoweredReanim->mLoopCount > 0)
	{
		DropHead(0U);
		DropArm(0U);
		DieWithLoot();
	}
}

bool Zombie::HasShadow()
{
	if (mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING_PAUSE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_RISE_WITHOUT_AXE ||
		mZombiePhase == ZombiePhase::PHASE_DIGGER_TUNNELING ||
		mZombiePhase == ZombiePhase::PHASE_RISING_FROM_GRAVE ||
		mZombiePhase == ZombiePhase::PHASE_DANCER_RISING ||
		mZombiePhase == ZombiePhase::PHASE_BOBSLED_BOARDING ||
		mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_IN_VAULT ||
		mZombiePhase == ZombiePhase::PHASE_DOLPHIN_INTO_POOL ||
		mZombiePhase == ZombiePhase::PHASE_SNORKEL_INTO_POOL)
		return false;

	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
		mZombieType == ZombieType::ZOMBIE_CATAPULT ||
		mZombieType == ZombieType::ZOMBIE_BOSS)
		return false;

	if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		if (!IsOnBoard() || mHitUmbrella)
		{
			return false;
		}
	}

	if (mZombieHeight == ZombieHeight::HEIGHT_DRAGGED_UNDER ||
		mZombieHeight == ZombieHeight::HEIGHT_IN_TO_CHIMNEY ||
		mZombieHeight == ZombieHeight::HEIGHT_GETTING_BUNGEE_DROPPED)
		return false;

	if (mInPool)
		return false;

	return mApp->mGameMode != GameMode::GAMEMODE_CHALLENGE_INVISIGHOUL || mFromWave == Zombie::ZOMBIE_WAVE_UI;
}

bool Zombie::SetupDrawZombieWon(Graphics* g)
{
	if (mFromWave != Zombie::ZOMBIE_WAVE_WINNER)
		return true;

	if (!mBoard->mCutScene->ShowZombieWalking())
		return false;

	switch (mBoard->mBackground)
	{
	case BackgroundType::BACKGROUND_1_DAY:
	case BackgroundType::BACKGROUND_2_NIGHT:
		g->ClipRect(-123 - mX, -mY, BOARD_WIDTH, BOARD_HEIGHT);
		break;
	case BackgroundType::BACKGROUND_3_POOL:
	case BackgroundType::BACKGROUND_4_FOG:
		g->ClipRect(-172 - mX, -mY, BOARD_WIDTH, BOARD_HEIGHT);
		break;
	case BackgroundType::BACKGROUND_5_ROOF:
	case BackgroundType::BACKGROUND_6_BOSS:
		g->ClipRect(-220 - mX, -mY, BOARD_WIDTH, 187);
		break;
	default:
		break;
	}

	return true;
}

void Zombie::DrawShadow(Graphics* g)
{
	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	if (mApp->mGameScene == GameScenes::SCENE_ZOMBIES_WON && !SetupDrawZombieWon(g))
		return;

	// shadows look really dumb in Zombiquarium
	if (mApp->mGameMode == GAMEMODE_CHALLENGE_ZOMBIQUARIUM) return;

	int aShadowType = 0;
	float aShadowOffsetX = aDrawPos.mImageOffsetX;
	float aShadowOffsetY = aDrawPos.mImageOffsetY + aDrawPos.mBodyY;
	float aScale = mScaleZombie;
	aShadowOffsetX += mScaleZombie * 20.0f - 20.0f;
	if (IsOnBoard() && mBoard->StageIsNight())
	{
		aShadowType = 1;
	}

	if (Zombie::IsFootballType(mZombieType))
	{
		if (IsWalkingBackwards())
		{
			aShadowOffsetX -= 11.0f * mScaleZombie;
		}
		else
		{
			aShadowOffsetX += 20.0f + 21.0f * mScaleZombie;
		}
		aShadowOffsetY += 16.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
	{
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 5.0f;
		}
		else
		{
			aShadowOffsetX += 29.0f;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_POLEVAULTER)
	{
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += -5.0f;
		}
		else
		{
			aShadowOffsetX += 36.0f;
		}
		aShadowOffsetY += 11.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BOBSLED)
	{
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 13.0f;
		}
		else
		{
			aShadowOffsetX += 20.0f;
		}
		aShadowOffsetY += 13.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_IMP)
	{
		aScale *= 0.6f;
		aShadowOffsetY += 7.0f;
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 13.0f;
		}
		else
		{
			aShadowOffsetX += 25.0f;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_DIGGER)
	{
		aShadowOffsetY += 5.0f;
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 14.0f;
		}
		else
		{
			aShadowOffsetX += 17.0f;
		}
	}
	else if (Zombie::IsSnorkelType(mZombieType))
	{
		aShadowOffsetY += 5.0f;
		if (IsWalkingBackwards())
		{
			aShadowOffsetX -= 2.0f;
		}
		else
		{
			aShadowOffsetX += 35.0f;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_DOLPHIN_RIDER)
	{
		aShadowOffsetY += 11.0f;
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 15.0f;
		}
		else
		{
			aShadowOffsetX += 19.0f;
		}
	}
	else if (mZombieType == ZombieType::ZOMBIE_YETI)
	{
		aShadowOffsetY += 20.0f;
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 20.0f;
		}
		else
		{
			aShadowOffsetX += 3.0f;
		}
	}
	else if (Zombie::IsGargType(mZombieType))
	{
		aScale *= 1.5f;
		aShadowOffsetX += 27.0f;
		aShadowOffsetY += 7.0f;
	}
	else if (mApp->ReanimationTryToGet(mBodyReanimID) != nullptr)
	{
		if (IsWalkingBackwards())
		{
			aShadowOffsetX += 11.0f;
		}
		else
		{
			aShadowOffsetX += 23.0f;
		}
	}
	else
	{
		if (IsWalkingBackwards())
		{
			aShadowOffsetX -= 2.0f;
		}
		else
		{
			aShadowOffsetX += 35.f;
		}
	}

	if (mZombieType == ZombieType::ZOMBIE_NEWSPAPER)
	{
		aShadowOffsetY += 4.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BALLOON)
	{
		aShadowOffsetY += 13.0f;
	}
	else if (mZombieType == ZombieType::ZOMBIE_BUNGEE)
	{
		aShadowOffsetX -= 12.0f;
		aScale = PvzpAnimateCurveFloat(BUNGEE_ZOMBIE_HEIGHT - 1000, 100, mAltitude, 0.1f, 1.5f, PvzpCurves::CURVE_LINEAR);
	}

	if (mZombieHeight == ZombieHeight::HEIGHT_UP_LADDER || mZombieHeight == ZombieHeight::HEIGHT_FALLING ||
		mZombiePhase == ZombiePhase::PHASE_IMP_GETTING_THROWN || mZombieType == ZombieType::ZOMBIE_BUNGEE || IsBouncingPogo() || IsFlying())
	{
		aShadowOffsetY += mAltitude;
		if (mOnHighGround)
		{
			aShadowOffsetY -= HIGH_GROUND_HEIGHT;
		}
	}

	if (mInPool)
	{
		PvzpDrawImageCenterScaledF(g, IMAGE_WHITEWATER_SHADOW, aShadowOffsetX, aShadowOffsetY + 67.0f, aScale, aScale);
	}
	else
	{
		PvzpDrawImageCenterScaledF(g, aShadowType == 0 ? IMAGE_PLANTSHADOW : IMAGE_PLANTSHADOW2, aShadowOffsetX, aShadowOffsetY + 92.0f, aScale, aScale);
	}

	g->ClearClipRect();
}

void Zombie::GetTrackPosition(const char* theTrackName, float& thePosX, float& thePosY)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr)
	{
		thePosX = mPosX;
		thePosY = mPosY;
		return;
	}

	int aTrackIndex = aBodyReanim->FindTrackIndex(theTrackName);
	SexyTransform2D aMatrix;
	aBodyReanim->GetTrackMatrix(aTrackIndex, aMatrix);
	thePosX = aMatrix.m02 + mPosX;
	thePosY = aMatrix.m12 + mPosY;
}

bool Zombie::IsFlying()
{
	return mZombiePhase == ZombiePhase::PHASE_BALLOON_FLYING || mZombiePhase == ZombiePhase::PHASE_BALLOON_POPPING;
}

int Zombie::GetBobsledPosition()
{
	if (mZombieType != ZombieType::ZOMBIE_BOBSLED)
	{
		return -1;
	}

	if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL && mFollowerZombieID[0] == ZombieID::ZOMBIEID_NULL)
	{
		return -1;
	}

	if (mRelatedZombieID == ZombieID::ZOMBIEID_NULL)
	{
		return 0;
	}

	ZombieID anId = mBoard->ZombieGetID(this);
	Zombie* aLeaderZombie = mBoard->ZombieGet(mRelatedZombieID);
	for (int i = 0; i < NUM_BOBSLED_FOLLOWERS; i++)
	{
		if (aLeaderZombie->mFollowerZombieID[i] == anId)
		{
			return i + 1;
		}
	}

	PVZP_ASSERT(false);

	Sexy::Unreachable();
}

bool Zombie::IsBobsledTeamWithSled()
{
	return GetBobsledPosition() != -1;
}

bool Zombie::IsDeadOrDying()
{
	return
		mDead ||
		mZombiePhase == ZombiePhase::PHASE_ZOMBIE_DYING ||
		mZombiePhase == ZombiePhase::PHASE_ZOMBIE_BURNED ||
		mZombiePhase == ZombiePhase::PHASE_ZOMBIE_MOWERED;
}

void Zombie::UpdateZombieChimney()
{
	if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
	{
		mAltitude = PvzpAnimateCurve(4000, 5000, mBoard->mCutScene->mCutsceneTime, 200, 0, PvzpCurves::CURVE_EASE_IN);
	}
}

void Zombie::WalkIntoHouse()
{
	AttachmentDetachCrossFadeParticleType(mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);
	mFromWave = Zombie::ZOMBIE_WAVE_WINNER;
	ReanimReenableClipping();

	if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
	{
		mZombiePhase = ZombiePhase::PHASE_POLEVAULTER_POST_VAULT;
		StartWalkAnim(0);
	}

	if (mBoard->mBackground == BackgroundType::BACKGROUND_1_DAY || mBoard->mBackground == BackgroundType::BACKGROUND_2_NIGHT ||
		mBoard->mBackground == BackgroundType::BACKGROUND_3_POOL || mBoard->mBackground == BackgroundType::BACKGROUND_4_FOG)
	{
		mPosY = 290.0f;
		mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, 2, 0);

		if (Zombie::IsGargType(mZombieType))
		{
			mPosY += 30.0f;
		}
		else if (mZombiePhase == ZombiePhase::PHASE_POLEVAULTER_PRE_VAULT)
		{
			mPosX += 35.0f;
		}
		else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
		{
			mPosY += 15.0f;
		}

		if (mBoard->StageHasPool())
		{
			if (Zombie::IsFootballType(mZombieType))
			{
				mPosX -= 10.0f;
			}
			else
			{
				mPosX -= 80.0f;
			}
		}
	}
	else if (mBoard->mBackground == BackgroundType::BACKGROUND_5_ROOF || mBoard->mBackground == BackgroundType::BACKGROUND_6_BOSS)
	{
		mPosX = -180.0f;
		mPosY = 250.0f;
		mZombieHeight = ZombieHeight::HEIGHT_IN_TO_CHIMNEY;
		mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, 0, 2);

		if (Zombie::IsGargType(mZombieType))
		{
			mPosY += 5.0f;
		}
		else if (Zombie::IsFootballType(mZombieType))
		{
			mPosX -= 14.0f;
		}
		else if (mZombieType == ZombieType::ZOMBIE_ZAMBONI)
		{
			mPosX -= 28.0f;
		}

		Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
		if (aBodyReanim && aBodyReanim->TrackExists("anim_idle") && mZombieType != ZombieType::ZOMBIE_POLEVAULTER)
		{
			PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 15.0f);
		}
	}
}

void Zombie::BossPlayIdle()
{
	mZombiePhase = ZombiePhase::PHASE_BOSS_IDLE;
	mPhaseCounter = RandRangeInt(100, 200);
	PlayZombieReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 6.0f);
}

void Zombie::DrawBossFireBall(Graphics* g)
{
	MakeParentGraphicsFrame(g);

	Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
	if (aFireBallReanim)
	{
		aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_NORMAL);

		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);

		g->SetDrawMode(Graphics::DRAWMODE_NORMAL);
		aFireBallReanim->DrawRenderGroup(g, RENDER_GROUP_BOSS_FIREBALL_TOP);
	}
}

void Zombie::DrawBossBackArm(Graphics* g, const ZombieDrawPosition& theDrawPos)
{
	float aImageOffsetX = 0.0f;
	float aImageOffsetY = 0.0f;
	if (mZombiePhase == PHASE_BOSS_DROP_RV)
	{
		aImageOffsetY = (mTargetRow - 1) * 85.0f - mTargetCol * 20.0f;
		aImageOffsetX = mTargetCol * 80.0f;
	}
	else if (mZombiePhase == PHASE_BOSS_BUNGEES_ENTER || mZombiePhase == PHASE_BOSS_BUNGEES_DROP || mZombiePhase == PHASE_BOSS_BUNGEES_LEAVE)
	{
		aImageOffsetX = mTargetCol * 80.0f - 23.0f;
	}

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	aBodyReanim->mOverlayMatrix.m02 += aImageOffsetX;
	aBodyReanim->mOverlayMatrix.m12 += aImageOffsetY;
	DrawReanim(g, theDrawPos, RENDER_GROUP_BOSS_BACK_ARM);
	aBodyReanim->mOverlayMatrix.m02 -= aImageOffsetX;
	aBodyReanim->mOverlayMatrix.m12 -= aImageOffsetY;
}

void Zombie::BossRVAttack()
{
	RemoveColdEffects();
	mZombiePhase = ZombiePhase::PHASE_BOSS_DROP_RV;
	mTargetRow = RandRangeInt(0, mBoard->StageHas6Rows() ? 4 : 3);  // pool boss compatibility
	mTargetCol = RandRangeInt(0, 2);

	PlayZombieReanim("anim_RV_1", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 16.0f);
	mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Zombie::BossRVLanding()
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= mTargetCol && aPlant->mPlantCol <= mTargetCol + 2)
		{
			aPlant->Squish();
		}
	}

	mBoard->ShakeBoard(1, 2);
	mApp->PlaySample(SOUND_RVTHROW);

	mSummonCounter = 500;
	mBossHeadCounter = 5000;
	if (mBossMode >= 1)
	{
		mBossStompCounter = 4000;
	}
	if (mBossMode >= 2)
	{
		mBossBungeeCounter = 6500;
	}
}

void Zombie::BossSpawnAttack()
{
	RemoveColdEffects();
	mZombiePhase = ZombiePhase::PHASE_BOSS_SPAWNING;
	if (mBossMode == 0)
	{
		mSummonCounter = RandRangeInt(450, 550);
	}
	else if (mBossMode == 1)
	{
		mSummonCounter = RandRangeInt(350, 450);
	}
	else if (mBossMode == 2)
	{
		mSummonCounter = RandRangeInt(150, 250);
	}

	mTargetRow = mBoard->PickRowForNewZombie(ZombieType::ZOMBIE_NORMAL);

	const char* aTrackName;
	switch (mTargetRow)
	{
	case 0:     aTrackName = "anim_spawn_1";    break;
	case 1:     aTrackName = "anim_spawn_2";    break;
	case 2:     aTrackName = "anim_spawn_3";    break;
	case 3:     aTrackName = "anim_spawn_4";    break;
	case 4:     aTrackName = "anim_spawn_5";    break;
	default:    aTrackName = "anim_spawn_5";    break;  // compromise fix for the pool-stage spawn crash without editing the animation
	}
	PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
	mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Zombie::BossSpawnContact()
{
	ZombieType aZombieType;
	if (mZombieAge < 3500)
	{
		aZombieType = ZombieType::ZOMBIE_NORMAL;
	}
	else if (mZombieAge < 8000)
	{
		aZombieType = ZombieType::ZOMBIE_TRAFFIC_CONE;
	}
	else if (mZombieAge < 12500)
	{
		aZombieType = ZombieType::ZOMBIE_PAIL;
	}
	else
	{
		int aZombieTypeCount = std::size(gBossZombieList);
		if (mTargetRow == 0)
		{
			PVZP_ASSERT(gBossZombieList[aZombieTypeCount - 1] == ZombieType::ZOMBIE_GARGANTUAR);
			aZombieTypeCount--;
		}

		aZombieType = PvzpPickFromArray(gBossZombieList, aZombieTypeCount);
	}

	Zombie* aZombie = mBoard->AddZombieInRow(aZombieType, mTargetRow, 0);
	aZombie->mPosX = 600.0f;
}

void Zombie::BossStompAttack()
{
	RemoveColdEffects();
	mZombiePhase = ZombiePhase::PHASE_BOSS_STOMPING;
	mBossStompCounter = RandRangeInt(5500, 6500);

	int aRowsCount = 0;
	int32_t aRowArray[4];
	for (int i = 0; i < 4; i++)
	{
		if (BossCanStompRow(i))
		{
			aRowArray[aRowsCount] = i;
			aRowsCount++;
		}
	}

	if (aRowsCount == 0)
		return;

	mTargetRow = PvzpPickFromArray(aRowArray, aRowsCount);

	const char* aTrackName = nullptr;
	switch (mTargetRow)
	{
	case 0:     aTrackName = "anim_stomp_1";    break;
	case 1:     aTrackName = "anim_stomp_2";    break;
	case 2:     aTrackName = "anim_stomp_3";    break;
	case 3:     aTrackName = "anim_stomp_4";    break;
	default:    PVZP_ASSERT(false);             return;
	}
	PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
	mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

bool Zombie::BossCanStompRow(int theRow)
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (!aPlant->NotOnGround() && aPlant->mRow >= theRow && aPlant->mRow <= theRow + 1 && aPlant->mPlantCol >= 5)
		{
			return true;
		}
	}
	return false;
}

void Zombie::BossStompContact()
{
	for (Plant* aPlant : mBoard->mPlants)
	{
		if (aPlant->mDead)
			continue;
		if (aPlant->mRow >= mTargetRow && aPlant->mRow <= mTargetRow + 1 && aPlant->mPlantCol >= 5)
		{
			aPlant->Squish();
		}
	}

	mBoard->ShakeBoard(1, 4);
	mApp->PlayFoley(FoleyType::FOLEY_THUMP);
}

void Zombie::BossBungeeAttack()
{
	RemoveColdEffects();
	mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_ENTER;
	mBossBungeeCounter = RandRangeInt(4000, 5000);
	mTargetCol = RandRangeInt(0, 2);

	PlayZombieReanim("anim_bungee_1_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
	mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
	mApp->PlayFoley(FoleyType::FOLEY_BUNGEE_SCREAM);
}

void Zombie::BossBungeeSpawn()
{
	mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_DROP;

	for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
	{
		Zombie* aZombie = mBoard->AddZombieInRow(ZombieType::ZOMBIE_BUNGEE, 0, 0);
		aZombie->PickBungeeZombieTarget(mTargetCol + i);
		aZombie->mAltitude = aZombie->mPosY - 30.0f;
		mFollowerZombieID[i] = mBoard->ZombieGetID(aZombie);
	}
}

void Zombie::BossBungeeLeave()
{
	mZombiePhase = ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE;

	for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
		if (aZombie && aZombie->mButteredCounter > 0)
		{
			aZombie->DieWithLoot();
		}
	}

	PlayZombieReanim("anim_bungee_1_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 18.0f);
}

bool Zombie::BossAreBungeesDone()
{
	int aBungeesRemaining = 0;
	for (int i = 0; i < NUM_BOSS_BUNGEES; i++)
	{
		Zombie* aZombie = mBoard->ZombieTryToGet(mFollowerZombieID[i]);
		if (aZombie)
		{
			if (aZombie->mZombiePhase == ZombiePhase::PHASE_BUNGEE_RISING)
			{
				return true;
			}
			aBungeesRemaining++;
		}
	}

	return aBungeesRemaining == 0;
}

void Zombie::BossHeadAttack()
{
	mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_ENTER;
	mBossHeadCounter = RandRangeInt(4000, 5000);

	PlayZombieReanim("anim_head_enter", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);
	mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Zombie::BossHeadSpit()
{
	Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
	if (aFireBallReanim)
	{
		aFireBallReanim->ReanimationDie();
		mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
	}

	mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_SPIT;
	mFireballRow = RandRangeInt(0, mBoard->StageHas6Rows() ? 5 : 4);  // pool boss compatibility
	mIsFireBall = RandRangeInt(0, 1) == 0;

	const char* aTrackName;
	switch (mFireballRow)
	{
	case 0:     aTrackName = "anim_head_attack_1";      break;
	case 1:     aTrackName = "anim_head_attack_2";      break;
	case 2:     aTrackName = "anim_head_attack_3";      break;
	case 3:     aTrackName = "anim_head_attack_4";      break;
	case 4:     aTrackName = "anim_head_attack_5";      break;
	default:    aTrackName = "anim_head_attack_5";      break;  // compromise fix for the pool-stage ball spit without editing the animation
	}
	PlayZombieReanim(aTrackName, ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 20, 12.0f);

	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	if (mIsFireBall)
	{
		aBodyReanim->SetImageOverride("Boss_eyeglow_red", nullptr);
		aBodyReanim->SetImageOverride("Boss_mouthglow_red", nullptr);
	}
	else
	{
		aBodyReanim->SetImageOverride("Boss_eyeglow_red", IMAGE_REANIM_ZOMBIE_BOSS_EYEGLOW_BLUE);
		aBodyReanim->SetImageOverride("Boss_mouthglow_red", IMAGE_REANIM_ZOMBIE_BOSS_MOUTHGLOW_BLUE);
	}

	Reanimation* aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
	aHeadReanim->PlayReanim("anim_drive", ReanimLoopType::REANIM_LOOP, 20, 36.0f);
}

void Zombie::BossDestroyIceballInRow()
{
	//if (theRow != mFireballRow)  // the row check happens at the call site, so theRow is no longer a parameter
	//    return;

	Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
	if (aFireBallReanim && !mIsFireBall)
	{
		float aPosX = aFireBallReanim->mOverlayMatrix.m02 + 80.0f;
		float aPosY = aFireBallReanim->mOverlayMatrix.m12 + 80.0f;
		mApp->AddPvzpParticle(aPosX, aPosY, 400000, ParticleEffect::PARTICLE_ICEBALL_DEATH);

		aFireBallReanim->ReanimationDie();
		mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
		mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_ICEBALL_TRAIL);
	}
}

void Zombie::BossDestroyFireball()
{
	Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
	if (aFireBallReanim && mIsFireBall)
	{
		float aPosX = aFireBallReanim->mOverlayMatrix.m02 + 80.0f;
		float aPosY = aFireBallReanim->mOverlayMatrix.m12 + 40.0f;
		for (int i = 0; i < 6; i++)
		{
			float aAngle = 2 * PI * i / 6 + PI / 2;
			Reanimation* aReanim = mApp->AddReanimation(aPosX + 60.0f * sin(aAngle), aPosY + 60.0f * cos(aAngle), 400000, ReanimationType::REANIM_JALAPENO_FIRE);
			aReanim->mAnimTime = 0.2f;
			aReanim->mLoopType = ReanimLoopType::REANIM_PLAY_ONCE_FULL_LAST_FRAME;
			aReanim->mAnimRate = RandRangeFloat(20.0f, 25.0f);
		}

		aFireBallReanim->ReanimationDie();
		mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
		mBoard->RemoveParticleByType(ParticleEffect::PARTICLE_FIREBALL_TRAIL);
	}
}

void Zombie::BossHeadSpitEffect()
{
	if (mIsFireBall)
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		int aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
		ReanimatorTransform aTransform;
		aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
		float aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
		float aFlamePosY = mPosY + aTransform.mTransY + 50.0f;
		mApp->AddPvzpParticle(aFlamePosX, aFlamePosY, mRenderOrder + 2, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
	}
	else
	{
		Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
		int aTrackIndex = aBodyReanim->FindTrackIndex("Boss_jaw");
		ReanimatorTransform aTransform;
		aBodyReanim->GetCurrentTransform(aTrackIndex, &aTransform);
		float aFlamePosX = mPosX + aTransform.mTransX + 100.0f;
		float aFlamePosY = mPosY + aTransform.mTransY + 50.0f;
		PvzpParticleSystem* aParticle = mApp->AddPvzpParticle(aFlamePosX, aFlamePosY, mRenderOrder + 2, ParticleEffect::PARTICLE_ZOMBIE_BOSS_FIREBALL);
		if (aParticle)
		{
			aParticle->OverrideImage(nullptr, IMAGE_ZOMBIE_BOSS_ICEBALL_PARTICLES);
		}
	}

	mApp->PlayFoley(FoleyType::FOLEY_BOSS_BOULDER_ATTACK);
}

void Zombie::BossHeadSpitContact()
{
	PVZP_ASSERT(!mApp->ReanimationTryToGet(mBossFireBallReanimID));

	float aPosY = mBoard->GetPosYBasedOnRow(550.0f, mFireballRow) - 90.0f;
	Reanimation* aFireBallReanim;
	if (mIsFireBall)
	{
		aFireBallReanim = mApp->AddReanimation(455.0f, aPosY, mRenderOrder + 1, ReanimationType::REANIM_BOSS_FIREBALL);
		aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
		aFireBallReanim->mIsAttachment = true;
		aFireBallReanim->AssignRenderGroupToTrack("additive", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
		aFireBallReanim->AssignRenderGroupToTrack("superglow", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
	}
	else
	{
		aFireBallReanim = mApp->AddReanimation(455.0f, aPosY, mRenderOrder + 1, ReanimationType::REANIM_BOSS_ICEBALL);
		aFireBallReanim->PlayReanim("anim_form", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 16.0f);
		aFireBallReanim->mIsAttachment = true;
		aFireBallReanim->AssignRenderGroupToTrack("ice_highlight", RENDER_GROUP_BOSS_FIREBALL_ADDITIVE);
	}

	mBossFireBallReanimID = mApp->ReanimationGetID(aFireBallReanim);
	mApp->ReanimationTryToGet(mSpecialHeadReanimID)->PlayReanim("anim_laugh", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
	mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC_SHORT);
}

void Zombie::UpdateBossFireball()
{
	Reanimation* aFireballReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
	if (aFireballReanim == nullptr)
		return;

	float aSpeed = aFireballReanim->GetTrackVelocity("_ground");
	aFireballReanim->mOverlayMatrix.m02 -= aSpeed;
	float aPosX = aFireballReanim->mOverlayMatrix.m02;
	float aPosY = mBoard->GetPosYBasedOnRow(aPosX + 75.0f, mFireballRow) - 90.0f;
	aFireballReanim->mOverlayMatrix.m12 = aPosY;

	if (aPosX < -180.0f)
	{
		aFireballReanim->ReanimationDie();
		mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;
	}

	SquishAllInSquare(mBoard->PixelToGridX(aPosX + 75, aPosY), mFireballRow, ZombieAttackType::ATTACKTYPE_DRIVE_OVER);

	for (LawnMower* aLawnMower : mBoard->mLawnMowers)
	{
		if (aLawnMower->mDead)
			continue;
		if (aLawnMower->mMowerState != LawnMowerState::MOWER_SQUISHED && aLawnMower->mRow == mFireballRow &&
			aLawnMower->mPosX > aPosX && aLawnMower->mPosX < aPosX + 50.0f)
		{
			aLawnMower->SquishMower();
		}
	}

	if (mIsFireBall)
	{
		if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0)
		{
			aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
			aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
		}

		if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0)
		{
			float aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
			float aBallPosY = mBoard->GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
			int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
			mApp->AddPvzpParticle(aBallPosX, aBallPosY, aRenderPosition, ParticleEffect::PARTICLE_FIREBALL_TRAIL);
		}
	}
	else
	{
		if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD && aFireballReanim->mLoopCount > 0)
		{
			aFireballReanim->PlayReanim("anim_role", ReanimLoopType::REANIM_LOOP, 0, 2.0f);
			aFireballReanim->mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_PARTICLE, mFireballRow, 0);
		}

		if (aFireballReanim->mLoopType == ReanimLoopType::REANIM_LOOP && Rand(10) == 0)
		{
			float aBallPosX = aPosX + 100.0f + RandRangeFloat(0.0f, 20.0f);
			float aBallPosY = mBoard->GetPosYBasedOnRow(aBallPosX - 40.0f, mFireballRow) + 90.0f + RandRangeFloat(-50.0f, 0.0f);
			int aRenderPosition = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_GRAVE_STONE, mFireballRow, 6);
			mApp->AddPvzpParticle(aBallPosX, aBallPosY, aRenderPosition, ParticleEffect::PARTICLE_ICEBALL_TRAIL);
		}
	}

	aFireballReanim->Update();
}

void Zombie::BossStartDeath()
{
	mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
	PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 24.0f);

	mApp->AddPvzpParticle(700.0f, 150.0f, 400000, ParticleEffect::PARTICLE_BOSS_EXPLOSION);
	mApp->PlaySample(SOUND_BOSSEXPLOSION);
	mApp->PlayFoley(FoleyType::FOLEY_GARGANTUDEATH);

	BossDie();
}

void Zombie::UpdateBoss()
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (mApp->mGameScene == GameScenes::SCENE_LEVEL_INTRO)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.24f) || aBodyReanim->ShouldTriggerTimedEvent(0.79f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_THUMP);
			mBoard->ShakeBoard(1, 4);
		}
		return;
	}

	Reanimation* aHeadReanim = mApp->ReanimationGet(mSpecialHeadReanimID);
	UpdateBossFireball();
	if (mIceTrapCounter == 0)
	{
		if (mSummonCounter > 0)
		{
			mSummonCounter--;
		}
		if (mBossBungeeCounter > 0)
		{
			mBossBungeeCounter--;
		}
		if (mBossStompCounter > 0)
		{
			mBossStompCounter--;
		}
		if (mBossHeadCounter > 0)
		{
			mBossHeadCounter--;
		}

		if (mChilledCounter > 0)
		{
			aHeadReanim->mAnimRate = 6.0f;
		}
		else if (aHeadReanim->mAnimRate == 0.0f)
		{
			aHeadReanim->mAnimRate = 12.0f;
		}
	}
	else
	{
		aHeadReanim->mAnimRate = 0.0f;
	}

	if (mZombiePhase == ZombiePhase::PHASE_BOSS_ENTER)
	{
		BossPlayIdle();
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_IDLE)
	{
		if (mBodyHealth == 1)
		{
			PlayDeathAnim(0U);
			return;
		}

		if (mPhaseCounter > 0)
			return;

		int aDamageIndex = GetBodyDamageIndex();
		if (aDamageIndex != mBossMode)
		{
			mBossMode = aDamageIndex;
			if (mBossMode == 1)  // on entering damage stage 1, immediately release bungees once
			{
				BossBungeeAttack();
			}
			else  // on entering damage stage 2, immediately throw an RV once
			{
				BossRVAttack();
			}
		}
		else if (mBossStompCounter == 0)
		{
			BossStompAttack();
		}
		else if (mBossBungeeCounter == 0)
		{
			if (Rand(mApp->IsAdventureMode() ? 4 : 2) == 0)  // 1/2 chance to throw an RV (1/4 in adventure mode), otherwise release bungees
			{
				mBossBungeeCounter = RandRangeInt(4000, 5000);
				BossRVAttack();
			}
			else
			{
				BossBungeeAttack();
			}
		}
		else if (mBossHeadCounter == 0)
		{
			BossHeadAttack();
		}
		else if (mSummonCounter == 0)
		{
			BossSpawnAttack();
		}
		else
		{
			mPhaseCounter = RandRangeInt(100, 200);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_SPAWNING)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.6f))
		{
			BossSpawnContact();
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			BossPlayIdle();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_STOMPING)
	{
		float aTrigger = 0.5f;
		if (mTargetRow >= 2)
		{
			aTrigger = 0.55f;
		}
		if (aBodyReanim->ShouldTriggerTimedEvent(aTrigger))
		{
			BossStompContact();
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			BossPlayIdle();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_ENTER)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.4f))
		{
			BossBungeeSpawn();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_DROP)
	{
		if (BossAreBungeesDone())
		{
			BossBungeeLeave();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_BUNGEES_LEAVE)
	{
		if (aBodyReanim->mLoopCount > 0)
		{
			BossPlayIdle();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_DROP_RV)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.65f))
		{
			BossRVLanding();
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			BossPlayIdle();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_ENTER)
	{
		if (GetBodyDamageIndex() == 2 && aBodyReanim->ShouldTriggerTimedEvent(0.37f))
		{
			ApplyBossSmokeParticles(true);
		}

		if (aBodyReanim->ShouldTriggerTimedEvent(0.55f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_HYDRAULIC);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT;
			PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
			mPhaseCounter = 500;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_BEFORE_SPIT)
	{
		if (mBodyHealth == 1)
		{
			BossStartDeath();
		}
		else if (mPhaseCounter == 0)
		{
			BossHeadSpit();
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_SPIT)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.37f))
		{
			BossHeadSpitEffect();
		}

		if (aBodyReanim->ShouldTriggerTimedEvent(0.42f))
		{
			BossHeadSpitContact();
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			aHeadReanim = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
			aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 20, 18.0f);
			mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT;
			PlayZombieReanim("anim_head_idle", ReanimLoopType::REANIM_LOOP, 0, 12.0f);
			mPhaseCounter = 300;
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_IDLE_AFTER_SPIT)
	{
		if (mBodyHealth == 1)
		{
			BossStartDeath();
		}
		else if (mPhaseCounter == 0)
		{
			mZombiePhase = ZombiePhase::PHASE_BOSS_HEAD_LEAVE;
			PlayZombieReanim("anim_head_leave", ReanimLoopType::REANIM_PLAY_ONCE_AND_HOLD, 0, 12.0f);
		}
	}
	else if (mZombiePhase == ZombiePhase::PHASE_BOSS_HEAD_LEAVE)
	{
		if (aBodyReanim->ShouldTriggerTimedEvent(0.23f))
		{
			mChilledCounter = 0;
			UpdateAnimSpeed();
		}

		if (aBodyReanim->ShouldTriggerTimedEvent(0.48f) || aBodyReanim->ShouldTriggerTimedEvent(0.8f))
		{
			mApp->PlayFoley(FoleyType::FOLEY_THUMP);
		}

		if (aBodyReanim->mLoopCount > 0)
		{
			ApplyBossSmokeParticles(false);
			BossPlayIdle();
		}
	}
	else
	{
		PVZP_ASSERT(false);
	}
}

void Zombie::BossDie()
{
	if (!IsOnBoard())
		return;

	Reanimation* aFireBallReanim = mApp->ReanimationTryToGet(mBossFireBallReanimID);
	if (aFireBallReanim)
	{
		aFireBallReanim->ReanimationDie();
		mBossFireBallReanimID = ReanimationID::REANIMATIONID_NULL;

		BossDestroyIceballInRow();
		BossDestroyFireball();
	}

	mApp->mMusic->FadeOut(200);

	for (Zombie* aZombie : mBoard->mZombies)
	{
		if (aZombie->mDead)
			continue;
		if (aZombie != this && !aZombie->IsDeadOrDying())
		{
			aZombie->DieWithLoot();
		}
	}

	RemoveColdEffects();
}

void Zombie::BossSetupReanim()
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	aBodyReanim->AssignRenderGroupToPrefix("Boss_innerleg", RENDER_GROUP_BOSS_BACK_LEG);
	aBodyReanim->AssignRenderGroupToPrefix("Boss_outerleg", RENDER_GROUP_BOSS_FRONT_LEG);
	aBodyReanim->AssignRenderGroupToPrefix("Boss_body2", RENDER_GROUP_BOSS_FRONT_LEG);
	aBodyReanim->AssignRenderGroupToPrefix("Boss_innerarm", RENDER_GROUP_BOSS_BACK_ARM);
	aBodyReanim->AssignRenderGroupToPrefix("Boss_RV", RENDER_GROUP_BOSS_BACK_ARM);

	Reanimation* aHeadReanim = mApp->AddReanimation(0.0f, 0.0f, 0, ReanimationType::REANIM_BOSS_DRIVER);
	aHeadReanim->PlayReanim("anim_idle", ReanimLoopType::REANIM_LOOP, 0, 18.0f);
	mSpecialHeadReanimID = mApp->ReanimationGetID(aHeadReanim);

	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head2");
	AttachEffect* aAttachEffect = AttachReanim(aTrackInstance->mAttachmentID, aHeadReanim, 28.0f, -84.0f);
	aBodyReanim->mFrameBasePose = 0;
	aAttachEffect->mOffset.m00 = 1.2f;
	aAttachEffect->mOffset.m11 = 1.2f;
	aAttachEffect->mDontDrawIfParentHidden = true;
}

void Zombie::DrawBossPart(Graphics* g, BossPart theBossPart)
{
	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);

	switch (theBossPart)
	{
	case BossPart::BOSS_PART_BACK_LEG:      DrawReanim(g, aDrawPos, RENDER_GROUP_BOSS_BACK_LEG);    break;
	case BossPart::BOSS_PART_FRONT_LEG:     DrawReanim(g, aDrawPos, RENDER_GROUP_BOSS_FRONT_LEG);   break;
	case BossPart::BOSS_PART_MAIN:          DrawReanim(g, aDrawPos, 0);                             break;
	case BossPart::BOSS_PART_BACK_ARM:      DrawBossBackArm(g, aDrawPos);                           break;
	case BossPart::BOSS_PART_FIREBALL:      DrawBossFireBall(g);                          break;
	default:                                                                                        break;
	}
}

void Zombie::PreloadZombieResources(ZombieType theZombieType)
{
	const ZombieDefinition& aZombieDef = GetZombieDefinition(theZombieType);
	if (aZombieDef.mReanimationType != ReanimationType::REANIM_NONE)
	{
		ReanimatorEnsureDefinitionLoaded(aZombieDef.mReanimationType, true);
	}

	if (theZombieType == ZombieType::ZOMBIE_DIGGER)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_DIGGER_DIRT, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_DIGGER, true);
	}
	else if (theZombieType == ZombieType::ZOMBIE_BOSS)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_DRIVER, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_FIREBALL, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BOSS_ICEBALL, true);

		for (size_t i = 0; i < std::size(gBossZombieList); i++)
		{
			const ZombieDefinition& aDef = GetZombieDefinition(gBossZombieList[i]);
			ReanimatorEnsureDefinitionLoaded(aDef.mReanimationType, true);
		}
	}
	else if (theZombieType == ZombieType::ZOMBIE_DANCER)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_BACKUP_DANCER, true);
	}
	else if (Zombie::IsGargType(theZombieType))
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_IMP, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_IMP, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_GARGANTUAR, true);
	}
	else if (theZombieType == ZombieType::ZOMBIE_ZAMBONI)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_IMP, true);
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_ZAMBONI, true);
	}
	else if (theZombieType == ZombieType::ZOMBIE_CATAPULT)
	{
		ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED_CATAPULT, true);
	}

	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_PUFF, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_ZOMBIE_CHARRED, true);
	ReanimatorEnsureDefinitionLoaded(ReanimationType::REANIM_LAWN_MOWERED_ZOMBIE, true);
}

void Zombie::ApplyBossSmokeParticles(bool theEnable)
{
	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName("Boss_head");
	AttachmentDetachCrossFadeParticleType(aTrackInstance->mAttachmentID, ParticleEffect::PARTICLE_ZAMBONI_SMOKE, nullptr);

	if (theEnable)
	{
		PvzpParticleSystem* aParticle1 = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
		PvzpParticleSystem* aParticle2 = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
		if (aParticle1)
		{
			AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle1, 120.0f, 30.0f);
			aAttachEffect->mDontDrawIfParentHidden = true;
			aAttachEffect->mDontPropogateColor = true;
		}
		if (aParticle2)
		{
			AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle2, 205.0f, 58.0f);
			aAttachEffect->mDontDrawIfParentHidden = true;
			aAttachEffect->mDontPropogateColor = true;
		}

		if (mBodyHealth < mBodyMaxHealth / BOSS_FLASH_HEALTH_FRACTION)
		{
			PvzpParticleSystem* aParticle3 = mApp->AddPvzpParticle(0.0f, 0.0f, 0, ParticleEffect::PARTICLE_ZAMBONI_SMOKE);
			if (aParticle3)
			{
				AttachEffect* aAttachEffect = aBodyReanim->AttachParticleToTrack("Boss_head", aParticle3, 193.0f, 27.0f);
				aAttachEffect->mDontDrawIfParentHidden = true;
				aAttachEffect->mDontPropogateColor = true;
			}
		}
	}
}

void Zombie::EnableMustache(bool theEnableMustache)
{
	if (mFromWave == Zombie::ZOMBIE_WAVE_UI)
		return;

	if (!mHasHead || Zombie::IsZombotany(mZombieType) || HasNutHead())
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr || !aBodyReanim->TrackExists("Zombie_mustache"))
		return;

	if (theEnableMustache)
	{
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_NORMAL);

		switch (RandRangeInt(1, 3))
		{
		case 1:     aBodyReanim->SetImageOverride("Zombie_mustache", nullptr);                          break;
		case 2:     aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE2);    break;
		case 3:     aBodyReanim->SetImageOverride("Zombie_mustache", IMAGE_REANIM_ZOMBIE_MUSTACHE3);    break;
		}
	}
	else
	{
		aBodyReanim->AssignRenderGroupToPrefix("Zombie_mustache", RENDER_GROUP_HIDDEN);
	}
}

void Zombie::EnableFuture(bool theEnableFuture)
{
	if (mFromWave == Zombie::ZOMBIE_WAVE_UI || Zombie::IsZombotany(mZombieType) || HasNutHead())
		return;

	Reanimation* aBodyReanim = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBodyReanim == nullptr || aBodyReanim->mReanimationType != ReanimationType::REANIM_ZOMBIE)
		return;

	if (theEnableFuture)
	{
		Image* aImage = nullptr;
		switch (static_cast<unsigned int>(mBoard->ZombieGetID(this)) % 4)
		{
		case 0:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES1;      break;
		case 1:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES2;      break;
		case 2:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES3;      break;
		case 3:     aImage = IMAGE_REANIM_ZOMBIE_HEAD_SUNGLASSES4;      break;
		default:    PVZP_ASSERT(false);                                       break;
		}
		aBodyReanim->SetImageOverride("anim_head1", aImage);
	}
	else
	{
		aBodyReanim->SetImageOverride("anim_head1", nullptr);
	}
}

void Zombie::EnableDance()
{
	if (!IsOnBoard())
		return;

	if (ZombieNotWalking() || IsDeadOrDying())
		return;

	if (mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL)
	{
		StartWalkAnim(0);
	}
}

void Zombie::SetupWaterTrack(const char* theTrackName)
{
	Reanimation* aBodyReanim = mApp->ReanimationGet(mBodyReanimID);
	ReanimatorTrackInstance* aTrackInstance = aBodyReanim->GetTrackInstanceByName(theTrackName);
	aTrackInstance->mIgnoreExtraAdditiveColor = true;
	aTrackInstance->mIgnoreColorOverride = true;
	aTrackInstance->mIgnoreClipRect = true;
}
