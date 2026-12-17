#pragma once
#include "../../Common/CharacterBase/CharacterStateBase.h"

#include <functional>

//スキル詠唱状態（敵共通）
//スキル名を出してから撃つまでの間、その場で止まって相手の方を向く
class EnemySkillCastState : public CharacterStateBase
{
public:

	EnemySkillCastState(
		std::function<void(void)> onEnter,
		std::function<void(void)> faceTarget,
		std::function<bool(void)> isCasting,
		std::function<void(void)> changeIdleState);

	~EnemySkillCastState() override = default;

	// 状態遷移後1度行う初期化処理
	void Enter(void) override;
	// 更新処理
	void Update(void) override;

private:

#pragma region 受け取る関数

	// 詠唱に入った時の処理（止まる・待機アニメーションなど）
	const std::function<void(void)> onEnter;
	// 攻撃対象の方を向く
	const std::function<void(void)> faceTarget;
	// まだ詠唱中か（スキルを撃つのを待っている間か）
	const std::function<bool(void)> isCasting;
	// 待機状態に遷移する
	const std::function<void(void)> changeIdleState;

#pragma endregion
};
