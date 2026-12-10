#pragma once
#include "../../../Common/CharacterBase/CharacterStateBase.h"
#include <vector>
#include <array>

class ChilbiAttackState : public CharacterStateBase
{
public:

	//攻撃パターン
	enum class PATTERN
	{
		None = -1,

		Pattern_1,	//攻撃パターン１

		Pattern_2,	//攻撃パターン２

		Max
	};

	ChilbiAttackState(
		std::function<void(void)> playAnimeAttack_1,
		std::function<void(void)> playAnimeAttack_2,
		std::function<void(void)> ChangeStateInit,
		std::function<bool(void)> isAnimeEnd,
		std::function<void(void)> PunchEnd,
		std::function<void(void)> playAnimeWindup,
		std::function<void(void)> faceTarget);

	~ChilbiAttackState() override = default;
;
	// 状態遷移後1度行う初期化処理
	void Enter(void)override;
	// 更新処理
	void Update(void)override;
	// 状態遷移前1度行う終了処理
	void Exit(void)override;

	// 使うパターンを指定する(Enterより前に呼ぶ)
	void SetPattern(PATTERN pattern);

private:

#pragma region 受け取る参照変数・関数

	// 攻撃アニメーション1の再生関数ポインタ
	const std::function<void(void)> playAnimeAttack_1;
	// 攻撃アニメーション2の再生関数ポインタ
	const std::function<void(void)> playAnimeAttack_2;

	// 待機状態に遷移する関数ポインタ
	const std::function<void(void)> ChangeStateIdle;

	// アニメーション終了取得関数ポインタ
	const std::function<bool(void)> isAnimeEnd;
	// パンチの当たり判定終了関数ポインタ
	const std::function<void(void)> PunchJuggeEnd;

	// 予備動作のアニメーション再生関数ポインタ
	const std::function<void(void)> playAnimeWindup;
	// 攻撃対象の方を向く関数ポインタ
	const std::function<void(void)> faceTarget;


#pragma endregion

#pragma region 定数

	//パターンの最大行動数
	static constexpr int PATTERN_ACTION_MAX = 3;

	//攻撃前の予備動作の時間（フレーム）
	static constexpr float WINDUP_FRAME = 30.0f;

#pragma endregion

	using ActionFunc = std::function<void(void)>;

	std::array<std::vector<ActionFunc>, (size_t)PATTERN::Max> patternTable_;

	// 現在のパターンと、何手目か
	PATTERN currentPattern_ = PATTERN::Pattern_1;

	size_t actionIndex_ = 0;

	//予備動作中か
	bool isWindup_ = false;
	//予備動作の残りフレーム
	float windupCounter = 0.0f;

	// 現在の手順のアニメーションを再生
	void PlayCurrentAction(void);

};

