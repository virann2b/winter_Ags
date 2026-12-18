#pragma once
#include "../../Common/CharacterBase/CharacterBase.h"
#include "../EnemyBase.h"

#include "../Wepon/NormalAttack.h"

class Chilbi_Boss : public EnemyBase
{

public:

	//isFriend：お友達（味方）として生成するならtrue
	Chilbi_Boss(Vector3 initPos, bool isFriend = false);
	~Chilbi_Boss()override = default;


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

		SkillCast,		//スキル詠唱（スキル名を出してから撃つまで止まる）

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
		Attack_2,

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
		0.7f,	// Attack_2

		0.6f,	// Hit
		
		0.8f	// Die
	};

	// アニメーションループ再生フラグテーブル
	const bool ANIME_LOOP_TABLE[(int)ANIME_TYPE::Max] =
	{
		true,	//Idle

		true,	//Move

		false,	//Attack_1
		false,	//Attack_2

		false,	//Hit

		false,	//Die


	};

	// アニメーションパステーブル
	const char* ANIME_PATH_TABLE[(int)ANIME_TYPE::Max] =
	{
		"Data/Model/Enemy/Chilbi/Idle.mv1",	//Idle

		"Data/Model/Enemy/Chilbi/Move.mv1",	//Run

		"Data/Model/Enemy/Chilbi/Attack_1.mv1",	//Attack_1
		"Data/Model/Enemy/Chilbi/Attack_2.mv1",	//Attack_1

		"Data/Model/Enemy/Chilbi/Hit.mv1",	//Hit

		"Data/Model/Enemy/Chilbi/Die.mv1",	//Die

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

	//ボスは仲間にできない
	bool IsRecruitable(void) const override { return false; }

	
	//チルビーの重さ
	static constexpr int CHILIBI_WEIGHT = 100;

	//攻撃準備の時間（止まって構えてから攻撃するまでのフレーム）
	static constexpr float ATTACK_READY_FRAME = 45.0f;

	//シールドの最大値
	static constexpr float BOSS_SHIELD_MAX = 100.0f;

	//BOSSチルビーの高さ
	static constexpr int DRAW_HEIGHT = 100;

	//ヒットエフェクトの大きさ（通常のチルビーを1として、体の大きさに合わせる）
	static constexpr float HIT_EFFECT_SCALE = 2.0f;
	//一閃のカメラを離す倍率（体が通常のチルビーの2倍）
	static constexpr float FINISH_CAM_SCALE = 2.0f;

	//当たり判定の半径
	static constexpr float BODY_RADIUS = 35.0f;

	//ファイアのクールタイム（フレーム）
	static constexpr float FIRE_COOLTIME = 180.0f;

	//通常攻撃・スキルを出す位置
	static constexpr float ATTACK_OFFSET_POS_Y = -230.0f;	//高さ
	static constexpr float ATTACK_OFFSET_POS_Z = 220.0f;	//正面の距離

	//通常攻撃
	NormalAttack* normalAttack;
	//状態
	STATE state;

};

