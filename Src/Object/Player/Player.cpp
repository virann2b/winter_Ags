#include "Player.h"
#include "../../Manager/AttackParam/AttackParamManager.h"
#include "../../Manager/Hit/HitNotifier.h"

#include <algorithm>
#include <cmath>

#include "../../Utility/Utility.h"

#include "../Common/Collider/CapsuleCollider.h"

#include "../Common/AnimationController/AnimationController.h"

#include "../Common/Shader/DefaultShader.h"
#include "../Common/Shader/RimLightShader.h"

#include "../../Manager/Sound/SoundManager.h"

#include "Wepon/Gun/Gun.h"
#include "Wepon/RangeAttack/RangeAttack.h"

#include "../Skill/SkillFire/SkillFire.h"
#include "../Skill/SkillIce/SkillIce.h"
#include "../Skill/SkillWind/SkillWind.h"

#include "../Enemy/EnemyBase.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/TimeScale/TimeScale.h"
#include "../../Manager/Camera/CurrentCamera.h"
#include "../../Manager/Camera/CameraEvent/FixedCameraEvent/FixedCameraEvent.h"
#include "../../Manager/Camera/CameraEvent/FollowOverheadCameraEvent/FollowOverheadCameraEvent.h"
#include "../../Manager/Effect/EffectManager.h"

#include "State/PlayerIdleState.h"
#include "State/PlayerMoveState.h"
#include "State/PlayerJumpState.h"
#include "State/PlayerRollState.h"
#include "State/PlayerHitState.h"
#include "State/PlayerGuardState.h"

#include "State/PlayerAttackNormalState.h"
#include "State/PlayerAttackAirState.h"
#include "State/PlayerAttackChargeState.h"

#include "State/PlayerGunState.h"	
#include "State/PlayerBreakFinishState.h"
#include "State/PlayerRecruitState.h"

Player::Player()
	:
	CharacterBase("Data/Parameter/Player/"),
	swordIsActive(true),
	gun(nullptr),
	sword(nullptr),
	rangeAttack(nullptr),
	skillSlot(),
	lockOnEnemyId(EnemyBase::INVALID_ID),
	findEnemy(),
	finishEnemyId(EnemyBase::INVALID_ID),
	finishStartPos(),
	finishTargetPos(),
	finishCamPrevPos(),
	finishReturnCounter(0.0f),
	finishEnemyOrigin(),
	isFinishMoved_(false)
{
}

bool Player::UseItem(ITEM_TYPE type)
{
	const int index = (int)type;
	if (index < 0 || index >= (int)ITEM_TYPE::Max) { return false; }

	//持っていない
	if (itemCounts[index] <= 0) { return false; }

	const CharacterStatus& st = GetStatus();
	switch (type)
	{
	case ITEM_TYPE::HpPotion:
	{
		//HPが満タンなら使わない
		if (st.hp >= st.maxHp) { return false; }
		AddHp(ITEM_HP_RECOVERY);
		break;
	}
	case ITEM_TYPE::MpPotion:
	{
		//MPが満タンなら使わない
		if (st.mp >= st.maxMp) { return false; }
		AddMp(ITEM_MP_RECOVERY);
		break;
	}
	default:
		return false;
	}

	//1つ減らす
	itemCounts[index]--;
	return true;
}

const char* Player::GetItemName(ITEM_TYPE type)
{
	switch (type)
	{
	case ITEM_TYPE::HpPotion:	return "回復薬";
	case ITEM_TYPE::MpPotion:	return "魔力薬";
	default:					return "";
	}
}

int Player::GetItemRecovery(ITEM_TYPE type)
{
	switch (type)
	{
	case ITEM_TYPE::HpPotion:	return ITEM_HP_RECOVERY;
	case ITEM_TYPE::MpPotion:	return ITEM_MP_RECOVERY;
	default:					return 0;
	}
}

void Player::Load(void)
{

#pragma region オブジェクト設定

	// 動的オブジェクトとしての処理を有効にする
	SetDynamicFlg(true);

	// 重力を有効にする
	SetGravityFlg(true);

	// 当たり判定による押し出しを有効にする
	SetPushFlg(true);

	// 押し出しだしによる重みを設定
	SetPushWeight(0);

#pragma endregion


#pragma region モデル設定

	// モデルの読み込み
	trans.LoadModel("Player/Player");

	// モデルのスケール設定
	trans.scale = PLAYER_SCALE;

	// モデルの中心点のズレの補正
	trans.centerDiff = PLAYER_CENTER_DIFF * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(180.0f)));


#pragma endregion


#pragma region アニメーション読み込み

	// アニメーションコントローラーの生成
	CreateAnimationController();

	//個別のアニメーション読み込み
	for (int i = 0; i < (int)ANIME_TYPE::Max; ++i) 
	{
		AddAnimation(i, ANIME_SPEED_TABLE[i], ANIME_LOOP_TABLE[i], ANIME_PATH_TABLE[i]);
	}

	//フレーム取得
	anime->SetPositionCorrectionFrame("smartrig:Hips");
	anime->SetPositionCorrection(true);

#pragma endregion


#pragma region コライダーの生成

	AddCollider(
		new CapsuleCollider(
			COLLIDER_TAG::Player,
			Vector3::Yonly(55.0f) * trans.scale,
			Vector3::Yonly(-55.0f) * trans.scale,
			20.0f * trans.scale.MaxElementF()
		)
	);

	//丸影：カプセルの下端（地面に接する位置）に合わせる
	SetShadowFootY(-(55.0f + 20.0f) * PLAYER_SCALE);

#pragma endregion


#pragma region 下位アクターの生成

	//銃の生成
	gun = new Gun(trans);

	gun->SetEnemyFinder([&](int id) { return findEnemy ? findEnemy(id) : nullptr; });
	gun->SetAddMp([this](int recovery) { AddMp(recovery); });

	//銃の生成
	AddChildActor(gun);

	//剣の生成
	sword = new Sword(trans,swordIsActive);
	AddChildActor(sword);

	//通常攻撃が当たったらMP回復
	sword->SetAddMp([this](int recovery) { AddMp(recovery); });

	//範囲攻撃の生成
	rangeAttack = new RangeAttack(trans);
	AddChildActor(rangeAttack);
	

	//スキルの生成
	SkillFire* skillFire = new SkillFire(trans, SkillBase::SKILL_USER::Player);
	SkillIce* skillIce = new SkillIce(trans, SkillBase::SKILL_USER::Player);
	SkillWind* skillWind = new SkillWind(trans, SkillBase::SKILL_USER::Player);

	AddChildActor(skillFire);
	AddChildActor(skillIce);
	AddChildActor(skillWind);


	//スキルのスロットごとに設定
	skillSlot[0] = skillFire;
	skillSlot[RECRUIT_SKILL_SLOT] = nullptr;	//説得専用（UseSkillで別に処理する）
	skillSlot[2] = skillWind;
	skillSlot[3] = skillIce;

	//剣の描画切り替え
	sword->ChangeActive(Sword::ACTIVE::DrawOnly);
	sword->ChangePosition(Sword::SWORD_POSITION::Back);

