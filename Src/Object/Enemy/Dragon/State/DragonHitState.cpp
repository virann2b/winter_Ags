#include "DragonHitState.h"


DragonHitState::DragonHitState(
	std::function<void(void)> playAnimeHit,
	std::function<bool(void)> ownState,
	std::function<void(void)> ChangeStateInit,
	std::function<bool(void)> isAnimeEnd)
	:
	playAnimeHit(playAnimeHit),
	ownState(ownState),
	ChangeStateInit(ChangeStateInit),
	isAnimeEnd(isAnimeEnd)
{
}

void DragonHitState::OwnStateConditionUpdate(void)
{
	if (!ownState())
	{
		OwnChangeState();
	}
}

void DragonHitState::Enter(void)
{
	//HITアニメーション再生
	playAnimeHit();
}

void DragonHitState::Update(void)
{
	//アニメーション終了後,状態遷移する
	if (isAnimeEnd())
	{
		ChangeStateInit();
	}
}
