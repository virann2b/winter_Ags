#include "ChilbiIdleState.h"

#include "../../../../Common/Vector3.h"

ChilbiIdleState::ChilbiIdleState(
	std::function<void(void)> playAnimeIdle,
	std::function<void(void)> changeMoveState,
	std::function<void(void)> changeAttackState,
	std::function<bool(void)> isDistanceNear,
	const float& attackCoolTime
):
	playAnimeIdle(playAnimeIdle),
	changeMoveState(changeMoveState),
	changeAttackState(changeAttackState),
	isDistanceNear(isDistanceNear),
	attackCoolTime(attackCoolTime)
{
}
void ChilbiIdleState::OwnStateConditionUpdate(void)
{

}

void ChilbiIdleState::Enter(void)
{
	playAnimeIdle();
}

void ChilbiIdleState::Update(void)
{
	//攻撃範囲にいない場合は移動状態へ
	if (!isDistanceNear())
	{
		changeMoveState();
		return;
	}

	//攻撃範囲にいて、クールタイムが明けていれば攻撃へ（クールタイム中は待機のまま）
	if (attackCoolTime <= 0.0f)
	{
		changeAttackState();
	}
}