#pragma endregion


#pragma region 状態設定


#pragma region 状態設定：基本操作

	// 待機状態
	AddState(
		STATE::Idle,
		new PlayerIdleState(
			[&]() { AnimePlay(ANIME_TYPE::Idle); },
			[&]() { sword->ChangeActive(Sword::ACTIVE::DrawOnly); }
		)
	);

	// 移動状態
	AddState(
		STATE::Move,
		new PlayerMoveState(
			MOVE_ACCEL_POW, DASH_SPEED_RATE, DASH_STAMINA_MAX,
			std::bind(&Player::MoveAccel, this, std::placeholders::_1),
			ACCEL_MAX,
			[&]() { AnimePlay(ANIME_TYPE::Run); },
			[&]() { AnimePlay(ANIME_TYPE::Run); }
		)
	);

	// ジャンプ状態
	AddState(
		STATE::Jump,
		new PlayerJumpState(
			JUMP_POW, velocity.y, isGround, isMaxJump,
			std::bind(&Player::MoveAccel, this, std::placeholders::_1),
			[&]() { AnimePlay(ANIME_TYPE::JumpStart);},
			[&]() { AnimePlay(ANIME_TYPE::JumpIdle); },
			[&]() 
			{ 

				Snd::GetIns().Play("Jump_End");
				AnimePlay(ANIME_TYPE::JumpEnd);
			},
			std::bind(&Player::IsAnimeEnd, this),
			[&]() { ChangeState(STATE::Idle); }
		)
	);

	//回避状態
	AddState(
		STATE::Roll,
		new PlayerRollState(
			[&]() 
			{
				AnimePlay(ANIME_TYPE::Roll);
				//回避中は判定なし
				SetGravityFlg(false);
				SetJudgeFlg(false);
				//回避SE再生
				Snd::GetIns().Play("Roll"); 

			},
			std::bind(&Player::IsAnimeEnd, this),
			std::bind(&Player::MoveAccel, this, std::placeholders::_1),
			ACCEL_MAX,
			trans,
			[&](){ ChangeState(STATE::Idle); },
			[&]()
			{
				//当たり・重力判定を戻す
				SetGravityFlg(true);
				SetJudgeFlg(true); 
			}
		)
	);

	//ガード状態
	AddState(
		STATE::Guard,
		new PlayerGuardState(
			[&]() 
			{ 
				AnimePlay(ANIME_TYPE::Guard);
			},
			std::bind(&Player::IsAnimeEnd, this),
			[&]() { ChangeState(STATE::Idle); }
		)
	);
#pragma endregion


