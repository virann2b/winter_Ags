#pragma once

#include "../EnemyBase.h"

class Dragon : public EnemyBase
{
public:

	//isFriend：お友達（味方）として生成するならtrue
	Dragon(Vector3 initPos, bool isFriend = false);
	~Dragon()override = default;


	// 読み込み
	void Load(void)override;


private:

	//状態定義
	enum class STATE
	{
		None = -1,

		Idle,

		Move,

		Attack,

		Hit,

		Die,

		Stun,

		Max
	};

#pragma region アニメーション関係定義

	// アニメーションタイプ定義
	enum class ANIME_TYPE
	{
		None = -1,

		Idle,

		Move,

		Attack_1,

		Hit,

		Die,

		Max
	};

	// アニメーション再生速度テーブル
	const float ANIME_SPEED_TABLE[(int)ANIME_TYPE::Max] =
	{
		1.0f,	// Idle

		0.8f,	// Move

		0.7f,	// Attack_1

		0.6f,	// Hit

		0.8f	// Die
	};

	// アニメーションループ再生フラグテーブル
	const bool ANIME_LOOP_TABLE[(int)ANIME_TYPE::Max] =
	{
		true,	//Idle

		true,	//Move

		false,	//Attack_1

		false,	//Hit

		false,	//Die


	};

	// アニメーションパステーブル
	const char* ANIME_PATH_TABLE[(int)ANIME_TYPE::Max] =
	{
		"Data/Model/Enemy/Dragon/Idle.mv1",	//Idle

		"Data/Model/Enemy/Dragon/Walk.mv1",	//Move（歩き）

		"Data/Model/Enemy/Dragon/Attack.mv1",	//Attack_1

		"Data/Model/Enemy/Dragon/Hit.mv1",	//Hit

		"Data/Model/Enemy/Dragon/Die.mv1",	//Die

	};

#pragma endregion


	//初期読み込み
	void EnemyInit(void)override;
	//更新処理
	void EnemyUpdate(void)override;
	//描画
	void EnemyDraw(void)override;

	//体勢崩れ
	void OnHit(void)override;
	//死亡
	void OnDie(void)override;
	//硬直
	void OnStun(void)override;

	void OnBreakFinished(void) override;

	//ドラゴンの重さ
	static constexpr int DRAGON_WEIGHT = 100;

	//表示したいドラゴンの高さ（モデルの元の大きさから倍率を計算する）
	static constexpr float DRAW_HEIGHT = 300.0f;
	//当たり判定（カプセル）の半径
	static constexpr float BODY_RADIUS = 100.0f;

	//モデルの大きさを測り、DRAW_HEIGHT の高さになるよう倍率と足元の位置を決める
	void FitModelSize(void);

	//状態
	STATE state;
};

