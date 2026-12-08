#include "DragonMoveState.h"

#include "../../../../Common/Vector3.h"

DragonMoveState::DragonMoveState(
	std::function<void(void)> playAnimeMove,
	std::function<void(void)> changeIdleState, 
	std::function<void(const Vector3&)> moveAccel,
	std::function<Vector3(void)> getTargetPos,
	std::function<bool(void)> isDistanceNear
):
	playAnimeMove(playAnimeMove),
	changeIdleState(changeIdleState),
	moveAccel(moveAccel),
	getTargetPos(getTargetPos),
	isDistanceNear(isDistanceNear)
{
}

void DragonMoveState::OwnStateConditionUpdate(void)
{
}

void DragonMoveState::Enter(void)
{
	//アニメーション再生
	playAnimeMove();
}

void DragonMoveState::Update(void)
{
	//攻撃対象との距離が一定以下なら待機に遷移（クールタイムを見て攻撃する）
	if (isDistanceNear())
	{
		changeIdleState();
		return;
	}

	//攻撃対象の方向に移動
	moveAccel(getTargetPos());
}