#pragma region 状態設定：攻撃関連

	//攻撃状態
	AddState(
		STATE::AttackNormal,
		new PlayerAttackNormalState(
			[&]() { ChangeState(STATE::Idle);},
			[&]()
			{ 
				//アニメーション・SE再生
				AnimePlay(ANIME_TYPE::AttackNormal_1);
				Snd::GetIns().Play("SwordSwing");

				//次の攻撃判定へ
				sword->StartNewAttack();

			},
			[&]() 
			{ 
				//アニメーション・SE再生
				AnimePlay(ANIME_TYPE::AttackNormal_2);
				Snd::GetIns().Play("VC_NormalCombo_1");
				Snd::GetIns().Play("SwordSwing");

				//次の攻撃判定へ
				sword->StartNewAttack();

			},
			[&]()
			{ 
				//アニメーション・SE再生
				AnimePlay(ANIME_TYPE::AttackNormal_3);
				Snd::GetIns().Play("VC_NormalCombo_2");
				Snd::GetIns().Play("SwordSwing");

				//次の攻撃判定へ
				sword->StartNewAttack();

			},
			std::bind(&Player::IsAnimeEnd, this),
			std::bind(&Player::GetAnimeRatio, this),
			std::bind(&Player::AttackStepStart,this),
			std::bind(&Player::AttackStepMove, this)
		)
	);

	//空中攻撃状態
	AddState(
		STATE::AttackAir,
		new PlayerAttackAirState(
			isGround, isMaxJump,
			[&](){ AnimePlay(ANIME_TYPE::AttackAir_Start);},
			[&]()
			{
				AnimePlay(ANIME_TYPE::AttackAir_End);
				Snd::GetIns().Play("Sword_Air");
				Snd::GetIns().Play("Jump_End");
			},
			[&]()
			{
				//1回のみ再生する
				if (!Eff::GetIns().IsPlaying(airAttackEffect))
				{
					//範囲攻撃発生
					rangeAttack->Start(RangeAttack::SCALE::Big);

					airAttackEffect = Eff::GetIns().Play("AirAttack", trans.pos + Vector3::Yonly(-50.0f));
				}

			},
			[&]()
			{
				//範囲攻撃削除
				rangeAttack->End();
			},
			std::bind(&Player::GetAnimeRatio, this),
			std::bind(&Player::IsAnimeEnd, this),
			[&](){ ChangeState(STATE::Idle);}
		)
	);

	//強攻撃状態
	AddState(
		STATE::AttackCharge,
		new PlayerAttackChargeState(
			[&]()
			{ 
				sword->ChangePosition(Sword::SWORD_POSITION::Hand);
				AnimePlay(ANIME_TYPE::AttackCharge_Start);
			},
			[&]()
			{ 
				AnimePlay(ANIME_TYPE::AttackCharge_End);
				FaceLockOnEnemy();

				//タメ専用剣のパラメータセット
				sword->SetAttackParam("SwordChargeFinish");
			},
			[&]()
			{
				AnimePlay(ANIME_TYPE::AttackCharge_1);
				//次の攻撃判定へ
				sword->StartNewAttack();
			},
			[&]()
			{
				AnimePlay(ANIME_TYPE::AttackCharge_2); 
				//次の攻撃判定へ
				sword->StartNewAttack();
			},
			[&]()
			{ 
				AnimePlay(ANIME_TYPE::AttackCharge_3);
				//次の攻撃判定へ
				sword->StartNewAttack();
			},
			std::bind(&Player::GetAnimeRatio, this),
			std::bind(&Player::SwordJudge, this, std::placeholders::_1),
			std::bind(&Player::IsAnimeEnd, this),
			[&](){ ChangeState(STATE::Idle);},
			std::bind(&Player::AttackStepStart, this),
			std::bind(&Player::AttackStepMove, this)
		)
	);

	// GUN状態
	AddState(
		STATE::Gun,
		new PlayerGunState(
			[&]() { AnimePlay(ANIME_TYPE::Gun);},
			[&]() { ChangeState(STATE::Idle);},
			std::bind(&Player::MoveAccel, this, std::placeholders::_1),
			[&]() { gun->Shot();},
			10.0f,
			ACCEL_MAX,
			//ロックオンしているか
			[&]() { return FindLockOnEnemy() != nullptr; }
		)
	);

	//HIT状態
	AddState(
		STATE::Hit,
		new PlayerHitState(
			[&]() {AnimePlay(ANIME_TYPE::Hit); },
			std::bind(&Player::IsAnimeEnd, this),
			std::bind(&Player::IsDead, this),
			[&]() {ChangeState(STATE::Idle); }
		)
	);

	//必殺技（一閃）状態
	AddState(
		STATE::BreakFinish,
		new PlayerBreakFinishState(
			//① 構え
			[&]()
			{
				FaceLockOnEnemy();
				//TODO：専用の構えアニメーションに差し替え
				AnimePlay(ANIME_TYPE::Attack_Special_1);
				//SE再生
				Snd::GetIns().Play("Special_1");
				//敵の行動を止める
				if (EnemyBase* enemy = findEnemy ? findEnemy(finishEnemyId) : nullptr)
				{
					enemy->StartBreakFinished();

					//ほかの敵もすべて止める（演出中に動かないように）
					if (freezeAllEnemies) { freezeAllEnemies(true); }

					//演出中はプレイヤーと怯んだ敵だけを描画する
					ActorBase::SetDrawFocus({ this, enemy });

					//プレイヤー→敵の向き（毎回同じ向きにして、立ち位置とカメラを固定する）
					const float finishRad = Deg2Rad(FINISH_DIR_DEG);
					const Vector3 toEnemy(sinf(finishRad), 0.0f, cosf(finishRad));

					//敵を元の場所からステージの中心へ移す（高さはそのまま）
					finishEnemyOrigin = enemy->GetTrans().pos;
					Vector3 enemyPos = finishEnemyOrigin;
					enemyPos.x = FINISH_ARENA_X;
					enemyPos.z = FINISH_ARENA_Z;
					enemy->WarpTo(enemyPos);
					isFinishMoved_ = true;

					//中心の敵から一定の距離だけ離れた位置で構え直す
					trans.pos.x = enemyPos.x - toEnemy.x * FINISH_START_DIST;
					trans.pos.z = enemyPos.z - toEnemy.z * FINISH_START_DIST;
					TargetDirection(toEnemy);

					//カメラ：敵側の斜め前からプレイヤーを映す
					const Vector3 right(toEnemy.z, 0.0f, -toEnemy.x);
					const Vector3 camPos = trans.pos
						+ toEnemy * FINISH_READY_CAM_FRONT
						+ right * FINISH_READY_CAM_SIDE
						+ Vector3::Yonly(FINISH_READY_CAM_HEIGHT);
					const Vector3 lookPos = trans.pos + Vector3::Yonly(FINISH_READY_LOOK_HEIGHT);

					CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, lookPos, Deg2Rad(FINISH_READY_CAM_FOV)));
				}
			},
			//② 一閃開始：敵の背後を到着点にする
			[&]()
			{
				//アニメーション再生
				AnimePlay(ANIME_TYPE::AttackCharge_End);
				//SE再生
				Snd::GetIns().Play("Special_Flash");

				//敵をすり抜けるため押し出しOFF
				SetPushFlg(false);
				SetGravityFlg(false);

				finishStartPos = trans.pos;
				finishTargetPos = trans.pos;

				if (EnemyBase* enemy = findEnemy ? findEnemy(finishEnemyId) : nullptr)
				{
					Vector3 toEnemy = enemy->GetTrans().pos - trans.pos;
					toEnemy.y = 0.0f;
					if (toEnemy.LengthSq() > 0.000001f)
					{
						//敵までの距離
						const float enemyDist = toEnemy.Length();

						toEnemy.Normalize();
						finishTargetPos = enemy->GetTrans().pos + toEnemy * FINISH_PASS_DIST;
						//高さは変えない
						finishTargetPos.y = trans.pos.y;

						//カメラ：プレイヤーの斜め後ろから、敵とプレイヤーが同時に映る画角
						const Vector3 right(toEnemy.z, 0.0f, -toEnemy.x);
						
						//カメラの位置
						const Vector3 camPos = trans.pos
							- toEnemy * FINISH_PASS_CAM_BACK
							- right * FINISH_PASS_CAM_SIDE
							+ Vector3::Yonly(FINISH_PASS_CAM_HEIGHT);

						//カメラの注視点
						const Vector3 lookPos = trans.pos
							+ toEnemy * (enemyDist * FINISH_PASS_LOOK_RATE)
							+ Vector3::Yonly(FINISH_PASS_LOOK_HEIGHT);

						CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, lookPos, Deg2Rad(FINISH_PASS_CAM_FOV)));

						//カメラの切り替えを暗転で隠す
						if (startBlackout) { startBlackout(); }
					}
				}
			},
			//一閃中の移動（rate：0～1）
			[&](float rate)
			{
				trans.pos.x = finishStartPos.x + (finishTargetPos.x - finishStartPos.x) * rate;
				trans.pos.z = finishStartPos.z + (finishTargetPos.z - finishStartPos.z) * rate;
			},
			//③ 背後に到着：ダメージ・ヒットストップ
			[&]()
			{
				//すり抜け終了：押し出し・重力を戻す
				SetPushFlg(true);
				SetGravityFlg(true);

				if (EnemyBase* enemy = findEnemy ? findEnemy(finishEnemyId) : nullptr)
				{
					//斬られた瞬間にアニメーションだけ再開してからダメージ
					//行動はカメラが戻るまで止めたまま
					enemy->ReleaseFinishFreeze();
					enemy->TakeFinishDamage(FINISH_DAMAGE);

					//一閃のヒットエフェクト（敵の体の中心に、敵の大きさに合わせて）
					Eff::GetIns().Play("Sp_Hit", enemy->GetHitEffectPos(trans.pos), Vector3(),
						FINISH_HIT_EFFECT_SCALE * enemy->GetHitEffectScale());

					//カメラ：敵の手前から、奥で残心するプレイヤーを映す（敵は手前・左に大きく）
					Vector3 passDir = trans.pos - finishStartPos;
					passDir.y = 0.0f;
					if (passDir.LengthSq() > 0.000001f)
					{
						passDir.Normalize();
						const Vector3 right(passDir.z, 0.0f, -passDir.x);

						//敵の見た目の大きさ（通常のチルビーを1とした倍率）
						const float size = enemy->GetFinishCamScale();
						//敵の中心と足元
						const Vector3 enemyPos = enemy->GetTrans().pos;
						const Vector3 enemyFoot = enemyPos + Vector3::Yonly(enemy->GetShadowFootY());

						//敵の足元を基準に、手前・横・少し上に置く（敵の大きさに合わせて離す）
						//カメラの手前への距離
						const float back = FINISH_HIT_CAM_BACK * size;

						//奥のプレイヤーへの視線が敵の体にかからない横のずれ（横に広い敵ほど大きく回り込む）
						Vector3 toPlayer = trans.pos - enemyPos;
						toPlayer.y = 0.0f;
						const float passLen = (std::max)(toPlayer.Length(), 1.0f);
						const float bodyRadius = FINISH_BODY_RADIUS_BASE * enemy->GetHitEffectScale();
						const float minSide = bodyRadius * FINISH_HIT_CLEAR_RATE * (back + passLen) / passLen;
						const float side = (std::max)(FINISH_HIT_CAM_SIDE * size, minSide);

						const Vector3 camPos = enemyFoot
							- passDir * back
							+ right * side
							+ Vector3::Yonly(FINISH_HIT_CAM_HEIGHT * size);

						//敵の中心とプレイヤーの間を見る（敵は手前に大きく、奥のプレイヤーも画面に入る）
						const Vector3 lookPos = enemyPos + (trans.pos - enemyPos) * FINISH_HIT_LOOK_RATE;

						CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, lookPos, Deg2Rad(FINISH_HIT_CAM_FOV)));
					}

				}

				//MP回復
				AddMp(FINISH_MP_RECOVERY);

				TimeScale::GetIns().TemporaryScale(FINISH_HITSTOP_SCALE, FINISH_HITSTOP_TIME);
		
			},
			std::bind(&Player::IsAnimeEnd, this),
			[&]()
			{
				//カメラを通常に戻す
				CurrentCamera::Get().EndEvent();
				//ステージ中心から元の場所へ戻す
				RestoreFinishPosition();
				//描画を元に戻す
				ActorBase::ClearDrawFocus();

				finishCamPrevPos = CurrentCamera::Get().GetPos();
				finishReturnCounter = 0.0f;
			},
			
			[&]()
			{
				//カメラが元の位置に戻ったか

				finishReturnCounter += 1.0f;

				//1フレームでのカメラの移動量
				const Vector3 camPos = CurrentCamera::Get().GetPos();
				const float move = (camPos - finishCamPrevPos).Length();
				finishCamPrevPos = camPos;

				//一定時間たったら戻す
				if (finishReturnCounter >= FINISH_RETURN_MAX_FRAME) { return true; }
				return finishReturnCounter >= FINISH_RETURN_MIN_FRAME && move <= FINISH_RETURN_SETTLE_DIST;
			},
		
			[&]()
			{
				//後始末

				//押し出し・重力ON
				SetPushFlg(true);
				SetGravityFlg(true);

				//カメラを通常に戻す
				CurrentCamera::Get().EndEvent();

				//途中で中断された場合も、ステージ中心から元の場所へ戻す
				RestoreFinishPosition();

				if (EnemyBase* enemy = findEnemy ? findEnemy(finishEnemyId) : nullptr) { enemy->EndBreakFinished(); }
				finishEnemyId = EnemyBase::INVALID_ID;

				//止めていたすべての敵を再開
				if (freezeAllEnemies) { freezeAllEnemies(false); }

				//描画を元に戻す
				ActorBase::ClearDrawFocus();
			},
			[&]() { ChangeState(STATE::Idle); }
		)
	);

	//説得状態
	AddState(
		STATE::Recruit,
		new PlayerRecruitState(
			std::bind(&Player::RecruitStart, this),
			std::bind(&Player::RecruitUpdate, this),
			std::bind(&Player::RecruitRelease, this)
		)
	);

