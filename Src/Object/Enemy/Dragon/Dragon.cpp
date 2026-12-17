#include "Dragon.h"

#include <cstdio>

#include "../../../Utility/Utility.h"

#include "../../../Manager/TimeScale/TimeScale.h"
#include "../../../Scene/SceneManager.h"

#include "../../Common/Collider/CapsuleCollider.h"

#include "../../Skill/SkillWind/SkillWind.h"

#include "State/DragonIdleState.h"
#include "State/DragonMoveState.h"
#include "State/DragonHitState.h"
#include "State/DragonAttackState.h"
#include "../State/EnemyAttackReadyState.h"
#include "State/DragonStunState.h"
#include "State/DragonDieState.h"



Dragon::Dragon(Vector3 initPos, bool isFriend)
	:
	EnemyBase(initPos, isFriend),
	normalAttack(nullptr),
	state(STATE::None)
{
}

void Dragon::Load(void)
{

#pragma region モデル設定

	//オブジェクト初期設定
	SetupEnemyObject(50);

	//敵の種類名
	SetEnemyName("Dragon");

	//属性耐性の読み込み
	LoadResistTable("Dragon");

	//怯み値の読み込み
	LoadStagger("Dragon");

	// モデルの読み込み
	trans.LoadModel("Enemy/Dragon/Dragon");

	//初期座標登録
	trans.pos = GetInitPos();

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, 0.0f, DRAW_HEIGHT * 0.5f);

	trans.scale = 90.0f;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromEulerXZY(Deg2Rad(Vector3(90.0f, 180.0f, 0.0f))));

	
	//加速度を調整
	ACCEL_MAX = 5.5f;

	//HPバー（頭の少し上）
	uiOffsetY = DRAW_HEIGHT * 0.5f + 30.0f;

	//ロックオン（体の中心）
	lockOnOffsetY = 0.0f;

	//HITエフェクトは体の表面（プレイヤー側）に出す
	hitEffectFront = BODY_RADIUS;

	//ヒットエフェクトの大きさ
	hitEffectScale = HIT_EFFECT_SCALE;

#pragma endregion

#pragma region アニメーション読み込み

	// アニメーションコントローラーの生成
	CreateAnimationController();

	//個別のアニメーション読み込み
	for (int i = 0; i < (int)ANIME_TYPE::Max; ++i)
	{
		AddAnimation(i, ANIME_SPEED_TABLE[i], ANIME_LOOP_TABLE[i], ANIME_PATH_TABLE[i]);
	}

#pragma endregion

#pragma region コライダーの生成

	AddCollider(
		new CapsuleCollider(
			IsFriend() ? COLLIDER_TAG::Friend : COLLIDER_TAG::Enemy,	//お友達は味方側の体
			Vector3::Yonly(DRAW_HEIGHT * 0.5f - BODY_RADIUS),
			Vector3::Yonly(-(DRAW_HEIGHT * 0.5f - BODY_RADIUS)),
			BODY_RADIUS
		)
	);



	//丸影：足元（カプセルの下端）に合わせる
	SetShadowFootY(-DRAW_HEIGHT * 0.5f);
	SetShadowSize(BODY_RADIUS * 3.0f);

#pragma endregion

