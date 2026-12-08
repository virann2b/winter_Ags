#include <DxLib.h>
#include "DragonAttackState.h"

#include "../../../../Manager/TimeScale/TimeScale.h"

DragonAttackState::DragonAttackState(
	std::function<void(void)> playAnimeAttack_1,
	std::function<void(void)> playAnimeAttack_2, 
	std::function<void(void)> ChangeStateIdle,
	std::function<bool(void)> isAnimeEnd,
	std::function<void(void)> PunchJuggeEnd,
	std::function<void(void)> playAnimeWindup,
	std::function<void(void)> faceTarget)
	:
	playAnimeAttack_1(playAnimeAttack_1),
	playAnimeAttack_2(playAnimeAttack_2),
	ChangeStateIdle(ChangeStateIdle),
	isAnimeEnd(isAnimeEnd),
	PunchJuggeEnd(PunchJuggeEnd),
	playAnimeWindup(playAnimeWindup),
	faceTarget(faceTarget)
{
	//パターン１
	patternTable_[(size_t)PATTERN::Pattern_1] =
	{
		this->playAnimeAttack_1,
		this->playAnimeAttack_2
	};

	//パターン２
	patternTable_[(size_t)PATTERN::Pattern_2] =
	{
		this->playAnimeAttack_1,
		this->playAnimeAttack_1
	};
}

void DragonAttackState::Enter(void)
{
	actionIndex_ = 0;
	currentPattern_ = (PATTERN)(GetRand((int)PATTERN::Max - 1));

	//すぐに殴らず、止まって相手の方を向く予備動作から始める
	isWindup_ = true;
	windupCounter = WINDUP_FRAME;
	playAnimeWindup();
	faceTarget();
}

void DragonAttackState::Update(void)
{
	//予備動作中：相手の方を向き続け、時間が来たら1手目を出す
	if (isWindup_)
	{
		faceTarget();

		windupCounter -= TimeScale::Get();
		if (windupCounter > 0.0f) { return; }

		isWindup_ = false;
		PlayCurrentAction();
		return;
	}

	//アニメーションが終了している場合は何もしない
	if (!isAnimeEnd()) return;

	actionIndex_++;

	const auto& actions = patternTable_[(size_t)currentPattern_];

	//再生中の攻撃を取得
	if (actionIndex_ < actions.size())
	{
		PlayCurrentAction();
	}
	else
	{
		//パターンを最後までやり終えたら待機へ
		ChangeStateIdle();
	}
}

void DragonAttackState::Exit(void)
{
	//攻撃の当たり判定終了
	PunchJuggeEnd();
}

void DragonAttackState::SetPattern(PATTERN pattern)
{
	if (pattern == PATTERN::None || pattern == PATTERN::Max){ return; }

	//攻撃を行うパターンをセットする
	currentPattern_ = pattern;
}

void DragonAttackState::PlayCurrentAction(void)
{
	const auto& actions = patternTable_[(size_t)currentPattern_];

	if (actionIndex_ < actions.size())
	{
		actions[actionIndex_]();
	}
}