#pragma endregion


#pragma region 状態遷移制御登録

	// 「待機状態」->「移動状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Move);
	// 「移動状態」->「待機状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Idle);

	// 「待機状態」->「ジャンプ状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Jump);
	// 「移動状態」->「ジャンプ状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Jump);

	// 「待機状態」->「回避状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Roll);
	// 「移動状態」->「回避状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Roll);

	// 「待機状態」->「ガード状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Guard);
	// 「移動状態」->「ガード状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Guard);

	// 「待機状態」->「通常攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::AttackNormal);
	// 「移動状態」->「通常攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::AttackNormal);

	// 「待機状態」->「強攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::AttackCharge);
	// 「移動状態」->「強攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::AttackCharge);

	// 「待機状態」->「銃状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Gun);
	// 「待機状態」->「銃状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Gun);

	// 「ジャンプ状態」->「空中攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Jump, STATE::AttackAir);

	// 「待機状態」->「HIT状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Hit);
	// 「移動状態」->「HIT状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Hit);
	
	
	
#pragma endregion

#pragma endregion


#pragma region ステータス設定・読み込み

	//読み込みファイル
	const std::string fileName = "PlayerStatus";

	// maxHpパラメーター名
	std::string parameterName = "MaxHp";
	// そのパラメータが存在するかどうか
	if (IsParameterExist(fileName, parameterName))
	{ MAX_HP =  GetParameterToInt(fileName, parameterName);}
	
	// maxHpパラメーター名
	parameterName = "MaxMp";
	// そのパラメータが存在するかどうか
	if (IsParameterExist(fileName, parameterName))
	{ MAX_MP = GetParameterToInt(fileName, parameterName);}

	//ステータス初期化
	InitStatus(MAX_HP, MAX_MP);

	//被弾後の無敵時間を使う
	invincibleFrame = INVINCIBLE_FRAME;

#pragma endregion
	
}

void Player::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	//必殺技中・説得中は無敵
	if (static_cast<STATE>(GetState()) == STATE::BreakFinish) { return; }
	if (static_cast<STATE>(GetState()) == STATE::Recruit) { return; }

	//被弾後の無敵中は、ダメージ・ガードのMP消費・のけぞりを全部受けない
	if (IsInvincible()) { return; }

	switch (other.GetTag())
	{
	case COLLIDER_TAG::EnemyNormalAttack:	//敵の通常攻撃（スキルと同じ処理）
	case COLLIDER_TAG::EnemySkill:
	{

		//ガード中の判定
		const bool isGuard = (static_cast<STATE>(GetState()) == STATE::Guard);
		//MPが使用可能か
		const bool isGuardAvailable = isGuard && (GetMp() >= GUARD_MP_COST);
		//攻撃IDから攻撃の値を引く（コライダーは値を持たず、IDだけを持っている）
		const AttackParam& param = AttackParamMng::GetIns().Find(other.GetAttackId());

		//受け取るダメージ量
		const int defaultDamage = param.damage;

		//受け渡すダメージ
		int damage;

		//ガード中かつMPを使用可能か
		if (isGuardAvailable)
		{
			//ガード中の被ダメージ
			damage = static_cast<int>(defaultDamage * GUARD_DAMAGE_RATE);
		}
		else
		{
			//デフォルトダメージ
			damage = defaultDamage;
		}

		// ガード中に攻撃を喰らった場合はMPを消費
		if (isGuardAvailable) { UseMp(GUARD_MP_COST); }

		//スキル側のコライダーに設定されたダメージ
		TakeDamage(damage);

		//ノックバック（ガードできたときは飛ばない）
		if (!isGuardAvailable) { StartKnockback(other.GetPos(), param.knockback_Pow); }

		//当たったことを知らせる
		HitEvent hitEvent;
		hitEvent.attackId = other.GetAttackId();
		hitEvent.param = &param;
		hitEvent.attackTag = other.GetTag();
		hitEvent.hitPos = (result.point != 0.0f) ? result.point : trans.pos;
		hitEvent.isPlayerTarget_ = true;
		hitEvent.isDead_ = IsDead();
		HitNotifier::GetIns().Notify(hitEvent);

		//空中攻撃中の場合はHIT状態に遷移しない
		if (GetState() == (int)STATE::AttackAir) { return; }

		// 敵のスキル攻撃かつガード中じゃない場合HIT状態に遷移
		if (!isGuardAvailable) { ChangeState(STATE::Hit); }

		break;
	}

	}

}

