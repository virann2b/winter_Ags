#pragma once
#include "../../Common/CharacterBase/CharacterStateBase.h"

#include <functional>

//攻撃準備状態（敵共通）
//その場で止まって相手の方を向き、少し溜めてから攻撃状態へ移る
class EnemyAttackReadyState : public CharacterStateBase
{
public:

	EnemyAttackReadyState(
		std::function<void(void)> onEnter,
		std::function<void(void)> faceTarget,
		std::function<void(void)> changeAttackState,
		float readyFrame);

	~EnemyAttackReadyState() override = default;

	// 状態遷移後1度行う初期化処理
	void Enter(void) override;
	// 更新処理
	void Update(void) override;

private:

#pragma region 受け取る参照変数・関数

	// 準備に入った時の処理関数ポインタ
	const std::function<void(void)> onEnter;
	// 攻撃対象の方を向く関数ポインタ
	const std::function<void(void)> faceTarget;
	// 攻撃状態に遷移する関数ポインタ
	const std::function<void(void)> changeAttackState;

	// 準備の時間
	const float readyFrame;

#pragma endregion

	// 準備の残りフレーム
	float readyCounter = 0.0f;
};
