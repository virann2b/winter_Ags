#pragma once

#include "../EnemyBase.h"
#include "../Wepon/NormalAttack.h"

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

		AttackReady,	//攻撃準備（止まって構える）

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

		1.0f,	// Attack_1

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
		"Data/Model/Enemy/Dragon/Idle.mv1",		//Idle

		"Data/Model/Enemy/Dragon/Walk.mv1",		//Move

		"Data/Model/Enemy/Dragon/Attack.mv1",	//Attack_1

		"Data/Model/Enemy/Dragon/Hit.mv1",		//Hit

		"Data/Model/Enemy/Dragon/Die.mv1",		//Die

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

	//攻撃準備の時間
	static constexpr float ATTACK_READY_FRAME = 45.0f;

	//表示したいドラゴンの高さ
	static constexpr float DRAW_HEIGHT = 300.0f;
	//ヒットエフェクトの大きさ
	static constexpr float HIT_EFFECT_SCALE = 5.0f;

	//当たり判定の半径
	static constexpr float BODY_RADIUS = 160.0f;

	//通常攻撃を出す位置
	static constexpr float ATTACK_OFFSET_POS_Y = -40.0f;	//高さ
	static constexpr float ATTACK_OFFSET_POS_Z = 220.0f;	//正面の距離

	//ウィンドのクールタイム
	static constexpr float WIND_COOLTIME = 180.0f;


	//通常攻撃
	NormalAttack* normalAttack;
	//状態
	STATE state;
};