void Player::SetPose(const Vector3& pos, const Vector3& lookPos)
{
	trans.pos = pos;
	trans.prevPos = pos;
	velocity = Vector3();

	//水平方向だけ向ける
	Vector3 dir = lookPos - pos;
	dir.y = 0.0f;
	if (dir.LengthSq() > 0.000001f) { TargetDirection(dir); }
}

void Player::TargetDirection(const Vector3& target)
{
	trans.SetRotation(Quaternion::FromRotationY(atan2f(target.x, target.z)));
}

void Player::SubUpdate(void)
{
	//着地判定
	if (isGround)
	{
		isMaxJump = false;
	}

	//お友達の召喚演出中は、銃・スキル・ロックオン・一閃などの入力を受け付けない
	if (isSummonHold_) { return; }

#pragma region 銃関連

	
	if(GetState() == (int)STATE::Gun)
	{
		//照準の更新処理
		gun->UpdateAim(FindLockOnEnemy() ? lockOnEnemyId : EnemyBase::INVALID_ID);
	}
	else
	{
		//構えていない時に照準リセット・弾の残弾数の回復
		gun->ResetAim();
		gun->UpdateRecover();

	}

	gun->UpdateHit();
	gun->FollowHand();


#pragma endregion


#pragma region スキル関連

	//スキル発動（スキルメニューを押している間）
	const KEY_TYPE SKILL_KEYS[SKILL_SLOT_MAX] =
	{
		KEY_TYPE::PlayerSkill1,
		KEY_TYPE::PlayerSkill2,
		KEY_TYPE::PlayerSkill3,
		KEY_TYPE::PlayerSkill4,
	};

	//スキルメニューの入力判定
	isSkillMenuOpen_ = 
		Input::GetIns().GetInfo(KEY_TYPE::PlayerSkillMenu).now || 
		Input::GetIns().GetTriggerInfo(TRIGGER_TYPE::Right).now;


	//スキルメニューを開いている時のみ（説得中は使えない）
	if (IsSkillMenuOpen() && static_cast<STATE>(GetState()) != STATE::Recruit)
	{
		for (int i = 0; i < SKILL_SLOT_MAX; ++i)
		{
			if (Input::GetIns().GetInfo(SKILL_KEYS[i]).down) { UseSkill(i); }
		}
	}

#pragma endregion



	//説得失敗後のクールタイム・「MPが足りない」の表示時間（スローに関係なく実フレームで減らす）
	if (recruitCoolTime > 0.0f) { recruitCoolTime = (std::max)(recruitCoolTime - 1.0f, 0.0f); }
	if (recruitMpShortCounter > 0.0f) { recruitMpShortCounter = (std::max)(recruitMpShortCounter - 1.0f, 0.0f); }

	//スキルのクールタイム（説得のクールタイムと同じく実フレームで減らす）
	for (float& cool : skillCoolCounter)
	{
		if (cool > 0.0f) { cool = (std::max)(cool - 1.0f, 0.0f); }
	}

	//受付開始判定更新
	UpdateBreakChanceEffect();

	//必殺技の入力チェック
	UpdateBreakFinishInput();

	EffectUpdate();

}

void Player::RestoreFinishPosition(void)
{
	//ステージ中心へ移していなければ何もしない
	if (!isFinishMoved_) { return; }
	isFinishMoved_ = false;

	//ステージ中心から元の場所までのずれ（水平のみ）
	const float shiftX = finishEnemyOrigin.x - FINISH_ARENA_X;
	const float shiftZ = finishEnemyOrigin.z - FINISH_ARENA_Z;

	//敵を元の場所へ戻す（高さは今のまま）
	if (EnemyBase* enemy = findEnemy ? findEnemy(finishEnemyId) : nullptr)
	{
		Vector3 enemyPos = enemy->GetTrans().pos;
		enemyPos.x = finishEnemyOrigin.x;
		enemyPos.z = finishEnemyOrigin.z;
		enemy->WarpTo(enemyPos);
	}

	//プレイヤーは敵との位置関係（敵の背後）を保ったまま移す
	//ステージの外に出る場合は範囲内に収める
	const Vector3 before = trans.pos;
	trans.pos.x = std::clamp(trans.pos.x + shiftX, -FINISH_STAGE_LIMIT, FINISH_STAGE_LIMIT);
	trans.pos.z = std::clamp(trans.pos.z + shiftZ, -FINISH_STAGE_LIMIT, FINISH_STAGE_LIMIT);

	//カメラもプレイヤーと同じだけずらして、画面がステージを横切って流れないようにする
	const Vector3 moved = trans.pos - before;
	CurrentCamera::Get().SetPos(CurrentCamera::Get().GetPos() + moved);
}

void Player::UpdateBreakFinishInput(void)
{
	// 入力してなければ受け付けない
	if (!Input::GetIns().GetInfo(KEY_TYPE::PlayerBreakFinish).down) { return; }

	//必殺技中・被ダメージ中は発動しない
	const STATE nowState = static_cast<STATE>(GetState());
	if (nowState == STATE::BreakFinish || nowState == STATE::Hit || nowState == STATE::Recruit) { return; }

	//ロックオン中の敵が怯みチャンス中か
	EnemyBase* enemy = findEnemy ? findEnemy(lockOnEnemyId) : nullptr;
	if (enemy == nullptr || enemy->IsDead() || !enemy->IsBreakChance()) { return; }

	//チャンス消費（二重発動防止）
	enemy->EndBreakChance();

	finishEnemyId = lockOnEnemyId;
	ChangeState(STATE::BreakFinish);
}

void Player::UpdateBreakChanceEffect(void)
{
	//ロックオン中の敵が怯みチャンス中か
	EnemyBase* enemy = findEnemy ? findEnemy(lockOnEnemyId) : nullptr;

	//現在の受付判定
	const bool isChance = enemy != nullptr && !enemy->IsDead() && enemy->IsBreakChance();

	//今のフレームと１フレームが入力を受け付けている時のみ再生する
	if (isChance && !wasBreakChance_)
	{
		//怯みチャンスのスロー再生
		TimeScale::GetIns().TemporaryScale(BREAK_SLOW_SCALE, BREAK_SLOW_TIME);
	
		//チャンスSE
		Snd::GetIns().Play("Special_Input");

		//チャンスエフェクト
		breakChanceEffect = Eff::GetIns().Play("Chance", trans.pos);


	}
	else if (!isChance && wasBreakChance_)
	{
		//エフェクト終了
		Eff::GetIns().Stop(breakChanceEffect);
		breakChanceEffect = -1;
	}

	//再生中は追従する
	if (Eff::GetIns().IsPlaying(breakChanceEffect))
	{
		Eff::GetIns().SetPos(breakChanceEffect,trans.pos);
	}

	//受付判定を更新
	wasBreakChance_ = isChance;
}

