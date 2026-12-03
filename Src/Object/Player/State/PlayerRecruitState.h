#pragma once
#include "../../Common/CharacterBase/CharacterStateBase.h"

//説得状態（連打 → 会話 → 結果の進行はPlayer側で行う）
class PlayerRecruitState : public CharacterStateBase
{
public:

	PlayerRecruitState(
		std::function<void(void)> RecruitStart,
		std::function<void(void)> RecruitUpdate,
		std::function<void(void)> RecruitRelease
	);

	// 状態遷移後1度行う初期化処理
	void Enter(void) override;
	// 更新処理
	void Update(void) override;
	// 状態遷移前1度行う終了処理
	void Exit(void) override;

private:

#pragma region 受け取る参照変数・関数

	// 説得開始関数ポインタ
	std::function<void(void)> RecruitStart;
	// 説得の更新関数ポインタ
	std::function<void(void)> RecruitUpdate;
	// 説得の後始末関数ポインタ
	std::function<void(void)> RecruitRelease;

#pragma endregion
};
