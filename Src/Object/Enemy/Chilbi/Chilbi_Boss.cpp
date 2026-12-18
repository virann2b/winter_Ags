#include "Chilbi_Boss.h"

#include "../../../Utility/Utility.h"

#include "../../../Manager/TimeScale/TimeScale.h"
#include "../../../Scene/SceneManager.h"

#include "../../Common/Collider/CapsuleCollider.h"

#include "State/ChilbiIdleState.h"
#include "State/ChilbiMoveState.h"
#include "State/ChilbiHitState.h"
#include "State/ChilbiDieState.h"
#include "State/ChilbiAttackState.h"
#include "../State/EnemyAttackReadyState.h"
#include "../State/EnemySkillCastState.h"
#include "State/ChilbiStunState.h"

#include "../../Skill/SkillFire/SkillFire.h"



Chilbi_Boss::Chilbi_Boss(Vector3 initPos, bool isFriend)
	:
	EnemyBase(initPos, isFriend),
	normalAttack(nullptr),
	state(STATE::None)
{
}

void Chilbi_Boss::Load(void)
{

#pragma region モデル設定

	//オブジェクト初期設定
	SetupEnemyObject(CHILIBI_WEIGHT);

	//敵の種類名（説得の会話の検索用）
	SetEnemyName("Chilbi");

	//属性耐性の読み込み
	LoadResistTable("Chilbi_Boss");

	//怯み値の読み込み
	LoadStagger("Chilbi_Boss");

	// モデルの読み込み
	trans.LoadModel("Enemy/Chilbi/Chilbi");

	// モデルのスケール設定
	trans.scale = 4.0f;

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, -102.81f, 0.0f) * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(180.0f)));

	//初期座標登録
	trans.pos = GetInitPos();

	//加速度を調整
	ACCEL_MAX = 5.5f;

	//HPバー：頭の上へ
	uiOffsetY = 20.0f * trans.scale.y;

	//ロックオン位置
	lockOnOffsetY = -60.0f * trans.scale.y;

	//HITエフェクトは体の表面（プレイヤー側）に出す
	hitEffectFront = BODY_RADIUS - 50.0f;

	//ヒットエフェクトの大きさ
	hitEffectScale = HIT_EFFECT_SCALE;
	//一閃のカメラを離す倍率
	finishCamScale = FINISH_CAM_SCALE;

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
			IsFriend() ? COLLIDER_TAG::Friend : COLLIDER_TAG::Enemy,	
			Vector3::Yonly(0.5f) * trans.scale,
			Vector3::Yonly(-60.0f) * trans.scale,
			BODY_RADIUS * trans.scale.MaxElementF()
		)
	);

	//丸影
	SetShadowFootY(-(60.0f + BODY_RADIUS) * trans.scale.y);
	SetShadowSize(250.0f);

#pragma endregion