void Player::UseSkill(int slot)
{
	//銃を構えている間はスキル・説得を使えない
	if (IsAiming()) { return; }

	//説得の枠はスキルではなく説得を発動する
	if (slot == RECRUIT_SKILL_SLOT) { TryStartRecruit(); return; }

	//範囲外・空き枠・発動中なら何もしない
	if (slot < 0 || slot >= SKILL_SLOT_MAX) { return; }
	SkillBase* skill = skillSlot[slot];
	if (skill == nullptr || skill->IsActive()) { return; }

	//クールタイム中は撃てない
	if (skillCoolCounter[slot] > 0.0f) { return; }

	//MPを支払う（足りなければ撃てない）
	if (!UseMp(skill->GetMpCost())) { return; }

	//ロックオン中なら敵の方向を向いてから撃つ
	FaceLockOnEnemy();

	skill->Activate();

	//撃った後のクールタイム（同じスキルが入っている枠はまとめて）
	for (int i = 0; i < SKILL_SLOT_MAX; ++i)
	{
		if (skillSlot[i] == skill) { skillCoolCounter[i] = SKILL_COOLTIME; }
	}
}

float Player::GetSkillCoolRate(int slot) const
{
	if (slot < 0 || slot >= SKILL_SLOT_MAX) { return 0.0f; }
	return skillCoolCounter[slot] / SKILL_COOLTIME;
}

const EnemyBase* Player::FindLockOnEnemy(void) const
{
	//敵がいない場合は空を返す
	if (!findEnemy) { return nullptr; }

	//敵を取得
	const EnemyBase* enemy = findEnemy(lockOnEnemyId);

	//既に死んでいる敵はロックオンしない
	if (enemy == nullptr || enemy->IsDead()) { return nullptr; }

	return enemy;
}

void Player::FaceLockOnEnemy(void)
{
	const EnemyBase* enemy = FindLockOnEnemy();
	if (enemy == nullptr) { return; }

	Vector3 dir = enemy->GetTrans().pos - trans.pos;
	dir.y = 0.0f;

	if (dir.LengthSq() > 0.000001f) { TargetDirection(dir); }
}

void Player::AttackStepStart(void)
{
	//踏み込みの速さ
	ACCEL_MAX = ATTACK_STEP_ACCEL_MAX;

	FaceLockOnEnemy();
}

void Player::AttackStepMove(void)
{
	//ロックオンしている場合
	if (const EnemyBase* enemy = FindLockOnEnemy())
	{
		//敵との距離を取得
		Vector3 toEnemy = enemy->GetTrans().pos - trans.pos;
		toEnemy.y = 0.0f;
		//距離が近い場合は何もしない
		if (toEnemy.Length() <= ATTACK_STEP_STOP_DIST) { return; }
	}

	//正面に進む
	Vector3 forward = trans.VTrans(Vector3(0.0f, 0.0f, 1.0f));
	forward.y = 0.0f;

	forward.Normalize();
	MoveAccel(forward);
}

void Player::OnChangeState(int prevState, int nextState)
{
	//次の状態に合わせて武器の状態を変更する
	ApplyWeaponState(static_cast<STATE>(nextState));

	//空中攻撃が終わったら（着地・被弾などどの終わり方でも）見下ろしカメラを終了
	//（GameCameraが補間しながら元の位置に戻る）
	if (static_cast<STATE>(prevState) == STATE::AttackAir) { CurrentCamera::Get().EndEvent(); }

	//空中攻撃の間は、プレイヤーの上から見下ろすカメラにする
	if (static_cast<STATE>(nextState) == STATE::AttackAir)
	{
		CurrentCamera::Get().StartEvent(new FollowOverheadCameraEvent(
			trans.pos,
			AIR_CAM_HEIGHT, AIR_CAM_BACK, AIR_CAM_LOOK_HEIGHT,
			Deg2Rad(AIR_CAM_FOV), AIR_CAM_BLEND_FRAME));
	}
}

void Player::ApplyWeaponState(STATE state)
{
	//剣の位置
	using POS = Sword::SWORD_POSITION;
	//剣の当たり判定
	using ACT = Sword::ACTIVE;

	switch (state)
	{
	case Player::STATE::Guard:
	{
		SetWeapon(POS::Guard, ACT::DrawOnly, false);
		break;
	}
	case Player::STATE::AttackNormal:
	{
		SetWeapon(POS::Hand, ACT::Active, false);
		sword->SetAttackParam("SwordNormal");
		break;
	}
	case Player::STATE::AttackAir:
	{
		SetWeapon(POS::Hand, ACT::DrawOnly, false);
		sword->SetAttackParam("SwordAir");
		break;
	}
	case Player::STATE::AttackCharge:
	{
		//判定ステート内で切り替え
		SetWeapon(POS::Hand, ACT::DrawOnly, false);
		sword->SetAttackParam("SwordCharge");
		break;
	}
	case Player::STATE::Gun:
	{
		//判定ステート内で切り替え
		SetWeapon(POS::Back, ACT::DrawOnly, true);
		break;
	}
	case Player::STATE::BreakFinish:
	{
		//見た目だけ手に持つ
		SetWeapon(POS::Hand, ACT::DrawOnly, false);
		break;
	}
	default:
	{
		SetWeapon(POS::Back, ACT::DrawOnly, false);
		sword->SetAttackParam("SwordNormal");
		break;
	}
	}
}

void Player::SetWeapon(Sword::SWORD_POSITION pos, Sword::ACTIVE active, bool isGunActive)
{
	//剣の位置・描画変更
	sword->ChangePosition(pos);
	sword->ChangeActive(active);
	//銃の描画変更
	gun->SetActive(isGunActive);
}

void Player::SwordJudge(bool isOn)
{
	if (isOn)
	{
		sword->ChangeActive(Sword::ACTIVE::Active);
	}
	else
	{
		sword->ChangeActive(Sword::ACTIVE::DrawOnly);
	}
}


bool Player::IsAiming(void) const
{
	return GetState() == (int)STATE::Gun;
}

const SkillBase* Player::GetSkill(int slot) const
{
	//スキルがセットされていない場合は何もしない
	if (slot < 0 || slot >= SKILL_SLOT_MAX) { return nullptr; }

	return skillSlot[slot];
}


bool Player::IsChance(void) const
{
	//ロックオン中の敵が怯みチャンス中か
	EnemyBase* enemy = findEnemy ? findEnemy(lockOnEnemyId) : nullptr;

	//現在の受付判定
	return enemy != nullptr && !enemy->IsDead() && enemy->IsBreakChance();
}

void Player::SubDraw(void)
{
	//銃状態の時のみ描画を行う
	if(GetState() == (int)STATE::Gun)
	{
		gun->DrawAimUI();
	}
}

#pragma region 説得

bool Player::CanRecruitLockOn(void) const
{
	//失敗後のクールタイム中は使えない
	if (recruitCoolTime > 0.0f) { return false; }

	//ロックオン中の敵が説得できる状態か（HPが半分以下など）
	const EnemyBase* enemy = FindLockOnEnemy();
	if (enemy == nullptr || !enemy->CanRecruit()) { return false; }

	//一定距離以内か（水平のみ）
	Vector3 toEnemy = enemy->GetTrans().pos - trans.pos;
	toEnemy.y = 0.0f;
	return toEnemy.Length() <= RECRUIT_RANGE;
}