#pragma region 状態設定

	//待機状態
	AddState(
		STATE::Idle,
		new DragonIdleState(
			[&]() { AnimePlay((int)ANIME_TYPE::Idle); },
			[&]() { ChangeState(STATE::Move); },
			[&]() { ChangeState(STATE::AttackReady); },
			[&]() { return IsNear(); },
			attackCoolTime
		)
	);

	//移動状態
	AddState(
		STATE::Move,
		new DragonMoveState(
			[&]() { AnimePlay((int)ANIME_TYPE::Move); },
			[&]() { ChangeState(STATE::Idle); },
			std::bind(&Dragon::MoveAccel, this, std::placeholders::_1),
			[&]() { return GetDirectionToTarget(); },
			[&]() { return IsNear(); }
		)
	);

	//HIT状態
	AddState(
		STATE::Hit,
		new DragonHitState(
			[&]()
			{
				//攻撃状態から遷移した場合の判定削除
				normalAttack->JudgeEnd();

				AnimePlay((int)ANIME_TYPE::Hit);
			},
			std::bind(&Dragon::IsDead, this),
			[&]() { ChangeState(STATE::Idle); },
			std::bind(&Dragon::IsAnimeEnd, this)
		)
	);

	//攻撃状態
	AddState(
		STATE::Attack,
		new DragonAttackState(
			[&]()
			{
				AnimePlay((int)ANIME_TYPE::Attack_1);
				normalAttack->JudgeStart();
			},
			[&]()
			{
				AnimePlay((int)ANIME_TYPE::Attack_1);
				normalAttack->JudgeStart();
			},
			[&]()
			{
				normalAttack->JudgeEnd();
				attackCoolTime = DEFAULT_ATTACK_COOLTIME;
				ChangeState(STATE::Idle);
			},
			std::bind(&Dragon::IsAnimeEnd, this),
			[&]() { normalAttack->JudgeEnd(); }
		)
	);

	//攻撃準備状態
	AddState(
		STATE::AttackReady,
		new EnemyAttackReadyState(
			[&]() { StopMove(); AnimePlay((int)ANIME_TYPE::Idle); },
			[&]() { FaceToTarget(); },
			[&]() { ChangeState(STATE::Attack); },
			ATTACK_READY_FRAME
		)
	);

	//硬直状態
	AddState(
		STATE::Stun,
		new DragonStunState(
			[&]()
			{
				//攻撃状態から遷移した場合の判定削除
				normalAttack->JudgeEnd();
				//HITアニメーションを再生
				AnimePlay((int)ANIME_TYPE::Hit);
			},
			[&]() { return GetStunFrame(); },
			[&]() { return GetStunRemain(); },
			[&](float frame) { CountStun(frame); },
			[&]() { return GetAnimeRatio(); },
			[&]() { return GetAnimeStep(); },
			[&](float step) { SetAnimeStep(step); },
			std::bind(&Dragon::IsAnimeEnd, this),
			[&]() { ChangeState(STATE::Idle); },
			[&]() { EndStun(); }
		)
	);

	//死亡状態
	AddState(
		STATE::Die,
		new DragonDieState(
			[&]()
			{
				//攻撃状態から遷移した場合の判定削除
				normalAttack->JudgeEnd();
				//アニメーション再生
				AnimePlay((int)ANIME_TYPE::Die);
			},
			std::bind(&Dragon::IsDead, this),
			std::bind(&Dragon::IsAnimeEnd, this),
			//死亡アニメーション終了後に描画・判定を消す
			[&]() { StartDieDissolve(); }
		)
	);

#pragma endregion

#pragma region 子クラス生成

	//通常攻撃の生成
	normalAttack = new NormalAttack(trans, IsFriend());

	//スキル（風)
	AddSkill(
		new SkillWind(trans, IsFriend() ? SkillBase::SKILL_USER::PlayerFriend : SkillBase::SKILL_USER::Enemy),
		DISTANCE::Middle, DISTANCE::Long,
		WIND_COOLTIME
	);


	AddChildActor(normalAttack);
	//通常攻撃を出す位置（体が大きいので正面の外側から）
	normalAttack->SetOffset(Vector3(0.0f, ATTACK_OFFSET_POS_Y, ATTACK_OFFSET_POS_Z));

#pragma endregion

#pragma region ステータス

	//ステータス初期化
	InitStatus(MAX_HP, MAX_MP);
	//HITエフェクト位置設定
	SetHitEffectPos(Vector3(0, -50, 0));

#pragma endregion

}


void Dragon::EnemyInit(void)
{
	//初期状態
	ChangeState(STATE::Idle);
}

void Dragon::EnemyUpdate(void)
{
	//攻撃クールタイムの更新
	if (attackCoolTime > 0.0f)
	{
		attackCoolTime -= TimeScale::Get();
	}
	else
	{
		attackCoolTime = 0.0f;
	}
}

void Dragon::EnemyDraw(void)
{
}

void Dragon::OnHit(void)
{
	ChangeState(STATE::Hit);
}

void Dragon::OnDie(void)
{
	ChangeState(STATE::Die);
}

void Dragon::OnStun(void)
{
	ChangeState(STATE::Stun);
}

void Dragon::OnBreakFinished(void)
{
	//攻撃判定を消す（行動停止はEnemyBase側で行う）
	normalAttack->JudgeEnd();
}