#pragma region 状態設定

	//待機状態
	AddState(
		STATE::Idle,
		new ChilbiIdleState(
			[&]() { AnimePlay((int)ANIME_TYPE::Idle);},
			[&]() { ChangeState(STATE::Move); },
			[&]() { ChangeState(STATE::AttackReady); },
			[&]() { return IsNear(); },
			attackCoolTime
		)
	);

	//移動状態
	AddState(
		STATE::Move,
		new ChilbiMoveState(
			[&]() { AnimePlay((int)ANIME_TYPE::Move); },
			[&]() { ChangeState(STATE::Idle); },
			std::bind(&Chilbi_Boss::MoveAccel, this, std::placeholders::_1),
			[&]() { return GetDirectionToTarget(); },
			[&]() { return IsNear(); }
		)
	);

	//HIT状態
	AddState(
		STATE::Hit,
		new ChilbiHitState(
			[&]() 
			{
				//攻撃状態から遷移した場合の判定削除
				normalAttack->JudgeEnd();

				AnimePlay((int)ANIME_TYPE::Hit);
			},
			std::bind(&Chilbi_Boss::IsDead, this),
			[&]() { ChangeState(STATE::Idle); },
			std::bind(&Chilbi_Boss::IsAnimeEnd, this)
		)
	);

	//攻撃状態
	AddState(
		STATE::Attack,
		new ChilbiAttackState(
			[&]() 
			{ 
				AnimePlay((int)ANIME_TYPE::Attack_1); 
				normalAttack->JudgeStart();
			},
			[&]()
			{ 
				AnimePlay((int)ANIME_TYPE::Attack_2); 
				normalAttack->JudgeStart();

			},
			[&]() 
			{ 
				normalAttack->JudgeEnd();
				attackCoolTime = DEFAULT_ATTACK_COOLTIME;
				ChangeState(STATE::Idle); 

			},
			std::bind(&Chilbi_Boss::IsAnimeEnd, this),
			[&](){	normalAttack->JudgeEnd(); }
		)
	);

	//攻撃準備状態（その場で止まって相手の方を向き、少し溜めてから攻撃）
	AddState(
		STATE::AttackReady,
		new EnemyAttackReadyState(
			[&]() { StopMove(); AnimePlay((int)ANIME_TYPE::Idle); },
			[&]() { FaceToTarget(); },
			[&]() { ChangeState(STATE::Attack); },
			ATTACK_READY_FRAME
		)
	);

	//スキル詠唱状態（スキル名を出してから撃つまで、その場で止まって相手の方を向く）
	AddState(
		STATE::SkillCast,
		new EnemySkillCastState(
			[&]() { StopMove(); AnimePlay((int)ANIME_TYPE::Idle); },
			[&]() { FaceToTarget(); },
			[&]() { return IsSkillCasting(); },
			[&]() { ChangeState(STATE::Idle); }
		)
	);

	//硬直状態
	AddState(
		STATE::Stun,
		new ChilbiStunState(
			[&]()
			{
				//攻撃状態から遷移した場合の判定削除
				normalAttack->JudgeEnd();
				//HITアニメーションを再生（途中で止める）
				AnimePlay((int)ANIME_TYPE::Hit);
			},
			[&]() { return GetStunFrame(); },
			[&]() { return GetStunRemain(); },
			[&](float frame) { CountStun(frame); },
			[&]() { return GetAnimeRatio(); },
			[&]() { return GetAnimeStep(); },
			[&](float step) { SetAnimeStep(step); },
			std::bind(&Chilbi_Boss::IsAnimeEnd, this),
			[&]() { ChangeState(STATE::Idle); },
			[&]() { EndStun(); }
		)
	);

	//死亡状態
	AddState(
		STATE::Die,
		new ChilbiDieState(
			[&]() 
			{ 
				//攻撃状態から遷移した場合の判定削除
				normalAttack->JudgeEnd();
				//アニメーション再生
				AnimePlay((int)ANIME_TYPE::Die); 
			},
			std::bind(&Chilbi_Boss::IsDead, this),
			std::bind(&Chilbi_Boss::IsAnimeEnd, this),
			//死亡アニメーション終了後に描画・判定を消す
			[&]() { StartDieDissolve(); }
		)
	);



#pragma endregion

#pragma region 子クラス生成

	//通常攻撃の生成
	normalAttack = new NormalAttack(trans, IsFriend());
	AddChildActor(normalAttack);
	//通常攻撃を出す位置（体が大きいので正面の外側から）
	normalAttack->SetOffset(Vector3(0.0f, ATTACK_OFFSET_POS_Y, ATTACK_OFFSET_POS_Z));

	//スキル（ファイア)：出す位置を設定してから追加
	SkillFire* fire = new SkillFire(trans, IsFriend() ? SkillBase::SKILL_USER::PlayerFriend : SkillBase::SKILL_USER::Enemy);
	fire->SetStartOffset(Vector3(0.0f, ATTACK_OFFSET_POS_Y, ATTACK_OFFSET_POS_Z));
	AddSkill(fire, DISTANCE::Middle, DISTANCE::Long, FIRE_COOLTIME);

#pragma endregion

#pragma region ステータス

	//ステータス初期化
	InitStatus(MAX_HP, MAX_MP);
	//HITエフェクト位置設定
	SetHitEffectPos(Vector3(0, -50, 0));

#pragma endregion

}


void Chilbi_Boss::EnemyInit(void)
{
	//初期状態
	ChangeState(STATE::Idle);

	//ボスはシールドを持つ
	SetupShield(BOSS_SHIELD_MAX);

}

void Chilbi_Boss::EnemyUpdate(void)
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

	//プレイヤーに近づいている途中（攻撃範囲外）ならスキルを使う
	//移動中にスキルを使ったら、詠唱の間は止まる
	if (GetState() == (int)STATE::Move && TryUseSkill() && IsSkillCasting())
	{
		ChangeState(STATE::SkillCast);
	}
}

void Chilbi_Boss::EnemyDraw(void)
{


}

void Chilbi_Boss::OnHit(void)
{
	ChangeState(STATE::Hit);
}

void Chilbi_Boss::OnStun(void)
{
	ChangeState(STATE::Stun);
}

void Chilbi_Boss::OnBreakFinished(void)
{
	//攻撃判定を消す
	normalAttack->JudgeEnd();
}

void Chilbi_Boss::OnDie(void)
{
	ChangeState(STATE::Die);

}