const RecruitTalk* Player::GetRecruitTalk(void) const
{
	if (recruitStep != RECRUIT_STEP::Talk || recruitTalks == nullptr) { return nullptr; }
	if (recruitQuestion >= static_cast<int>(recruitOrder.size())) { return nullptr; }

	//ランダムに選んだ順で質問を出す
	return &recruitTalks->at(recruitOrder[recruitQuestion]);
}

void Player::TryStartRecruit(void)
{
	//必殺技中・被ダメージ中・説得中は発動しない
	const STATE nowState = static_cast<STATE>(GetState());
	if (nowState == STATE::BreakFinish || nowState == STATE::Hit || nowState == STATE::Recruit) { return; }

	//距離・HP・クールタイムの条件
	if (!CanRecruitLockOn()) { return; }

	//MPを支払う（足りなければ「MPが足りない」を表示）
	if (!UseMp(RECRUIT_MP_COST))
	{
		recruitMpShortCounter = RECRUIT_MP_SHORT_FRAME;
		return;
	}

	recruitEnemyId = lockOnEnemyId;
	ChangeState(STATE::Recruit);
}

void Player::RecruitStart(void)
{
	recruitStep = RECRUIT_STEP::Mash;
	recruitGauge = 0.0f;
	recruitTimer = 0.0f;
	recruitQuestion = 0;
	recruitChoice = 0;
	recruitCorrect = 0;
	recruitOrder.clear();
	recruitTalks = nullptr;

	//その場で止まって敵の方を向く
	velocity = Vector3();
	FaceLockOnEnemy();
	AnimePlay(ANIME_TYPE::Idle);

	EnemyBase* enemy = findEnemy ? findEnemy(recruitEnemyId) : nullptr;
	if (enemy == nullptr) { return; }

	//敵の種類ごとの会話を取得
	recruitTalks = &RecruitTalkMng::GetIns().Get(enemy->GetEnemyName());

	//一閃と同じく、すべての敵を止めて、プレイヤーと対象の敵だけを描画する
	if (freezeAllEnemies) { freezeAllEnemies(true); }
	ActorBase::SetDrawFocus({ this, enemy });

	//会話する敵は強制的に待機にして、待機アニメーションだけ動かす（行動は止めたまま）
	enemy->ForceIdle();
	enemy->ReleaseFinishFreeze();

	//カメラ：プレイヤーの斜め後ろから、敵とプレイヤーが同時に映る画角
	Vector3 toEnemy = enemy->GetTrans().pos - trans.pos;
	toEnemy.y = 0.0f;
	const float enemyDist = toEnemy.Length();
	if (enemyDist <= 0.000001f) { return; }
	toEnemy.Normalize();

	const Vector3 right(toEnemy.z, 0.0f, -toEnemy.x);
	const Vector3 camPos = trans.pos
		- toEnemy * RECRUIT_CAM_BACK
		- right * RECRUIT_CAM_SIDE
		+ Vector3::Yonly(RECRUIT_CAM_HEIGHT);
	const Vector3 lookPos = trans.pos
		+ toEnemy * (enemyDist * RECRUIT_CAM_LOOK_RATE)
		+ Vector3::Yonly(RECRUIT_CAM_LOOK_HEIGHT);

	CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, lookPos, Deg2Rad(RECRUIT_CAM_FOV)));
}

void Player::RecruitUpdate(void)
{
	switch (recruitStep)
	{
	case RECRUIT_STEP::Mash:	RecruitMashUpdate();	break;
	case RECRUIT_STEP::Talk:	RecruitTalkUpdate();	break;
	case RECRUIT_STEP::Vanish:
	{
		//敵が消え終わったら、ログを見せて決定ボタンを待つ
		const EnemyBase* enemy = findEnemy ? findEnemy(recruitEnemyId) : nullptr;
		if (enemy == nullptr || enemy->IsDieEnd()) { recruitStep = RECRUIT_STEP::Result; }
		break;
	}
	case RECRUIT_STEP::Result:
		//決定ボタンで説得を終わる
		if (Input::GetIns().GetInfo(KEY_TYPE::Enter).down)
		{
			Snd::GetIns().Play("Comand_Decision");
			ChangeState(STATE::Idle);
		}
		break;
	default:
		//対象がいないなど、始められなかった場合は待機へ
		ChangeState(STATE::Idle);
		break;
	}
}

void Player::RecruitMashUpdate(void)
{
	//スローに関係なく実フレームで数える
	recruitTimer += 1.0f;

	//押すたびに溜まり、放っておくと少しずつ減る
	if (Input::GetIns().GetInfo(KEY_TYPE::PlayerRecruit).down) 
	{ 
		Snd::GetIns().Play("Recruit_CountUp");
		recruitGauge += 1.0f; 
	}
	recruitGauge = (std::max)(recruitGauge - RECRUIT_MASH_DECAY, 0.0f);

	//満タンになったら会話へ
	if (recruitGauge >= RECRUIT_MASH_MAX)
	{
		recruitGauge = RECRUIT_MASH_MAX;

		//会話が登録されていない敵は、連打だけで成功
		if (recruitTalks == nullptr || recruitTalks->empty()) { RecruitSuccess(); return; }

		recruitStep = RECRUIT_STEP::Talk;
		recruitQuestion = 0;
		recruitChoice = 0;
		recruitCorrect = 0;

		//会話の一覧をシャッフルして、先頭から RECRUIT_TALK_MAX 問を使う
		const int talkCount = static_cast<int>(recruitTalks->size());
		recruitOrder.resize(talkCount);
		for (int i = 0; i < talkCount; ++i) { recruitOrder[i] = i; }
		for (int i = talkCount - 1; i > 0; --i) { std::swap(recruitOrder[i], recruitOrder[GetRand(i)]); }
		recruitOrder.resize((std::min)(RECRUIT_TALK_MAX, talkCount));

		//会話の演出開始（敵だけを正面から映す）
		RecruitTalkStart();
		return;
	}

	//時間切れは失敗
	if (recruitTimer >= RECRUIT_MASH_TIME) { RecruitFail(); }
}

void Player::RecruitTalkStart(void)
{
	EnemyBase* enemy = findEnemy ? findEnemy(recruitEnemyId) : nullptr;
	if (enemy == nullptr) { return; }

	//会話中は話し相手の敵だけを映す
	ActorBase::SetDrawFocus({ enemy });

	//敵をプレイヤーのほうへ向ける
	enemy->FaceToPos(trans.pos);

	//敵→プレイヤーの向き（敵の正面）
	Vector3 toPlayer = trans.pos - enemy->GetTrans().pos;
	toPlayer.y = 0.0f;
	if (toPlayer.LengthSq() <= 0.000001f) { return; }
	toPlayer.Normalize();

	//敵の大きさに合わせて距離を決める
	const float dist = enemy->GetShadowSize() * RECRUIT_TALK_CAM_DIST_RATE;

	//敵の足元
	const Vector3 footPos = enemy->GetTrans().pos + Vector3::Yonly(enemy->GetShadowFootY());

	//カメラ：敵の正面から、足元が画面の真ん中に来るように映す（体は枠より上に出る）
	//敵とカメラの間が壁でふさがっていたら、角度をずらして見える位置を探す
	const Vector3 camPos = FindTalkCameraPos(enemy->GetTrans().pos, footPos, toPlayer, dist);
	const Vector3 lookPos = footPos + Vector3::Yonly(RECRUIT_TALK_LOOK_HEIGHT);

	CurrentCamera::Get().StartEvent(new FixedCameraEvent(camPos, lookPos, Deg2Rad(RECRUIT_TALK_CAM_FOV)));

	//カメラの切り替えを暗転で隠す（一閃と同じ）
	if (startBlackout) { startBlackout(); }
}

bool Player::IsVictoryReady(void) const
{
	//一閃・説得の演出中は、それが終わるまで待つ
	return !IsDead()
		&& GetState() != (int)STATE::BreakFinish
		&& recruitStep == RECRUIT_STEP::None;
}

void Player::StartVictory(void)
{
	if (isVictory_) { return; }

	//攻撃などの途中でも待機に戻してから止める
	ChangeState(STATE::Idle);
	isVictory_ = true;
	velocity = Vector3();

	//納刀（ループしない）
	AnimePlay(ANIME_TYPE::Attack_Special_1, 0);
}

bool Player::IsVictorySheathed(void) const
{
	return isVictory_
		&& GetAnimePlayType() == (int)ANIME_TYPE::Attack_Special_1
		&& IsAnimeEnd();
}

Vector3 Player::FindTalkCameraPos(const Vector3& checkFrom, const Vector3& footPos, const Vector3& front, float dist) const
{
	const Vector3 up = Vector3::Yonly(RECRUIT_TALK_CAM_HEIGHT);

	//正面に置いたときの位置
	const Vector3 frontPos = footPos + front * dist + up;

	//壁を調べられないときは正面
	if (!checkStageLine) { return frontPos; }

	//どこもふさがっていたときに使う位置（一番遠くまで見通せた向きの、壁の手前）
	Vector3 bestPos = frontPos;
	float bestLen = -1.0f;

	for (int i = 0; i < RECRUIT_TALK_CAM_TRY_MAX; i++)
	{
		//正面 → 右30度 → 左30度 → 右60度 → 左60度 … の順に試す
		const int step = (i + 1) / 2;
		const float sign = (i % 2 == 1) ? 1.0f : -1.0f;
		const float rad = Deg2Rad(sign * step * RECRUIT_TALK_CAM_TRY_DEG);

		//正面の向きをY軸まわりに回す
		const Vector3 dir(
			front.x * cosf(rad) + front.z * sinf(rad),
			0.0f,
			-front.x * sinf(rad) + front.z * cosf(rad));
		const Vector3 candidate = footPos + dir * dist + up;

		//敵の体の中心からカメラまで見通せれば、そこに決定
		Vector3 hitPos;
		if (!checkStageLine(checkFrom, candidate, hitPos)) { return candidate; }

		//ふさがっている：どこまで見通せたかを覚えておく
		const float len = (hitPos - checkFrom).Length();
		if (len > bestLen)
		{
			bestLen = len;
			const float safeLen = (std::max)(len - RECRUIT_TALK_CAM_WALL_MARGIN, 0.0f);
			bestPos = checkFrom + (candidate - checkFrom).Normalized() * safeLen;
		}
	}

	//どの向きもふさがっていた：一番見通せた向きで、壁の手前に置く
	return bestPos;
}

void Player::RecruitTalkUpdate(void)
{
	const RecruitTalk* talk = GetRecruitTalk();
	if (talk == nullptr) { RecruitFail(); return; }

	//選択肢を選ぶ
	const int choiceMax = RecruitTalkManager::CHOICE_MAX;
	if (Input::GetIns().GetInfo(KEY_TYPE::PlayerRecruitUp).down)
	{ 
		Snd::GetIns().Play("Comand_Select");
		recruitChoice = (recruitChoice + choiceMax - 1) % choiceMax;
	}
	if (Input::GetIns().GetInfo(KEY_TYPE::PlayerRecruitDown).down) 
	{ 
		Snd::GetIns().Play("Comand_Select");
		recruitChoice = (recruitChoice + 1) % choiceMax;
	}

	//決定
	if (!Input::GetIns().GetInfo(KEY_TYPE::Enter).down) 
	{ 
		return; 
	}
	else
	{
		Snd::GetIns().Play("Comand_Decision");
	}

	//MPが足りない選択肢は選べない
	const int mpCost = talk->mpCost[recruitChoice];
	if (mpCost > 0 && !UseMp(mpCost))
	{
		recruitMpShortCounter = RECRUIT_MP_SHORT_FRAME;
		return;
	}

	//HPを支払う
	const int hpCost = talk->hpCost[recruitChoice];
	if (hpCost > 0) { TakeDamage(hpCost); }

	//正解の数を数えて、次の質問へ（正解・不正解に関係なく全問聞く）
	if (recruitChoice == talk->answer) { ++recruitCorrect; }
	++recruitQuestion;
	recruitChoice = 0;

	//全問答え終わるまでは続ける
	if (recruitQuestion < static_cast<int>(recruitOrder.size())) { return; }

	//正解数で判定
	if (recruitCorrect >= RECRUIT_NEED_CORRECT) { RecruitSuccess(); }
	else { RecruitFail(); }
}

void Player::RecruitSuccess(void)
{
	//敵は
	// って消える（倒した扱い）
	if (EnemyBase* enemy = findEnemy ? findEnemy(recruitEnemyId) : nullptr)
	{
		enemy->RecruitSuccess();

		//お友達の一覧に追加
		if (onRecruited) { onRecruited(enemy->GetEnemyName()); }

		//「説得に成功した」「〇〇が仲間になった」のログを出す
		recruitLogName = enemy->GetEnemyName();
	}

	//消え終わるまで待つ
	recruitStep = RECRUIT_STEP::Vanish;
}

void Player::RecruitFail(void)
{
	//敵の怯み値が全回復し、しばらく説得できない（MPは戻らない）
	if (EnemyBase* enemy = findEnemy ? findEnemy(recruitEnemyId) : nullptr) { enemy->RecruitFail(); }
	recruitCoolTime = RECRUIT_COOL_TIME;

	ChangeState(STATE::Idle);
}

void Player::RecruitRelease(void)
{
	//止めていたすべての敵を再開
	if (freezeAllEnemies) { freezeAllEnemies(false); }

	//描画とカメラを元に戻す
	ActorBase::ClearDrawFocus();
	CurrentCamera::Get().EndEvent();

	recruitStep = RECRUIT_STEP::None;
	recruitEnemyId = EnemyBase::INVALID_ID;
	recruitTalks = nullptr;
}


#pragma endregion
